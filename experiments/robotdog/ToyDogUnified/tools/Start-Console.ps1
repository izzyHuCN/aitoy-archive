$ErrorActionPreference = 'Stop'
$taskServer = Join-Path $PSScriptRoot 'serve_console.py'
$taskPython = Get-Command python.exe -ErrorAction SilentlyContinue
$taskBundlePython = Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe'
if (Test-Path -LiteralPath $taskBundlePython) {
    & $taskBundlePython $taskServer
} elseif ($taskPython) {
    & $taskPython.Source $taskServer
} else {
    Write-Host 'Python 3 is required. Install Python, then reopen this launcher.'
    exit 1
}
exit $LASTEXITCODE
