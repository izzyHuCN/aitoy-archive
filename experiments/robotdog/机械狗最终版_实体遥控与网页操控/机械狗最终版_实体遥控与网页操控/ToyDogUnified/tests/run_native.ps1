param([string]$Compiler='D:\msys64\ucrt64\bin\c++.exe', [string]$Python='python')
$ErrorActionPreference='Stop'
$env:PYTHONDONTWRITEBYTECODE='1'
$env:PATH=(Split-Path -Parent $Compiler)+';'+$env:PATH
$testBuild=Join-Path $env:TEMP ('toydog-time-tests-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $testBuild | Out-Null
& $Python -X utf8 (Join-Path $PSScriptRoot 'static_audit.py')
if ($LASTEXITCODE -ne 0) { throw 'Original parameter/hardware/reset audit failed' }
& $Python -X utf8 (Join-Path $PSScriptRoot 'make_greet_power_variants.py') $testBuild
if ($LASTEXITCODE -ne 0) { throw 'Greeting power variant generation failed' }
# Right roll is strictly generated from the current left roll; verify full paired motor output and peak-hold behavior.
foreach ($name in @('right_roll_tests','exercise_tests','native_tests','frog_small_lift_tests','handstand_sync_tests','roll_peak_hold_tests','time_control_tests','independent_time_tests','greet_support_tests','greet_wave_tests','greet_power_tests','pee_support_tests','handstand_full_adc_tests','http_tests')) {
  $flags=@('-std=c++17','-O2','-Wall','-Wextra','-Werror','-fno-rtti','-fno-exceptions',('-I'+(Join-Path $PSScriptRoot 'stubs')))
  $flags+=('-I'+$testBuild)
  if ($name -eq 'http_tests') { $flags=@(('-I'+(Join-Path $PSScriptRoot 'http_stubs')))+$flags }
  $exe=Join-Path $testBuild ($name+'.exe')
  & $Compiler @flags (Join-Path $PSScriptRoot ($name+'.cpp')) -o $exe
  if ($LASTEXITCODE -ne 0) { throw ('Compile failed: '+$name) }
  & $exe
  if ($LASTEXITCODE -ne 0) { throw ('Test failed: '+$name) }
}
& $Python -X utf8 (Join-Path $PSScriptRoot 'check_config.py')
if ($LASTEXITCODE -ne 0) { throw 'Network config test failed' }
Write-Output 'PASS: independent-time and preserved-gait regression suite'
