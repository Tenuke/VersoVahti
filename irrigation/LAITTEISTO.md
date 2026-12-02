# Versovahdin tarvitsemat laitteet

Versovahti ohjaa enintään neljää pumppua ja lukee enintään kahdeksaa
maankosteusanturia. Alla on nykyisen suunnitelman osaluettelo.
Moduulien tarkka malli, virrankulutus, liitinjärjestys ja ohjausyhteensopivuus
varmistetaan ennen kytkentää. Ohjelma ei korvaa pumpun fyysistä turvakatkaisua.

## Ohjelman asentamiseen ja käyttöliittymän kokeilemiseen

| Osa | Määrä | Vaatimus |
| --- | ---: | --- |
| ESP32-S3-kehityskortti | 1 | **N16R8: 16 MB flash ja 8 MB Octal-PSRAM**, esimerkiksi dokumentoitu DevKitC-1-pohjainen kortti. |
| USB-datakaapeli | 1 | Kortin liittimeen sopiva, ei pelkkä latauskaapeli. |
| Windows-tietokone | 1 | Lataamiseen; Arduino IDE lähdekoodista asennettaessa tai esptool valmiin paketin kanssa. |
| Selain ja Wi-Fi-yhteys | 1 | Tietokone tai puhelin; ESP32 voi tehdä oman paikallisen tukiaseman. |

Pelkkä kortti ja USB riittävät ohjelman lataukseen ja sivujen kokeilemiseen.
Anturit ja pumput sallitaan erikseen vasta käyttöönotossa. Android-sovellus
on valinnainen; selaimella voi käyttää laitetta ilman sitä.

## Kastelun mittaus ja ohjaus

| Osa | Määrä täydelle kokoonpanolle | Vaatimus / käyttötarkoitus |
| --- | ---: | --- |
| ADS1115-moduulit | 2 | Neljä analogikanavaa/moduuli, 3.3 V syöttö ja I²C-tasot; osoitteet 0x48 ja 0x49. |
| Analogiset maankosteusanturit | 1–8 | 3.3 V käyttöön sopivat; ulostulo välillä 0–3.3 V. Jokainen kalibroidaan erikseen. |
| Pumppuohjain | 1 nelikanavainen tai vastaava | Erilliset potentiaalivapaat kosketintulot; jatkuva kosketin kiinni = käy, auki = pysähtyy. Varmista käytetyn mallin toiminta. |
| Pumput | 1–4 | Ohjaimeen, virtalähteeseen ja tarvittavaan veden virtaukseen sopivat. |
| Pumppuohjauksen relekanavat | 4 | 3.3 V LOW-aktiiviseen ESP32-ohjaukseen sopivat; **COM–NO ohjaa pumppuohjaimen tuloa**, ei pumpun käyttövirtaa. |
| Anturisyötön relekanava | 1 | 3.3 V LOW-aktiivinen, GPIO6:n open-drain-ohjaukseen sopiva; katkaisee anturien 3.3 V pluslinjan. ADS1115:t pysyvät virrallisina. |
| Vesivarasto, letkut ja liittimet | tarpeen mukaan | Vuotamattomat liitokset ja hallittu veden reitti; huomioi myös mahdollinen lappovirtaus. |
| Virtalähteet ja suojaus | mitoituksen mukaan | Vakaa ESP32-/moduulisyöttö, releiden ja pumppujen vaatimat syötöt, sulakkeet ja käsin käytettävä pumppujen syötön katkaisu. |
| Kotelo, johtimet ja liittimet | tarpeen mukaan | Vesi ja elektroniikka erilleen, vedonpoistot ja huollettavat liitokset. |

Antureita ja pumppuja voi käyttää vähemmän kuin enimmäismäärän.
Salli ohjelmasta vain oikeasti kytketyt kanavat. Relemoduulin oma ylösveto
ei saa nostaa ESP32:n tuloa yli 3.3 V:n; GPIO ei syötä relekelaa.
Mitoita moduulien käyttöjännitteet ja virrat niiden omista tiedoista.

## Täydentävät osat

| Osa | Määrä | Käyttö |
| --- | ---: | --- |
| SHT41-AD1B-moduuli | 1, valinnainen | Huoneilman lämpötila ja kosteus, I²C 0x44, jatkuva 3.3 V syöttö. Ei ohjaa kastelupäätöksiä. |
| Potentiaalivapaa kaksijohtiminen kohoanturi | 1, valinnainen | GPIO15–GND; kosketin kiinni = vettä riittävästi, auki = vähän vettä tai irronnut johto. |
| AP:n ON/OFF-kytkin | 1, valinnainen | GPIO4–GND, pysyvä kytkin; maadoitus pyytää tukiaseman päälle. |
| Hälytyksen mykistyskytkin | 1, valinnainen | GPIO7–GND; kiinni = mykistetty. |
| LED-merkkivalot ja etuvastukset | enintään 4 | AP-kytkimen asento, mykistyksen asento, AP:n todellinen tila ja hälytys. Jokaiselle oma vastus. |
| Aktiivinen 5 V HIGH-trigger -summeri | 1, valinnainen | Nykyinen hälytyssuunnitelma, erillisen releen kosketinpuolella. |
| Summerin relekanava | 1, jos summeri käytössä | GPIO5:n 3.3 V LOW-aktiivinen ohjaus; 5 V pysyy kosketinpuolella. |
| Ylösveto- ja etuvastukset | kytkennän mukaan | Tyypilliset lähtöarvot 10 kohm ylösvetoon ja 1 kohm pienivirtaisen merkkivalon etuvastukseksi; varmista todellisilla osilla. |

Täydessä nykykokoonpanossa tarvitaan **kuusi relekanavaa**: neljä
pumppuohjaimelle, yksi anturisyötölle ja yksi summerille.

## Kytkentä ja käyttöönotto

- [Tarkat GPIO-varaukset ja ohjausnapaisuudet](HARDWARE_IO.md).
- [ADS1115:n kytkentä ja anturien kalibrointi](ADS1115.md).
- [Käsikirja 20 ja kytkentäkuvat](docs/Versovahdin_kasikirja_20.pdf).
- [Vaiheittaiset laitekokeet ja tulosten kirjaaminen](KAYTTOONOTTOTESTIT.md).

ESP32:n GPIO:t eivät siedä 5 V:tä. Käynnistyksen ja resetin aikaiset
reletilat varmistetaan fyysisesti ennen pumppujen käyttöönottoa.
Ohjelmistokäännös tai tietokoneella läpäissyt testi ei osoita kytkennän toimivuutta.
