# Versovahdin historia

Vaiheittaiset kokeet ja täytettävä tulospöytäkirja:
[KAYTTOONOTTOTESTIT.md](KAYTTOONOTTOTESTIT.md). Siinä erotetaan käyttäjän
tehtävät ja erikseen valmisteltavat kehittäjäkokeet.

## Mitä OTA-varaus tarkoittaa?

OTA (Over The Air) tarkoittaa laitteen ohjelman päivittämistä verkon kautta,
Versovahdissa esimerkiksi tietokoneen selaimesta paikallisen Wi-Fin kautta.
Laite voisi pysyä kotelossaan eikä USB-kaapelia tarvitsisi kytkeä päivitystä
varten. Internetpalvelua tai automaattisia päivityksiä ei tähän tarvittaisi.

Kaksi ohjelmaosiota mahdollistaa uuden ohjelman kirjoittamisen toiseen
osioon nykyisen ohjelman ollessa toisessa. Käynnistettävä ohjelma vaihdetaan
vasta onnistuneen päivityksen jälkeen. Pelkkä osioiden varaaminen ei toteuta
päivitystoimintoa eikä automaattista palautumista viallisesta ohjelmasta.
Palautuminen vaatii erikseen toteutettavan ja testattavan käynnistystarkistuksen
sekä sitä tukevat käynnistyslataajan asetukset.

Käyttäjän päätös: OTA jätetään pois. Kotelo on helppo avata ja laite on
helposti saatavilla. Päivityksiin käytetään [USB-päivityspakettia](USB_PAIVITYS.md).
Nykyisen osiotaulun toinen ohjelmaosio on aiempi tilavaraus, ei suunniteltu
OTA-toiminto. Sen poistaminen muuttaisi osiojakoa ja vaatisi erillisen
siirtymän; tavallinen USB-päivityspaketti ei muuta osiotaulua.
Jos OTA joskus myöhemmin valitaan toiseen käyttötapaukseen, pitää ratkaista kirjautuminen,
kelvollisen ohjelmatiedoston tarkistus, pumppujen pysäytys ja käynnistysten
esto päivityksen ajaksi, katkennut siirto sekä palautuminen. USB jätetään
korjauskeinoksi. OTA ei muuta kastelun mittausvälejä tai historiapuskuria.
Sitä ei ole otettu käyttöön tässä muutoksessa.

Tekninen lähde: [Espressifin OTA-ohje](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html).

## Käyttö

Historia-sivu näyttää mullan kosteuden, valitun anturin, huoneilman lämpötilan
ja ilmankosteuden. Etusivulla on pienet 24 tunnin kuvaajat. Sivut toimivat
ilman CDN:ää tai internetyhteyttä. Pisteitä voi napauttaa; katkoviivat vain
yhdistävät mitatut pisteet. Virheellinen arvo ei ole nolla.

Aikavälejä ovat 24 h, 7 vrk, 30 vrk, vuosi ja kaikki saatavilla; lisäksi
alku- ja loppuaika. Tuntemattoman kellonajan käynnistykset voi valita erikseen.
Taulukossa näkyvät pumpputilan muutokset, pysäytyksen syy, asetusmuutokset,
hälytystilan muutokset sekä 24 tunnin pumppuyhteenvedot. Aikavälin ja
käynnistystunnisteen valinta rajaa sekä kuvaajia että tapahtumataulukkoa.
Pumppujen tiedot kuvaavat ohjelman lähtöjä, eivät veden virtausta. Muutokset havaitaan
loop-kierroksittain; yhden kierroksen sisällä kokonaan tapahtuva erittäin
lyhyt käsikäynnistys ja pysäytys ei välttämättä näy lokissa.

## Tallennus ja asetukset

N16R8 on nyt oletettu kohdekortti. Projektin partitions.csv määrittelee
16 MiB flashille kaksi 3 MiB ohjelmaosiota ja 9,875 MiB spiffs-nimisen
LittleFS-alueen. OTA-osiot ovat tilavaraus; OTA-päivitystoimintoa ei ole
lisätty. NVS:n ja OTA-metatietojen alkuosoitteet säilyvät ennallaan.
Tyhjää/viallista tiedostojärjestelmää ei alusteta automaattisesti.

Arduino-asetukset: ESP32S3 Dev Module, Flash Size 16 MB, PSRAM OPI PSRAM.
Projektin partitions.csv otetaan mukaan käännökseen. CLI-esimerkki:

