# Versovahti

Versovahti on ESP32-S3-pohjainen kastelujärjestelmä, joka ohjaa neljää
pumppua ja lukee enintään kahdeksaa kosteusanturia kahdelta ADS1115-muuntimelta.
Laitetta käytetään paikallisella verkkokäyttöliittymällä tai USB-sarjaportin kautta.

## Dokumentaatio

- [Julkinen jakelurepo, lähdekoodit ja ladattavat käännökset](https://github.com/Tenuke/VersoVahti)
- [Tarvittavat kirjastot ja työkalut linkkeineen](KIRJASTOT.md)
- [Tarvittava laitteisto ja osaluettelo](LAITTEISTO.md)

- [Android-sovelluksen kehitysversio](android/README.md)

- [Käyttö ja tekninen käsikirja 20, yhteis- ja laatikkokastelu](docs/Versovahdin_kasikirja_20.pdf)
- [Laatikkokastelun käyttöohje selaimessa](docs/Laatikkokastelun_kayttoohje.html)
- [Kytkentäkuvat ja dokumentaation tausta](docs/README.md)
- [GPIO-varaukset](HARDWARE_IO.md)
- [Anturien käyttöönotto](ADS1115.md)
- [Hälytykset](ALARMS.md)
- [HTTP API](WEB_API.md)
- [Historia, kuvaajat ja tallennus](HISTORY.md)
- [Vaiheittaiset laitekokeet ja tulospöytäkirja](KAYTTOONOTTOTESTIT.md)
- [USB-päivityspaketti Windowsille](USB_PAIVITYS.md)
- [ESP32:n ensiasennus vaiheittain Windowsissa](ESP32_ASENNUS.md)
- [Kehitysmuistio](KEHITYSMUISTIO.md)
- [Koodikatselmoinnin toimeksianto agentille](KOODIKATSELMOINNIN_OHJE.md)

## Kohdekortti

Oletettu kortti on ESP32-S3 N16R8: 16 MiB flash ja 8 MiB Octal-PSRAM.
Projektin `partitions.csv` käyttää 16 MiB osiojakoa. Arduino-asetukset:
Flash Size **16 MB** ja PSRAM **OPI PSRAM**. Käyttöönotto ja vanhasta
osiojaosta siirtyminen: [HISTORY.md](HISTORY.md).

## Kehitys

Paikalliset työkalut: `D:\DevTools\VersoVahti`. Käännös- ja testitulokset:
`D:\Build\VersoVahti\irrigation`. Molemmat ovat Google Driven synkronoiman
lähdepuun ulkopuolella. Asetukset: `tools/project-paths.json`; ympäristömuuttujat
`VERSOVAHTI_TOOLS_ROOT` ja `VERSOVAHTI_BUILD_ROOT` ohittavat oletukset.
Linuxissa ja macOS:ssa oletukset ovat `~/.local/share/versovahti/tools` ja
järjestelmän väliaikaishakemiston `versovahti/irrigation`.

```powershell
. ./tools/Set-DevEnvironment.ps1
./tools/build-firmware.ps1
./tools/build-android.ps1 -Offline
```

Firmware syntyy tulosjuuren `.build-firmware`-kansioon, APK tiedostoon
`android/app/build/outputs/apk/debug/app-debug.apk` tulosjuuren alla.
Android-skripti ohjaa myös projektivälimuistin tulosjuureen. Vanhat
`.build*`-kansiot säilyvät tulosjuuressa alkuperäisillä nimillään.

Arduino-ohjelman tiedosto on `irrigation.ino`. Sen nimi vastaa projektikansion
nimeä Arduino-työkalujen edellyttämällä tavalla.
Käännöksessä käytetyt riippuvuudet: Espressifin **esp32 3.3.12** -korttipaketti,
Rob Tillaartin **ADS1X15 0.6.2** ja Thomas Ouellet Fredericksin **Bounce2 2.71**.
SHT41-ajuri sisältyy projektiin eikä tarvitse erillistä anturikirjastoa.
N16R8-käännöksen komento ja osiojaon ohje ovat [HISTORY.md](HISTORY.md)-tiedostossa.
Verkkokäyttöliittymän lähteet ovat `web/`-hakemistossa. Muutosten jälkeen
päivitä firmwareen sisällytettävät resurssit:

```sh
node tools/embed-web.cjs
```

## Nimenmuutos

Projektin nimi on 29.10.2026 alkaen Versovahti. Tukiaseman oletusnimi on
`Versovahti` (aiemmin `ESP32-Kastelu`). Jo tallennettu tukiaseman nimi säilyy
ohjelmapäivityksessä; sen voi vaihtaa verkkokäyttöliittymästä tai komennolla
`ap set ssid Versovahti`.
Oletuskirjautuminen `kastelu` / `kastelu2` ja tukiaseman oletussalasana
`kastelu2` säilyvät ennallaan.

## Anturien releohjaus 29.10.2026

- GPIO6 ohjaa valmista 3.3 V LOW-aktiivista relemoduulia open-drain-tilassa.
  LOW = rele vetaa, HIGH = ohjaus vapautettu ja rele pois.
- Anturien 3.3 V syotto -> COM; NO -> kaikkien anturien VCC.
  NC jaa kayttamatta. Anturien GND pysyy yhteisena ADS1115:n kanssa.
  ADS1115-moduuleilla on jatkuva 3.3 V syotto. GPIO ei syota relekelaa.
- Relemoduulin IN-tulon tulee sopia 3.3 V sink-ohjaukseen. Moduulin oma
  ylosveto ei saa nostaa GPIO6:tta yli 3.3 V:n. Kayta tarvittaessa sopivaa
  valmista sovitinmoduulia. Relekelan syotto valitaan moduulin mukaan.
- HIGH esiasetetaan ennen OUTPUT_OPEN_DRAIN | PULLUP -alustusta.
  Varmista ulkoisella 3.3 V ylosvedolla ja moduulin valinnalla, etta rele
  ei veda bootissa/resetissa; ohjelma ei hallitse pinnia ennen setupia.
- Levon oletus on 10800 s (3 h), sallittu 900-86400 s (15 min-24 h).
  Vanha tata lyhyempi tallennettu vali korvataan RAMissa 3 h oletuksella;
  `save` tai asetuksen tallennus vie uuden arvon NVS:aan.
- Kaynnistyksen ensimmainen automaattitarkistus tehdaan heti, jos antureita
  on sallittu. Rele kytkeytyy kerran koko mittausjaksolle. Virran kytkemisen
  jalkeen odotetaan 1000 ms loopia pysayttamatta. Arvo on alustava:
  mittaa tasaantuminen oikeilla antureilla ja tarkista kalibrointi.
- Kolme kuivaa automaattikierrosta vahvistetaan saman jakson aikana 1 s
  valein. Maraksi palautuva tai virheellinen tulos katkaisee vahvistuksen.
- Auto- ja kasikastelussa syotto pysyy paalla, kun antureita on sallittu.
  Automaattikastelun kosteutta mitataan 1 s valein; pumpun turva-aika
  tarkistetaan jokaisella loop-kierroksella ja ADC-naytteiden valilla.
- Mittausten/kastelun jalkeen syotto katkeaa 15 s jalkipidon paatyttya.
  Lahekkain tulevat mittaukset jakavat taman virrankytkennan.
- Webin Mittaa nyt ja Serialin `sensors`/`sensors refresh` jonottavat
  mittauksen. Nayttomittauksia tehdaan enintaan 10 s valein. `sensors`
  tulostaa tulokset myohemmin; `sensors cached` ei kayta reletta.
- Mittaustulosten luku API:sta ei tee uusia mittauksia. Pyydetty mittaus
  ei vahvista kuivuutta; onnistunut automaattikierros palvelee myos pyynnon.
- Tarkista takasyotto OUT-johtojen kautta anturien ollessa virrattomia.
  Katkaisua ei saa tulkita anturivian havaitsemiseksi: viimeinen lukema on
  valimuistissa aikaleimoineen, eika virratonta anturia mitata.

SHT41-anturi nayttaa etusivulla asunnon lampotilan ja ilmankosteuden.
Kytkenta, ajastus ja virhetilat: [laitteistodokumentaatio](HARDWARE_IO.md#sht41-huoneilman-mittaus).

- [Historian käyttöönotto, asetukset ja rajat](HISTORY.md)

## Katselmoinnin korjausten testaus

Nopeat regressiot: `node tests/refactor-regression.cjs` ja
`node tests/history-maintenance-regression.cjs`. Historian selaintesti on
`node tests/history-web-regression.cjs`.

Natiivikoe `node tests/native-storage-regression.cjs` kääntää tuotannon
`history_storage.h`- ja `config_reader.h`-toteutukset testiadaptereilla.
Se vaatii C++17-kääntäjän: aseta `CXX` kääntäjän suoritettavan tiedoston
poluksi tai `ZIG` Zig-ohjelman poluksi. Oletuskomento on `c++`.
Kääntäjä tarvitaan vain testiin, eikä firmwareen lisätä riippuvuutta.
Tulokset syntyvät tulosjuuren `.build-native`-hakemistoon. Windowsissa siirretty
Zig löytyy automaattisesti, ellei `CXX`- tai `ZIG`-asetusta ole annettu.
Kaikkien `tests/*-regression.cjs`-testien ajossa sama kääntäjäasetus tarvitaan.

Testi simuloi avaus-, lyhyen kirjoituksen, flush-, sync-, close-, rename-
ja poistovirheet sekä puuttuvat ja virheellisesti luettavat NVS-avaimet.
Se ei emuloi ESP32-flashia tai FreeRTOSia. Fyysiset kokeet ovat edelleen
`KAYTTOONOTTOTESTIT.md`:ssä.
