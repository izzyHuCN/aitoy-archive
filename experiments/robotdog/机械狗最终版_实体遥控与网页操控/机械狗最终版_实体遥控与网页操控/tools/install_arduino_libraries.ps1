param([string]$Sketchbook = '')
$ErrorActionPreference = 'Stop'
$bundle = Join-Path (Split-Path $PSScriptRoot -Parent) '依赖库'
if (-not $Sketchbook) {
    $config = Join-Path $env:USERPROFILE '.arduinoIDE/arduino-cli.yaml'
    if (Test-Path -LiteralPath $config) {
        $match = [regex]::Match((Get-Content -LiteralPath $config -Raw -Encoding UTF8), '(?m)^\s+user:\s*(.+?)\s*$')
        if ($match.Success) { $Sketchbook = $match.Groups[1].Value.Trim().Trim('"').Trim("'") }
    }
    if (-not $Sketchbook) { $Sketchbook = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Arduino' }
}
$libraryRoot = Join-Path ([IO.Path]::GetFullPath($Sketchbook)) 'libraries'
$libraries = @('Adafruit_NeoPixel-1.15.5', 'ArduinoJson-7.4.3', 'esp32_opus_arduino-master', 'WebSockets-2.7.2')
# Validate all destinations first; never overwrite an existing different library.
foreach ($library in $libraries) {
    $source = Join-Path $bundle $library
    if (-not (Test-Path -LiteralPath (Join-Path $source 'library.properties'))) { throw "Missing bundled library: $source" }
    $destination = Join-Path $libraryRoot $library
    if (Test-Path -LiteralPath $destination) {
        foreach ($file in Get-ChildItem -LiteralPath $source -File -Recurse) {
            $relative = $file.FullName.Substring($source.Length).TrimStart('\', '/')
            $installed = Join-Path $destination $relative
            if (-not (Test-Path -LiteralPath $installed) -or
                (Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $installed).Hash) {
                throw "Existing library differs; preserved without overwriting: $destination"
            }
        }
    }
}
New-Item -ItemType Directory -Path $libraryRoot -Force | Out-Null
foreach ($library in $libraries) {
    $source = Join-Path $bundle $library
    $destination = Join-Path $libraryRoot $library
    if (-not (Test-Path -LiteralPath $destination)) { Copy-Item -LiteralPath $source -Destination $destination -Recurse }
    Write-Host "Installed: $destination"
}
Write-Host 'Restart Arduino IDE, then compile your sketch. No device has been flashed.'
