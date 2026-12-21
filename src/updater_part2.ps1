# updater_part2.ps1 - Part 2 of 2 (lives inside src/)
# Everything after the source install:
#   Step 3 - Reads the two local offset files (offsets.h and offsets2.h),
#            merges them, and writes src\src\core\roblox\offsets\Offsets.h
#   Step 4 - Builds the external with MSBuild (Release x64)
#   Step 5 - Creates the Ardvark.lnk shortcut one folder above src
#
# Booted automatically by updater.ps1 (part 1) from the freshly downloaded
# src, or run it directly from src.
#
# Offset sources (local files, no downloads):
#   offsets.h  is the primary source.
#   offsets2.h fills in missing offsets.
# Duplicates: if an offset name already exists in the same namespace from
# offsets.h, the offsets2.h version is skipped (primary wins).
#
# Parameters (optional):
#   -OutputFile : path to output file (default: src\core\roblox\offsets\Offsets.h
#                 relative to this script, i.e. inside this src folder)
#   -TheosUrl   : unused, kept only so part 1 can still pass it
#   -JonahUrl   : unused, kept only so part 1 can still pass it
#   -Version    : unused, kept only so part 1 can still pass it

[CmdletBinding()]
param(
    [string]$OutputFile   = 'src\core\roblox\offsets\Offsets.h',
    [string]$TheosUrl     = '',
    [string]$JonahUrl     = '',
    [string]$Version      = ''
)

try {
$ErrorActionPreference = 'Stop'

# Resolve output path relative to this script if not rooted
if (-not [System.IO.Path]::IsPathRooted($OutputFile)) {
    $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    $OutputFile = Join-Path $scriptDir $OutputFile
}

# ---- Helper: case-sensitive ordered map ----
function New-Map {
    return New-Object -TypeName System.Collections.Specialized.OrderedDictionary -ArgumentList ([System.StringComparer]::Ordinal)
}

# ---- Helper: locate a local offsets file ----
function Find-LocalOffsetsFile {
    param([string]$Name, [string]$OutFile)

    $candidates = @()
    # Next to this script, and one folder up (repo root, next to updater.ps1).
    if ($PSScriptRoot) {
        $candidates += (Join-Path $PSScriptRoot $Name)
        $candidates += (Join-Path (Split-Path -Parent $PSScriptRoot) $Name)
    }

    foreach ($candidate in $candidates) {
        if (-not $candidate) { continue }
        # Never read the generated Offsets.h as a source (case-insensitive match).
        if ($OutFile -and ($candidate -ieq $OutFile)) { continue }
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            return $candidate
        }
    }
    return $null
}

# ---- Read the two local offset files ----
$primaryFile = Find-LocalOffsetsFile -Name 'offsets.h' -OutFile $OutputFile
if (-not $primaryFile) {
    throw 'offsets.h not found. Put offsets.h next to updater.ps1 or next to updater_part2.ps1.'
}
$secondaryFile = Find-LocalOffsetsFile -Name 'offsets2.h' -OutFile $OutputFile
if (-not $secondaryFile) {
    throw 'offsets2.h not found. Put offsets2.h next to updater.ps1 or next to updater_part2.ps1.'
}

Write-Host "Reading primary offsets from $primaryFile ..."
$primaryContent = Get-Content -Path $primaryFile -Raw

Write-Host "Reading secondary offsets from $secondaryFile ..."
$secondaryContent = Get-Content -Path $secondaryFile -Raw

# Existing Offsets.h is used only to fill names that the new files do not have.
$fallbackContent = $null
$fallbackFile = $null
if (Test-Path -LiteralPath $OutputFile -PathType Leaf) {
    $fallbackFile = $OutputFile
    $fallbackContent = Get-Content -Path $OutputFile -Raw -ErrorAction SilentlyContinue
}

