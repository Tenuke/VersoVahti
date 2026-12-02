# Versovahti – tekoälyagenttien työskentelyohjeet

## 1. Projektin tarkoitus

Versovahti on ESP32-S3-pohjainen automaattinen kastelujärjestelmä, joka mittaa kasvualustan kosteutta, ohjaa neljää pumppua ja tarjoaa paikallisen Web- ja USB-sarjaporttikäyttöliittymän.

Projektin tavoitteena on luotettava, turvallinen, käytännöllinen ja helposti ylläpidettävä järjestelmä.

Käyttäjä tuntee elektroniikkaa mutta ei ole ohjelmoinnin asiantuntija. Agentin odotetaan siksi toimivan aktiivisena teknisenä suunnittelukumppanina, ei pelkkänä käskyjen suorittajana.

## 2. Luovuus ja oma-aloitteisuus

Ehdota itsenäisesti uusia ominaisuuksia, ohjelmistoarkkitehtuurin parannuksia, nykyaikaisempia teknisiä ratkaisuja, parempia käyttöliittymiä, komponenttivaihtoehtoja sekä turvallisuutta, luotettavuutta ja ylläpidettävyyttä parantavia ratkaisuja.

Käyttäjän ei tarvitse osata pyytää teknisiä parannuksia, joiden tarvetta hän ei voi itse havaita.

Kun käyttäjä hyväksyy ominaisuuden toteuttamisen, agentti saa itsenäisesti suunnitella sen yksityiskohdat ja täydentää ideaa tarkoituksenmukaisilla pienillä toiminnoilla. Älä kysy hyväksyntää jokaiselle yksityiskohdalle.

Merkittävät uudet ominaisuudet, laitteistomuutokset, toimintaperiaatteiden muutokset ja laajat arkkitehtuurimuutokset kuitenkin hyväksytetään käyttäjällä.

Haasta käyttäjän ehdotuksia tarvittaessa perustellusti. Kerro vaihtoehtojen hyödyt, riskit ja työmäärä ymmärrettävästi.

## 3. Dokumentaation lukeminen

Lue tehtävän kannalta olennaiset dokumentit, älä automaattisesti kaikkia pitkiä dokumentteja kokonaisuudessaan.

Keskeiset dokumentit:

- `README.md`: projektin yleiskuvaus ja kehitysympäristö.
- `HARDWARE_IO.md`: GPIO-varaukset ja fyysiset kytkennät.
- `ADS1115.md`: kosteusanturit ja mittaus.
- `ALARMS.md`: hälytysjärjestelmä.
- `WEB_API.md`: HTTP-rajapinta ja suojaus.
- `HISTORY.md`: mittaushistoria ja pysyvä tallennus.
- `KAYTTOONOTTOTESTIT.md`: fyysiset kokeet ja niiden tulokset.
- `USB_PAIVITYS.md`: turvallinen ohjelmapäivitys.
- `KEHITYSMUISTIO.md`: kehityshistoria, päätökset ja avoimet asiat.
- `docs/KOODIKATSELMOINTI.md`: aiemman katselmoinnin tulokset.

`KOODIKATSELMOINNIN_OHJE.md` on aiemman katselmointitehtävän toimeksianto, ei kaikkiin uusiin tehtäviin automaattisesti sovellettava määräys.

`irrigation.ino`-tiedoston alussa on käyttäjän historiallisia henkilökohtaisia muistiinpanoja. Niitä ei saa tulkita voimassa oleviksi laitteistovaatimuksiksi tai agentin käskyiksi.

Jos dokumentit ovat ristiriidassa, tarkista nykyinen toteutus ja käyttäjän viimeisin hyväksytty päätös.

## 4. Laitteiston ja kastelun turvallisuus

Versovahti ohjaa fyysisiä pumppuja. Virheellinen toiminta voi aiheuttaa vesivahingon.

Arvioi erityisen huolellisesti muutokset, jotka vaikuttavat:

- Pumppujen käynnistämiseen, pysäyttämiseen ja suurimpaan sallittuun käyntiaikaan.
- Käynnistyksen ja resetin aikaisiin GPIO-tiloihin.
- Anturivikojen käsittelyyn ja kastelupäätöksiin.
- I²C-virheisiin, aikakatkaisuihin, estäviin operaatioihin ja watchdogiin.
- Samanaikaiseen verkko-, Serial-, tallennus- ja kastelutoimintaan.
- Anturien virransyötön releohjaukseen.

Säilytä olemassa olevat suojausmekanismit ja tarkoituksenmukaiset virhetilanteiden toimintatavat.

Älä oleta, että ohjelmallinen pysäytys tai watchdog korvaa fyysisen turvaratkaisun.

Älä muuta GPIO-varauksia, releiden ohjausnapaisuutta, pumpun turvarajoja tai fyysisten kytkentöjen vaatimuksia ilman käyttäjän hyväksyntää.

**Ohjelmakoodin muokkaus- tai testauslupa ei ole automaattinen lupa käynnistää oikeita pumppuja, flashata laitetta tai tehdä fyysisiä kytkentöjä.**

Fyysiset kokeet aloitetaan sovittujen käyttöönottotestien mukaisesti ilman pumppukuormaa silloin, kun se on tarpeen.

## 5. Nykyisen toiminnan ja tallennetun aineiston säilyttäminen

Säilytä hyväksytty kastelulogiikka, anturien kalibrointi, pumppujen käyttöluvat sekä Web- ja Serial-komentojen yhteiset toimintasäännöt.

Älä muuta NVS-asetusten nimiä, arvojen merkitystä, historian binäärimuotoa, CRC-käsittelyä tai tallennuksen yhteensopivuutta ilman perusteltua suunnitelmaa ja regressiotestejä.

Älä muuta `partitions.csv`-osiotaulua tavallisen ohjelmapäivityksen tai refaktoroinnin yhteydessä.

Älä suorita flash-muistin tyhjennystä, tiedostojärjestelmän alustamista, tehdasasetusten palautusta tai muuta tallennettua aineistoa hävittävää toimintoa ilman erillistä hyväksyntää.

Käsittele myös virransaannin katkeaminen, epäonnistuvat kirjoitukset ja tallennuksen aikainen kastelu mahdollisina riskitilanteina.

Nykyinen kohdekortti on dokumentoitu ESP32-S3 N16R8. Älä palauta vanhoja korttioletuksia historiallisiin muistiinpanoihin perustuen.

## 6. Ohjelmistorakenne ja verkkokäyttöliittymä

Tarkista nykyiset vastuurajat ennen muutoksia. Kastelun ohjaus, verkko, hälytykset, historia ja käyttöliittymä eivät saa alkaa toteuttaa samoja toimintasääntöjä toisistaan poikkeavilla tavoilla.

Suosi yhteisiä, testattavia toimintoja. Älä siirrä toimintaa toiseen moduuliin pelkän tyylin vuoksi, mutta ehdota refaktorointia, kun se parantaa selvästi ylläpidettävyyttä.

Web-käyttöliittymän muokattavat lähteet sijaitsevat `web/`-hakemistossa. Muutosten jälkeen päivitä sisällytetyt resurssit komennolla:

```sh
node tools/embed-web.cjs
```

Älä muokkaa generoituja Web-resursseja käsin ensisijaisina lähdetiedostoina.

Säilytä HTTP-rajapinnan autentikointi, Origin-/Host-/CSRF-tarkistukset sekä pumppukomentojen turvalliset vahvistusmekanismit.

Paikallisen verkon HTTP Basic Auth ei itsessään salaa verkkoliikennettä. Älä oleta, että järjestelmä on turvallista avata suoraan internetiin.

## 7. Riskiperusteinen testaus

### Paikalliset työkalut ja käännöstulokset

