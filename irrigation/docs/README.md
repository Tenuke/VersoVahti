# Versovahdin dokumentaatio

Nykyisen N16R8-, SHT41- ja historiatoteutuksen vaiheittaiset laitekokeet sekä
täytettävä tulospöytäkirja: [KAYTTOONOTTOTESTIT.md](../KAYTTOONOTTOTESTIT.md).
Historia ja OTA-tilavarauksen selitys: [HISTORY.md](../HISTORY.md).

Uusin käsikirja on [versio 20 PDF](Versovahdin_kasikirja_20.pdf), 24.11.2026.
Laatikkokastelu on sijoitettu aiheiden yhteyteen: käyttöönotto 2.4, tilakortit ja
käsikäyttö 3.1–3.2, historia 4.3, laskentatavat ja painotuksen käyttötarkoitus 5.2,
asetukset 6.2, Serial 6.3, varmuuskopiointi ja palautus 6.6–6.7,
anturiviat 7.3, tekninen toiminta 11.3 ja rajapinta 14.3.
Yhteiskastelu ja laatikkokastelu erotetaan myös yleiskuvauksessa.

Julkaisussa on 69 sivua. Sisällysluettelon 78 otsikkoa, sivunumerot, linkit ja
PDF-kirjanmerkit muodostetaan uuden sivutuksen perusteella.
Kaikki yhdeksän perusosan kuvaa säilyvät. Sivut on renderöity ja tarkistettu.

Koosta PDF projektin juuressa komennolla `python tools/build-manual.py` käyttäen
Codexin mukana toimitettua Python-ajoympäristöä (`python-docx`, `reportlab`, `pypdf`)
ja Windowsin Arial- sekä Consolas-kirjasimia. Muokattavat lähteet ovat version 18
Word-perusosa ja `tools/build-zone-guide.py`-tiedoston hyväksytty `chapters`-sisältö;
uudelleensijoittelu ja täsmennykset ovat koostajassa `tools/build-manual.py`.
Koostaja päivittää sisällysluettelon ja tarkistaa PDF:n tekstin, sivunumerot sekä
kirjanmerkkien kohteet. Sen tarkistustiedot tulevat paikalliseen
`D:/Build/VersoVahti/irrigation/.build-manual-v20/pagination.json`-tiedostoon.

[Aiempi versio 19](Versovahdin_kasikirja_19.pdf) säilyy historiallisena julkaisuna,
jossa laatikko-ohje on erillinen luku 15. Myös [erillinen HTML-ohje](Laatikkokastelun_kayttoohje.html)
ja [tulostettava laatikko-ohje](Laatikkokastelun_kayttoohje.pdf) säilyvät.
Niiden koostaja `tools/build-zone-guide.py` tuottaa version 19 ja päivittää
laitteen selainohjeen; sillä ei koosteta nykyistä yhtenäistä käsikirjaa.

Aiempi muokattava perusosa on [Versovahdin_kasikirja_18.docx](Versovahdin_kasikirja_18.docx),
18.11.2026. Se sisaltaa asennuksen, kayttoonoton, kayton, huollon ja teknisen
viiteosan. Mukana ovat SHT41, historiakayrat ja tallennusasetukset,
USB-paivityspaketti seka pumppuohjaimen kuivat koskettimet.
Kytkennat ovat luvuissa 9–10. Vanhemmat DOCX-versiot sailytetaan erikseen.
Tulostettava PDF: [Versovahdin_kasikirja_18.pdf](Versovahdin_kasikirja_18.pdf).
Versio 18 selkeyttää kytkentöjen yleiskuvaa, kytkimiä ja merkkivaloja, anturien johdotusta ja syöttörelettä, pumppureleitä sekä tilakonetta. Kaaviot ja tarkemmat asennustiedot on jaettu omille sivuilleen; käsikirjassa on 57 sivua. Version 17 hälytysrele- ja summeriohje sekä version 16 hakemistot ja vianetsintä säilyvät.

Kehityksen testitulokset ja testausvelat pidetaan erillisessa tyolistassa.

- Luku 4.1 neuvoo Android-sovelluksen yhdistämisen ja selaimessa tehtävät tiedostotoiminnot.
- Luku 3.4 käsittelee kasteluvesisäiliön pinnankorkeusvahdin käyttöä ja
  luku 9.3 kohoanturin kytkentää ja tarkistusta.
- Luvuissa 6.6–6.7 neuvotaan palautuspisteen ja JSON-varmuuskopion
  tekeminen sekä asetusten palautus.
- Luvussa 7.5 neuvotaan yömykistyksen käyttö ja kellonajan asettaminen.

Versio 8 sailyttaa aiempien versioiden seitseman kuvaa. SVG-lahteet ja niista muodostetut
PNG-kuvat ovat hakemistossa `kytkentakuvat/`:

- `kokonaiskytkenta-v6`: toimintalohkot, I2C-vayla ja erillinen pumppuohjain.
- `pumppuohjain-v6`: yhden kanavan kuivat COM–NO-koskettimet ja ohjauksen tilat.
- `halytysrele-v6`: 5 V HIGH-trigger-summerin COM–NO–NC-kytkenta.
- `sht41-putkisuoja-v6`: anturi liimauksen aikana ulkopuolella ja lopuksi putkessa.

Kuvat tuotetaan komennolla `node tools/render-manual-diagrams.cjs`, kun sharp
on kaytettavissa Node-ymparistossa. DOCX:ssa kaytetaan tarkkoja PNG-versioita;
SVG on muokattava lahde. Kuvissa ovat liitantojen tehtavat, eivat tuntemattoman
moduulin fyysiset pinnipaikat tai pumppuohjaimen keksityt liitintunnukset.
Vanhat kokonaiskytkenta-, halytyslahto- ja pumput-ja-anturisyotto-kuvat
sailyvat aiempien versioiden aineistona; niita ei kayteta nykykytkennan ohjeena.

## Aiemmat dokumentointi ja kuvapaivitykset

18.10.2026 paivitys perustuu aiempaan kasikirjaan. Alkuperainen tiedosto
sailytettiin muuttamattomana aiemmassa dokumentointihakemistossa.
Tassa kopiossa vanhat halytyslahdon varausmaininnat ja asiaan liittyvat
IO-/suoritusjarjestyskuvaukset paivitettiin. Kyseessa ei ole kaikkien muiden
lukujen uusi ohjelmistokatselmus.

## Kuvat ja niiden rajat

Kuvat ovat hakemistossa `kytkentakuvat/`. Ne tehtiin sisaanrakennetulla
image_gen-tyokalulla kayttajan pyynnosta. Lopulliset generointi- ja
korjauskehotteet ovat `kytkentakuvat/generation-prompts.json`-tiedostossa.

- `kokonaiskytkenta.png`: toimintalohkot ja nykyinen pinnijako.
- `kytkimet-ja-ledit.png`: GPIO4/7-kytkimet, asentovalot ja GPIO14-tilavalo.
- `ads1115-ja-anturit.png`: kaksi muunninta, osoitteet ja kahdeksan kanavaa.
- `halytyslahto.png`: ehdollinen 3.3 V LOW-trigger-summerimoduulin kytkenta.
- `pumput-ja-anturisyotto.png`: releohjauksen periaate ja GPIO6:n LOW-aktiivinen anturirele.

Kuvien moduulilohkot eivat esita fyysista liitinjarjestysta. Kaavioiden
tiedot tarkistetaan aina myos kasikirjan taulukoista. Ne eivat ole EDA:ssa
validoituja kaavioita tai fyysisesti testattuja kytkentoja.
Summerin ja relekortin tarkka malli ja tuloaste on varmistettava ennen
kytkentaa. GPIO6 ohjaa nyt anturien syottoreletta.

## Tekniset lahteet

- `../irrigation.ino`, `../alarm_runtime.h`, `../HARDWARE_IO.md`, `../ALARMS.md`.
- [Texas Instruments ADS1115 datasheet Rev. E](https://www.ti.com/lit/ds/symlink/ads1115.pdf).
- [Espressif ESP32-S3-DevKitC-1 v1.1 User Guide](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html).

Kun pinnijako tai komponentti vaihtuu, paivita kasikirja, kuvat ja
HARDWARE_IO.md yhdessa. 29.10.2026 anturireleen ohjelma, ajastukset ja kuvat paivitettiin.

Kolme anturisyottoa kuvaavaa kuvaa paivitettiin 29.10.2026 SVG-lahteista.
SVG on muokattava lahde ja PNG kasikirjan upotuskuva. generation-prompts.json
kuvaa aiempien kuvien historiaa; sen vanhat GPIO6-varaukset eivat ole nykyohje.

Versio 7 tarkentaa historian yllapidon virhetilanteet, asetusluonnokset,
asetusten lukuvirheen kastelulukon, API-tilat ja Serial-kasittelyn rajauksen.
Aiempi versio 6 on sailytetty muuttamattomana.

Versio 8 kuvaa vapaaehtoisen ohjatun käyttöönoton luvussa 2.3 ja etusivun
toiminnan selityksen sekä viimeisimmän kastelujakson päättymisen luvussa 3.1.
Sivuhakemisto ja HTTP-tilatietojen kuvaus on päivitetty. Opasta ei tarvitse
käyttää laitteen käyttöönottoon. Versio 7 on säilytetty muuttamattomana.