# ---- Helper: find top-level namespace blocks (brace-matched, comments skipped) ----
function Get-NamespaceBlocks {
    param([string]$Text)

    $blocks = @()
    $i = 0
    $len = $Text.Length
    $nsStartRegex = [regex]'^namespace\s+([A-Za-z_]\w*)\s*\{'

    while ($i -lt $len) {
        $c = $Text[$i]

        # Skip // comments
        if ($c -eq '/' -and ($i + 1) -lt $len -and $Text[$i + 1] -eq '/') {
            while ($i -lt $len -and $Text[$i] -ne "`n") { $i++ }
            continue
        }
        # Skip /* */ comments
        if ($c -eq '/' -and ($i + 1) -lt $len -and $Text[$i + 1] -eq '*') {
            $i += 2
            while (($i + 1) -lt $len -and -not ($Text[$i] -eq '*' -and $Text[$i + 1] -eq '/')) { $i++ }
            $i += 2
            continue
        }
        # Skip string literals
        if ($c -eq '"') {
            $i++
            while ($i -lt $len) {
                if ($Text[$i] -eq '\') { $i += 2; continue }
                if ($Text[$i] -eq '"') { $i++; break }
                $i++
            }
            continue
        }

        if ($c -eq 'n' -and ($i -eq 0 -or $Text[$i - 1] -notmatch '[A-Za-z0-9_]')) {
            $probeLen = [Math]::Min(160, $len - $i)
            $m = $nsStartRegex.Match($Text.Substring($i, $probeLen))
            if ($m.Success) {
                $name = $m.Groups[1].Value
                $bodyStart = $i + $m.Length

                # Find the matching closing brace
                $depth = 1
                $j = $bodyStart
                $endIdx = -1
                while ($j -lt $len) {
                    $ch = $Text[$j]
                    if ($ch -eq '/' -and ($j + 1) -lt $len -and $Text[$j + 1] -eq '/') {
                        while ($j -lt $len -and $Text[$j] -ne "`n") { $j++ }
                        continue
                    }
                    if ($ch -eq '/' -and ($j + 1) -lt $len -and $Text[$j + 1] -eq '*') {
                        $j += 2
                        while (($j + 1) -lt $len -and -not ($Text[$j] -eq '*' -and $Text[$j + 1] -eq '/')) { $j++ }
                        $j += 2
                        continue
                    }
                    if ($ch -eq '"') {
                        $j++
                        while ($j -lt $len) {
                            if ($Text[$j] -eq '\') { $j += 2; continue }
                            if ($Text[$j] -eq '"') { $j++; break }
                            $j++
                        }
                        continue
                    }
                    if ($ch -eq '{') { $depth++ }
                    elseif ($ch -eq '}') {
                        $depth--
                        if ($depth -eq 0) { $endIdx = $j; break }
                    }
                    $j++
                }

                if ($endIdx -lt 0) { break }

                $body = $Text.Substring($bodyStart, $endIdx - $bodyStart)
                $blocks += @{ Name = $name; Body = $body; Start = $i; End = $endIdx + 1 }
                $i = $endIdx + 1
                continue
            }
        }
        $i++
    }
    return $blocks
}

# ---- Helper: blank out block ranges but keep line breaks ----
function Remove-Blocks {
    param([string]$Text, [array]$Blocks)

    if ($Blocks.Count -eq 0) { return $Text }

    $sb = New-Object System.Text.StringBuilder
    $pos = 0
    foreach ($b in $Blocks) {
        $null = $sb.Append($Text.Substring($pos, $b.Start - $pos))
        $chunk = $Text.Substring($b.Start, $b.End - $b.Start)
        $null = $sb.Append(($chunk -replace '[^\r\n]', ' '))
        $pos = $b.End
    }
    $null = $sb.Append($Text.Substring($pos))
    return $sb.ToString()
}

# ---- Helper: walk scopes and collect offsets/enums ----
function Add-Scope {
    param(
        [string]$Text,
        [bool]$IsRoot,
        [string]$NamespaceName,
        [hashtable]$State,
        [hashtable]$Rules
    )

    $blocks = @(Get-NamespaceBlocks -Text $Text)

    # Nested namespace blocks become top-level namespaces in the output.
    foreach ($b in $blocks) {
        Add-Scope -Text $b.Body -IsRoot $false -NamespaceName $b.Name -State $State -Rules $Rules
    }

    $direct = Remove-Blocks -Text $Text -Blocks $blocks

    if ($IsRoot) {
        foreach ($dm in $Rules.DefineRegex.Matches($direct)) {
            $name  = $dm.Groups['name'].Value
            $value = $dm.Groups['value'].Value
            if (-not $State.Global.Contains($name)) {
                $State.Global[$name] = @{ Value = $value; Type = '#define' }
            }
        }
        foreach ($om in $Rules.OffsetRegex.Matches($direct)) {
            $name  = $om.Groups['name'].Value
            $value = $om.Groups['value'].Value
            $type  = $om.Groups['type'].Value
            if (-not $State.Global.Contains($name)) {
                $State.Global[$name] = @{ Value = $value; Type = $type }
            }
        }
        foreach ($em in $Rules.EnumRegex.Matches($direct)) {
            $enumName = $em.Groups['name'].Value
            if (-not $State.GlobalEnums.Contains($enumName)) {
                $State.GlobalEnums[$enumName] = $em.Value
            }
        }
    } else {
        $foundOffsets = (New-Map)
        foreach ($om in $Rules.OffsetRegex.Matches($direct)) {
            $name  = $om.Groups['name'].Value
            $value = $om.Groups['value'].Value
            $type  = $om.Groups['type'].Value
            if (-not $foundOffsets.Contains($name)) {
                $foundOffsets[$name] = @{ Value = $value; Type = $type }
            }
        }
        $foundEnums = (New-Map)
        foreach ($em in $Rules.EnumRegex.Matches($direct)) {
            $enumName = $em.Groups['name'].Value
            if (-not $foundEnums.Contains($enumName)) {
                $foundEnums[$enumName] = $em.Value
            }
        }

        # Skip empty containers such as "namespace Offsets {" that only hold nested namespaces.
        if ($foundOffsets.Count -eq 0 -and $foundEnums.Count -eq 0) { return }

        if (-not $State.Namespaces.Contains($NamespaceName)) {
            $State.Namespaces[$NamespaceName] = (New-Map)
            $State.Enums[$NamespaceName]     = (New-Map)
            [void]$State.Order.Add($NamespaceName)
        }
        foreach ($k in $foundOffsets.Keys) {
            if (-not $State.Namespaces[$NamespaceName].Contains($k)) {
                $State.Namespaces[$NamespaceName][$k] = $foundOffsets[$k]
            }
        }
        foreach ($k in $foundEnums.Keys) {
            if (-not $State.Enums[$NamespaceName].Contains($k)) {
                $State.Enums[$NamespaceName][$k] = $foundEnums[$k]
            }
        }
    }
}

# ---- Parsing function (works on any content) ----
function Parse-OffsetsFile {
    param([string]$Content)

    $state = @{
        Namespaces  = (New-Map)
        Enums       = (New-Map)
        Order       = New-Object System.Collections.ArrayList
        Global      = (New-Map)
        GlobalEnums = (New-Map)
    }
    $rules = @{
        OffsetRegex = [regex]'(?m)^[ \t]*(?:(?:inline|static)\s+)?constexpr\s+(?<type>(?:std::|::std::)?(?:ptrdiff_t|int64_t|uint64_t|uintptr_t|DWORD64|int32_t|uint32_t|auto))\s+(?<name>\w+)\s*=\s*(?<value>0x[0-9a-fA-F]+|\d+)\s*;'
        EnumRegex   = [regex]'(?ms)^[ \t]*enum\s+(?:class\s+)?(?<name>\w+)\s*(?::\s*(?<type>\w+)\s*)?\{(?<body>.*?)\};'
        DefineRegex = [regex]'(?m)^[ \t]*#define\s+(?<name>\w+)\s+(?<value>0x[0-9a-fA-F]+|\d+)\b'
    }

    Add-Scope -Text $Content -IsRoot $true -NamespaceName '' -State $state -Rules $rules

    return @{
        Namespaces     = $state.Namespaces
        NamespaceEnums = $state.Enums
        NamespaceOrder = @($state.Order)
        Global         = $state.Global
        GlobalEnums    = $state.GlobalEnums
    }
}

# ---- Parse both files ----
$primary   = Parse-OffsetsFile -Content $primaryContent
$secondary = Parse-OffsetsFile -Content $secondaryContent
$fallback  = $null
if ($fallbackContent) {
    $fallback = Parse-OffsetsFile -Content $fallbackContent
}

# ----- Merge: primary then secondary (missing only) -----
$mergedNs       = (New-Map)
$mergedEnums    = (New-Map)
$mergedOrder    = @()

# 1. Copy all primary namespaces (offsets + enums)
foreach ($ns in $primary.NamespaceOrder) {
    $mergedNs[$ns]    = (New-Map)
    $mergedEnums[$ns] = (New-Map)
    foreach ($off in $primary.Namespaces[$ns].GetEnumerator()) {
        $mergedNs[$ns][$off.Key] = $off.Value
    }
    foreach ($enum in $primary.NamespaceEnums[$ns].GetEnumerator()) {
        $mergedEnums[$ns][$enum.Key] = $enum.Value
    }
    $mergedOrder += $ns
}

# 2. Copy all primary globals
$mergedGlobal      = (New-Map)
$mergedGlobalEnums = (New-Map)
foreach ($off in $primary.Global.GetEnumerator())     { $mergedGlobal[$off.Key] = $off.Value }
foreach ($enum in $primary.GlobalEnums.GetEnumerator()) { $mergedGlobalEnums[$enum.Key] = $enum.Value }

# 3. Add secondary namespaces/offsets/enums only if missing
foreach ($ns in $secondary.NamespaceOrder) {
    if (-not $mergedNs.Contains($ns)) {
        # New namespace: add everything
        $mergedNs[$ns]    = (New-Map)
        $mergedEnums[$ns] = (New-Map)
        $mergedOrder += $ns
        foreach ($off in $secondary.Namespaces[$ns].GetEnumerator()) {
            $mergedNs[$ns][$off.Key] = $off.Value
        }
        foreach ($enum in $secondary.NamespaceEnums[$ns].GetEnumerator()) {
            $mergedEnums[$ns][$enum.Key] = $enum.Value
        }
    } else {
        # Existing namespace: add only offsets/enums whose name is not already taken
        foreach ($off in $secondary.Namespaces[$ns].GetEnumerator()) {
            if (-not $mergedNs[$ns].Contains($off.Key)) {
                $mergedNs[$ns][$off.Key] = $off.Value
            }
        }
        foreach ($enum in $secondary.NamespaceEnums[$ns].GetEnumerator()) {
            if (-not $mergedEnums[$ns].Contains($enum.Key)) {
                $mergedEnums[$ns][$enum.Key] = $enum.Value
            }
        }
    }
}

# 4. Add secondary globals only if missing by name
foreach ($off in $secondary.Global.GetEnumerator()) {
    if (-not $mergedGlobal.Contains($off.Key)) {
        $mergedGlobal[$off.Key] = $off.Value
    }
}
foreach ($enum in $secondary.GlobalEnums.GetEnumerator()) {
    if (-not $mergedGlobalEnums.Contains($enum.Key)) {
        $mergedGlobalEnums[$enum.Key] = $enum.Value
    }
}

Write-Host "Merged offsets from $($mergedOrder.Count) namespaces (offsets.h primary, offsets2.h secondary)."

# 5. Add old Offsets.h values only for names the new files do not have
if ($fallback) {
    $fallbackAdded = 0
    foreach ($ns in $fallback.NamespaceOrder) {
        if (-not $mergedNs.Contains($ns)) {
            $mergedNs[$ns]    = (New-Map)
            $mergedEnums[$ns] = (New-Map)
            $mergedOrder += $ns
        }
        foreach ($off in $fallback.Namespaces[$ns].GetEnumerator()) {
            if (-not $mergedNs[$ns].Contains($off.Key)) {
                $mergedNs[$ns][$off.Key] = $off.Value
                $fallbackAdded++
            }
        }
        foreach ($enum in $fallback.NamespaceEnums[$ns].GetEnumerator()) {
            if (-not $mergedEnums[$ns].Contains($enum.Key)) {
                $mergedEnums[$ns][$enum.Key] = $enum.Value
            }
        }
    }
    foreach ($off in $fallback.Global.GetEnumerator()) {
        if (-not $mergedGlobal.Contains($off.Key)) {
            $mergedGlobal[$off.Key] = $off.Value
            $fallbackAdded++
        }
    }
    foreach ($enum in $fallback.GlobalEnums.GetEnumerator()) {
        if (-not $mergedGlobalEnums.Contains($enum.Key)) {
            $mergedGlobalEnums[$enum.Key] = $enum.Value
        }
    }
    Write-Host "Kept $fallbackAdded old offsets that the new files do not have."
}

# ----- Generate output file -----
$lines = @(
    '#pragma once'
    '#include <cstdint>'
    ''
    '// geeg offsets'
    '// Auto-generated by updater_part2.ps1'
    "// Primary source: $([System.IO.Path]::GetFileName($primaryFile))"
    "// Secondary source: $([System.IO.Path]::GetFileName($secondaryFile))"
    '// Missing names are kept from the previous Offsets.h'
    ''
)

# Global offsets first
if ($mergedGlobal.Count -gt 0) {
    foreach ($off in $mergedGlobal.GetEnumerator()) {
        $type  = $off.Value.Type
        $value = $off.Value.Value
        if ($type -eq '#define') {
            $lines += "#define $($off.Key) $value"
        } else {
            $lines += "constexpr $type $($off.Key) = $value;"
        }
    }
    $lines += ''
}

# Global enums
if ($mergedGlobalEnums.Count -gt 0) {
    foreach ($enum in $mergedGlobalEnums.Values) {
        $lines += ($enum -split "`r?`n")
        $lines += ''
    }
}

# Namespace blocks
foreach ($ns in $mergedOrder) {
    $lines += "namespace $ns {"

    # Offsets inside namespace
    foreach ($off in $mergedNs[$ns].GetEnumerator()) {
        $type  = $off.Value.Type
        $value = $off.Value.Value
        $lines += "    constexpr $type $($off.Key) = $value;"
    }

    # Enums inside namespace
    if ($mergedEnums[$ns].Count -gt 0) {
        if ($mergedNs[$ns].Count -gt 0) {
            $lines += ''   # blank line between offsets and enums
        }
        foreach ($enum in $mergedEnums[$ns].Values) {
            $lines += ($enum -split "`r?`n")
            $lines += ''   # blank line after each enum (optional)
        }
    }

    $lines += "}"
    $lines += ''
}

Set-Content -Path $OutputFile -Value $lines -Encoding Ascii

Write-Host "Wrote $OutputFile"
Write-Host ''

# ==============================================================
#  Step 4 - Build the external with MSBuild (Release x64)
# ==============================================================
Write-Host '[*] Locating Visual Studio / MSBuild...'
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsInstall = $null
if (Test-Path $vswhere) {
    $vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vsInstall) {
    throw 'Could not find Visual Studio with the C++ workload. Install "Desktop development with C++" and try again.'
}

# ---- Helper: run VsDevCmd in a cmd session and import its environment variables ----
function Import-VsDevEnvironment {
    param([string]$VsDevCmd)

    $envOutput = & cmd.exe /d /c "`"$VsDevCmd`" -arch=x64 >nul 2>&1 && set"
    if ($LASTEXITCODE -ne 0) {
        throw 'Failed to set up the Visual Studio build environment.'
    }
    foreach ($line in $envOutput) {
        if ($line -match '^([^=]+)=(.*)$') {
            [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
        }
    }
}

# ---- Helper: true when the environment has the Windows SDK headers and libraries ----
function Test-WindowsSdkEnvironment {
    if (-not $env:WindowsSdkDir) { return $false }
    if (-not $env:INCLUDE -or -not $env:LIB) { return $false }

    $headers = @{}
    foreach ($dir in ($env:INCLUDE -split ';')) {
        if (-not $dir) { continue }
        $path = $dir.TrimEnd('\')
        foreach ($header in @('ctype.h', 'stddef.h', 'Windows.h', 'd3d11.h')) {
            if (-not $headers.ContainsKey($header) -and (Test-Path -LiteralPath (Join-Path $path $header) -PathType Leaf)) {
                $headers[$header] = $true
            }
        }
    }

    $libs = @{}
    foreach ($dir in ($env:LIB -split ';')) {
        if (-not $dir) { continue }
        $path = $dir.TrimEnd('\')
        foreach ($lib in @('kernel32.lib', 'd3d11.lib')) {
            if (-not $libs.ContainsKey($lib) -and (Test-Path -LiteralPath (Join-Path $path $lib) -PathType Leaf)) {
                $libs[$lib] = $true
            }
        }
    }

    return ($headers.Count -eq 4 -and $libs.Count -eq 2)
}

# ---- Helper: add a Windows 10/11 SDK that is on this PC but missing from the environment ----
function Add-InstalledWindowsSdkToEnvironment {
    $roots = @()
    foreach ($key in @('HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots', 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots')) {
        try {
            $root = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).KitsRoot10
            if ($root) { $roots += $root }
        } catch { }
    }
    if (${env:ProgramFiles(x86)}) { $roots += (Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10') }
    if ($env:ProgramFiles)        { $roots += (Join-Path $env:ProgramFiles 'Windows Kits\10') }

    foreach ($root in ($roots | Select-Object -Unique)) {
        $root = "$($root.TrimEnd('\'))\"
        $includeRoot = Join-Path $root 'Include'
        if (-not (Test-Path -LiteralPath $includeRoot -PathType Container)) { continue }

        $versions = @(Get-ChildItem -LiteralPath $includeRoot -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' } |
            Sort-Object { [version]$_.Name } -Descending)

        foreach ($version in $versions) {
            $ver = $version.Name
            $ucrt = Join-Path $root "Include\$ver\ucrt"
            $um = Join-Path $root "Include\$ver\um"
            $libUcrt = Join-Path $root "Lib\$ver\ucrt\x64"
            $libUm = Join-Path $root "Lib\$ver\um\x64"
            $complete = (Test-Path -LiteralPath (Join-Path $ucrt 'ctype.h') -PathType Leaf) -and
                        (Test-Path -LiteralPath (Join-Path $um 'Windows.h') -PathType Leaf) -and
                        (Test-Path -LiteralPath (Join-Path $um 'd3d11.h') -PathType Leaf) -and
                        (Test-Path -LiteralPath (Join-Path $libUcrt 'libucrt.lib') -PathType Leaf) -and
                        (Test-Path -LiteralPath (Join-Path $libUm 'kernel32.lib') -PathType Leaf) -and
                        (Test-Path -LiteralPath (Join-Path $libUm 'd3d11.lib') -PathType Leaf)
            if (-not $complete) { continue }

            # Variables that MSBuild and VsDevCmd read to locate the SDK.
            $env:WindowsSdkDir = $root
            $env:WindowsSdkDir_10 = $root
            $env:UniversalCRTSdkDir = $root
            $env:UniversalCRTSdkDir_10 = $root
            $env:UCRTContentRoot = $root
            $env:WindowsSDKVersion = "$ver\"
            $env:UCRTVersion = $ver
            $env:WindowsSdkBinPath = Join-Path $root 'bin\'
            $env:WindowsSdkVerBinPath = Join-Path $root "bin\$ver\"

            # INCLUDE: SDK headers for cl.exe, then the paths that were already there.
            $sdkIncludes = @()
            foreach ($part in @('ucrt', 'um', 'shared', 'winrt', 'cppwinrt')) {
                $dir = Join-Path $root "Include\$ver\$part"
                if (Test-Path -LiteralPath $dir -PathType Container) { $sdkIncludes += $dir }
            }
            $oldIncludes = @($env:INCLUDE -split ';' | Where-Object { $_ -and ($_ -notmatch '(?i)\\Windows Kits\\10\\+include\\') })
            $env:INCLUDE = (@($sdkIncludes) + $oldIncludes) -join ';'

            # LIB: SDK libraries for the linker, then the paths that were already there.
            $oldLibs = @($env:LIB -split ';' | Where-Object { $_ -and ($_ -notmatch '(?i)\\Windows Kits\\10\\+lib\\') })
            $env:LIB = (@($libUcrt, $libUm) + $oldLibs) -join ';'

            # PATH: SDK tools such as rc.exe and mt.exe.
            $sdkBin = Join-Path $root "bin\$ver\x64"
            if (Test-Path -LiteralPath $sdkBin -PathType Container) {
                $oldPath = @($env:PATH -split ';' | Where-Object { $_ -and ($_ -notmatch '(?i)\\Windows Kits\\10\\+bin\\') })
                $env:PATH = (@($sdkBin) + $oldPath) -join ';'
            }
            return $true
        }
    }
    return $false
}

# ---- Helper: add the Windows 11 SDK component through the Visual Studio Installer ----
function Install-WindowsSdkComponent {
    param([string]$VsInstall)

    $setup = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\setup.exe'
    if (-not (Test-Path -LiteralPath $setup -PathType Leaf)) {
        $setup = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vs_installer.exe'
    }
    if (-not (Test-Path -LiteralPath $setup -PathType Leaf)) { return $false }

    Write-Host '    Windows SDK is missing. Adding it to Visual Studio (accept the Windows permission prompt)...'
    $installerArgs = @('modify', '--installPath', "`"$VsInstall`"", '--add', 'Microsoft.VisualStudio.Component.Windows11SDK.26100', '--quiet', '--norestart')
    try {
        $process = Start-Process -FilePath $setup -ArgumentList $installerArgs -Verb RunAs -Wait -PassThru
    } catch {
        Write-Host "    Could not start the Visual Studio Installer: $($_.Exception.Message)"
        return $false
    }
    if ($process.ExitCode -eq 0 -or $process.ExitCode -eq 3010) {
        Write-Host '[+] Windows SDK installed.'
        return $true
    }
    Write-Host "    Visual Studio Installer exited with code $($process.ExitCode)."
    return $false
}

Write-Host '[*] Setting up the MSBuild / VC environment...'
$vsDevCmd = Join-Path $vsInstall 'Common7\Tools\VsDevCmd.bat'
if (-not (Test-Path $vsDevCmd)) {
    throw "VsDevCmd.bat not found: $vsDevCmd"
}

Import-VsDevEnvironment -VsDevCmd $vsDevCmd
$useEnvironmentPaths = $false

# A VS install without the Windows SDK builds nothing (missing ctype.h, Windows.h, ...).
# Check for the SDK, use one that is already on disk, or install it first.
if (-not (Test-WindowsSdkEnvironment)) {
    Write-Host '[*] Windows SDK not found in the build environment. Checking for an installed Windows SDK...'
    if (Add-InstalledWindowsSdkToEnvironment) {
        $useEnvironmentPaths = $true
        Write-Host "[+] Using the Windows SDK at $env:WindowsSdkDir"
    } elseif (Install-WindowsSdkComponent -VsInstall $vsInstall) {
        Import-VsDevEnvironment -VsDevCmd $vsDevCmd
        if (-not (Test-WindowsSdkEnvironment)) {
            if (Add-InstalledWindowsSdkToEnvironment) { $useEnvironmentPaths = $true }
        }
    }
    if (-not (Test-WindowsSdkEnvironment)) {
        throw 'The Windows SDK was not found. Install the "Windows 11 SDK" component in the Visual Studio Installer (Individual components) or from https://developer.microsoft.com/windows/downloads/windows-sdk/ and run the updater again.'
    }
}

Write-Host '[*] Building external (MSBuild Release x64)...'
$msbuildArgs = @((Join-Path $scriptDir 'jewsploit.sln'), '/m', '/p:Configuration=Release', '/p:Platform=x64', '/v:minimal')
if ($useEnvironmentPaths) {
    # Make MSBuild take the compiler, include and library paths from this environment.
    $msbuildArgs += '/p:UseEnv=true'
}
& msbuild @msbuildArgs
if ($LASTEXITCODE -ne 0) {
    throw "Build failed (exit code $LASTEXITCODE)."
}
Write-Host '[+] Build complete.'
Write-Host ''

# ==============================================================
#  Step 5 - Create a shortcut one folder above src
# ==============================================================
$targetExe = Join-Path $scriptDir 'x64\Release\jewsploit.exe'
if (-not (Test-Path $targetExe)) {
    throw "Built executable not found: $targetExe"
}

Write-Host '[*] Creating shortcut one folder above src...'
$shortcutPath = Join-Path (Split-Path -Parent $scriptDir) 'Ardvark.lnk'
$wsShell = New-Object -ComObject WScript.Shell
$sc = $wsShell.CreateShortcut($shortcutPath)
$sc.TargetPath = $targetExe
$sc.WorkingDirectory = Join-Path $scriptDir 'x64\Release'
$sc.Save()

Write-Host ''
Write-Host '[+] Done.'
Write-Host "    Shortcut : $shortcutPath"
Write-Host "    Target   : $targetExe"
Write-Host ''

exit 0

} catch {
    Write-Host ''
    Write-Host "[!] Error: $($_.Exception.Message)"
    Read-Host 'Press Enter to exit...'
    exit 1
}
