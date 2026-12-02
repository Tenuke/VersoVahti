# Valmiin ESP32-ohjelman ensiasennus Windowsissa

Tämä paketti on **ESP32-S3 N16R8** -kortille (16 MB flash, 8 MB Octal-PSRAM).
Se sisältää valmiin ohjelman, käynnistyslataajan ja projektin osiotaulun.
Arduino IDEä tai Pythonia ei tarvita tämän paketin lataamiseen.

**Käytä tätä vain tyhjälle/uudelle kortille.** Jos kortilla on jo Versovahti,
käytä USB-päivityspakettia ja sen ohjetta. Tässä kirjoitetaan myös osiotaulu
ja käynnistyksen valintatiedot. Vanhan osiojaon siirtymä tarvitsee oman
varmistus- ja siirtymäsuunnitelman. Paketti ei sisällä flashin tyhjennyskomentoa.

1. Irrota pumppujen sähkösyöttö ennen USB:n kytkemistä. Varmista kortin N16R8-malli.
2. Pura koko ZIP tietokoneelle. Kytke kortti USB-datakaapelilla.
3. Etsi kortin COM-portti Windowsin Laitehallinnan Portit-kohdasta.
   Vertaa listaa USB irrotettuna ja kytkettynä, jos et ole varma.
   Sulje Arduino IDE:n sarjamonitori ja muut samaa porttia käyttävät ohjelmat.
4. Avaa PowerShell **purettuun kansioon**: avaa kansio Resurssienhallinnassa,
   kirjoita sen osoiteriville `powershell` ja paina Enter.
5. Seuraava komento **kirjoittaa kortille**. Vaihda `COM4` oman korttisi portiksi
   ja suorita vasta, kun olet varmistanut tyhjän kohdekortin ja pumppujen virrattomuuden:

```powershell
.\tools\esptool.exe --chip esp32s3 --port COM4 --baud 115200 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```

6. Odota kirjoituksen ja kaikkien tiedostojen tarkistuksen valmistumista.
   Virheilmoitus tarkoittaa, ettei asennusta pidä hyväksyä valmiiksi.
   Älä irrota kaapelia kesken kirjoituksen. Tarvittaessa paina lopuksi RESET/EN.
7. Pidä pumppujen syöttö irrotettuna. Odota noin minuutti ja yhdistä
   Wi-Fiin **Versovahti**, salasana **kastelu2**. Avaa **http://192.168.42.1**.
   Käyttäjä **kastelu**, salasana **kastelu2**. Vaihda oletussalasanat.
8. Jatka mukana olevan `KAYTTOONOTTOTESTIT.md`-ohjeen mukaisesti.
   Älä kytke pumppuja käyttövalmiiksi ennen sovittuja kytkentä- ja turvallisuuskokeita.

Jos yhteys ei muodostu, pidä BOOT painettuna, paina ja vapauta RESET/EN,
vapauta BOOT, tarkista COM-portti uudelleen ja yritä samaa latausta.
Painikemenettely ja USB-liittimen valinta varmistetaan oman kortin ohjeesta.
USB–UART-muunnin voi tarvita valmistajan ajurin. Älä tyhjennä flashia kokeeksi.

**Tämä on testiversio.** Tietokoneella tehty käännös ja tarkistukset eivät
korvaa oikean ESP32-kortin, anturien, releiden ja pumppujen kokeita.
Tämän paketin yhteydessä ei ole suoritettu fyysisiä laitekokeita.

Lähdekoodi ja käsikirja: https://github.com/Tenuke/VersoVahti
Riippuvuudet ja linkit: mukana oleva `KIRJASTOT.md`.
Esptoolin lisenssi: `tools/esptool-LICENSE.txt`.
