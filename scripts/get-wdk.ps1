# Downloads the pinned WDK/SDK NuGet packages into build\_wdk (no system-wide installation).
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$version = '10.0.26100.6584'
$dest = Join-Path (Split-Path $PSScriptRoot) 'build\_wdk'
New-Item -ItemType Directory -Force $dest | Out-Null
foreach ($p in 'microsoft.windows.wdk.x64', 'microsoft.windows.sdk.cpp') {
    $dir = Join-Path $dest $p
    if (Test-Path (Join-Path $dir 'c\Include')) { "$p vorhanden"; continue }
    $zip = Join-Path $dest "$p.zip"
    Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/$p/$version/$p.$version.nupkg" -OutFile $zip
    Expand-Archive -LiteralPath $zip -DestinationPath $dir -Force
    Remove-Item -LiteralPath $zip
    "$p $version geladen"
}
