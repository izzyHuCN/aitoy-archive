# 狗端固件构建助手（候选工具，只读同事原件）
# 用法示例:
#   pwsh -File build_dog.ps1 -Sketch "<sketch目录>" -Libraries "<依赖库目录>" -Name baseline -Artifacts "<输出留档目录>"
# 说明:
#   * 构建目录与产物目录一律用 ASCII 路径（D:\toydog-build\...），
#     因为 xtensa 工具链在链接阶段写入带中文的 .elf 路径会失败（ld: cannot open output file ... .elf）。
#   * 不修改 sketch 目录里的任何文件；--libraries 指到同事的依赖库源码目录，不安装到用户库。
param(
  [Parameter(Mandatory=$true)][string]$Sketch,
  [Parameter(Mandatory=$true)][string]$Libraries,
  [string]$Name = 'dog',
  [string]$BuildRoot = 'D:\toydog-build',
  [string]$Fqbn = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=default,PartitionScheme=no_fs',
  [string]$Cli = 'C:\Arduino\arduino配置\ArduinoIDE\resources\app\lib\backend\resources\arduino-cli.exe',
  [string]$Artifacts = '',
  [switch]$Clean
)
$ErrorActionPreference = 'Continue'
$buildDir = Join-Path $BuildRoot ($Name + '\build')
$outDir   = Join-Path $BuildRoot ($Name + '\out')
$logPath  = Join-Path $BuildRoot ($Name + '\compile.log')
New-Item -ItemType Directory -Force -Path $buildDir, $outDir, (Split-Path $logPath) | Out-Null
if ($Clean) { Remove-Item -Recurse -Force $buildDir, $outDir -ErrorAction SilentlyContinue; New-Item -ItemType Directory -Force -Path $buildDir, $outDir | Out-Null }

Write-Host ('[build_dog] sketch   = ' + (Resolve-Path $Sketch).Path)
Write-Host ('[build_dog] libs     = ' + (Resolve-Path $Libraries).Path)
Write-Host ('[build_dog] buildDir = ' + $buildDir)
Write-Host ('[build_dog] outDir   = ' + $outDir)
$argv = @('compile', '--fqbn', $Fqbn, '--libraries', (Resolve-Path $Libraries).Path,
          '--build-path', $buildDir, '--output-dir', $outDir, (Resolve-Path $Sketch).Path)
$argv | ForEach-Object { $_ } | Out-File -FilePath $logPath -Encoding utf8
"[build_dog] cli = $Cli" | Out-File -FilePath $logPath -Append -Encoding utf8
"[build_dog] fqbn = $Fqbn" | Out-File -FilePath $logPath -Append -Encoding utf8
& $Cli @argv 2>&1 | Tee-Object -FilePath $logPath -Append
$code = $LASTEXITCODE
"[build_dog] EXIT=$code" | Out-File -FilePath $logPath -Append -Encoding utf8
Write-Host ("[build_dog] EXIT=$code")
if ($Artifacts -and (Test-Path $outDir)) {
  New-Item -ItemType Directory -Force -Path $Artifacts | Out-Null
  Copy-Item -Path (Join-Path $outDir '*') -Destination $Artifacts -Recurse -Force
  Copy-Item -Path (Join-Path $buildDir 'ToyDogUnified.ino.map') -Destination $Artifacts -Force -ErrorAction SilentlyContinue
  Copy-Item -Path $logPath -Destination $Artifacts -Force -ErrorAction SilentlyContinue
  Write-Host ('[build_dog] artifacts -> ' + $Artifacts)
}
exit $code
