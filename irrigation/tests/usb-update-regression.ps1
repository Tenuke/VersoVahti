$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../tools/usb-update/Update.Common.ps1')
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path ([IO.Path]::GetTempPath()) ('versovahti-update-test-'+[Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$count=0
function Assert-True($Value,[string]$Name) { if (!$Value) { throw "FAIL: $Name" }; $script:count++ }
function Assert-Reject([scriptblock]$Action,[string]$Name) {
    $rejected=$false; try { & $Action } catch { $rejected=$true }
    Assert-True $rejected $Name
}
function Write-TestPackage($Files,[string]$Path,[switch]$Duplicate) {
    $zip=[IO.Compression.ZipFile]::Open($Path,[IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($name in $Files.Keys) {
            $entry=$zip.CreateEntry($name);$s=$entry.Open()
            try { $s.Write($Files[$name],0,$Files[$name].Length) } finally { $s.Dispose() }
        }
        if ($Duplicate) { $null=$zip.CreateEntry('firmware.bin') }
    } finally { $zip.Dispose() }
}
try {
    $fw=New-Object byte[] 256; $fw[0]=233;$fw[3]=0x4f;$fw[12]=9
    $pt=New-Object byte[] 3072;$pt[0]=0xaa;$pt[1]=0x50;$pt[2]=0;$pt[3]=0x10
    [BitConverter]::GetBytes([uint32]65536).CopyTo($pt,4)
    [BitConverter]::GetBytes([uint32]3145728).CopyTo($pt,8)
    $ota=New-Object byte[] 8192;$ota[0]=1
    $files=@{'firmware.bin'=$fw;'partitions.bin'=$pt;'boot_app0.bin'=$ota}
    $hash=@{};foreach($name in $files.Keys){$hash[$name]=Get-BytesHash $files[$name]}
    $m=@{format='versovahti-usb-update-v1';version='TEST';chip='esp32s3';flashBytes=16777216;
        appOffset=65536;appMaxBytes=3145728;mode='application-only';esptoolSha256='test';sha256=$hash}
    $files['manifest.json']=[Text.Encoding]::UTF8.GetBytes(($m|ConvertTo-Json -Depth 5))
    $path=Join-Path $root 'good.esp';Write-TestPackage $files $path
    $p=Read-UpdatePackage $path
    Assert-True ($p.Manifest.version -eq 'TEST') 'valid package'
    Assert-Reject { Read-UpdatePackage (Join-Path $root 'missing.esp') } 'missing package'
    $dup=Join-Path $root 'duplicate.esp';Write-TestPackage $files $dup -Duplicate
    Assert-Reject { Read-UpdatePackage $dup } 'duplicate zip entry'
    $fw[50]=1;$bad=Join-Path $root 'damaged.esp';Write-TestPackage $files $bad
    Assert-Reject { Read-UpdatePackage $bad } 'damaged firmware hash'
    $hash['firmware.bin']=Get-BytesHash $fw
    $fw[12]=0;$hash['firmware.bin']=Get-BytesHash $fw
    $files['manifest.json']=[Text.Encoding]::UTF8.GetBytes(($m|ConvertTo-Json -Depth 5))
    $bad=Join-Path $root 'wrong-chip.esp';Write-TestPackage $files $bad
    Assert-Reject { Read-UpdatePackage $bad } 'wrong image chip even with matching hash'
    $fw[12]=9;$hash['firmware.bin']=Get-BytesHash $fw;$m.appOffset=0
    $files['manifest.json']=[Text.Encoding]::UTF8.GetBytes(($m|ConvertTo-Json -Depth 5))
    $bad=Join-Path $root 'offset.esp';Write-TestPackage $files $bad
    Assert-Reject { Read-UpdatePackage $bad } 'refuse writing bootloader offset'
    $m.appOffset=65536;$fw[3]=0x2f;$hash['firmware.bin']=Get-BytesHash $fw
    $files['manifest.json']=[Text.Encoding]::UTF8.GetBytes(($m|ConvertTo-Json -Depth 5))
    $bad=Join-Path $root 'small-flash.esp';Write-TestPackage $files $bad
    Assert-Reject { Read-UpdatePackage $bad } 'wrong firmware flash size'
    $device=New-Object byte[] 16777216
    $p.Files['partitions.bin'].CopyTo($device,32768)
    $p.Files['boot_app0.bin'].CopyTo($device,57344)
    $backup=Join-Path $root 'device.bin';[IO.File]::WriteAllBytes($backup,$device)
    Assert-DeviceBackup $backup $p;$count++
    $device[32780]=1;[IO.File]::WriteAllBytes($backup,$device)
    Assert-Reject { Assert-DeviceBackup $backup $p } 'different on-device partition table'
    $device[32780]=0;$device[57345]=2;[IO.File]::WriteAllBytes($backup,$device)
    Assert-Reject { Assert-DeviceBackup $backup $p } 'unexpected active OTA selection'
    for($i=57344;$i -lt 65536;$i++){$device[$i]=255}
    [IO.File]::WriteAllBytes($backup,$device);Assert-DeviceBackup $backup $p;$count++
    [IO.File]::WriteAllBytes($backup,(New-Object byte[] 4194304))
    Assert-Reject { Assert-DeviceBackup $backup $p } '4 MiB device rejected'
    # Production entry points must parse in Windows PowerShell 5.1 as well.
    foreach($script in @('usb-update/Paivita.ps1','usb-update/Update.Common.ps1','build-usb-update.ps1')){
        $tokens=$null;$errors=$null
        $null=[Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot "../tools/$script"),[ref]$tokens,[ref]$errors)
        Assert-True ($errors.Count -eq 0) "PowerShell syntax: $script"
    }
    Write-Host "PASS: $count USB package, device-layout, boot-selection and script checks. No hardware accessed."
} finally {
    # Only files directly created in this unique test directory; never recursive deletion.
    Get-ChildItem -LiteralPath $root -File | ForEach-Object { Remove-Item -LiteralPath $_.FullName }
    [IO.Directory]::Delete($root)
}
