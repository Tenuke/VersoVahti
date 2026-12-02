Set-StrictMode -Version Latest
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

function Get-BytesHash([byte[]]$Bytes) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try { return ([BitConverter]::ToString($sha.ComputeHash($Bytes))).Replace('-', '').ToLowerInvariant() }
    finally { $sha.Dispose() }
}

function Read-UpdatePackage([string]$Path) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw 'update.esp puuttuu skriptin vieresta. Pura koko paivityskansio ensin.' }
    $zip = [IO.Compression.ZipFile]::OpenRead($Path)
    try {
        $expected = @('manifest.json', 'firmware.bin', 'partitions.bin', 'boot_app0.bin')
        if ($zip.Entries.Count -ne $expected.Count) { throw 'Paketin tiedostomaara ei kelpaa.' }
        $files = @{}
        foreach ($name in $expected) {
            $entries = @($zip.Entries | Where-Object { $_.FullName -ceq $name })
            if ($entries.Count -ne 1 -or $entries[0].Length -gt 3145728) { throw "Paketin tiedosto ei kelpaa: $name" }
            $stream = $entries[0].Open(); $memory = New-Object IO.MemoryStream
            try { $stream.CopyTo($memory); $files[$name] = $memory.ToArray() }
            finally { $stream.Dispose(); $memory.Dispose() }
        }
        $m = [Text.Encoding]::UTF8.GetString($files['manifest.json']) | ConvertFrom-Json
        if ($m.format -ne 'versovahti-usb-update-v1' -or $m.chip -ne 'esp32s3' -or
            $m.flashBytes -ne 16777216 -or $m.appOffset -ne 65536 -or $m.appMaxBytes -ne 3145728 -or
            $m.mode -ne 'application-only') { throw 'Paketti ei ole taman paivittajan tukema N16R8-ohjelmapaivitys.' }
        foreach ($name in @('firmware.bin', 'partitions.bin', 'boot_app0.bin')) {
            if ((Get-BytesHash $files[$name]) -cne $m.sha256.$name) { throw "Paketin tarkistussumma ei tasmaa: $name" }
        }
        $fw = $files['firmware.bin']
        if ($fw.Length -lt 256 -or $fw.Length -gt 3145728 -or $fw[0] -ne 233 -or
            [BitConverter]::ToUInt16($fw, 12) -ne 9 -or ($fw[3] -shr 4) -ne 4) { throw 'Ohjelmatiedosto ei ole kelvollinen ESP32-S3 / 16 MB -kuva.' }
        $pt = $files['partitions.bin']
        if ($pt.Length -ne 3072) { throw 'Osiotaulun koko ei kelpaa.' }
        $app = $false
        for ($i=0; $i -lt $pt.Length -and [BitConverter]::ToUInt16($pt,$i) -eq 0x50aa; $i+=32) {
            if ($pt[$i+2] -eq 0 -and $pt[$i+3] -eq 0x10 -and
                [BitConverter]::ToUInt32($pt,$i+4) -eq 65536 -and
                [BitConverter]::ToUInt32($pt,$i+8) -eq 3145728) { $app=$true }
        }
        if (!$app -or $files['boot_app0.bin'].Length -ne 8192) { throw 'Ohjelmaosion tai kaynnistystietojen rakenne ei kelpaa.' }
        return @{ Manifest=$m; Files=$files }
    } finally { $zip.Dispose() }
}

function Assert-DeviceBackup([string]$Path, $Package) {
    $device = [IO.File]::ReadAllBytes($Path)
    if ($device.Length -ne 16777216) { throw 'Laitteen flash ei ole odotettu 16 MB. Mitaan ei kirjoitettu.' }
    $pt = New-Object byte[] 3072
    [Array]::Copy($device,32768,$pt,0,$pt.Length)
    if ((Get-BytesHash $pt) -cne (Get-BytesHash $Package.Files['partitions.bin'])) {
        throw 'Laitteen osiojako eroaa paketista. Tarvitaan erillinen ensiasennus/siirtymaohje. Mitaan ei kirjoitettu.'
    }
    $ota = New-Object byte[] 8192
    [Array]::Copy($device,57344,$ota,0,$ota.Length)
    $blank = $true
    foreach ($b in $ota) { if ($b -ne 255) { $blank=$false; break } }
    if (!$blank -and (Get-BytesHash $ota) -cne (Get-BytesHash $Package.Files['boot_app0.bin'])) {
        throw 'Kaynnistysosion valinta ei ole odotettu app0. Paivitys keskeytettiin kirjoittamatta.'
    }
}
