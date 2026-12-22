# updater.ps1 - downloads the latest Ardvark release and installs it
#
# Files come from the latest GitHub release of gooneralert/Ardvark:
#   Ardvark.exe  - the app. It is copied next to this script.
#   assets.zip   - the "assets" and "fonts" folders that must sit beside the exe.
# Downloads use curl.exe.
#
# After the files are installed, a shortcut (Ardvark.lnk) is created next
# to this script and points to Ardvark.exe.

[CmdletBinding()]
param()

$Repo          = 'gooneralert/Ardvark'
$ApiUrl        = "https://api.github.com/repos/$Repo/releases/latest"
$FallbackBase  = "https://github.com/$Repo/releases/latest/download"
$ExeName       = 'Ardvark.exe'
$AssetsZipName = 'assets.zip'

try {
    $ErrorActionPreference = 'Stop'
    $scriptDir = $PSScriptRoot
    if (-not $scriptDir) { $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path }

    $tempDir = Join-Path $env:TEMP 'ardvark_update'
    if (Test-Path -LiteralPath $tempDir) { Remove-Item -LiteralPath $tempDir -Recurse -Force }
    New-Item -ItemType Directory -Path $tempDir -Force | Out-Null

    # ---- Step 1: find the latest release ----
    Write-Host '[*] Checking the latest Ardvark release...'
    $exeUrl = $null
    $zipUrl = $null
    $tag = ''
    try {
        $apiText = & curl.exe -sL --fail -A 'Ardvark-Updater' -H 'Accept: application/vnd.github+json' --max-time 30 $ApiUrl
        if ($LASTEXITCODE -eq 0 -and $apiText) {
            $release = $apiText | ConvertFrom-Json
            $tag = [string]$release.tag_name
            foreach ($asset in @($release.assets)) {
                if ($asset.name -ieq $ExeName) { $exeUrl = [string]$asset.browser_download_url }
                elseif ($asset.name -ieq $AssetsZipName) { $zipUrl = [string]$asset.browser_download_url }
            }
            if (-not $exeUrl) {
                $other = @($release.assets | Where-Object { $_.name -match '\.exe$' }) | Select-Object -First 1
                if ($other) { $exeUrl = [string]$other.browser_download_url }
            }
        }
    } catch { }
    if (-not $exeUrl) { $exeUrl = "$FallbackBase/$ExeName" }
    if (-not $zipUrl) { $zipUrl = "$FallbackBase/$AssetsZipName" }
    if ($tag) {
        Write-Host "[*] Latest release is $tag."
    } else {
        Write-Host '[*] Using the latest release download link.'
    }

    # ---- Step 2: download the exe ----
    Write-Host '[*] Downloading Ardvark.exe (using curl.exe)...'
    $newExe = Join-Path $tempDir $ExeName
    & curl.exe -L --fail --silent --show-error -A 'Ardvark-Updater' -o $newExe $exeUrl
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to download Ardvark.exe (curl exit code $LASTEXITCODE). Check your internet connection and that a release exists at https://github.com/$Repo/releases/latest"
    }
    if (-not (Test-Path -LiteralPath $newExe -PathType Leaf)) {
        throw 'Download failed: Ardvark.exe was not saved.'
    }

    # A real Windows program starts with "MZ".
    $stream = [System.IO.File]::OpenRead($newExe)
    try {
        $magic = New-Object byte[] 2
        $read = $stream.Read($magic, 0, 2)
    } finally {
        $stream.Close()
    }
    if ($read -lt 2 -or $magic[0] -ne 0x4D -or $magic[1] -ne 0x5A) {
        throw 'The downloaded file is not a Windows program. The release file may be wrong.'
    }

    # ---- Step 3: download assets.zip (fonts and assets folders) ----
    $newZip = Join-Path $tempDir $AssetsZipName
    & curl.exe -sL --fail -A 'Ardvark-Updater' -o $newZip $zipUrl
    $haveZip = ($LASTEXITCODE -eq 0) -and (Test-Path -LiteralPath $newZip -PathType Leaf) -and ((Get-Item -LiteralPath $newZip).Length -gt 0)
    if (-not $haveZip) {
        Write-Host '[!] assets.zip was not found in the release. Fonts and assets are not updated.'
    }

    # ---- Step 4: install the new exe ----
    $targetExe = Join-Path $scriptDir $ExeName
    Write-Host '[*] Installing Ardvark.exe...'
    try {
        Copy-Item -LiteralPath $newExe -Destination $targetExe -Force
    } catch {
        throw 'Could not replace Ardvark.exe. Close Ardvark and run the updater again.'
    }

    # ---- Step 5: install the fonts and assets folders ----
    if ($haveZip) {
        Write-Host '[*] Installing fonts and assets...'
        $extractDir = Join-Path $tempDir 'extracted'
        New-Item -ItemType Directory -Path $extractDir -Force | Out-Null
        $extracted = $false
        try {
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            [System.IO.Compression.ZipFile]::ExtractToDirectory($newZip, $extractDir)
            $extracted = $true
        } catch { }
        if (-not $extracted) {
            Write-Host '[!] Could not extract assets.zip. Fonts and assets are not updated.'
        } else {
            foreach ($folder in @('assets', 'fonts')) {
                $from = Join-Path $extractDir $folder
                if (-not (Test-Path -LiteralPath $from -PathType Container)) { continue }
                $to = Join-Path $scriptDir $folder
                if (-not (Test-Path -LiteralPath $to -PathType Container)) {
                    New-Item -ItemType Directory -Path $to -Force | Out-Null
                }
                Copy-Item -Path (Join-Path $from '*') -Destination $to -Recurse -Force
            }
        }
    }

    # ---- Step 6: create or refresh the shortcut ----
    Write-Host '[*] Creating shortcut...'
    $shortcutPath = Join-Path $scriptDir 'Ardvark.lnk'
    $wsShell = New-Object -ComObject WScript.Shell
    $shortcut = $wsShell.CreateShortcut($shortcutPath)
    $shortcut.TargetPath = $targetExe
    $shortcut.WorkingDirectory = $scriptDir
    $shortcut.Save()

    Remove-Item -LiteralPath $tempDir -Recurse -Force -ErrorAction SilentlyContinue

    Write-Host ''
    Write-Host '[+] Ardvark is up to date.'
    if ($tag) { Write-Host "    Release  : $tag" }
    Write-Host "    App      : $targetExe"
    Write-Host "    Shortcut : $shortcutPath"
    Write-Host ''
    exit 0
} catch {
    Write-Host ''
    Write-Host "[!] Error: $($_.Exception.Message)"
    if ($tempDir) { Remove-Item -LiteralPath $tempDir -Recurse -Force -ErrorAction SilentlyContinue }
    exit 1
}
