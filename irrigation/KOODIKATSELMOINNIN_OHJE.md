# Versovahdin koodikatselmoinnin toimeksianto

Päivitetty 1.11.2026. Tämä ohje antaa koodin tarkastavalle agentille projektin
taustan, tarkastuksen tavoitteet, sovitut toiminnalliset rajat ja varmennustavat.
Lue se yhdessä nykyisen lähdekoodin kanssa. Käyttäjän myöhemmät päätökset
ovat tämän tilannekuvan edellä.

## Tavoite ja työn lopputulos

Tee koko projektin perusteellinen koodikatselmointi. Arvioi toiminnan
oikeellisuus, virhetilanteet, rinnakkaisuus, ylläpidettävyys ja testien
todistusvoima. Selvitä, missä refaktorointi tuottaisi konkreettista hyötyä.
Edellinen yhtenäisyystarkistus ei ollut koko arkkitehtuurin eikä kaikkien
suorituspolkujen tarkastus.

Tämän toimeksiannon ensisijainen tulos on perusteltu katselmointiraportti ja
priorisoitu muutosehdotus. Pelkkä tämän tiedoston lukeminen ei valtuuta
laajaan uudelleenkirjoitukseen, toiminnallisten päätösten vaihtamiseen tai
laitteen flashaamiseen. Jos käyttäjä pyytää myös korjausten toteuttamista,
tee ne pieninä, erikseen varmennettavina kokonaisuuksina. Älä muuta ulkoista
toimintaa huomaamatta rakenteellisen siivouksen yhteydessä.

Raportoi jokaisesta merkittävästä löydöksestä:

- Vakavuus, tiedosto ja tarkka kohta nykyisessä versiossa.
- Konkreettinen laukaisuehto, suorituspolku ja vaikutus käyttäjälle.
- Onko kyse todistetusta viasta, perustellusta riskistä vai ylläpidettävyydestä.
- Pienin järkevä korjaus, sen yhteensopivuusvaikutukset ja varmennustapa.

Erota bugikorjaukset, hyödyllinen refaktorointi ja valinnainen jatkokehitys.
Älä nimeä tiedostojen siirtelyä parannukseksi ilman osoitettua hyötyä.
Älä lupaa täydellistä virheettömyyttä testien läpäisyn perusteella.

## Työjärjestys kevyeltä asetukselta syvätarkastukseen

Käyttäjä haluaa tehdä katselmoinnin kahdessa vaiheessa. Tässä Light tarkoittaa
käyttäjän valitsemaa kevyempää asetusta; älä oleta käyttöliittymän nimikkeestä
tarkkaa mallia tai päättelytasoa. Suurempi päättelytaso on apu tarkasteluun,
ei todiste löydöksen oikeellisuudesta.

### Vaihe 1 Yleiskatselmointi kevyellä asetuksella

1. Lue tämä ohje ja kartoita lähdekoodi, riippuvuudet sekä pääasialliset
   suorituspolut. Kirjaa tarkastettu commit ja työpuun mahdolliset muutokset.
2. Tarkista koodin luettavuus, pitkät funktiot, toisto, vastuunjako,
   dokumentaation ristiriidat, ilmeiset validointi- ja virheenkäsittelypuutteet.
3. Tutustu testeihin ja aja tarkoituksenmukainen lähtötason testikierros.
   Erota testin todistama asia sen ulkopuolelle jäävistä oletuksista.
4. Kartoita myös kriittisten osien toteutus ja epäilyttävät kohdat, mutta jätä
   niiden lopullinen arvio seuraavaan vaiheeseen. Älä merkitse rinnakkaisuutta
   tai pysäytysvasteita hyväksytyiksi pelkän yleiskatselmoinnin perusteella.
5. Tallenna alustavat havainnot tiedostoon `docs/KOODIKATSELMOINTI.md`.
   Tee siihen erillinen jatkolista: tarkat tiedostot/funktiot, epäilty
   suorituspolku, avoin kysymys ja tarvittava varmennus. Älä tee vielä
   refaktorointia tai toiminnallisia korjauksia tämän katselmointivaiheen aikana.

Päätä vaihe käyttäjälle annettavaan väliraporttiin: tärkeimmät löydökset,
ajetut testit ja niiden tulokset sekä seuraavan vaiheen konkreettiset tehtävät.
Pyydä käyttäjää nostamaan Astran päättelytaso korkeaksi ja ilmoittamaan, kun
asetus on vaihdettu. Esimerkiksi:

> Ensimmäinen katselmointivaihe on valmis ja havainnot on tallennettu.
> Nosta nyt Astran päättelytaso korkeaksi (High tai käyttöliittymän vastaava
> asetus) ja vastaa ”tehot nostettu, jatka”. Seuraavaksi tarkastan historian
> rinnakkaisuuden, tallennuksen virhetilanteet ja pumppujen pysäytyspolut.

Pysähdy tähän vaiheiden välissä. Älä väitä vaihtaneesi asetusta itse tai
tietäväsi käyttöliittymän valintaa, jos sitä ei ole luotettavasti saatavilla.
Jatka vaiheen 2 työtä käyttäjän vahvistuksen jälkeen. Jos käyttäjä kertoo jo
alussa korkean asetuksen olevan käytössä, välipysähdystä ei tarvita: tee silti
molemmat vaiheet ja kirjaa niiden tulokset. Käyttäjän myöhempi ohje käyttää
koko katselmointiin kevyttä asetusta ohittaa tämän välipysähdyksen; kirjaa
tällöin arvioinnin epävarmuudet ilman perusteetonta hyväksyntää.

### Vaihe 2 Kriittisten osien syvätarkastus ja lopullinen arvio

1. Lue väliraportti ja tarkista, onko koodi muuttunut. Hyödynnä aiemmat
   tulokset; älä aloita samaa yleiskatselmointia uudestaan.
2. Tarkasta pääohjelman ja historiatyön yhteinen tila: lukitukset, atomisuus,
   tietueiden elinkaari, puskureiden ylikirjoitus ja ylläpitotoimintojen kilpailut.
3. Seuraa pumpun pysäytys- ja aikarajapolut myös ADC/I²C-, Serial-, NVS-,
   verkko- ja flash-operaatioiden sekä virhetilanteiden yhteydessä.
4. Tarkasta historian palautuminen, osittaiset kirjoitukset, tiedostojen kierto,
   muistin loppuminen, kellon muutokset sekä päivityksen yhteensopivuus.
5. Varmenna tai kumoa vaiheen 1 löydökset. Lisää tarpeelliset kohdennetut
   kokeet, mutta säilytä laitekoetta vaativat kysymykset avoimina.
6. Viimeistele raportti ja priorisoitu refaktorointiehdotus tämän tiedoston
   raportointiohjeen mukaan. Kerro käyttäjälle myös kumotut epäilyt ja perustelut.

Korkeampi asetus ei itsessään valtuuta toteutusmuutoksiin. Varsinaiset
korjaukset ja refaktorointi tehdään käyttäjän toteutustoimeksiannon perusteella.

## Nykytilanne ja aineiston lukujärjestys

Ohjetta laadittaessa viimeisin ohjelmistocommit on `1896617`
(`Align history behavior and operating instructions`), haarassa `main`.
Etärepo on `https://github.com/Tenuke/irrigation-system.git`.
Tarkista aina aloittaessa todellinen HEAD, Git-tila ja mahdolliset
`AGENTS.md`-ohjeet. Säilytä käyttäjän keskeneräiset muutokset.

1. `README.md`, `HARDWARE_IO.md`, `ALARMS.md` ja `ADS1115.md`.
2. `irrigation.ino`, erityisesti setup/loop, tilakone, mittaus ja komentopolut.
3. `room_sensor.h`, `history_runtime.h`, `history_web.h`, `partitions.csv`.
4. `network_settings.h`, `network_runtime.h`, `web_security.h`, `web_api.h`.
5. `web/`, `tools/embed-web.cjs`, `tools/preview-web.cjs` ja `tests/`.
6. `HISTORY.md`, `WEB_API.md`, `USB_PAIVITYS.md` ja USB-päivitysskriptit.
7. `KEHITYSMUISTIO.md` ja `KAYTTOONOTTOTESTIT.md`.
8. Tarvittaessa `docs/Versovahdin_kasikirja_6.docx` ja `docs/README.md`.

Kehitysmuistio sisältää myös historiallisia suunnitelmia. Samoin
`docs/HISTORIASUUNNITELMA.md` on alkuperäinen suunnittelupohja;
nykytoteutuksen rajat kuvataan `HISTORY.md`:ssä. Älä tulkitse kaikkia vanhoja
ehdotuksia toteutettaviksi vaatimuksiksi. Koodin ja ohjeen ristiriita on
selvitettävä sovittujen päätösten avulla, ei olettamalla kumpaakaan oikeaksi.