```powershell
./tools/build-firmware.ps1
```

`upload.maximum_size` asettaa myös käännöksen kokotarkistuksen 3 MiB:iin.
Ilman sitä Arduino saattaa näyttää oletusosiomallin pienemmän kokorajan,
vaikka projektin oma osiotaulu on käytössä.

Ensimmäinen lataus vanhasta osiojaosta ei ole tavallinen OTA-päivitys:
ohjelma ja osiotaulu on ladattava yhdessä sarjaportin kautta.
Uusi tiedostoalue ei lue vanhaan sijaintiin tallennettua historiaa.
Ota asetukset ja CSV-vienti talteen ennen siirtymistä. Sijaintien säilyminen
ei ole varmuuskopio eikä takaa kaikkien lataustyökalujen säilyttävän NVS:ää.
Älä käytä tätä osiotaulua alle 16 MiB flashilla. Laitteeseen ei ole ladattu
muutoksia tämän kehitystyön aikana.
Alustus ja tyhjennys sallitaan vain pumppujen ollessa pysäytettyinä;
käsittelyn aikana uusia pumppukäynnistyksiä ei hyväksytä.
Historia-sivun vahvistettava alustus voi formatoida tämän tiedostoalueen:
se poistaa mahdolliset alueen tiedostot. NVS-asetukset ovat eri osiossa.
Alustus tehdään ennen historian ensimmäistä pysyvää tallennusta.

Mittaus- ja tapahtumatiedot puskuroidaan. Tallennusväliksi voi valita 6, 8,
12, 24, 48, 96 tai 168 tuntia. Oletus on 12 h. Valinta ei muuta anturien
mittausvälejä tai releiden ohjausta. Asetus hylätään, jos arvioitu RAM-budjetti
ei riitä. Asetukset säilyvät NVS:ssä ja ovat muutettavissa Webistä tai
Serialilla: `history set hours 12`, `history set raw 7`,
`history set summary 365`, `history set events 7`, `history set pumps 365`,
`history set errors 7`. Säilytysajat ovat päivinä 1–3650.
`history save` tai sivun Tallenna historia nyt jonottaa tallennuksen.
Pyyntö hylätään, jos tiedostoalue tai tallennuksen taustatehtävä ei ole käytettävissä.
Historian tyhjennys on erillinen vahvistettava toiminto.

Säilytysajat ovat enimmäisaikoja, eivät lupauksia kapasiteetista.
Toteutus käyttää yhtä rajattua kiertävää lokia: eri tietoryhmien säilytysajan
asettaminen ei varaa niille omaa arkistokiintiötä. Runsas tarkka data voi
syrjäyttää myös vanhoja yhteenvetoja ennen asetettua aikaa. Käytännön
kapasiteetti riippuu tietomäärästä, flash-osiosta ja käytettävissä olevasta
RAM/PSRAM-muistista. Vuoden tuntihistoriaa ei luvata oletusosioinnilla.

PSRAM-varaus mitoitetaan enintään puoleen suurimmasta vapaasta PSRAM-lohkosta
ja korkeintaan 65536 tietueeseen. Ilman PSRAMia käytetään pienempää
puskuria ja jätetään vähintään noin 128 KiB vapaata kekomuistia varaushetkellä
muille toiminnoille. N16R8-kortilla Octal-PSRAM tulee sallia Arduino-asetuksissa.
Puuttuva PSRAM ei estä kastelua. Muistin loppuessa historia näyttää virheen.

Taustatehtävä tekee tiedostokirjoitukset; kastelulooppi vain lisää tietueet
rajattuun puskuriin. Puskurin 90 prosentin täyttyminen voi käynnistää aiemman
kirjoituksen. Tilatiedoissa näkyvät odottavat tietueet, kapasiteetti,
tallennusvirhe ja menetettyjen tietueiden laskuri. CSV sisältää myös
kirjoittamattoman historian. Katkossa kirjoittamaton jakso menetetään.
Flash-operaatioiden laitetason vaikutus pysäytysvasteeseen on testattava
ESP32:lla; taustatehtävä ei yksin takaa, ettei flashin käyttö aiheuta viivettä.

## Näytteet ja yhteenvedot

