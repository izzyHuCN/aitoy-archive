param([string]$Python='python', [switch]$Remote)
$ErrorActionPreference='Stop'
$taskBuildScript=Join-Path $PSScriptRoot 'tools/build_final_firmware.py'
if ($Remote) { & $Python -X utf8 $taskBuildScript --remote }
else { & $Python -X utf8 $taskBuildScript }
if ($LASTEXITCODE -ne 0) { throw 'Final firmware build failed; see build logs.' }