`irrigation.ino` alkaa käyttäjän henkilökohtaisilla muistiinpanoilla. Ne on
erikseen merkitty historiallisiksi muistiinpanoiksi, ei agentin ohjeiksi.
Säilytä ne; älä päättele niistä nykyistä korttia, kytkentää tai ostoslistaa.

## Sovittu laitteisto ja toimintaperiaatteet

Laite tulee käyttäjän ystävän Arskan kotiin. Laitteisto ei ole vielä koottu;
rakentamiseen ja käytännön kokeisiin voi kulua kuukausia. Pumppuohjaimen
tarkan mallin käyttäjä selvittää Arskan kanssa.

| Kohde | Sovittu toteutus |
| --- | --- |
| Ohjain | Oletettu ESP32-S3 N16R8, 16 MiB flash ja 8 MiB OPI-PSRAM |
| Pumput 0–3 | GPIO10–13, oletuksena LOW = päälle; tavallinen lähtö, ei open-drain |
| Pumppureleet | Kuivat COM–NO-koskettimet erillisen pumppuohjaimen tuloihin; eivät kytke moottorivirtaa |
| Pumppuohjaimen tavoitetila | Kosketin kiinni = käy, auki = pysähtyy; mallin liittimet ja DIP-asetus avoimia |
| Maankosteusanturit | Enintään kahdeksan, kaksi ADS1115-muunninta osoitteissa 0x48 ja 0x49 |
| Anturirele | GPIO6, LOW-aktiivinen open-drain; COM–NO katkaisee anturien +3,3 V:n |
| Jatkuvat syötöt | ADS1115:t ja SHT41 saavat jatkuvan 3,3 V:n; anturien maat pysyvät yhteisinä |
| I²C | GPIO8 SDA, GPIO9 SCL; ylösvetojen taso 3,3 V |
| Huoneilma | SHT41 osoitteessa 0x44; lämpötila ja RH ovat lisätietoa, eivät kastelun tai hälytyslähdön ohjausperuste |
| Hälytyslähtö | GPIO5, LOW-aktiivinen open-drain, erillinen LED etuvastuksineen sekä relemoduulin IN |
| Summeri | 5 V HIGH-trigger; jatkuva VCC/GND, SIG → releen COM, NO → +5 V, NC → GND |
| Kytkimet | GPIO4 AP-pyyntö, GPIO7 hälytyslähdön mykistys; suljettu kytkin yhdistää maahan |
| AP-tilavalo | GPIO14; kertoo toteutuneesta tukiasematilasta |

Relekanavia tarvitaan kuusi. Relemoduulin tulojen on sovittava ESP32:n
3,3 V ohjaukseen; GPIO:ihin ei saa tulla 5 V:ta. GPIO ei syötä relekelaa.
Optoerotuksen ja kelasyötön tarkka kytkentä riippuu ostetusta moduulista.
Älä keksi puuttuvia moduulikohtaisia tietoja tai oleta kelasyötön katkaisun
yksin varmasti pysäyttävän tuntematonta pumppuohjainta.

Pumpuille ja antureille ehdotettujen huoltokytkinten toteutus on avoin.
Ohjelmallista huoltotilan tunnistusta ei ole sovittu valmiiksi toteutetuksi.
Fyysinen huolto tehdään virrat katkaistuina, myös erillisistä syötöistä.
Mittauksissa, jotka vaativat ohjaimen päälle, pumppujen käyttöluvat poistetaan.

## Käyttäytyminen joka pitää säilyttää

- Pumput ja maankosteusanturit ovat ensikäynnistyksessä ja tehdasresetin
  jälkeen käyttöluviltaan pois. Aiemmat käyttövalinnat säilyvät päivityksessä.
- Levon automaattimittausväli on oletuksena 3 h, sallittu 15 min–24 h.
  Vanha alle 15 minuutin asetus korvataan RAMissa 3 h oletuksella.
  Ensimmäinen automaattitarkistus tehdään käynnistyksen jälkeen heti,
  jos maankosteusantureita on sallittu.
- Anturireleen jälkeen odotetaan 1 s tasaantuminen. Kolme kuivaa havaintoa
  vahvistetaan 1 s välein samalla virrankytkennällä. Kastelun aikana syöttö
  pysyy päällä ja automaattikastelussa mitataan 1 s välein. Jälkipito on 15 s.
