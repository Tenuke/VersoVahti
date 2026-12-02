param(
    [Parameter(Mandatory=$true)][string]$BuildPath,
    [Parameter(Mandatory=$true)][string]$EsptoolPath,
    [Parameter(Mandatory=$true)][string]$Version,
    [string]$OutputPath
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Set-DevEnvironment.ps1')
if (!$OutputPath) { $OutputPath = Join-Path $env:VERSOVAHTI_BUILD_ROOT '.build-usb-update' }
. (Join-Path $PSScriptRoot 'usb-update/Update.Common.ps1')
Add-Type -AssemblyName System.IO.Compression.FileSystem
$build = (Resolve-Path -LiteralPath $BuildPath).Path
$exe = (Resolve-Path -LiteralPath $EsptoolPath).Path
$options = Get-Content -LiteralPath (Join-Path $build 'build.options.json') -Raw | ConvertFrom-Json
if ($options.fqbn -notmatch '^esp32:esp32:esp32s3:' -or $options.fqbn -notmatch 'FlashSize=16M' -or $options.fqbn -notmatch 'PSRAM=opi') {
    throw 'Vaaditaan ESP32-S3, FlashSize=16M ja PSRAM=opi -kaannos.'
}
if ([IO.Path]::GetFileName($exe) -ne 'esptool.exe') { throw 'Anna Windowsin esptool.exe.' }
$license = Join-Path ([IO.Path]::GetDirectoryName($exe)) 'LICENSE'
if (!(Test-Path -LiteralPath $license)) { throw 'Esptoolin LICENSE puuttuu.' }
$out = [IO.Path]::GetFullPath($OutputPath)
if (Test-Path -LiteralPath $out) { throw 'Kohdekansio on jo olemassa. Valitse uusi OutputPath; vanhaa pakettia ei ylikirjoiteta.' }
$bytes = @{
    'firmware.bin'=[IO.File]::ReadAllBytes((Join-Path $build 'irrigation.ino.bin'))
    'partitions.bin'=[IO.File]::ReadAllBytes((Join-Path $build 'irrigation.ino.partitions.bin'))
    'boot_app0.bin'=[IO.File]::ReadAllBytes((Join-Path $build 'boot_app0.bin'))
}
$hashes=@{}; foreach ($name in $bytes.Keys) { $hashes[$name]=Get-BytesHash $bytes[$name] }
$m=[ordered]@{format='versovahti-usb-update-v1';version=$Version;createdUtc=[DateTime]::UtcNow.ToString('o');
    chip='esp32s3';flashBytes=16777216;appOffset=65536;appMaxBytes=3145728;mode='application-only';
    esptoolSha256=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant();sha256=$hashes}
$bytes['manifest.json']=[Text.Encoding]::UTF8.GetBytes(($m | ConvertTo-Json -Depth 5))
[void][IO.Directory]::CreateDirectory((Join-Path $out 'tools'))
$packagePath=Join-Path $out 'update.esp'
$zip=[IO.Compression.ZipFile]::Open($packagePath,[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($name in $bytes.Keys) {
        $entry=$zip.CreateEntry($name);$s=$entry.Open()
        try { $s.Write($bytes[$name],0,$bytes[$name].Length) } finally { $s.Dispose() }
    }
} finally { $zip.Dispose() }
$null=Read-UpdatePackage $packagePath
foreach ($name in @('Paivita.cmd','Paivita.ps1')) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot "usb-update/$name") -Destination $out }
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'usb-update/Update.Common.ps1') -Destination (Join-Path $out 'tools')
Copy-Item -LiteralPath $exe -Destination (Join-Path $out 'tools/esptool.exe')
Copy-Item -LiteralPath $license -Destination (Join-Path $out 'tools/esptool-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../USB_PAIVITYS.md') -Destination (Join-Path $out 'LUE-ENSIN.md')
foreach ($doc in @('HISTORY.md','KAYTTOONOTTOTESTIT.md')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "../$doc") -Destination $out
}
Write-Host "Paketti luotu: $out"
Write-Host 'Kopioi kansion KOKO sisalto tikun juureen tai mihin tahansa kansioon.'
