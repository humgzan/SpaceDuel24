# Run from any directory. All derived outputs remain outside the Git repository.
$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$base = Split-Path $repo -Parent
$python = Join-Path $base 'local-audio\.venv\Scripts\python.exe'
if (-not (Test-Path -LiteralPath $python)) { $python = 'python' }
$env:PYTHONUTF8 = '1'
& $python "$PSScriptRoot\run_audio.py"
if ($LASTEXITCODE -ne 0) { throw 'Audio workflow failed' }
& $python "$PSScriptRoot\export_report.py"
if ($LASTEXITCODE -ne 0) { throw 'Report export failed' }

