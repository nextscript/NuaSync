# Builds engine, UI, helper and tests. Uses at most -Jobs threads at low priority.
param([int]$Jobs = 4, [string]$Target = 'all')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
(Get-Process -Id $PID).PriorityClass = 'BelowNormal'
if (-not $env:VSCMD_VER) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = & $vswhere -products * -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
    if (-not $vs) { throw 'Visual Studio 2022 Build Tools (C++) nicht gefunden.' }
    $sdk = if (Test-Path "${env:ProgramFiles(x86)}\Windows Kits\10\Include\10.0.26100.0\um") { '10.0.26100.0' } else { '' }      # otherwise the newest installed SDK
    $env:PATH += ";$(Split-Path $vswhere)"
    cmd /d /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" $sdk >nul && set" | ForEach-Object { if ($_ -match '^([^=]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2] } }
}
$env:VSLANG = '1033'
Push-Location $root
try {
    if (-not (Test-Path 'build\release\build.ninja')) { cmake --preset release "-DCMAKE_PREFIX_PATH=$(($env:QT_ROOT_DIR, 'C:/Qt/6.10.3/msvc2022_64' | Where-Object { $_ } | Select-Object -First 1).Replace('\', '/'))"; if ($LASTEXITCODE) { throw 'CMake-Konfiguration fehlgeschlagen' } }
    cmake --build build\release --parallel $Jobs --target $Target
    if ($LASTEXITCODE) { throw 'Build fehlgeschlagen' }
} finally { Pop-Location }
