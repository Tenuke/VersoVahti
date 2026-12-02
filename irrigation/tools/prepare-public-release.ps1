param(
    [Parameter(Mandatory=$true)][ValidatePattern('^[a-zA-Z0-9._-]+$')][string]$Version,
    [string]$BuildName = '.build-firmware',
    [string]$EsptoolPath = "$env:LOCALAPPDATA/Arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool.exe"
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Set-DevEnvironment.ps1')
$source = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$build = Join-Path $env:VERSOVAHTI_BUILD_ROOT $BuildName
$releaseRoot = Join-Path $env:VERSOVAHTI_BUILD_ROOT "public-release-$Version"
if (Test-Path -LiteralPath $releaseRoot) { throw 'Julkaisukansio on jo olemassa; valitse uusi versio.' }
Push-Location $source
try {
    $changes = git status --porcelain
    if ($LASTEXITCODE -ne 0 -or $changes) { throw 'Commitoi ja tarkista lähteet ennen julkaisun valmistelua.' }
    $sourceCommit = git rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Lähdekoodicommitin lukeminen epäonnistui.' }
    foreach ($name in @('irrigation.ino.bin','irrigation.ino.bootloader.bin','irrigation.ino.partitions.bin','boot_app0.bin','build.options.json')) {
        if (!(Test-Path -LiteralPath (Join-Path $build $name))) { throw "Käännöstiedosto puuttuu: $name" }
    }
    $options = Get-Content -LiteralPath (Join-Path $build 'build.options.json') -Raw | ConvertFrom-Json
    if ($options.fqbn -notmatch 'esp32:esp32:esp32s3:' -or $options.fqbn -notmatch 'FlashSize=16M' -or $options.fqbn -notmatch 'PSRAM=opi') { throw 'Väärä kohdekortti.' }
    if ((Get-FileHash (Join-Path $build 'partitions.csv')).Hash -ne (Get-FileHash (Join-Path $source 'partitions.csv')).Hash) { throw 'Käännöksen osiotaulu ei vastaa lähteitä.' }
    $apk = Join-Path $env:VERSOVAHTI_BUILD_ROOT 'android/app/build/outputs/apk/debug/app-debug.apk'
    if (!(Test-Path -LiteralPath $apk)) { throw 'Käännä Android-APK ennen pakkaamista.' }
    [void][IO.Directory]::CreateDirectory($releaseRoot)
    $repo = Join-Path $releaseRoot 'repo'
    $assets = Join-Path $releaseRoot 'assets'
    $snapshot = Join-Path $repo 'irrigation'
    [void][IO.Directory]::CreateDirectory($snapshot)
    [void][IO.Directory]::CreateDirectory($assets)
    $archive = Join-Path $releaseRoot 'snapshot.zip'
    & git archive --format=zip "--output=$archive" HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Lähdekoodiarkiston vienti epäonnistui.' }
    Expand-Archive -LiteralPath $archive -DestinationPath $snapshot
    Copy-Item -LiteralPath (Join-Path $source 'tools/distribution/README.md') -Destination (Join-Path $repo 'README.md')
    $manifest = [ordered]@{
        version=$Version; sourceCommit=$sourceCommit; createdUtc=[DateTime]::UtcNow.ToString('o')
        target='ESP32-S3 N16R8'; fqbn=$options.fqbn; status='prerelease-no-esp32-hardware-tests'
        firmwareSha256=(Get-FileHash (Join-Path $build 'irrigation.ino.bin') -Algorithm SHA256).Hash.ToLowerInvariant()
        apkSha256=(Get-FileHash $apk -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    $manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $repo 'JULKAISU.json') -Encoding UTF8
    Copy-Item -LiteralPath (Join-Path $repo 'JULKAISU.json') -Destination $assets
    $initial = Join-Path $releaseRoot 'ensiasennus'
    [void][IO.Directory]::CreateDirectory((Join-Path $initial 'tools'))
    $binaryNames = @{'irrigation.ino.bin'='firmware.bin';'irrigation.ino.bootloader.bin'='bootloader.bin';'irrigation.ino.partitions.bin'='partitions.bin';'boot_app0.bin'='boot_app0.bin'}
    foreach ($name in $binaryNames.Keys) { Copy-Item -LiteralPath (Join-Path $build $name) -Destination (Join-Path $initial $binaryNames[$name]) }
    Copy-Item -LiteralPath $EsptoolPath -Destination (Join-Path $initial 'tools/esptool.exe')
    Copy-Item -LiteralPath (Join-Path (Split-Path $EsptoolPath) 'LICENSE') -Destination (Join-Path $initial 'tools/esptool-LICENSE.txt')
    Copy-Item -LiteralPath (Join-Path $source 'tools/distribution/ENSIASENNUS.md') -Destination (Join-Path $initial 'LUE-ENSIN.md')
    foreach ($doc in @('KIRJASTOT.md','KAYTTOONOTTOTESTIT.md','partitions.csv')) { Copy-Item -LiteralPath (Join-Path $source $doc) -Destination $initial }
    $update = Join-Path $releaseRoot 'usb-paivitys'
    & (Join-Path $PSScriptRoot 'build-usb-update.ps1') -BuildPath $build -EsptoolPath $EsptoolPath -Version $Version -OutputPath $update
    Compress-Archive -Path (Join-Path $initial '*') -DestinationPath (Join-Path $assets "Versovahti-ESP32-N16R8-ensiasennus-$Version.zip")
    Compress-Archive -Path (Join-Path $update '*') -DestinationPath (Join-Path $assets "Versovahti-USB-paivitys-$Version.zip")
    Compress-Archive -Path (Join-Path $repo '*') -DestinationPath (Join-Path $assets "Versovahti-lahdekoodi-$Version.zip")
    Copy-Item -LiteralPath $apk -Destination (Join-Path $assets "Versovahti-Android-$Version-debug.apk")
    Copy-Item -LiteralPath (Join-Path $source 'docs/Versovahdin_kasikirja_20.pdf') -Destination $assets
    $sums = Get-ChildItem -LiteralPath $assets -File | Sort-Object Name | ForEach-Object { "{0}  {1}" -f (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant(), $_.Name }
    $sums | Set-Content -LiteralPath (Join-Path $assets 'SHA256SUMS.txt') -Encoding ASCII
    Write-Host "Julkinen lähdepuu: $repo"
    Write-Host "Julkaisuliitteet: $assets"
    Write-Host 'Valmistelu ei luo GitHub-repoa, julkaise tiedostoja tai kirjoita laitteelle.'
} finally { Pop-Location }