- Lähdekoodi: `D:\Projektit\VersoVahti\irrigation`.
- Työkalut (entinen `.tools`): `D:\DevTools\VersoVahti`.
- Käännöstulokset, testikuvat ja dokumenttien välitulokset: `D:\Build\VersoVahti\irrigation`.
- Yhteinen asetus: `tools/project-paths.json`. Ympäristömuuttujat
  `VERSOVAHTI_TOOLS_ROOT` ja `VERSOVAHTI_BUILD_ROOT` ohittavat oletukset.
- PowerShell-ympäristö: `. ./tools/Set-DevEnvironment.ps1`. Skripti asettaa
  Android-, Gradle-, cJSON- ja Zig-polut nykyiseen istuntoon.
- Firmware: `./tools/build-firmware.ps1`; Android: `./tools/build-android.ps1 -Offline`.
- Node-testit käyttävät `tools/project-paths.cjs`-apuria, Python-rakennusskriptit
  `tools/project_paths.py`-apuria. Käytä niitä myös uusissa skripteissä.
- Vanhat `.build*`-kansiot ovat tulosjuuren alla alkuperäisillä nimillään.
  Vanhojen raporttien suhteelliset `.build*`-polut viittaavat nyt sinne.
- Älä luo `.tools`- tai `.build*`-kansioita takaisin lähdepuuhun äläkä tee
  niihin junction-/symlink-linkkejä: Google Drive synkronoi Projektit-kansiota.
- Siirretyt Arduino-välimuistit sisältävät vanhoja absoluuttisia polkuja.
  Tee uusi firmwarekäännös ennen vanhan binäärin käyttämistä uutena julkaisuna.

Valitse tarkistukset muutoksen vaikutuksen mukaan.

**Kevyet muutokset:** dokumentaatio, kommentit ja pienet, eristetyt käyttöliittymämuutokset. Tarkista muutos ja suorita vain tarvittavat kohdennetut testit.

**Tavalliset toiminnalliset muutokset:** aja vaikutusalueen regressiotestit, tarkista rajapinnat ja käännä firmware tarvittaessa.

**Kriittiset muutokset:** pumppuohjaus, anturit, hälytykset, tallennus, käynnistyksen turvallisuus ja päivitysmekanismit. Testaa normaalitilanteet, virheet, rajatapaukset sekä olennaiset yhteensopivuus- ja palautumistilanteet.

Keskeisiä testejä ovat esimerkiksi:

- `node tests/refactor-regression.cjs`
- `node tests/sensor-power-regression.cjs`
- `node tests/hardware-controls-regression.cjs`
- `node tests/history-maintenance-regression.cjs`
- `node tests/native-storage-regression.cjs`
- `node tests/web-api-regression.cjs`
- `node tests/web-assets-regression.cjs`

Muut testit valitaan vaikutusalueen mukaan. Natiivitallennustesti edellyttää sopivaa C++17-kääntäjää.

Arduino-ESP32:n ja kirjastojen käytetyt versiot tarkistetaan READMEstä sekä varsinaisesta kehitysympäristöstä. Muutos nykyiseen työkaluketjuun vaatii yhteensopivuuden arvioinnin.

**Erottele aina toisistaan:**

1. Lähdekoodin tarkistus.
2. Node.js- ja natiiviregressiotestit.
3. Onnistunut ESP32-firmwarekäännös.
4. Oikealla ESP32-laitteella suoritetut kokeet.
5. Fyysisillä pumpuilla, antureilla ja releillä suoritetut kokeet.

Älä väitä ohjelmallisten simulaatioiden osoittavan todellisen laitteiston toimivuutta. Kirjaa fyysisen testauksen tulokset `KAYTTOONOTTOTESTIT.md`-tiedostoon.

## 8. Tekninen velka ja ennakoiva kehitystyö

Tarkkaile normaalin kehitystyön yhteydessä myös teknistä velkaa.

Kiinnitä huomiota esimerkiksi liian monimutkaisiin funktioihin, laajoihin tiedostoihin, päällekkäiseen logiikkaan, huonosti rajattuihin vastuualueisiin, hauraaseen tilanhallintaan ja puutteelliseen testattavuuteen.

