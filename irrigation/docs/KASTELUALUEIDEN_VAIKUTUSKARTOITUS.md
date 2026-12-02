# Kastelualueiden vaikutuskartoitus ja RAM-malli

Vaihe 2, 23.11.2026. Uutta mallia ei vielä kutsuta firmwaresta.

## Nykyiset vastuut ja integraation ehdot

| Kohde | Nykyinen riippuvuus | Tulevan muutoksen ehto |
|---|---|---|
| irrigation.ino, updateSystem | Yhteinen state, globalMoisture, dryReadingCounter, pumpStartTime ja cooldownStartTime | Aluekohtaiset tilat ja ajat eriytetään, yhteistila säilytetään. |
| irrigation.ino, mittaus | readGlobalMoisture yhdistää anturit; mittausvirhe voi pysäyttää koko kastelun | Uusi aluepolku tarvitsee anturikohtaiset tulokset ja yhteisten ADC-vikojen rajauksen; vanhan polun virhesääntö säilyy. |
| Anturisyöttö ja näyttömittaus | Yhteinen rele, tasaantuminen, vahvistusjakso, jälkipito; näyttömittaus ei vahvista kuivuutta | Yhteinen mittausjakso säilyy, vahvistus ja kelpoisuus arvioidaan alueittain. |
| Käsikäyttö, fyysiset kytkimet, säiliövahti | Pumppujen yhteiset ohjausfunktiot ja nykyiset lukitukset | Vanhat komennot ja fyysiset ohjaukset säilytetään; aluepolku ei ohita niitä. |
| alarm_runtime.h | Anturikohtaiset read-failed/out-of-range-bitit ja nykyinen kuittaus | Varatoiminnan ja toipumisen esitys sovitetaan nykyisiin hälytyksiin. |
| history_runtime.h | Anturit ja pumppubittikartta, yhteinen kosteus; tapahtuman syy käyttää yhteistä ajastinta, tilaa ja tavoitetta | Alueen päättymissyy tarvitaan luotettavasti; vanhaa binäärimuotoa ja CRC:tä ei muuteta sivuvaikutuksena. |
| web_api.h | Yhteinen kastelun syy, kuivuuslaskuri, jälkitauko ja pumpuille yhteinen kulunut aika | Lisää aluekohtainen tila säilyttäen vanhojen kenttien merkitys; komennot yhteiseen validointiin. |
| config_backup.h / config_restore.h | JSON-versio 1 ja tarkka kenttämäärä, yhteiset kasteluasetukset | Suunnittele versionhallinta, vanhojen varmuuskopioiden oletukset ja palautuksen atomisuus ennen integraatiota. |
| irrigation.ino, save/load | Nykyiset NVS-avaimet th/tg/cool jne., configLoadFailed-kastelulukko | Älä nimeä uudelleen tai muuta merkityksiä; uusi aluedata tarvitsee oman suunnitellun tallennusmenettelyn. |
| web/ | Laitteen tilakuva ja nykyiset yhteiset lomakkeet | Aluevalinnat ja pysäytysvahvistukset toteutetaan vasta rajapinnan jälkeen. |
| Android MainActivity.java | Nykyinen Android-kuori käyttää laitteen Web-sivuja | Tarkista päivitetty Web-käyttö myös Androidissa; erillistä natiivia aluelaskentaa ei tarvita. |

## Uusi eristetty malli

`zone_settings.h` sisältää kiinteän neljän paikan RAM-rakenteen. Alueella on
käyttövalinta, nimi (enintään 32 UTF-8-tavua), pumppu, 1–2 anturia, laskentatapa,
painotus, kosteusrajat, jälkitauko sekunteina ja anturivian toimintatapa.
Käyttövalinta ei ole pumpun tai anturin fyysinen käyttölupa.
Nimen UTF-8-kelpoisuus tarkistetaan tulevassa tuonti-/komentorajapinnassa;
RAM-validointi tarkistaa pituusrajan sisällä päättyvän, epätyhjän nimen.

- `initializeZoneSettings` on eksplisiittinen kertaluonteinen alustaja.
  Parametreina ovat aktiivisten alueiden määrä ja nykyiset yhteiset rajat sekä
  jälkitauko sekunteina. Ei NVS-lukua tai vanhojen asetusten hiljaista korjausta.
- Alustus valitsee aina yhteistilan ja jakaa pumput 0–3 sekä anturit 0/1–6/7.
  Alueiden lukumäärä 1–4; virheellinen syöte jättää kohderakenteen ennalleen.
- `validZoneConfig` tarkistaa myös käytöstä poistetun alueen paikalliset arvot.
  Yhden anturin määrityksessä toinen paikka on -1; sillä ei ohiteta vikatilannetta.
- `validZoneSettings` estää laitevarausten päällekkäisyydet aktiivisten alueiden
  välillä. Ei-aktiivinen määritys ei varaa laitteita, mutta aktivointi tarkistetaan.
  Laatikkotila vaatii vähintään yhden aktiivisen alueen; yhteistila ei vaadi sitä.
- Kosteusrajat 0–100 %, käynnistysraja alle tavoitteen. Jälkitauko 1–86400 s
  vastaa nykyisiä rajoja. Pumppujen turvarajaa ei kopioida alueasetuksiin.
- Malli ei sisällä laiteohjausta, mittausten kelpoisuuspäätöksiä, turva-ajastimia
  tai pysyvää levymuotoa. Rakenteita ei saa tallentaa raakamuistina.
  Laskentatunnukset ovat erillään vanhoista yhteistilan tunnuksista.

## Tarkistukset ja seuraava vaihe

PASS: 197 host-tarkistusta tuotannon funktiorunkojen rajatulla JS-käännöksellä:
1–4 aluetta, yhden anturin valinta, kaikki laskenta-/vikatilat, muokattu jako,
raja-arvot, päällekkäisyydet, virheellinen alustus ja validoinnin muuttumattomuus.
PASS: mallin erillinen ESP32-S3-objektikäännös (C++11, -Wall -Wextra -Werror,
paikallinen xtensa-esp32s3-elf-g++ 2511). Lisäksi aiemman kosteusmoduulin
regressiot, nykyisen logiikan 210 host-tapausta, anturireleen regressiot ja
28 mockattua fyysisten hallintakytkinten tarkistusta läpäistiin.
Natiivia host-C++-suoritusta, koko firmwaren käännöstä ja laitekokeita ei tehty.

Seuraava vaihe: nosta Sol Korkealle ennen asetusten versionhallinnan,
virheenkestävän tallennuksen, palautuspisteiden ja JSON-yhteensopivuuden toteutusta.
Vaihe 2 valmistuu tähän; mallia ei vielä kytketä nykyiseen ohjaussilmukkaan.
