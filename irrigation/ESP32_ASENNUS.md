# Versovahdin asentaminen ESP32:lle Windowsissa

Tämä ohje koskee ohjelman ensiasennusta **ESP32-S3 N16R8** -kortille
(16 MB flash, 8 MB Octal-PSRAM). Asennuksessa lähdekoodi käännetään
kortille sopivaksi ohjelmaksi ja siirretään USB-kaapelilla kortin muistiin.

Jos Versovahti on jo asennettu ja käytössä on nykyinen osiojako, käytä
ensisijaisesti [USB-päivitysohjetta](USB_PAIVITYS.md). Sen valmis päivityspaketti
ottaa flash-varmuuskopion ja kirjoittaa vain ohjelmaosion. Tämä ensiasennus
kirjoittaa myös käynnistyslataajan ja osiotaulun.

## 1. Mistä uusin ohjelma löytyy?

### GitHubista

- [Julkinen lähdekoodi ja latauslinkit](https://github.com/Tenuke/VersoVahti).
- [Lataa julkinen lähdekoodi ZIP-tiedostona](https://github.com/Tenuke/VersoVahti/archive/refs/heads/main.zip).
- [Julkaisut ja valmiit käännökset](https://github.com/Tenuke/VersoVahti/releases).

Julkisen repon ZIP sisältää projektin `irrigation/`-alikansiossa.
Avaa sen sisältä `irrigation.ino`. Kehitysprojektin paikallinen sijainti
tällä tietokoneella säilyy alla kuvatulla tavalla.

Päähaara `main` sisältää projektikäytännön mukaan valmiiksi hyväksytyn työn.
Julkaisut-sivulla mahdollisesti oleva paketti voi olla päähaaraa vanhempi:
tarkista sen versio ja julkaisutiedot. Lähdekoodin ZIP ei ole valmis
USB-päivityspaketti, eikä sitä voi syöttää `Paivita.cmd`-ohjelmalle.

ZIP-lataus: pura **koko** paketti. Nimeä purettu projektikansio tarvittaessa
nimelle `irrigation`, jotta sen sisällä olevan `irrigation.ino`-tiedoston ja
kansion nimet vastaavat toisiaan. Älä siirrä pelkkää `.ino`-tiedostoa:
myös otsaketiedostot, `partitions.csv` ja muut projektitiedostot tarvitaan.

### Tällä tietokoneella

| Sisältö | Sijainti |
| --- | --- |
| Versovahdin lähdekoodi | `D:\Projektit\VersoVahti\irrigation` |
| Arduino IDE:llä avattava ohjelma | `D:\Projektit\VersoVahti\irrigation\irrigation.ino` |
| Tämä asennusohje | `D:\Projektit\VersoVahti\irrigation\ESP32_ASENNUS.md` |
| Projektin käännösskripti | `D:\Projektit\VersoVahti\irrigation\tools\build-firmware.ps1` |
| Skriptillä käännetyn ohjelman oletuskansio | `D:\Build\VersoVahti\irrigation\.build-firmware` |
| Erilliset kehitystyökalut | `D:\DevTools\VersoVahti` |

Käännöskansion tiedostot syntyvät vasta käännöksessä. Arduino IDE käyttää
omia käännöskansioitaan. Vanhan binäärin olemassaolo ei osoita sen olevan
uusin: käännä nykyinen lähdekoodi ennen asennusta. Paikallinen lähdekoodi ei
päivity itsestään GitHubista. Tarkista GitHubin `main`-haara, kun tarvitset
uusimman version; säilytä omat keskeneräiset muutokset ennen päivittämistä.

## 2. Valmistele kortti turvallisesti

1. Varmista kortin merkinnöistä tai myyjän tiedoista **ESP32-S3 N16R8**.
   Tämä ohje ei sovellu suoraan esimerkiksi 4 MB flashin kortille.
2. Jos laite on käytössä, paina **Pysäytä kaikki** ja ota asetukset sekä
   Historia-sivun **Vie CSV** talteen ennen lataamista.
3. Irrota pumppujen sähkösyöttö. Pidä se irrotettuna myös asennuksen
   jälkeisten ensimmäisten kokeiden ajan. USB:n kytkeminen voi jo resetoida kortin.
4. Käytä USB-**datakaapelia**. Ensiasennuksen voi tehdä pelkälle kortille
   ilman pumppuja ja antureita.

Jos kortilla on vanha Versovahti ja eri osiojako, pysähdy ennen latausta ja
suunnittele siirtymä [HISTORY.md](HISTORY.md)-ohjeen mukaan. Uusi osiojako
ei lue vanhaan sijaintiin tallennettua historiaa. Älä tyhjennä flashia tai
palauta tehdasasetuksia asennusongelman korjaamiseksi.

## 3. Valmistele Arduino IDE

1. Avaa Arduino IDE 2. Jos sitä ei ole asennettu, hanki se
   [Arduinon ohjelmistosivulta](https://www.arduino.cc/en/software/).
2. Avaa **File → Preferences** (Tiedosto → Asetukset). Lisää tarvittaessa
   Additional Boards Manager URLs -kenttään Espressifin korttipakettiosoite:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
   Säilytä kentän mahdolliset muut osoitteet.
3. Avaa **Boards Manager** (Korttien hallinta), etsi **esp32 by Espressif
   Systems** ja asenna versio **3.3.12**.
4. Avaa **Library Manager** (Kirjastojen hallinta) ja asenna:
   - **ADS1X15**, Rob Tillaart, versio **0.6.2**.
   - **Bounce2**, Thomas Ouellet Fredericks, versio **2.71**.
5. SHT41-ajuri on jo projektissa; sille ei tarvita erillistä kirjastoa.
6. Valitse **File → Open** ja avaa
   `D:\Projektit\VersoVahti\irrigation\irrigation.ino`.

Nämä riippuvuusversiot on tarkistettu tämän tietokoneen kehitysympäristöstä
2.12.2026. Älä vaihda niitä vain siksi, että hallinta tarjoaa uudempaa versiota.

## 4. Valitse kortti ja latausasetukset

Valitse **Tools → Board → esp32 → ESP32S3 Dev Module**. Aseta Tools-valikosta:

| Asetus | Arvo |
| --- | --- |
| Flash Size | **16MB (128Mb)** / 16 MB |
| PSRAM | **OPI PSRAM** |
| Flash Mode | **QIO 80MHz** |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
| Erase All Flash Before Sketch Upload | **Disabled** |
| Upload Mode | **UART0 / Hardware CDC** |
| Upload Speed | **115200** ensimmäiseen lataukseen |

Projektin oma **`partitions.csv` määrää todellisen osiojaon**, myös
LittleFS-historia-alueen. Säilytä tiedosto projektikansiossa. Valikon
3 MB ohjelmavaihtoehto asettaa Arduino IDE:n kokotarkistuksen sopivaksi;
valikon FATFS-nimi ei tarkoita, että projekti käyttäisi FATFS:ää.

USB-asetus riippuu kortin käytettävästä liittimestä:

- Jos käytät kortin **USB–UART-muuntimen** liitintä, jätä **USB CDC On Boot =
  Disabled**. Ohjelman sarjaviestit tulevat UART0:n kautta.
- Jos käytät ESP32-S3:n **omaa USB-liitintä**, valitse **USB Mode = Hardware
  CDC and JTAG** ja **USB CDC On Boot = Enabled**, jotta sarjaviestit näkyvät
  samassa USB-yhteydessä.

Liitinten nimet vaihtelevat korteittain. Tarkista kortin ohjeesta, kumpi
liitin on kyseessä; älä päättele pelkästä liittimen muodosta.

## 5. Käännä ja lataa ohjelma

1. Kytke kortti USB-kaapelilla tietokoneeseen.
2. Valitse **Tools → Port** -valikosta kortin COM-portti. Jos portti on
   epäselvä, vertaa porttilistaa ennen USB:n kytkemistä ja sen jälkeen.
3. Paina **Verify** (valintamerkki). Tämä kääntää ohjelman, mutta ei vielä
   kirjoita kortille mitään. Ensimmäinen käännös voi kestää useita minuutteja.
4. Jos käännös onnistuu, sulje sarjamonitorit ja muut samaa porttia käyttävät
   ohjelmat. Paina **Upload** (nuoli oikealle).
5. Odota latauksen valmistumista. Älä irrota kaapelia kesken kirjoituksen.
   Onnistuneessa latauksessa kirjoitus ja tarkistus valmistuvat ilman virhettä.
6. Jos ohjelma ei käynnisty latauksen jälkeen, paina kerran **RESET/EN**.

Jos yhteys jää kohtaan `Connecting...`, kokeile kortin lataustilaa:
pidä **BOOT** painettuna, paina ja vapauta **RESET/EN**, vapauta BOOT ja
yritä latausta uudelleen. Valitse tarvittaessa uudelleen COM-portti.
Tarkka painikemenettely ja USB-portin vaihtuminen riippuvat kortista.

Projektin vaihtoehtoinen **pelkkä käännös** PowerShellissä:

```powershell
Set-Location 'D:\Projektit\VersoVahti\irrigation'
./tools/build-firmware.ps1
```

Skripti käyttää projektin N16R8-asetuksia ja kirjoittaa tulokset
`D:\Build\VersoVahti\irrigation\.build-firmware`-kansioon. Se **ei lataa**
ohjelmaa kortille. Jos PowerShell estää suorituksen, voit käyttää yllä
kuvattua Arduino IDE -menetelmää muuttamatta koneen suojausasetuksia.

## 6. Avaa Versovahti ensimmäisen kerran

Pidä pumppujen sähkösyöttö edelleen irrotettuna.

1. Odota käynnistymisen jälkeen noin minuutti. Uudella kortilla ei ole
   kotiverkon tunnuksia, joten laite avaa oman Wi-Fi-tukiaseman.
2. Yhdistä tietokone tai puhelin verkkoon **Versovahti**, salasana **kastelu2**.
   Hyväksy tarvittaessa yhteyden säilyttäminen, vaikka verkossa ei ole internetiä.
3. Avaa selaimessa **http://192.168.42.1**. Huomaa osoitteen **42**:
   tämä ei ole monista ESP32-esimerkeistä tuttu 192.168.4.1.
4. Kirjaudu: käyttäjä **kastelu**, salasana **kastelu2**.
5. Tarkista Pumput-sivulta tilat ja poista pumppujen käyttöluvat valmistelun
   ajaksi. Vaihda oletussalasanat verkkoasetuksista ja tallenna ne itsellesi.

Jo käytössä olleen laitteen verkkonimi, osoite ja tunnukset voivat olla
muutettuja; käytä silloin omia asetuksiasi.

Sarjaviestit näkyvät Arduino IDE:n **Serial Monitor** -ikkunassa nopeudella
**115200 baud**. Tarvittaessa valitse käynnistymisen jälkeen ilmestynyt
COM-portti ja paina RESET nähdäksesi käynnistysviestit. Tyhjä sarjamonitori
voi johtua väärästä USB-liittimestä tai CDC-asetuksesta.

## 7. Asennuksen jälkeiset kokeet

Ohjelman latauksen onnistuminen ei vielä osoita releiden, anturien tai
pumppujen toimivan oikein. Jatka [käyttöönottotesteihin](KAYTTOONOTTOTESTIT.md)
sen mukaan, mitä laitteistoa on rakennettu, ja kirjaa tulokset sinne.

Anturit määritetään ja kalibroidaan [anturiohjeen](ADS1115.md) mukaan.
Releiden ja pumppujen kokeet aloitetaan ilman pumppujen sähkösyöttöä.
Ensimmäinen oikea pumppukoe tehdään valvotusti testiastiaan käyttöönottotestin mukaan.

Tyhjän kortin historian tiedostoaluetta ei alusteta automaattisesti.
Jos haluat historian pysyvän tallennuksen käyttöön, lue ensin
[historian alustusohje](HISTORY.md). Historia-sivun **Alusta historian
tiedostoalue** poistaa kyseisen alueen mahdollisen aiemman sisällön;
se ei ole tavallisen ohjelmapäivityksen vaihe.

## Jos asennus ei onnistu

| Ongelma | Tarkista |
| --- | --- |
| COM-porttia ei näy | Datakaapeli, toinen USB-portti ja kortin oikea liitin. USB–UART-muunnin voi tarvita valmistajan ajurin. |
| Portti on varattu | Sulje Serial Monitor ja muut sarjaporttiohjelmat. |
| Kirjastoa ei löydy | Tarkista kohdasta 3 kirjaston tarkka nimi, tekijä ja versio. |
| Ohjelma on liian suuri | Tarkista kohdan 4 Partition Scheme sekä projektin `partitions.csv`. Älä suurenna ohjelmaosiota muuttamalla tiedostoa. |
| Yhteys katkeaa latauksessa | Pidä pumput virrattomina, tarkista USB-kaapeli ja vakaa virransyöttö; yritä sama lataus uudelleen. |
| Laite käynnistyy jatkuvasti uudelleen | Tarkista N16R8-malli, 16 MB flash, OPI PSRAM ja sarjamonitorin virheviesti. |
| Wi-Fi näkyy mutta sivu ei aukea | Tarkista että olet Versovahdin verkossa, osoite on `http://192.168.42.1` ja yhteys säilyy ilman internetiä. |

Jos ongelma jatkuu, ota talteen tarkka virheilmoitus, kortin malli,
käytetty USB-liitin ja Arduino-asetukset. Älä tyhjennä flashia kokeeksi.

Ohjeen asetukset on tarkistettu projektin lähdekoodista, käännösskriptistä
ja paikallisesta Arduino-ESP32 3.3.12 -korttipaketista 2.12.2026.
Tämän ohjeen kirjoittamisen yhteydessä ei ladattu ohjelmaa ESP32:lle
eikä tehty fyysisiä laitekokeita.