Maankosteuden automaattimittauksista tallennetaan enintään yksi tietue
minuutissa, eikä historia aiheuta uusia mittauksia. SHT41:stä tallennetaan
viimeinen onnistunut mittaus enintään viiden minuutin välein. Kaikki uudet
automaattimittaukset ja SHT41-tulokset osallistuvat tunnin minimi-, maksimi-
ja keskiarvotietueisiin. Tunti tarkoittaa tässä 3600 s keräysjaksoa käynnistyksestä,
ei kalenteritunnin tasahetkeä. Pumppujen 24 h yhteenveto sisältää
käynnistysmäärät ja käyntiajat (10 sekunnin tarkkuus). Kesken oleva yhteenveto
on RAMissa ja voi kadota resetissä.

Tietueessa on versiotunniste, juokseva numero, käynnistystunniste, monotoninen
aika, mahdollinen UTC-aika, kelpoisuusmaski, arvot ja CRC32. Latauksessa
kelpaamattomat tietueet ohitetaan. Alkuperäinen kalibrointi ei ole lokissa
kokonaisuudessaan; muutos merkitään tapahtumaksi, vanhoja prosentteja ei
lasketa uudelleen. Raaka-ADC:n täydellinen historiatallennus ei kuulu tähän.

NTP käynnistetään kotiverkkoyhteyden muodostuttua. Ajan voi asettaa myös
vahvistettavasti selaimesta. Saman käynnistyksen aiempia ajattomia tietueita
voidaan näyttää myöhemmin saadun ajan perusteella. Toisen käynnistyksen
puuttuvaa kellonaikaa tai sähkökatkon kestoa ei arvata. Aikaleiman lisäksi
CSV säilyttää käynnistystunnisteen ja käyntiajan. Selaimen ajan asetus
kirjataan tapahtumana. Verkon myöhempi kellonkorjaus ei muuta jo kirjattua UTC-aikaa.

## Rajapinta ja testaus

Rajapinta käyttää nykyistä Basic Auth-, Host-, Origin- ja CSRF-suojausta:
GET `/api/history/status`; POST `/api/history/query` (`after`: kokonaislukukursori),
`/api/history/settings` (`key`, `value`), `/api/history/save` (tyhjä objekti),
`/api/history/time` (`utc`: Unix-sekunnit), `/api/history/initialize` ja
`/api/history/clear` (`confirm`: `YES`). Luku sivutetaan 20 tietueeseen.
Historia ei kasvata nykyistä JSON-vastauspuskuria. CSV muodostetaan selaimessa.

Testit: `node tests/history-regression.cjs` ja
`node tests/history-web-regression.cjs` sekä olemassa olevat regressiotestit.
Tietueiden palautuminen todellisessa sähkökatkossa, täysi tiedostoalue ja
samanaikainen kastelu on lisäksi varmistettava oikealla laitteella.


## Katselmoinnin jälkeiset tallennuskorjaukset 2.11.2026

Tallennus tarkistaa kirjoituksen, fflush/fsync-synkronoinnin, sulkemisen ja
korvaavan nimeämisen tulokset. Vanhaa kohdetiedostoa ei poisteta nimeämisen
virheen jälkeen. Väliaikainen vh.tmp ei ole kuitattua historiaa: se ohitetaan
käynnistyksessä ja korvataan seuraavassa kirjoituksessa. Nykyinen tietuerakenne,
CRC, tiedostonimet ja NVS-avaimet säilyvät; vanha historia luetaan kuten ennen.

Tyhjennys käsittelee puuttuvat tiedostot normaalisti mutta raportoi muut
poistovirheet. Osittainen poisto ei ole atominen: jo poistetut tiedostot eivät
palaudu, mutta poistamatta jääneet voivat näkyä uudelleenkäynnistyksen jälkeen.
RAM-historian rajaa siirretään vain onnistuneen tyhjennyksen jälkeen.
Virheilmoitus säilyy tämän käynnistyksen ajan seuraavaan onnistuneeseen
Tyhjennä historia -toimintoon asti. Myös epäonnistunut toiminto vapauttaa
kastelun käynnistyseston; pyyntö hylätään, jos työntekijä puuttuu tai toinen
ylläpitotoiminto on kesken. Tallennuksen aikana saapuva uusi tallennuspyyntö
säilyy seuraavalle työntekijän kierrokselle.

