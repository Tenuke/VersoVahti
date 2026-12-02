param([string]$Port, [switch]$CheckOnly)
$ErrorActionPreference = 'Stop'
$work = $null
try {
    . (Join-Path $PSScriptRoot 'tools/Update.Common.ps1')
    $package = Read-UpdatePackage (Join-Path $PSScriptRoot 'update.esp')
    Write-Host "Versovahti USB-paivitys: $($package.Manifest.version)"
    Write-Host 'Paketti tarkistettu. Kohde: ESP32-S3 N16R8. Vain ohjelma paivitetaan.'
    $tool = Join-Path $PSScriptRoot 'tools/esptool.exe'
    if (!(Test-Path -LiteralPath $tool -PathType Leaf)) { throw 'tools/esptool.exe puuttuu. Pura koko paivityspaketti.' }
    if ((Get-FileHash -LiteralPath $tool -Algorithm SHA256).Hash.ToLowerInvariant() -cne $package.Manifest.esptoolSha256) {
        throw 'Lataustyokalun tarkistussumma ei tasmaa.'
    }
    if ($CheckOnly) { Write-Host 'Tarkistus valmis. Laitteeseen ei otettu yhteytta.'; exit 0 }
    Write-Host ''
    Write-Host '1. Pysayta kastelu ja IRROTA PUMPPUJEN SAHKOSYOTTO paivityksen ajaksi.'
    Write-Host '2. Kytke ESP32 tietokoneeseen USB-datakaapelilla. Sulje Arduino Serial Monitor.'
    Write-Host 'Laite voi kaynnistya uudelleen jo varmuuskopioinnin aikana.'
    if ((Read-Host 'Kun valmistelut on tehty, kirjoita PAIVITA (muuten Enter peruuttaa)') -cne 'PAIVITA') {
        Write-Host 'Peruutettu. Mitaan ei kirjoitettu.'; exit 0
    }
    $ports = @([IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
    if ($ports.Count -eq 0) { throw 'USB-sarjaportteja ei loytynyt. Tarkista datakaapeli ja tarvittava USB-ajuri.' }
    if (!$Port) {
        Write-Host ('Saatavilla olevat portit: ' + ($ports -join ', '))
        Write-Host 'Jos et tieda oikeaa: peruuta, irrota USB ja vertaa porttilistaa uudelleen.'
        $Port = (Read-Host 'Kirjoita laitteen portti, esim. COM4').Trim().ToUpperInvariant()
    }
    if ($Port -notmatch '^COM[0-9]+$' -or $Port -notin $ports) { throw 'Valittua sarjaporttia ei loytynyt.' }
    $id = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
    $backupDir = Join-Path $env:LOCALAPPDATA ('Versovahti/varmuuskopiot/' + $id)
    [void][IO.Directory]::CreateDirectory($backupDir)
    $work = Join-Path ([IO.Path]::GetTempPath()) ('versovahti-' + $id)
    [void][IO.Directory]::CreateDirectory($work)
    $log = Join-Path $backupDir 'paivitysloki.txt'
    $backup = Join-Path $backupDir 'flash-ennen-paivitysta.bin'
    $baseArgs = @('--chip','esp32s3','--port',$Port,'--baud','460800','--before','default-reset','--after','hard-reset')
    function Invoke-FlashTool([string[]]$ToolArgs) {
        & $tool @baseArgs @ToolArgs 2>&1 | ForEach-Object { $line = $_.ToString(); Write-Host $line; Add-Content -LiteralPath $log -Value $line }
        if ($LASTEXITCODE -ne 0) { throw "Lataustyokalu epaonnistui (koodi $LASTEXITCODE). Loki: $log" }
    }
    Write-Host "Varmuuskopioidaan koko flash tietokoneelle. Tama voi kestaa useita minuutteja: $backupDir"
    Invoke-FlashTool @('read-flash','0','ALL',$backup)
    Assert-DeviceBackup $backup $package
    # Checks precede every write. No bootloader, partition table, NVS, OTA data or filesystem writes.
    $firmware = Join-Path $work 'firmware.bin'
    [IO.File]::WriteAllBytes($firmware,$package.Files['firmware.bin'])
    $package.Manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $backupDir 'manifest.json') -Encoding UTF8
    Write-Host 'Osiojako ja kaynnistysvalinta tarkistettu. Kirjoitetaan ohjelma...'
    Invoke-FlashTool @('write-flash','0x10000',$firmware)
    Invoke-FlashTool @('verify-flash','0x10000',$firmware)
    Write-Host ''
    Write-Host 'PAIVITYS VALMIS ja flashin sisalto tarkistettu.'
    Write-Host "Varmuuskopio ja loki: $backupDir"
    Write-Host 'Avaa laitteen sivu ja tarkista asetukset/historia ennen pumppujen syoton palauttamista.'
    Write-Host 'Latauksen tarkistus ei viela todista uuden ohjelman oikeaa toimintaa.'
} catch {
    Write-Host ''
    Write-Host ('PAIVITYS KESKEYTYI: ' + $_.Exception.Message) -ForegroundColor Red
    Write-Host 'Pida pumppujen syotto irrotettuna. Jos kirjoitus ehti alkaa, ohjelma voi tarvita uuden latauksen.'
    Write-Host 'Tarkista USB/portti. Tarvittaessa pida BOOT pohjassa, paina RESET ja vapauta BOOT ennen uutta yritysta.'
    Write-Host 'Ala tyhjenna flashia tai palauta varmuuskopiota arvaamalla; sailyta loki vian selvitysta varten.'
    exit 1
} finally {
    # Delete only the exact files created in our unique temporary directory.
    if ($work -and (Test-Path -LiteralPath $work)) {
        $tempFirmware = Join-Path $work 'firmware.bin'
        if (Test-Path -LiteralPath $tempFirmware) { Remove-Item -LiteralPath $tempFirmware -Force }
        [IO.Directory]::Delete($work)
    }
}