- Käyttäjän näyttömittaus jonotetaan, enintään yksi kierros 10 s välein.
  API:n tilaluku ja `sensors cached` eivät kytke relettä tai mittaa.
  Näyttömittaus ei kerrytä automaattisia kuivuusvahvistuksia.
- Oletusrajat: käynnistys 35 %, tavoite 55 %, yhteinen enimmäiskäyntiaika
  80 s, automaattikastelun jälkitauko 600 s. Käsikastelu ei pysähdy
  tavoitekosteuteen. Uusi käynnistyskäsky ei nollaa jo käyvän jakson aikarajaa.
- Pysäytys ja käyttöluvan poistaminen toimivat myös virhetilanteissa.
  Pysäytä kaikki ei poista myöhemmän automaattikäynnistyksen mahdollisuutta.
  Anturivirhe pysäyttää automaattikastelun; asetusten todellinen latausvirhe
  estää kastelun käynnistyksen. Selvitä tarkat poikkeukset lähdekoodista.
- SHT41 mitataan 30 s välein. Epäonnistuminen merkitsee vanhan tuloksen
  epäkelvoksi; 90 s ikäinen tulos ei ole tuore. Puuttuva arvo ei ole nolla.
- Hälytyslähtö on oletuksena pois, pulssi 100 ms / oletusväli 30 s.
  GPIO7 mykistää myös testin ja LEDin pulssit, mutta ei kuittaa vikasyitä.
- Web ja Serial käyttävät samoja toiminnallisia rajoja. Poistopyynnön
  vahvistusta odotettaessa muu Serial-komento peruuttaa pyynnön ja jää itse
  suorittamatta; pysäytykset käsitellään ensin. Historian luku ei peruuta
  Web-vahvistusta. Muuttavat pyynnöt peruuttavat sen.

## Historia ja pysyvä tallennus

Historian on säilyttävä virrankatkaisun yli siltä osin kuin se on kirjoitettu
flashiin. Käyttäjä hyväksyy pitkän RAM-puskuroinnin ja tallentamattoman jakson
menetyksen katkossa. Tämä data ei ole kriittistä.

- Tallennusvälit: 6, 8, 12, 24, 48, 96 tai 168 h; oletus 12 h.
- Säilytysajat ovat käyttäjän valittavia, 1–3650 vrk tietoryhmittäin.
  Oletukset: tarkat mittaukset 7 vrk, mittausyhteenvedot 365 vrk,
  pumpputapahtumat 7 vrk, pumppuyhteenvedot 365 vrk, virhetapahtumat 7 vrk.
- Maankosteushistoria enintään kerran minuutissa olemassa olevista
  automaattimittauksista; SHT41:n onnistuneet historiapisteet 5 min välein.
  Tuntiyhteenvedot ja 24 h pumppuyhteenvedot lasketaan käyntiajan jaksoina.
- Erillinen taustatehtävä kirjoittaa LittleFS:ään. Lähes täysi puskuri voi
  pakottaa aiemman tallennuksen. Tämä ei saa lisätä anturien mittauksia.
- Yksi rajattu kiertävä loki jakaa kapasiteetin tietoryhmien kesken.
  Säilytysajat ovat enimmäisaikoja, eivät kapasiteettilupaus tai erilliset kiintiöt.
- Tarkista CRC, tiedostojen kierto, osittaiset kirjoitukset, uudelleennimeäminen,
  tyhjennys, alustus, palautus ja sequence/boot/cursor-rajojen toiminta.
- Tarkista erityisesti taustatehtävän ja loopin yhteiset muuttujat, lukitusten
  kattavuus, atomiset operaatiot, tietueiden ylikirjoitus ja muistin omistajuus.
  Pelkkä taustatehtävä ei todista pysäytysvasteen säilyvän flash-operaatiossa.
- Kellonaika saadaan NTP:llä tai selaimesta. Tuntemattomia sähkökatkon kestoja
  tai aiempien käynnistysten kellonaikoja ei arvata. Tarkista kellon siirtymät.
- Historian alustus/tyhjennys vaatii pysäytetyt pumput; käsittelyn aikana
  käynnistykset estetään. Tehdasreset ei poista historiaa eikä sen asetuksia.
- Historian aikarajaus koskee kuvaajia ja tapahtumataulukkoa. CSV vie koko
  selaimen hakeman historian, myös vielä puskuroituja tietueita.

