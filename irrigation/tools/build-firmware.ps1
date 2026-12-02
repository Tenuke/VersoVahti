param(
    [string]$BuildName = '.build-firmware',
    [string]$ArduinoCli = "$env:LOCALAPPDATA/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Set-DevEnvironment.ps1')
if ($BuildName -notmatch '^\.build[-a-zA-Z0-9_]*$') { throw 'BuildName must be a .build-prefixed directory name.' }
$output = Join-Path $env:VERSOVAHTI_BUILD_ROOT $BuildName
& $ArduinoCli compile --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi' --build-property 'upload.maximum_size=3145728' --build-path $output (Join-Path $PSScriptRoot '..')
if ($LASTEXITCODE -ne 0) { throw "Firmware build failed: $LASTEXITCODE" }
