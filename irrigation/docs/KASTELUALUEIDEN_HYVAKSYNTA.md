# Kastelualueiden ohjelmallinen hyväksyntä

24.11.2026. Vaihe 6 on toteutettu ja vaiheen 7 ohjelmallinen varmennus
läpäisty. PerZone voidaan nyt valita Webistä tai Serialista. Uusi/asetuksiltaan
vanha laite aloittaa edelleen Shared-tilasta, eikä aluevalinta salli pumppuja
tai antureita automaattisesti. Fyysinen käyttöönotto ei sisälly tähän hyväksyntään.

## Toteutettu kokonaisuus

- 1–4 laatikkoa, oma pumppu ja 1–2 anturia; oletusjako 0+0/1, 1+2/3 jne.
- Keskiarvo, kuivin, märin ja säädettävä painotettu keskiarvo. Sama sääntö
  aloitukseen ja tavoitteen saavuttamiseen. Yksi määritetty anturi käyttää arvoaan.
- Omat rajat, kuivuusvahvistukset, jälkitauot ja käyntibudjetit. Yhteinen
  mittausväli, anturisyöttö ja enimmäiskäyntiajan asetus säilyvät.
- Anturivian oletusesto ja erikseen valittava ehjän anturin varatoiminta,
  mittausmoduulin esto, kolmen hyvän automaattikierroksen toipuminen.
- Atomisesti vahvistettava asetusehdotus, vaikutusalueen pysäytys ennen
  tallennusta, kanava-/lähtötila-/tuoreustarkistukset ja jälkitaukojen siirto.
- Laatikon oma käsikäyttö muiden alueiden rinnalla. Vanhat yhteisen MANUAL-
  jakson komennot, turva-aika ja kaikkien pysäytys säilyvät.
- Aluekohtaiset Web-tilat, yhteinen asetuslomake ja ohjattu käyttöönotto,
  Android-kuoren samat sivut, tunnistettavat historiatapahtumat ja CSV-lisäkentät.
- Vain JSON-v2-varmuuskopio/palautuspiste. Vanhojen NVS-avainten ja historian
  binäärirakenteen/CRC:n merkitys säilyy. Historian aluetyypit ovat lisätyyppejä.

## Lähdekatselmoinnin kohteet ja korjaukset

Katselmointi kohdistui GPIO-pysäytyksen ja NVS-kirjoituksen järjestykseen,
neljän pumpun erillisiin aikabudjetteihin, anturivikojen rajaukseen,
näyttömittauksen ja automaattikehyksen erottamiseen, vahvistusten uudelleenkäyttöön,
vanhoihin käsikomentoihin, palautuksen käynnistyspolkuun sekä historian tulkintaan.

Tässä työssä korjattiin myös kohdetilan pidempi jälkitauko molemmissa
suunnissa ja siirretyn tauon myöhempi pidennys. Lyhennys ei poista voimassa
olevaa vähimmäistaukoa. Jo siirretyn pidemmän tauon säilytys voi tehdä
odotuksesta nykyistä asetusarvoa pidemmän. Kellolaskurin kierto ja yläraja testattu.

Vanha karsittu yhteiskeskiarvo ei enää rajoita valitun PerZone-tilan
anturimäärää. Shared-kohteen kolme anturia tarkistetaan ennen pysäytystä.
Käynnistyksen lykätty yhteisasetuksen säilytys ei saa korvata palautettua arvoa.

Selainohjeen uusi taulukko korjattiin puhelinleveyteen. System-testin
mock-kytkinten tarkistukset tehtiin deterministisellä poll-kutsulla; ensimmäisen
ajon ajallista odotushäiriötä ei tulkittu laite- tai verkkoviaksi.

## Host- ja natiiviregressiot

| Tarkistus | Tulos |
|---|---|
| Nykylogiikan host-regressio | PASS, 217 tapausta |
| Kosteusaritmetiikka / aluemalli, tuotannon rajattu JS-käännös | PASS, 3 173 001 / 197 tarkistusta |
| Web Auth/Host/Origin/CSRF ja komentopolut | PASS, 122 tarkistusta |
| Tilatiedot / hälytykset / fyysisten kytkinten mock | PASS, 28 / 27 / 28 |
| Wi-Fi-tilakone | PASS, 79 |
| Anturisyöttö, koho, SHT41, yömykistys, historian huolto ja säilytys | PASS |
| Osiojako ja 14 Web-lähteen generoidut resurssit | PASS |
| Aluetilakone / asetusmuutoskoordinaattori, oikea C++ | PASS, 73 / 87 |
| Todelliset firmwarefunktiot, simuloitu ADC/GPIO/NVS/kello | PASS, 128 |
| Alueiden Web-tilakuva ja komennot / Serial | PASS, 131 / 83 |
| Aluehistorian lähtömuutokset ja tietueet | PASS, 33 |
| Alueiden tallennus / JSON-bootstrap / varmuuskopio-palautus | PASS, 937 / 206 / 61 |
| Alkuperäinen natiivi tallennustransaktio ja tarkistettu NVS-lukija | PASS |

