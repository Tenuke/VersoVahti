# Kirjastot ja käännöstyökalut

Tässä ovat Versovahdin käyttämät riippuvuudet. Linkit osoittavat projektien
pääsivuille, jotta ne eivät riipu yhden julkaisun lataustiedoston nimestä.
Versiot ovat tämän julkaisun käännösversioita, eivät kehotus asentaa aina uusinta.

## ESP32-ohjelma

| Riippuvuus | Käytetty versio | Tarkoitus ja projektin linkki |
| --- | --- | --- |
| Arduino-ESP32 | 3.3.12 | Espressifin korttipaketti ESP32-S3:lle: [arduino-esp32](https://github.com/espressif/arduino-esp32). |
| ADS1X15, Rob Tillaart | 0.6.2 | ADS1115-muuntimien lukeminen: [ADS1X15](https://github.com/RobTillaart/ADS1X15). |
| Bounce2, Thomas Ouellet Fredericks | 2.71 | Fyysisten kytkinten kosketinvärähtelyn suodatus: [Bounce2](https://github.com/thomasfredericks/Bounce2). |

Asenna korttipaketti Arduino IDE:n Boards Managerista ja kaksi kirjastoa
Library Managerista. Vaiheittaiset asetukset ovat [asennusohjeessa](ESP32_ASENNUS.md).
SHT41-ajuri on projektin oma `room_sensor.h`: erillistä SHT-kirjastoa ei tarvita.
WiFi, WebServerin sijasta käytetty ESP-IDF:n HTTP-palvelin, Wire, Preferences,
LittleFS sekä FreeRTOS tulevat korttipaketin ja sen ESP-IDF-riippuvuuksien mukana.
Niitä ei asenneta erillisinä Arduino-kirjastoina. Web-käyttöliittymä ei tarvitse
CDN-palvelua tai ladattavia JavaScript-kehyksiä.

Kohde: **ESP32S3 Dev Module, FlashSize=16M, PSRAM=opi**, projektin
`partitions.csv`, ohjelmaosion kokoraja 3145728 tavua. Käännösskripti:
`tools/build-firmware.ps1`. Arduino CLI tulee tämän koneen Arduino IDE:n mukana.

## Windowsin USB-päivityspaketti

- [esptool, Espressif](https://github.com/espressif/esptool), tämän ympäristön
  versio **5.3.1**. Windows-paketissa ovat `esptool.exe` ja sen lisenssi.
- Windows PowerShell **5.1** ja .NETin ZIP- ja SHA-256-toiminnot.
- Paketin tekeminen: `tools/build-usb-update.ps1`; käyttö: [USB_PAIVITYS.md](USB_PAIVITYS.md).

## Android-sovellus (valinnainen)

| Työkalu | Käytetty versio | Projektin linkki |
| --- | --- | --- |
| JDK | 17 | [OpenJDK](https://openjdk.org/projects/jdk/17/) |
| Gradle | 9.6.0 | [Gradle](https://gradle.org/) |
| Android Gradle Plugin | 9.5.3 | [Androidin käännöstyökalut](https://developer.android.com/build) |
| Android SDK | API 37 | [Android SDK / Studio](https://developer.android.com/studio) |
| Android SDK Build Tools | 37.0.0 | [SDK Build Tools](https://developer.android.com/tools/releases/build-tools) |

Sovellus käyttää Androidin omia rajapintoja ja WebView'ta. Erillisiä sovelluksen
Maven-kirjastoriippuvuuksia ei ole. Asennukseen riittää **Android 13 tai uudempi**;
yllä olevia kehitystyökaluja ei tarvita APK:n asentamiseen.
Käännös ja laitetestien rajaukset: [android/README.md](android/README.md).

## Testit, Web-resurssit ja käsikirjan koostaminen

- [Node.js](https://nodejs.org/): regressiotestit ja `tools/embed-web.cjs`;
  tässä ympäristössä Node.js 24.22.3. Useimmat testit käyttävät vain Node.js:n omia moduuleja.
- C++17-kääntäjä natiivitesteihin; paikallinen vaihtoehto
  [Zig](https://ziglang.org/) **0.15.2**. Tallennustestien lisäriippuvuus
  [cJSON](https://github.com/DaveGamble/cJSON) **1.7.19**.
- [Python](https://www.python.org/), [python-docx](https://github.com/python-openxml/python-docx),
  [ReportLab](https://www.reportlab.com/) ja [pypdf](https://github.com/py-pdf/pypdf)
  käsikirjan koostamiseen. Kuvakaavioiden renderöinti käyttää
  [sharp](https://github.com/lovell/sharp)-kirjastoa. Valmiin PDF:n lukeminen
  ei edellytä näitä työkaluja. Koostusohje ja lähteet: [docs/README.md](docs/README.md).

Kolmansien osapuolten lisenssit säilyvät niiden omissa projekteissa.
Arduino-ESP32 sisältää useita eri lisensseillä julkaistuja osia;
tarkista sen sekä käytettyjen kirjastojen lisenssit ennen omaa edelleenjakelua.
Windowsin jakelupaketin mukana toimitetaan esptoolin lisenssiteksti.