## Katselmoinnin painopisteet

1. **Pysäytys ja aikarajat:** käy läpi kaikki käynnistys- ja pysäytysreitit,
   tilasiirtymät, käynnistys/reset, watchdog ja millis-laskurin kierto.
   Etsi estävät ADC/I²C-, Serial-, NVS-, verkko- ja flash-operaatiot.
2. **Rinnakkaisuus ja historia:** tutki jaettu tila ja epäonnistumispolut
   järjestelmällisesti. Tarkista ettei virhe ilmoitu onnistumisena tai
   tallennuksen ylläpitotoiminto jätä kastelua pysyvästi lukkoon.
3. **Muisti ja tiedostomuodot:** PSRAMin puuttuminen, varausvirheet,
   JSON-rajat, pinot, kokonaislukujen ylivuodot, tietuerakenteen padding,
   versionhallinta ja vanhan tiedon yhteensopivuus.
4. **Web ja Serial:** samat validoinnit ja vaikutukset, kertakäyttöiset
   pumppulipukkeet, vahvistukset, CSRF/Origin/Host, uudelleenkäynnistyminen,
   kadonneet vastaukset ja käyttöliittymän näyttämän tilan totuudenmukaisuus.
5. **Rakenne:** pitkät funktiot, tiivis historiakoodi, globaalien omistajuus,
   riippuvuussuunta, toistuvat validoinnit ja rajapintojen selkeys.
   Älä tuo yleistä frameworkia tai uusia riippuvuuksia ilman hyötyä.
6. **Testit:** kattaako testi oikean tuotantokoodin ja todellisen vian vai
   vain sen uudelleenkirjoitetun mallin? Ehdota tarvittaessa natiiveja C++-
   testejä ja rajattuja vikasimulointeja. Älä korvaa puuttuvaa laitekoetta
   staattisella merkkijonoassertiolla.
7. **USB-päivitys:** paketin rajat, tarkistussummat, kohteen tunnistus,
   varmuuskopio, osio- ja boot-valinta, epäonnistuvan päivityksen jatkaminen.

## Työkalut ja varmennus

Työtila tällä koneella: `D:\Projektit\Kastelujärjestelmä\irrigation`, PowerShell.
Kirjastot: esp32 3.3.12, ADS1X15 0.6.2, Bounce2 2.71.
SHT41-ajuri on projektissa. Paikallinen Arduino CLI löytyy tarvittaessa:
`C:/Users/nukes/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe`.
Polut ovat tämän koneen apuja, eivät siirrettävän ohjelman riippuvuuksia.

Web-lähteiden muuttamisen jälkeen:

```powershell
node tools/embed-web.cjs
```

`web_assets.h` generoidaan; älä muokkaa sen pakattuja tavuja käsin.
Selainresurssit sisältyvät firmwareen. LittleFS on historiatiedostoille.

Regressiotestit projektin juuresta:

```powershell
Get-ChildItem tests/*-regression.cjs | ForEach-Object {
    & node $_.FullName
    if ($LASTEXITCODE -ne 0) { throw "Testi epäonnistui: $($_.Name)" }
}
powershell -NoProfile -ExecutionPolicy Bypass -File tests/usb-update-regression.ps1
if ($LASTEXITCODE -ne 0) { throw 'USB-pakettitesti epäonnistui' }
```

Selainkokeet käyttävät Playwrightia ja oletuksena Edgeä; osa testeistä käyttää
paikallista kirjastopolkua. Tarkista riippuvuudet ennen ajoa. Esikatselupalvelin
on mock, ei ESP32-simulaattori. Osa host-testeistä poimii C++-funktioita ja
muuntaa niitä JavaScriptiksi: ne eivät todista C++-tyyppien, FreeRTOSin,
ESP32-muistimallin tai fyysisen I/O:n toimintaa.

