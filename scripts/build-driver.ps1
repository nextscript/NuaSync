# Builds the NuaSync kernel driver, verifies the INF and creates the (unsigned) catalog.
# -TestCertificate <thumbprint>: additionally test-signs. Only for an isolated test VM.
param([string]$WdkRoot, [string]$TestCertificate)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (-not $WdkRoot) { $WdkRoot = Join-Path $root 'build\_wdk' }
$wdk = Join-Path $WdkRoot 'microsoft.windows.wdk.x64\c'
$sdk = Join-Path $WdkRoot 'microsoft.windows.sdk.cpp\c'
if (-not (Test-Path $wdk)) { throw "WDK fehlt: zuerst scripts\get-wdk.ps1 ausfuehren." }
# The WDK tools cannot handle non-ASCII paths, therefore everything is staged in %TEMP%.
$stage = Join-Path $env:TEMP ('nuasync-driver-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory $stage | Out-Null
function Invoke-Tool([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "$(Split-Path $Exe -Leaf) meldet Fehler $LASTEXITCODE" }
}
try {
    Copy-Item (Join-Path $root 'driver\cable'), (Join-Path $root 'driver\common'), (Join-Path $root 'driver\build.cmd') $stage -Recurse
    Invoke-Tool 'cmd.exe' @('/d', '/c', "`"$stage\build.cmd`" `"$wdk`" `"$sdk`"")
    $pkg = Join-Path $stage 'pkg'; New-Item -ItemType Directory $pkg | Out-Null
    Copy-Item "$stage\obj\nuasynccable.sys", (Join-Path $root 'driver\packaging\nuasynccable.inf') $pkg
    Invoke-Tool "$wdk\tools\10.0.26100.0\x64\infverif.exe" @('/v', '/w', "$pkg\nuasynccable.inf")
    $signtool = "$sdk\bin\10.0.26100.0\x64\signtool.exe"
    if ($TestCertificate) { Invoke-Tool $signtool @('sign', '/fd', 'sha256', '/sha1', $TestCertificate, "$pkg\nuasynccable.sys") }
    Invoke-Tool "$wdk\bin\10.0.26100.0\x86\Inf2Cat.exe" @("/driver:$pkg", '/os:10_VB_X64,10_CO_X64,10_NI_X64,10_GE_X64', '/uselocaltime')
    if ($TestCertificate) { Invoke-Tool $signtool @('sign', '/fd', 'sha256', '/sha1', $TestCertificate, "$pkg\nuasynccable.cat") }
    $out = Join-Path $root 'build\driver'; New-Item -ItemType Directory -Force $out | Out-Null
    Copy-Item "$pkg\*", "$stage\obj\nuasynccable.pdb" $out -Force
    Get-ChildItem $out | ForEach-Object { '{0}  {1}  {2}' -f $_.Name, $_.Length, (Get-FileHash $_.FullName).Hash.Substring(0, 16) }
} finally { Remove-Item -LiteralPath $stage -Recurse -Force }
