# Unit tests, optionally the end-to-end test with quiet tones on idle virtual endpoints (see tests\integration).
param([switch]$Integration)
$root = Split-Path $PSScriptRoot; $env:PATH = "$(if ($env:QT_ROOT_DIR) { $env:QT_ROOT_DIR } else { 'C:\Qt\6.10.3\msvc2022_64' })\bin;$env:PATH"; $env:PYTHONIOENCODING = 'utf-8'
(Get-Process -Id $PID).PriorityClass = 'BelowNormal'
& "$root\build\release\bin\nuasync_tests.exe"; $code = $LASTEXITCODE
if ($Integration) { python "$root\tests\integration\run_integration.py" "$root\build\release\bin" "$env:TEMP\nuasync-it" "$root\build\logs\integration.json"; $code = $code -bor $LASTEXITCODE }
exit $code