N16R8-käännös, CLI PATHissa tai yllä olevalla täydellä polulla:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi --build-property upload.maximum_size=3145728 --build-path .build-code-review .
```

Ota huomioon Arduino-esikäsittely refaktoroitaessa .ino-koodia C++-tiedostoiksi.
Käännös on välttämätön tuotantokoodin muutosten jälkeen. Päivitä web-resurssit
ennen käännöstä ja varmista, että viimeinen käännös sisältää lopulliset lähteet.
Aja muutokseen liittyvät testit; laajenna kierrosta uusien riskien perusteella.
Älä toista jo onnistuneita testejä ilman muuttunutta koodia tai uutta syytä.

Viimeksi varmennettu ohjelma (`1896617`): 1 111 163 tavua eli 35 % 3 MiB
ohjelmaosiosta; staattinen RAM 57 140 tavua. Nämä luvut eivät kuvaa ajonaikaisen
heapin, PSRAMin tai kaikkien tehtävien pinojen pahinta käyttöä.

## USB-paketti ja jakelu

OTA on käyttäjän päätöksellä jätetty pois. Kotelo on helposti avattavissa;
päivitys tehdään Windowsissa USB:n kautta, ilman Arduino IDEä.
Toinen 3 MiB ohjelmaosio on aiempi tilavaraus. Älä muuta osiotaulua vain
varauksen poistamiseksi: sillä on tietojen säilymiseen liittyviä vaikutuksia.

`tools/build-usb-update.ps1` tekee paketin. `Paivita.cmd`/`Paivita.ps1`
etsivät `update.esp`:n omasta kansiostaan. Paketti varmuuskopioi flashin,
tarkistaa yhteensopivuuden ja kirjoittaa vain sovelluksen osoitteeseen 0x10000.
Se ei ole tyhjän laitteen ensiasennin. Täydellinen ohje on `USB_PAIVITYS.md`.

Viimeisin paikallinen jakelu:
`.build-usb-delivery/Versovahti-USB-1896617-kehitys.zip`.
Se on tarkistettu myös purettuna `-CheckOnly`-tilassa ilman laiteyhteyttä.
Ohjelmamuutosten jälkeen tämä paketti ei enää edusta uusinta koodia: uusi
paketti tehdään uudesta käännöksestä erillisellä versionimellä. `.build*`
hakemistot ovat Gitin ulkopuolisia tuotoksia, eivät versionhallittua lähdekoodia.
Älä julkaise flash-varmuuskopioita: ne voivat sisältää verkkotunnuksia.

## Dokumentaatio ja käytännön kokeet

Käyttäjä haluaa käsikirjaan kuvia tekstin rinnalle. Vanhentunut kuva korvataan
päivitetyllä kuvalla; kuvia ei poisteta vain siksi, että tekstin muutos on helpompi.
Versiossa 6 on seitsemän kuvaa. SVG-lähteet ovat `docs/kytkentakuvat/`-kansiossa;
uusien kuvien generaattori on `tools/render-manual-diagrams.cjs`.

Käsikirja käsittelee asennusta, käyttöönottoa, käyttöä ja huoltoa. Kehityksen
testausvelat ja keskeneräisyyden selostukset kuuluvat kehitysmuistioon ja
`KAYTTOONOTTOTESTIT.md`:hen. DOCX-muutoksissa säilytä aiemmat versiot ja
varmenna taitto dokumenttityönkulun mukaisesti. Pelkkä tekstin poiminta ei
todista kuvituksen tai sivutuksen toimivuutta.

Fyysisiä laitekokeita ei ole tehty. Erityisesti historian palautuminen
sähkökatkosta, tallennusvirheet, levylokin kierto ja flash-kirjoituksen vaikutus
pysäytysviiveeseen ovat avoimia. Tarkat valmistelut löytyvät laitekokeiden
työohjeen luvusta 10. Säilytä ne tulevaa rakentamisvaihetta varten.
Käyttäjällä ei ole oskilloskooppia; anna tarvittaessa toteuttamiskelpoinen
koeohje ja erottele erikoisvälineitä vaativat kehittäjäkokeet.

## Raportin luovutus

Kirjoita käyttäjälle suomeksi. Kerro ensin tärkeimmät löydökset ja niiden
merkitys. Tallenna yksityiskohtainen raportti esimerkiksi tiedostoon
`docs/KOODIKATSELMOINTI.md` ja merkitse tarkastettu commit sekä rajaukset.
Kerro myös, mitkä osat kannattaa pitää nykyisellään ja miksi.

Esitä refaktoroinnille toteutusjärjestys, hyöty, riskit ja hyväksymiskriteerit.
Jos toteutat muutoksia käyttäjän toimeksiannosta, dokumentoi testitulokset,
säilytä asetusten/tallennusformaatin yhteensopivuus tai kuvaa tarvittava
migraatio, ja noudata käyttäjän Git-tallennusta koskevaa ohjetta.
Älä aloita laitekokeita tai päivityslatausta pelkän katselmointipyynnön nojalla.
