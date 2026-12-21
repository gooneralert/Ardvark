// External Luau heap scanner, ported from roblox-source-1-master
// (cheat/luavm/gc/gc.cpp, cheat/luavm/game/object.cpp, cheat/luavm/core/link.cpp).
// It reads the game heap through g_Memory and registers getgc, setgc, findgc
// and gcprobe in the executor's own Lua state. setgc is a plain heap scan: no
// game code is patched.
#include "pch.h"
#include "LuaGcExt.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

#include "core/globals/Globals.h"
#include "core/memory/Memory.h"
#include "core/roblox/offsets/Offsets.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Cheat {
namespace Features {
namespace LuaGcExt {
namespace {

struct Io {
    template <class T>
    bool read(std::uintptr_t address, T& out) const {
        if (!address) return false;
        return g_Memory.ReadRawDirect(address, &out, sizeof(T)) == sizeof(T);
    }
    bool read_bytes(std::uintptr_t address, void* out, std::size_t size) const {
        if (!address || !out || !size) return false;
        return g_Memory.ReadRawDirect(address, out, size) == size;
    }
    bool write_bytes(std::uintptr_t address, const void* data, std::size_t size) const {
        if (!address || !data || !size) return false;
        return g_Memory.WriteRawDirect(address, data, size) == size;
    }
};

Io& io() {
    static Io instance;
    return instance;
}

bool plausible(std::uintptr_t address) { return address >= 0x10000 && address < 0x00007FFFFFFFFFFF; }

bool vm_open() { return g_Memory.IsAttached() && g_Memory.GetModuleBase() != 0; }

std::uintptr_t module() { return g_Memory.GetModuleBase(); }

std::size_t module_size() {
    static std::uintptr_t cached_base = 0;
    static std::size_t cached_size = 0;
    const std::uintptr_t base = module();
    if (!base) return 0;
    if (cached_base == base && cached_size) return cached_size;
    std::uint8_t hdr[0x1000]{};
    if (!io().read_bytes(base, hdr, sizeof(hdr))) return 0;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(hdr);
    if (dos->e_lfanew <= 0 || dos->e_lfanew + (int)sizeof(IMAGE_NT_HEADERS64) > (int)sizeof(hdr)) return 0;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(hdr + dos->e_lfanew);
    cached_base = base;
    cached_size = nt->OptionalHeader.SizeOfImage;
    return cached_size;
}

bool read_class(std::uint64_t inst, std::string& out);

bool is_datamodel(std::uintptr_t addr) {
    std::string cls;
    return plausible(addr) && read_class(addr, cls) && cls == "DataModel";
}

std::uintptr_t datamodel() {
    if (is_datamodel(Globals::InstanceDataModel.address)) return Globals::InstanceDataModel.address;
    const std::uintptr_t base = module();
    std::uintptr_t front = 0;
    std::uintptr_t dm = 0;
    if (base && io().read(base + FakeDataModel::Pointer, front) && plausible(front)) {
        if (io().read(front + FakeDataModel::RealDataModel, dm) && is_datamodel(dm)) return dm;
        if (is_datamodel(front)) return front;
    }
    std::uintptr_t ve = 0;
    if (base && io().read(base + VisualEngine::Pointer, ve) && plausible(ve)) {
        std::uintptr_t fake = 0;
        if (io().read(ve + VisualEngine::FakeDataModel, fake) && plausible(fake)) {
            if (io().read(fake + FakeDataModel::RealDataModel, dm) && is_datamodel(dm)) return dm;
            if (io().read(fake + RenderJob::RealDataModel, dm) && is_datamodel(dm)) return dm;
            if (is_datamodel(fake)) return fake;
        }
    }
    return 0;
}

bool read_string(std::uintptr_t object, std::string& out) {
    out.clear();
    if (!plausible(object)) return false;
    std::uint64_t length = 0;
    std::uint64_t capacity = 0;
    if (!io().read(object + 0x10, length) || !io().read(object + 0x18, capacity)) return false;
    if (length > 2048) return false;
    if (length == 0) return true;
    std::uintptr_t text = object;
    if (capacity >= 16 || length >= 16) {
        if (!io().read(object, text) || !plausible(text)) return false;
    }
    out.resize((std::size_t)length);
    if (!io().read_bytes(text, out.data(), (std::size_t)length)) {
        out.clear();
        return false;
    }
    return true;
}

bool read_class(std::uint64_t inst, std::string& out) {
    std::uintptr_t descriptor = 0;
    std::uintptr_t name = 0;
    if (!io().read(inst + ::Instance::ClassDescriptor, descriptor) || !plausible(descriptor)) return false;
    if (!io().read(descriptor + ::Instance::ClassName, name) || !plausible(name)) return false;
    return read_string(name, out);
}

bool children(std::uint64_t inst, std::vector<std::uint64_t>& out) {
    out.clear();
    std::uintptr_t kids = 0;
    std::uintptr_t first = 0;
    std::uintptr_t last = 0;
    if (!io().read(inst + ::Instance::ChildrenStart, kids) || !plausible(kids)) return false;
    if (!io().read(kids, first) || !io().read(kids + ::Instance::ChildrenEnd, last)) return false;
    if (!plausible(first) || last <= first || last - first > 0x100000) return false;
    for (std::uintptr_t p = first; p < last; p += ::Instance::ChildrenStride) {
        std::uintptr_t child = 0;
        if (io().read(p, child) && plausible(child)) out.push_back(child);
    }
    return true;
}

constexpr const char* k_mt = "cheat.GcTable";
constexpr const char* k_fn = "cheat.GcFunc";
char k_tag;
char k_fn_tag;
char k_proto_tag;
constexpr std::uint8_t tt_string = 5;
constexpr std::uint8_t tt_table = 6;
constexpr std::uint8_t tt_function = 7;
constexpr std::uint8_t tt_userdata = 8;
constexpr std::uint8_t tt_thread = 9;
constexpr std::int32_t tv_bool = 1;
constexpr std::int32_t tv_number = 3;
constexpr std::int32_t tv_vector = 4;
constexpr std::int32_t tv_string = 5;
constexpr std::int32_t tv_table = 6;
constexpr std::int32_t tv_function = 7;
constexpr std::int32_t tv_userdata = 8;
constexpr std::int32_t tv_thread = 9;
constexpr std::size_t k_tv = 16;
constexpr std::size_t k_array_max = 100000;

struct Page {
    std::uintptr_t addr;
    std::uint32_t size;
    std::uint32_t block;
};

struct Table {
    std::uintptr_t node;
    std::uintptr_t array;
    std::int32_t sizearray;
    std::uint8_t lsz;
};

struct Item {
    std::string key;
    bool is_bool;
    double num;
    bool flag;
};

bool vm_ok(std::uintptr_t cand, std::uintptr_t& global) {
    if (!plausible(cand)) return false;
    std::uint8_t tt = 0;
    if (!io().read(cand + LuauObject::tt, tt) || tt != tt_thread) return false;
    const std::uintptr_t g_offs[] = { 0x8, 0x18, 0x20, 0x28, 0x30, LuaState::Global, 0x40, 0x48, 0x50, 0x58, 0x60, 0x68, 0x70, 0x78, 0x80, 0x88, 0x90 };
    for (std::uintptr_t off : g_offs) {
        std::uintptr_t g = 0;
        std::uintptr_t main = 0;
        if (!io().read(cand + off, g) || !plausible(g)) continue;
        if (io().read(g + LuauGlobal::mainthread, main) && main == cand) {
            global = g;
            return true;
        }
    }
    return false;
}

std::uintptr_t decode_state(std::uintptr_t field, std::uint64_t enc) {
    const std::uint64_t key = (std::uint32_t)field;
    return (std::uintptr_t)(enc ^ (key | (key << 32)));
}

bool take_vm(std::uint64_t kid, std::uintptr_t& vm, std::uintptr_t& global) {
    std::string cls;
    if (!read_class(kid, cls) || cls != "ScriptContext") return false;
    const std::uintptr_t slots[] = {
        ScriptContext::LuaStateMain,
        ScriptContext::LuaStateCore,
    };
    for (std::uintptr_t slot : slots) {
        std::uint64_t enc = 0;
        if (!io().read(kid + slot, enc) || !enc) continue;
        const std::uintptr_t cands[] = {
            decode_state(kid + slot, enc),
            (std::uintptr_t)((std::uint32_t)enc ^ (std::uint32_t)(enc >> 32)),
            (std::uintptr_t)enc,
        };
        for (std::uintptr_t cand : cands) {
            if (!vm_ok(cand, global)) continue;
            vm = cand;
            return true;
        }
    }
    return false;
}

bool find_vm(std::uintptr_t& vm, std::uintptr_t& global) {
    if (!vm_open()) return false;
    const std::uintptr_t dm = datamodel();
    std::vector<std::uint64_t> kids;
    if (!dm || !children(dm, kids)) return false;
    for (std::uint64_t kid : kids) {
        if (take_vm(kid, vm, global)) return true;
        std::vector<std::uint64_t> sub;
        if (!children(kid, sub)) continue;
        for (std::uint64_t s : sub)
            if (take_vm(s, vm, global)) return true;
    }
    return false;
}

std::vector<Page> pages(std::uintptr_t global);

void push_global_ptr(std::uintptr_t cand, std::vector<std::uintptr_t>& globals) {
    std::uintptr_t global = 0;
    if (!vm_ok(cand, global)) return;
    for (std::uintptr_t g : globals) if (g == global) return;
    globals.push_back(global);
}

void scan_wrapper_fields(std::uintptr_t base, std::uintptr_t span, std::vector<std::uintptr_t>& globals) {
    if (!plausible(base)) return;
    for (std::uintptr_t off = 0; off < span; off += 8) {
        std::uint64_t enc = 0;
        if (!io().read(base + off, enc) || !enc) continue;
        push_global_ptr((std::uintptr_t)enc, globals);
        push_global_ptr((std::uintptr_t)((std::uint32_t)enc ^ (std::uint32_t)(enc >> 32)), globals);
    }
}

void push_vm(std::uint64_t kid, std::vector<std::uintptr_t>& globals) {
    std::string cls;
    if (!read_class(kid, cls) || cls != "ScriptContext") return;
    const std::uintptr_t slots[] = {
        ScriptContext::LuaStateMain,
        ScriptContext::LuaStateCore,
    };
    for (std::uintptr_t slot : slots) {
        std::uint64_t enc = 0;
        if (!io().read(kid + slot, enc) || !enc) continue;
        const std::uintptr_t cands[] = {
            decode_state(kid + slot, enc),
            (std::uintptr_t)enc,
            (std::uintptr_t)((std::uint32_t)enc ^ (std::uint32_t)(enc >> 32)),
        };
        for (std::uintptr_t cand : cands) {
            push_global_ptr(cand, globals);
            scan_wrapper_fields(cand, 0x100, globals);
        }
    }
    std::unordered_set<std::uintptr_t> visited;
    std::vector<std::uintptr_t> todo;
    for (std::uintptr_t off = 0; off < 0x2000; off += 8) {
        std::uint64_t enc = 0;
        if (!io().read(kid + off, enc) || !enc) continue;
        const std::uintptr_t cands[] = {
            decode_state(kid + off, enc),
            (std::uintptr_t)enc,
            (std::uintptr_t)((std::uint32_t)enc ^ (std::uint32_t)(enc >> 32)),
        };
        for (std::uintptr_t cand : cands) {
            if (!plausible(cand)) continue;
            std::uintptr_t global = 0;
            if (vm_ok(cand, global)) {
                bool known = false;
                for (std::uintptr_t g : globals) if (g == global) { known = true; break; }
                if (!known) globals.push_back(global);
                continue;
            }
            if (todo.size() < 256 && visited.insert(cand).second) todo.push_back(cand);
        }
    }
    for (std::size_t i = 0; i < todo.size() && i < 256; ++i) {
        const std::uintptr_t member = todo[i];
        scan_wrapper_fields(member, 0x100, globals);
        std::vector<std::uintptr_t> nested;
        for (std::uintptr_t off = 0; off < 0x100 && nested.size() < 32; off += 8) {
            std::uint64_t enc = 0;
            if (!io().read(member + off, enc) || !enc) continue;
            const std::uintptr_t cand = (std::uintptr_t)enc;
            if (cand != member && plausible(cand) && nested.size() < 32) nested.push_back(cand);
        }
        for (std::uintptr_t inner : nested) {
            std::uintptr_t global = 0;
            if (vm_ok(inner, global)) {
                bool known = false;
                for (std::uintptr_t g : globals) if (g == global) { known = true; break; }
                if (!known) globals.push_back(global);
            }
        }
    }
}

std::vector<std::uintptr_t> find_globals() {
    std::vector<std::uintptr_t> globals;
    if (!vm_open()) return globals;
    const std::uintptr_t dm = datamodel();
    std::vector<std::uint64_t> kids;
    if (!dm || !children(dm, kids)) return globals;
    for (std::uint64_t kid : kids) {
        push_vm(kid, globals);
        std::vector<std::uint64_t> sub;
        if (!children(kid, sub)) continue;
        for (std::uint64_t s : sub) push_vm(s, globals);
    }
    if (globals.empty()) {
        std::uintptr_t vm = 0, global = 0;
        if (find_vm(vm, global)) globals.push_back(global);
    }
    return globals;
}

std::vector<Page> all_pages() {
    std::vector<Page> out;
    const std::vector<std::uintptr_t> globals = find_globals();
    std::unordered_set<std::uintptr_t> seen;
    for (std::uintptr_t g : globals) {
        for (const Page& p : pages(g))
            if (seen.insert(p.addr).second) out.push_back(p);
    }
    return out;
}

bool read_page(std::uintptr_t addr, Page& page, std::uintptr_t (&links)[4]) {
    std::uint8_t h[0x48]{};
    if (!plausible(addr) || !io().read_bytes(addr, h, sizeof(h))) return false;
    std::int32_t size = 0, block = 0;
    std::memcpy(&size, h + LuauObject::page_size, 4);
    std::memcpy(&block, h + LuauObject::page_block, 4);
    if (size < 0x40 || size > 0x10000000 || block < 16 || block > size - (std::int32_t)LuauObject::page_data) return false;
    if ((size - (std::int32_t)LuauObject::page_data) / block < 1) return false;
    page.size = (std::uint32_t)size;
    page.block = (std::uint32_t)block;
    std::memcpy(links, h, sizeof(links));
    page.addr = addr;
    return true;
}

std::vector<Page> pages(std::uintptr_t global) {
    std::vector<Page> out;
    std::unordered_set<std::uintptr_t> seen;
    std::vector<std::uintptr_t> todo;
    auto consider = [&](std::uintptr_t addr) {
        if (plausible(addr)) todo.push_back(addr);
    };
    std::uintptr_t head[0x300 / 8]{};
    if (io().read_bytes(global, head, sizeof(head))) {
        for (std::uintptr_t p : head) consider(p);
    }
    auto walk_root = [&](std::uintptr_t root) {
        std::uintptr_t p = 0;
        if (!io().read(global + root, p)) return;
        std::unordered_set<std::uintptr_t> hops;
        for (int i = 0; i < 20000 && plausible(p); ++i) {
            if (!hops.insert(p).second) break;
            consider(p);
            std::uintptr_t next = 0;
            if (!io().read(p + LuauGlobal::page_next_all, next) || next == p) break;
            p = next;
        }
    };
    walk_root(LuauGlobal::gcopages);
    walk_root(LuauGlobal::gcopages_large);
    for (std::uintptr_t i = 0; i < LuauGlobal::gcopages_domain_count; ++i)
        walk_root(LuauGlobal::gcopages_domains + i * LuauGlobal::gcopages_domain_stride);
    while (!todo.empty()) {
        const std::uintptr_t addr = todo.back();
        todo.pop_back();
        Page page{};
        std::uintptr_t links[4]{};
        if (!seen.insert(addr).second || !read_page(addr, page, links)) continue;
        out.push_back(page);
        for (std::uintptr_t l : links)
            if (l) consider(l);
    }
    return out;
}

template <class F>
void each_block(const std::vector<Page>& list, F&& f) {
    std::vector<std::uint8_t> buf;
    for (const Page& page : list) {
        if (page.size > 0x400000) continue;
        const std::size_t count = (page.size - LuauObject::page_data) / page.block;
        if (count < 1 || count > 0x20000) continue;
        buf.resize(count * page.block);
        if (!io().read_bytes(page.addr + LuauObject::page_data, buf.data(), buf.size())) continue;
        for (std::size_t i = 0; i < count; ++i) {
            const std::uint8_t* b = buf.data() + i * page.block;
            const std::uint8_t tt = b[LuauObject::tt];
            if (tt < tt_string || tt > 15) continue;
            if (!f(page.addr + LuauObject::page_data + i * page.block, b, page.block)) return;
        }
    }
}

bool table_from_block(const std::uint8_t* b, Table& t) {
    if (b[LuauObject::tt] != tt_table) return false;
    t.lsz = b[LuauObject::table_lsz];
    if (t.lsz > 18) return false;
    std::memcpy(&t.sizearray, b + LuauObject::table_sizearray, 4);
    std::memcpy(&t.node, b + LuauObject::table_node, 8);
    std::memcpy(&t.array, b + LuauObject::table_array, 8);
    if (t.sizearray < 0 || t.sizearray > 1000000) return false;
    if (!plausible(t.node) || (t.node & 7)) return false;
    if (t.node >= module() && t.node < module() + module_size()) return false;
    return true;
}

bool read_table(std::uintptr_t addr, Table& t) {
    std::uint8_t b[0x30]{};
    if (!plausible(addr) || !io().read_bytes(addr, b, sizeof(b))) return false;
    return table_from_block(b, t);
}

bool has_hash(const Table& t) {
    return plausible(t.node) && !(t.node >= module() && t.node < module() + module_size());
}

bool read_nodes(const Table& t, std::vector<std::uint8_t>& out) {
    out.clear();
    if (!has_hash(t)) return true;
    out.resize((std::size_t)LuauObject::node_size << t.lsz);
    return io().read_bytes(t.node, out.data(), out.size());
}

bool read_tstring(std::uintptr_t ts, std::string& out) {
    std::uint32_t len = 0;
    if (!plausible(ts) || !io().read(ts + LuauObject::string_len, len) || len > 0x10000) return false;
    out.resize(len);
    return len == 0 || io().read_bytes(ts + LuauObject::string_data, out.data(), len);
}

std::uintptr_t u64(const std::uint8_t* b) {
    std::uintptr_t v = 0;
    std::memcpy(&v, b, 8);
    return v;
}

void new_func(lua_State* L, std::uintptr_t addr, bool proto);

void new_proxy(lua_State* L, std::uintptr_t addr) {
    lua_createtable(L, 0, 0);
    luaL_setmetatable(L, k_mt);
    lua_pushinteger(L, (lua_Integer)addr);
    lua_rawsetp(L, -2, &k_tag);
}

std::uintptr_t proxy_addr(lua_State* L, int idx) {
    lua_rawgetp(L, idx, &k_tag);
    const std::uintptr_t addr = (std::uintptr_t)lua_tointeger(L, -1);
    lua_pop(L, 1);
    return addr;
}

void push_tv_bytes(lua_State* L, const std::uint8_t* b) {
    std::int32_t tt = 0;
    std::memcpy(&tt, b + LuauObject::tv_tt, 4);
    char text[48];
    switch (tt) {
    case tv_bool:
        lua_pushboolean(L, b[0] != 0);
        return;
    case tv_number: {
        double v = 0;
        std::memcpy(&v, b, 8);
        lua_pushnumber(L, v);
        return;
    }
    case tv_vector: {
        float v[3];
        std::memcpy(v, b, 8);
        std::memcpy(v + 2, b + 8, 4);
        lua_createtable(L, 0, 3);
        lua_pushnumber(L, v[0]);
        lua_setfield(L, -2, "x");
        lua_pushnumber(L, v[1]);
        lua_setfield(L, -2, "y");
        lua_pushnumber(L, v[2]);
        lua_setfield(L, -2, "z");
        return;
    }
    case tv_string: {
        std::string s;
        if (read_tstring(u64(b), s)) lua_pushlstring(L, s.data(), s.size());
        else lua_pushnil(L);
        return;
    }
    case tv_table: {
        Table t{};
        if (read_table(u64(b), t)) new_proxy(L, u64(b));
        else lua_pushnil(L);
        return;
    }
    case tv_function:
        new_func(L, u64(b), false);
        return;
    case tv_userdata:
    case tv_thread:
        std::snprintf(text, sizeof(text), "%s: 0x%llX", tt == tv_thread ? "thread" : "userdata", (unsigned long long)u64(b));
        lua_pushstring(L, text);
        return;
    default:
        lua_pushnil(L);
        return;
    }
}

void push_tv(lua_State* L, std::uintptr_t tv) {
    std::uint8_t b[k_tv]{};
    if (!io().read_bytes(tv, b, sizeof(b))) lua_pushnil(L);
    else push_tv_bytes(L, b);
}

std::uintptr_t locate(lua_State* L, int idx, const Table& t) {
    if (lua_isinteger(L, idx)) {
        const lua_Integer k = lua_tointeger(L, idx);
        if (k >= 1 && k <= t.sizearray) return t.array + (std::uintptr_t)(k - 1) * k_tv;
    }
    if (lua_type(L, idx) != LUA_TSTRING) return 0;
    std::size_t len = 0;
    const char* key = lua_tolstring(L, idx, &len);
    std::vector<std::uint8_t> nodes;
    if (!read_nodes(t, nodes)) return 0;
    std::string text;
    for (std::size_t o = 0; o + LuauObject::node_size <= nodes.size(); o += LuauObject::node_size) {
        if ((nodes[o + LuauObject::node_keytt] & 0xF) != tv_string) continue;
        const std::uintptr_t ts = u64(&nodes[o + LuauObject::node_key]);
        if (!read_tstring(ts, text) || text.size() != len || std::memcmp(text.data(), key, len) != 0) continue;
        return t.node + o;
    }
    return 0;
}

int proxy_index(lua_State* L) {
    Table t{};
    if (!read_table(proxy_addr(L, 1), t)) {
        lua_pushnil(L);
        return 1;
    }
    const std::uintptr_t slot = locate(L, 2, t);
    if (slot) push_tv(L, slot);
    else lua_pushnil(L);
    return 1;
}

int proxy_newindex(lua_State* L) {
    Table t{};
    if (!read_table(proxy_addr(L, 1), t)) return luaL_error(L, "gc table is gone");
    const std::uintptr_t slot = locate(L, 2, t);
    if (!slot) return luaL_error(L, "gc table has no such field");
    std::int32_t tt = 0;
    if (!io().read(slot + LuauObject::tv_tt, tt)) return luaL_error(L, "gc table read failed");
    if (tt == tv_number && lua_type(L, 3) == LUA_TNUMBER) {
        const double v = lua_tonumber(L, 3);
        io().write_bytes(slot, &v, sizeof(v));
    } else if (tt == tv_bool && lua_type(L, 3) == LUA_TBOOLEAN) {
        const std::uint32_t v = lua_toboolean(L, 3) ? 1u : 0u;
        io().write_bytes(slot, &v, sizeof(v));
    } else {
        return luaL_error(L, "gc table field is not a number or boolean of the same type");
    }
    return 0;
}

int proxy_len(lua_State* L) {
    Table t{};
    lua_pushinteger(L, read_table(proxy_addr(L, 1), t) ? t.sizearray : 0);
    return 1;
}

int proxy_tostring(lua_State* L) {
    char text[40];
    std::snprintf(text, sizeof(text), "gctable: 0x%llX", (unsigned long long)proxy_addr(L, 1));
    lua_pushstring(L, text);
    return 1;
}

int proxy_pairs(lua_State* L) {
    Table t{};
    const bool alive = read_table(proxy_addr(L, 1), t);
    lua_newtable(L);
    if (alive && t.sizearray > 0 && (std::size_t)t.sizearray <= k_array_max) {
        std::vector<std::uint8_t> arr((std::size_t)t.sizearray * k_tv);
        if (io().read_bytes(t.array, arr.data(), arr.size())) {
            for (std::int32_t i = 0; i < t.sizearray; ++i) {
                push_tv_bytes(L, arr.data() + (std::size_t)i * k_tv);
                if (lua_isnil(L, -1)) lua_pop(L, 1);
                else lua_rawseti(L, -2, (lua_Integer)i + 1);
            }
        }
    }
    std::vector<std::uint8_t> nodes;
    if (alive) read_nodes(t, nodes);
    std::string text;
    for (std::size_t o = 0; o + LuauObject::node_size <= nodes.size(); o += LuauObject::node_size) {
        const std::uint8_t kt = nodes[o + LuauObject::node_keytt] & 0xF;
        const std::uint8_t* key = &nodes[o + LuauObject::node_key];
        if (kt == tv_string && read_tstring(u64(key), text)) lua_pushlstring(L, text.data(), text.size());
        else if (kt == tv_number) {
            double v = 0;
            std::memcpy(&v, key, 8);
            lua_pushnumber(L, v);
        } else continue;
        push_tv_bytes(L, &nodes[o]);
        if (lua_isnil(L, -1)) lua_pop(L, 2);
        else lua_rawset(L, -3);
    }
    lua_getglobal(L, "next");
    lua_insert(L, -2);
    lua_pushnil(L);
    return 3;
}

int l_getgc(lua_State* L) {
    if (!vm_open()) return luaL_error(L, "getgc: lua vm not found");
    const std::vector<Page> list = all_pages();
    if (list.empty()) return luaL_error(L, "getgc: lua vm not found");
    if (!lua_toboolean(L, 1)) {
        std::int64_t strings = 0, tables = 0, functions = 0, userdata = 0, threads = 0;
        each_block(list, [&](std::uintptr_t, const std::uint8_t* b, std::uint32_t) {
            switch (b[LuauObject::tt]) {
            case tt_string: ++strings; break;
            case tt_table: ++tables; break;
            case tt_function: ++functions; break;
            case tt_userdata: ++userdata; break;
            case tt_thread: ++threads; break;
            default: break;
            }
            return true;
        });
        lua_createtable(L, 0, 6);
        lua_pushinteger(L, (lua_Integer)find_globals().size());
        lua_setfield(L, -2, "globals");
        lua_pushinteger(L, (lua_Integer)list.size());
        lua_setfield(L, -2, "pages");
        lua_pushinteger(L, strings);
        lua_setfield(L, -2, "strings");
        lua_pushinteger(L, tables);
        lua_setfield(L, -2, "tables");
        lua_pushinteger(L, functions);
        lua_setfield(L, -2, "functions");
        lua_pushinteger(L, userdata);
        lua_setfield(L, -2, "userdata");
        lua_pushinteger(L, threads);
        lua_setfield(L, -2, "threads");
        return 1;
    }
    const lua_Integer limit = luaL_optinteger(L, 2, 20000);
    lua_Integer n = 0;
    lua_createtable(L, 0, 0);
    each_block(list, [&](std::uintptr_t addr, const std::uint8_t* b, std::uint32_t block) {
        Table t{};
        if (block < 0x30 || !table_from_block(b, t)) return true;
        luaL_checkstack(L, 4, "getgc");
        new_proxy(L, addr);
        lua_rawseti(L, -2, ++n);
        return n < limit;
    });
    return 1;
}

bool item_from(lua_State* L, int key_idx, int value_idx, Item& item) {
    item.key = luaL_checkstring(L, key_idx);
    item.is_bool = false;
    item.num = 0;
    item.flag = false;
    if (lua_type(L, value_idx) == LUA_TNUMBER) {
        item.num = lua_tonumber(L, value_idx);
        return true;
    }
    if (lua_type(L, value_idx) == LUA_TBOOLEAN) {
        item.is_bool = true;
        item.flag = lua_toboolean(L, value_idx) != 0;
        return true;
    }
    return false;
}

int l_setgc(lua_State* L) {
    std::vector<Item> items;
    if (lua_istable(L, 1)) {
        lua_pushnil(L);
        while (lua_next(L, 1)) {
            Item item;
            if (lua_type(L, -2) != LUA_TSTRING || !item_from(L, -2, -1, item)) return luaL_error(L, "setgc: table entries must be name = number|boolean");
            items.push_back(item);
            lua_pop(L, 1);
        }
    } else {
        Item item;
        if (!item_from(L, 1, 2, item)) return luaL_error(L, "setgc: value must be a number or a boolean");
        items.push_back(item);
    }
    if (!vm_open()) return luaL_error(L, "setgc: lua vm not found");
    const std::vector<Page> list = all_pages();
    if (list.empty()) return luaL_error(L, "setgc: lua vm not found");
    std::unordered_map<std::uintptr_t, std::string> keys;
    auto key_text = [&](std::uintptr_t ts, std::string& text) -> bool {
        const auto it = keys.find(ts);
        if (it != keys.end()) { text = it->second; return !text.empty(); }
        if (!read_tstring(ts, text)) return false;
        if (keys.size() < 200000) keys.emplace(ts, text);
        return !text.empty();
    };
    lua_Integer hits = 0;
    std::vector<std::uint8_t> nodes;
    std::string text;
    each_block(list, [&](std::uintptr_t, const std::uint8_t* b, std::uint32_t block) {
        Table t{};
        if (block < 0x30 || !table_from_block(b, t) || !has_hash(t) || !read_nodes(t, nodes)) return true;
        for (std::size_t o = 0; o + LuauObject::node_size <= nodes.size(); o += LuauObject::node_size) {
            if ((nodes[o + LuauObject::node_keytt] & 0xF) != tv_string) continue;
            if (!key_text(u64(&nodes[o + LuauObject::node_key]), text)) continue;
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (items[i].key != text) continue;
                const Item& item = items[i];
                std::int32_t vtt = 0;
                std::memcpy(&vtt, &nodes[o + LuauObject::tv_tt], 4);
                const int kind = vtt & 0xF;
                if (item.is_bool && kind == tv_bool) {
                    const std::uint32_t v = item.flag ? 1u : 0u;
                    if (io().write_bytes(t.node + o, &v, sizeof(v))) ++hits;
                } else if (!item.is_bool && kind == tv_number) {
                    if (io().write_bytes(t.node + o, &item.num, sizeof(item.num))) ++hits;
                }
            }
        }
        return true;
    });
    lua_pushinteger(L, hits);
    return 1;
}

bool same_tv(const std::uint8_t* node, lua_State* L, int idx) {
    std::int32_t tt = 0;
    std::memcpy(&tt, node + LuauObject::tv_tt, 4);
    const int kind = lua_type(L, idx);
    if (kind == LUA_TNUMBER && tt == tv_number) {
        double v = 0;
        std::memcpy(&v, node, 8);
        return v == lua_tonumber(L, idx);
    }
    if (kind == LUA_TBOOLEAN && tt == tv_bool) return (node[0] != 0) == (lua_toboolean(L, idx) != 0);
    if (kind == LUA_TSTRING && tt == tv_string) {
        std::size_t len = 0;
        const char* want = lua_tolstring(L, idx, &len);
        std::string text;
        return read_tstring(u64(node), text) && text.size() == len && std::memcmp(text.data(), want, len) == 0;
    }
    return false;
}

int l_findgc(lua_State* L) {
    std::size_t klen = 0;
    const char* key = luaL_checklstring(L, 1, &klen);
    const bool filter = !lua_isnoneornil(L, 2);
    const lua_Integer limit = luaL_optinteger(L, 3, 100);
    if (!vm_open()) return luaL_error(L, "findgc: lua vm not found");
    const std::vector<Page> list = all_pages();
    if (list.empty()) return luaL_error(L, "findgc: lua vm not found");
    lua_createtable(L, 0, 0);
    if (limit < 1) return 1;
    lua_Integer n = 0;
    std::unordered_map<std::uintptr_t, std::string> keys;
    auto key_matches = [&](std::uintptr_t ts) -> bool {
        const auto it = keys.find(ts);
        if (it != keys.end()) return it->second.size() == klen && std::memcmp(it->second.data(), key, klen) == 0;
        std::string text;
        if (!read_tstring(ts, text)) return false;
        if (keys.size() < 200000) keys.emplace(ts, text);
        return text.size() == klen && std::memcmp(text.data(), key, klen) == 0;
    };
    std::vector<std::uint8_t> nodes;
    each_block(list, [&](std::uintptr_t addr, const std::uint8_t* b, std::uint32_t block) {
        Table t{};
        if (block < 0x30 || !table_from_block(b, t) || !has_hash(t) || !read_nodes(t, nodes)) return true;
        for (std::size_t o = 0; o + LuauObject::node_size <= nodes.size(); o += LuauObject::node_size) {
            if ((nodes[o + LuauObject::node_keytt] & 0xF) != tv_string) continue;
            if (!key_matches(u64(&nodes[o + LuauObject::node_key]))) continue;
            if (filter && !same_tv(&nodes[o], L, 2)) continue;
            luaL_checkstack(L, 6, "findgc");
            lua_createtable(L, 0, 2);
            push_tv_bytes(L, &nodes[o]);
            lua_setfield(L, -2, "value");
            new_proxy(L, addr);
            lua_setfield(L, -2, "table");
            lua_rawseti(L, -2, ++n);
            return n < limit;
        }
        return true;
    });
    return 1;
}

void new_func(lua_State* L, std::uintptr_t addr, bool proto) {
    lua_createtable(L, 0, 0);
    luaL_setmetatable(L, k_fn);
    lua_pushinteger(L, (lua_Integer)addr);
    lua_rawsetp(L, -2, &k_fn_tag);
    lua_pushboolean(L, proto);
    lua_rawsetp(L, -2, &k_proto_tag);
}

int l_gcprobe(lua_State* L) {
    std::size_t klen = 0;
    const char* key = luaL_checklstring(L, 1, &klen);
    if (!vm_open()) return luaL_error(L, "gcprobe: lua vm not found");
    const std::vector<std::uintptr_t> globals = find_globals();
    const std::vector<Page> list = all_pages();
    lua_Integer strings = 0, tables = 0, hits = 0;
    std::vector<std::string> values;
    each_block(list, [&](std::uintptr_t, const std::uint8_t* b, std::uint32_t block) {
        if (b[LuauObject::tt] != tt_string) return true;
        if (block < LuauObject::string_data || block < LuauObject::string_len + 4) return true;
        std::uint32_t len = 0;
        std::memcpy(&len, b + LuauObject::string_len, 4);
        if (len == klen && len <= block - LuauObject::string_data && std::memcmp(b + LuauObject::string_data, key, klen) == 0) ++strings;
        return true;
    });
    std::unordered_map<std::uintptr_t, std::string> keys;
    auto key_text = [&](std::uintptr_t ts, std::string& text) -> bool {
        const auto it = keys.find(ts);
        if (it != keys.end()) { text = it->second; return true; }
        if (!read_tstring(ts, text)) return false;
        if (keys.size() < 200000) keys.emplace(ts, text);
        return true;
    };
    std::vector<std::uint8_t> nodes;
    std::string text;
    each_block(list, [&](std::uintptr_t, const std::uint8_t* b, std::uint32_t block) {
        Table t{};
        if (block < 0x30 || !table_from_block(b, t)) return true;
        ++tables;
        if (!has_hash(t) || !read_nodes(t, nodes)) return true;
        for (std::size_t o = 0; o + LuauObject::node_size <= nodes.size(); o += LuauObject::node_size) {
            if ((nodes[o + LuauObject::node_keytt] & 0xF) != tv_string) continue;
            if (!key_text(u64(&nodes[o + LuauObject::node_key]), text)) continue;
            if (text.size() != klen || std::memcmp(text.data(), key, klen) != 0) continue;
            ++hits;
            std::int32_t vtt = 0;
            std::memcpy(&vtt, &nodes[o + LuauObject::tv_tt], 4);
            const int kind = vtt & 0xF;
            char vb[64];
            if (kind == tv_number) {
                double v = 0;
                std::memcpy(&v, &nodes[o], 8);
                std::snprintf(vb, sizeof(vb), "number %.14g", v);
            } else if (kind == tv_bool) {
                std::snprintf(vb, sizeof(vb), "bool %s", nodes[o] ? "true" : "false");
            } else {
                std::snprintf(vb, sizeof(vb), "tt=%d", kind);
            }
            if (values.size() < 10) values.emplace_back(vb);
        }
        return true;
    });
    lua_createtable(L, 0, 8);
    lua_pushinteger(L, (lua_Integer)globals.size());
    lua_setfield(L, -2, "globals");
    lua_pushinteger(L, (lua_Integer)list.size());
    lua_setfield(L, -2, "pages");
    lua_pushinteger(L, tables);
    lua_setfield(L, -2, "tables");
    lua_pushinteger(L, strings);
    lua_setfield(L, -2, "string_matches");
    lua_pushinteger(L, hits);
    lua_setfield(L, -2, "key_nodes");
    lua_createtable(L, (int)values.size(), 0);
    for (std::size_t i = 0; i < values.size(); ++i) {
        lua_pushlstring(L, values[i].data(), values[i].size());
        lua_rawseti(L, -2, (lua_Integer)i + 1);
    }
    lua_setfield(L, -2, "values");
    return 1;
}

int fn_tostring(lua_State* L) {
    lua_rawgetp(L, 1, &k_fn_tag);
    const std::uintptr_t addr = (std::uintptr_t)lua_tointeger(L, -1);
    lua_pop(L, 1);
    lua_rawgetp(L, 1, &k_proto_tag);
    const bool proto = lua_toboolean(L, -1) != 0;
    lua_pop(L, 1);
    char text[64];
    std::snprintf(text, sizeof(text), "%s: 0x%llX", proto ? "proto" : "function", (unsigned long long)addr);
    lua_pushstring(L, text);
    return 1;
}

int fn_call(lua_State* L) {
    return luaL_error(L, "cannot call a game closure");
}

} // namespace

void Register(lua_State* L) {
    luaL_newmetatable(L, k_mt);
    lua_pushcfunction(L, proxy_index);
    lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, proxy_newindex);
    lua_setfield(L, -2, "__newindex");
    lua_pushcfunction(L, proxy_len);
    lua_setfield(L, -2, "__len");
    lua_pushcfunction(L, proxy_pairs);
    lua_setfield(L, -2, "__pairs");
    lua_pushcfunction(L, proxy_tostring);
    lua_setfield(L, -2, "__tostring");
    lua_pop(L, 1);
    lua_pushcfunction(L, l_getgc);
    lua_setglobal(L, "getgc");
    lua_pushcfunction(L, l_gcprobe);
    lua_setglobal(L, "gcprobe");
    lua_pushcfunction(L, l_setgc);
    lua_setglobal(L, "setgc");
    lua_pushcfunction(L, l_findgc);
    lua_setglobal(L, "findgc");
    luaL_newmetatable(L, k_fn);
    lua_pushcfunction(L, fn_tostring);
    lua_setfield(L, -2, "__tostring");
    lua_pushcfunction(L, fn_call);
    lua_setfield(L, -2, "__call");
    lua_pop(L, 1);
    // Only the GC heap API is registered. Ardvark keeps its own getscripts,
    // and the source module's getloadedmodules and function-introspection
    // helpers (getupvalues/getconstants/getprotos/getinfo/...) are not needed.
}

} // namespace LuaGcExt
} // namespace Features
} // namespace Cheat
