# Tests the setup logic with the per-user test build (no elevation, own product name) and the portable package.
param([string]$Work = "$env:TEMP\nuasync-setup-test")
$root = Split-Path $PSScriptRoot; $fail = 0
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"          # no Qt, no compiler: like a normal PC
function Test-That($name, $ok) { if ($ok) { "PASS $name" } else { "FAIL $name"; $script:fail++ } }
function Start-Setup($exe, $line) { $p = Start-Process -FilePath $exe -ArgumentList $line -PassThru -Wait; $p.ExitCode }
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
New-Item -ItemType Directory -Force "$Work\fremd" | Out-Null; Set-Content "$Work\fremd\wichtig.txt" 'x'
$setup = "$root\build\package\SetupTest.exe"; $dir = "$Work\Programm mit Leerzeichen ä"; $key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\NuaSync Setuptest'
$stage = Get-ChildItem -LiteralPath "$root\build\package\NuaSync" -Recurse -File
Test-That 'Fremder Ordner wird abgelehnt' ((Start-Setup $setup "/S /D=$Work\fremd") -ne 0 -and (Get-ChildItem "$Work\fremd").Count -eq 1)
Test-That 'Installation Exitcode 0' ((Start-Setup $setup "/S /D=$dir") -eq 0)
$bad = $stage | Where-Object { $t = $dir + $_.FullName.Substring("$root\build\package\NuaSync".Length); -not (Test-Path -LiteralPath $t) -or (Get-FileHash -LiteralPath $t).Hash -ne (Get-FileHash -LiteralPath $_.FullName).Hash }
Test-That "Alle $($stage.Count) Dateien identisch" (-not $bad)
Test-That 'Eintrag in Windows-Apps' ((Get-ItemProperty $key -ErrorAction SilentlyContinue).InstallLocation -eq $dir)
Test-That 'Startmenue' (Test-Path "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\NuaSync Setuptest.lnk")
function Test-App($name, $exe, $more) {
    $pipe = "NuaSync.Setup.$PID.$name"; $p = Start-Process -FilePath $exe -ArgumentList (@('--pipe', $pipe) + $more) -PassThru; Start-Sleep 5
    $eng = Get-CimInstance Win32_Process -Filter "Name='NuaSyncEngine.exe'" | Where-Object { $_.CommandLine -like "*$pipe*" }
    Test-That "$name startet mit Engine" (-not $p.HasExited -and $eng)
    $lock = $false; if ($name -eq 'Installiert') { $lock = (Start-Setup $setup '/S') -ne 0; Test-That 'Update bei laufendem Programm bricht sauber ab' ($lock -and -not $p.HasExited) }
    $q = Start-Process -FilePath $exe -ArgumentList '--quit', '--pipe', $pipe -PassThru -Wait
    Start-Sleep 1; Test-That "$name beendet sich mit --quit samt Engine" ($q.ExitCode -eq 0 -and $p.HasExited -and -not (Get-Process -Id $eng.ProcessId -ErrorAction SilentlyContinue))
}
Test-App 'Installiert' "$dir\NuaSync.exe" @('--config', "`"$Work\cfg\test.ini`"")
Test-That 'Update ueber bestehende Installation' ((Start-Setup $setup '/S') -eq 0)
Set-Content -LiteralPath "$dir\eigene-datei.txt" 'x'
# _?= keeps the uninstaller in place, so that its exit code can be awaited
Test-That 'Deinstallation Exitcode 0' ((Start-Setup "$dir\Uninstall.exe" "/S _?=$dir") -eq 0)
$left = @(Get-ChildItem -LiteralPath $dir -Recurse -File | Select-Object -ExpandProperty Name)
Test-That "Nur fremde Datei bleibt ($($left -join ', '))" (-not ($left | Where-Object { $_ -notin 'eigene-datei.txt', 'Uninstall.exe' }))
Test-That 'Registry und Startmenue sauber' (-not (Test-Path $key) -and -not (Test-Path "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\NuaSync Setuptest.lnk"))
Expand-Archive -LiteralPath "$root\dist\NuaSync-portable.zip" -DestinationPath "$Work\portabel"
Test-App 'Portabel' "$Work\portabel\NuaSync\NuaSync.exe" @()
Test-That 'Portable Einstellungen im eigenen Ordner' (Test-Path "$Work\portabel\NuaSync\config\nuasync.ini")
"$fail Fehler"; exit $fail