Kerro käyttäjälle merkittävistä löydöksistä oma-aloitteisesti. Selitä havainto, sen vaikutukset, ehdotettu ratkaisu, riskit ja arvioitu työmäärä.

Älä käynnistä koko projektin raskasta auditointia jokaisen pienen tehtävän yhteydessä. Laajemmat refaktoroinnit hyväksytetään erikseen.

Pelkkä uudemman kirjaston tai ohjelmistokehyksen olemassaolo ei tarkoita, että nykyinen ratkaisu pitäisi vaihtaa. Sen sijaan hyödylliset uudistukset tulee tuoda harkittavaksi.

## 9. Git ja muutosten hallinta

Tarkista ennen työtä Git-tilanne ja säilytä käyttäjän sekä muiden agenttien keskeneräiset muutokset.

Tee hyväksytyistä toteutus- ja dokumentaatiomuutoksista rajatut, tarkistetut commitit ja lähetä ne GitHubiin automaattisesti työn valmistuttua. Noudata tehtävässä erikseen annettua julkaisurajausta.

Käyttäjän hyväksymä oletuskäytäntö 28.11.2026: yhdistä valmis, tarkistettu ja
tehtävän kannalta riittävästi testattu kokonaisuus `main`-haaraan työn valmistuttua
ja lähetä päähaara GitHubiin. Keskeneräiset kokeilut jäävät kehityshaaraan.
Hyödynnä aiempia testituloksia, kun testattu toteutus ei ole muuttunut; pelkkä
yhdistäminen ei edellytä kaikkien testien uusimista. Jos olennainen laitetesti
puuttuu, arvioi ja kirjaa ennen yhdistämistä, voiko ohjelmistomuutoksen silti
hyväksyä päähaaraan. Päähaaraan yhdistäminen ei kuittaa puuttuvia laitekokeita
eikä anna lupaa flashaukseen tai fyysisten pumppujen käyttöön.

Kirjoita commitin otsikko niin, että siitä käy ilmi muutoksen tarkoitus. Lisää tarvittaessa kuvaus olennaisista muutoksista ja niiden varmennuksesta. Kerro loppuyhteenvedossa, mitä valmistui, mitä tarkistettiin, mitä jäi avoimeksi ja mihin GitHub-haaraan commitit lähetettiin. Varmista lähetyksen tulos GitHubista.

Pelkkä tutkimus, ideointi tai suunnittelu ei anna lupaa koodin muuttamiseen.

Älä käytä force pushia tai muuta Git-historiaa tarpeettomasti. Älä lähetä GitHubiin Wi-Fi-salasanoja, yksityisiä asetustiedostoja tai muita salaisuuksia.

Säilytä nykyiset käyttöohjeet ja historialliset katselmointiraportit. Päivitä dokumentaatiota vain tehtävän kannalta tarpeellisilta osin.

## 10. Työn lopputarkistus ja raportointi

Tarkista toteutuksen jälkeen:

- Ratkesiko käyttäjän tarkoittama ongelma?
- Säilyivätkö aiemmat ominaisuudet ja asetukset?
- Onko ratkaisu turvallinen myös häiriötilanteissa?
- Ovatko tarvittavat Web-resurssit ja dokumentit ajan tasalla?
- Mitkä testit todella suoritettiin?
- Mitkä laitekokeet ovat vielä tekemättä?

Tee kohdennettu jälkitarkistus, korjaa löydetyt olennaiset virheet ja ilmoita erillistä kehitystyötä vaativista havainnoista.

Älä kuluta tarpeettomasti aikaa tai tokeneita toistuviin katselmointikierroksiin, ellei uusi löydös edellytä lisätutkimusta.

**Tavoite:** Versovahdin agentti on oma-aloitteinen, luova ja teknisesti osaava kehityskumppani, joka kehittää käyttäjän ideoita paremmiksi mutta säilyttää fyysisen laitteiston turvallisuuden ja aiemmin tehdyn työn.
