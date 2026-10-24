param([string]$Compiler='D:\msys64\ucrt64\bin\c++.exe', [string]$Python='python')
$ErrorActionPreference='Stop'
$env:PYTHONDONTWRITEBYTECODE='1'
$env:PATH=(Split-Path -Parent $Compiler)+';'+$env:PATH
$testBuild=Join-Path $env:TEMP ('toydog-front-tail-'+[guid]::NewGuid().ToString('N'))
& $Python -X utf8 (Join-Path $PSScriptRoot 'make_front_roll_tail_variants.py') $testBuild
if ($LASTEXITCODE -ne 0) { throw 'Front tail variant generation failed' }
$exe=Join-Path $testBuild 'front_roll_tail_turn_tests.exe'
& $Compiler -std=c++17 -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions ('-I'+(Join-Path $PSScriptRoot 'stubs')) ('-I'+$testBuild) (Join-Path $PSScriptRoot 'front_roll_tail_turn_tests.cpp') -o $exe
if ($LASTEXITCODE -ne 0) { throw 'Front tail test compilation failed' }
& $exe
if ($LASTEXITCODE -ne 0) { throw 'Front tail test failed' }