Historian asetuslomake näyttää laitteen nykyarvon erikseen omasta luonnoksesta.
Muualta muutettu arvo päivittyy koskemattomaan kenttään. Kalibrointimuutokset
tunnistetaan kenttävertailulla, myös käänteinen DRY/WET-pari ja oman
kalibroinnin vahvistaminen oletusarvoilla.

Tiedostojärjestelmän rajapinnan tausta: [LittleFS](https://github.com/littlefs-project/littlefs)
ja [ESP-IDF-portti](https://github.com/joltwallet/esp_littlefs).
Natiivit virhesimuloinnit eivät korvaa luvun 10 sähkökatko- ja pysäytysviivekokeita.

## Laatikkotilan lisätyypit 12–15 24.11.2026

HistoryRecord-rakenne, magic, CRC32, tiedostonimet, vanhat tyypit 1–11 ja
23 numerokentän HTTP-rivi säilyvät. Lisätyypit ovat 12 (alueen minuuttinäyte),
13 (yksittäisen pumpun lähtömuutos), 14 (alueasetukset) ja 15 (nimen etuliite).
Tyypin 13 kirjaus tapahtuu setPumpOutput-muutoksesta, joten yhden alueen
pysähtyminen ei huku muiden pumppujen käyntiin tai historian loop-näytteistykseen.
Shared-tilan vanha tyypin 3 tapahtuma säilyy; PerZone käyttää tarkkoja tyypin 13 syitä.

Tyyppien 12–14 value[0..13]: alueen id, pumppu, päätöskosteus tai -1,
käynnistysraja, tavoite, laskentatapa 0–3, ensimmäisen paino, anturi 0,
anturi 1 tai -1, cooldown-sekuntien alemmat 16 bittiä, ylemmät 16 bittiä,
vikatoiminto 0/1, alue käytössä 0/1, kastelutapa 0 Shared/1 PerZone.
Sekuntiarvo yhdistetään uint16-puolikkaista (ei etumerkin laajennusta).
Valid-maskin bitit 0–4 tarkoittavat päätöskosteus kelvollinen, varatoiminta,
pumpun lähtö päällä, paikallinen käsikäyttö ja vanha yhteinen käsikäyttö.
Reason on zone_diagnostics.h:n vakaa 0–17-syykoodi, ei C++-enumin tallennus.

Tyypin 15 value[0] on id, value[1] tavumäärä 0–24 ja value[2..13] nimen
UTF-8-tavut, alempi tavu ensin. Merkkiä ei katkaista. Reason=1 kertoo
lyhennyksestä. Täydellinen enintään 32 tavun nimi säilyy asetuksissa; historia
näyttää lyhennetyn nimen ja aina alueen/pumpun tunnuksen. Metatieto kirjataan
ennen ensimmäistä lähtömuutosta ja asetusten muuttuessa. Vanhojen tapahtumien
jakoa tai nimeä ei päätellä laitteen nykyisistä asetuksista.

Tyypin 12 säilytys noudattaa rawDays-arvoa; 13 eventDays-arvoa; 14–15
asetushistorian nykyistä pisimmän relevantin säilytyksen sääntöä. Alueille ei
lisätä tuntikoosteita. Anturien tuntikoosteet ja pumppujen 24 h koosteet säilyvät.
Selaimen laatikkokäyrä käyttää type=12-tietueita, katkaisee viivan virheeseen ja
näyttää näytteen aikaiset rajat. Tapahtumat näyttävät myös osittaiset pysäytykset.

CSV:n aiemmat 23 saraketta säilyvät ensimmäisinä. Loppuun lisätään zone_id,
zone_name, zone_pump, zone_moisture, zone_threshold, zone_target,
zone_calculation, zone_first_weight, zone_sensor0, zone_sensor1,
zone_cooldown_s, zone_failure, zone_enabled ja irrigation_mode.
Nämä ovat muissa kuin aluetyypeissä tyhjiä. Aluetyyppien vanhat value-sarakkeet
sisältävät yllä kuvatun tyyppikohtaisen datan; niitä ei pidä lukea soil/room-arvoina.
Nimikentät suojataan CSV-kaavasyötteeltä. Binäärihistoriaan ei tehdä migraatiota.

Testit: zone-history-regression.cjs ja zone-history-web-regression.cjs sekä
nykyiset tallennus-/historiaregressiot. Laitteen sähkökatko- ja ajoituskokeet
ovat edelleen tekemättä.