Natiivit käyttävät Zig 0.15.2:n C++17-kääntäjää ja JSON-kokeissa oikeaa
cJSON 1.7.19:ää. ADC, GPIO, NVS, kellot ja verkkorajapinnan ympäristö ovat
testisovittimia. Testit eivät emuloi ESP32:n FreeRTOS-ajoitusta tai flashin
fyysisiä keskeytyksiä. Toistuvasti ajettuja apufikstuurin tarkistuksia ei lasketa
uusiksi riippumattomiksi testeiksi.

## Selain ja Android

Kaikki seuraavat selainajot PASS puhelin-, tabletti- ja työpöytäkoossa
(390, 768 ja 1440 px), paikallista testipalvelinta vasten:

| Ajo | Tulos |
|---|---|
| Vanha tila/pumppu-UI | 66 tarkistusta |
| Järjestelmä ja käyttöohje | 87 |
| Hälytykset | 48 |
| Vanhojen anturi-/asetuslomakkeiden toiminnot | 81 |
| Vapaaehtoinen käyttöönotto | 49 |
| Uudet aluelomakkeet ja käsikäyttö | 58 |
| Aluehistoria ja CSV | 12 |
| Uuden ohjeen sisältö, taulukot ja julkaistut tiedostot | 12 |
| Alkuperäiset historian käyrät, asetukset, tallennus ja CSV | PASS |

Mukana peruutus, vanhentunut ehdotus, muualta muuttunut asetus, kadonnut
mutta palvelimella toteutunut tallennusvastaus, varatoiminta, vanhat käyttöluvat,
yhteyskatkon käynnistysesto sekä HTML-/CSV-tekstin turvallinen esitys.

Android assembleDebug --offline --no-daemon PASS paikallisella JDK 17 /
Gradle 8.13 / SDK 36 -ympäristöllä. SDK XML -versioero tuotti varoituksen,
mutta käännös onnistui. Työkaluketjua ei päivitetty. Puhelin-/WebView-kokeita ei tehty.

## Firmware ja ohje

Koko ESP32-S3 N16R8 -käännös PASS: esp32 3.3.12, ADS1X15 0.6.2, Bounce2 2.71.
FQBN esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi ja ohjelmaosio 3 MiB.

- Ohjelma 1 167 435 tavua, 37 % ohjelmaosiosta.
- Staattinen RAM 76 676 tavua, 23 %; paikallisille muuttujille 251 004 tavua.
- Kaikki 34 firmwarelähdettä (root-headerit, sketch ja osiotaulu) vastasivat lopullista
  käännettyä lähdekoostetta SHA-256-vertailussa. Paikallinen tarkisteluettelo
  .build-zone-final/verified-sources.json.
- Binääri .build-zone-final/out/irrigation.ino.bin, SHA-256:
  A0E6DE6B262C14E0FFBA2216EDFF2A4BBEDFBC125B40AE3C642EA66121395750.

[Käsikirja 19 PDF](Versovahdin_kasikirja_19.pdf) sisältää 63 sivua. Uusi
luku 15 alkaa sivulta 58. Uusi kansi ja kaikki kuusi uutta sivua renderöitiin
Popplerilla ja tarkistettiin kuvina. Perusosan 56 sisältösivun PDF-sisältövirrat
säilyivät muuttumattomina. Sama ohjeteksti on selaimessa ja erillisessä HTML/PDF-
luvussa. Painotuksen tarkoitus ja 70/30-juuristo/reuna-esimerkki on selitetty.
Version 18 Word-perusosa säilytettiin; version 19 ajantasainen kokonaisuus on PDF.

## Oikea laite ja fyysinen käyttöönotto

| Tarkistus | Tila |
|---|---|
| Firmware ladattu ESP32:lle | Ei tehty |
| Oikeat ADS1115-, kosteus- ja SHT41-anturit | Ei tehty |
| Releet, pumpun ohjain ja oikeat pumput/vesi | Ei tehty |
| Sähkökatko NVS-/historiakirjoituksen aikana ja fyysinen pysäytysviive | Ei tehty |
| Android-puhelin / WebView ja todellinen Wi-Fi | Ei tehty |

Tarkka jatkolista on [käyttöönoton pöytäkirjassa](../KAYTTOONOTTOTESTIT.md).
Ohjelmallinen hyväksyntä ei kuittaa näitä rivejä. GPIO-varauksia, napaisuutta,
pumpun turvarajoja tai osiotaulua ei muutettu. Työ ei flashannut laitetta,
käynnistänyt pumppuja tai muuttanut oikean laitteen tallennuksia.
