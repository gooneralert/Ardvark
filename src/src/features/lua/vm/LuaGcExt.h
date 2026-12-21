#pragma once

struct lua_State;

namespace Cheat {
namespace Features {
namespace LuaGcExt {

// Registers getgc, setgc, findgc and gcprobe (external heap scan) in the
// executor's Lua state.
void Register(lua_State* L);

} // namespace LuaGcExt
} // namespace Features
} // namespace Cheat
