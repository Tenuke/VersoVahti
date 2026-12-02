# Versovahdin kehitysmuistio

## Päähaaran päivitys ja pysyvä Git-käytäntö 28.11.2026

- Käyttäjä hyväksyi valmiiden, tarkistettujen ja riittävästi testattujen
  kokonaisuuksien yhdistämisen main-haaraan työn valmistuttua. Oletuskäytäntö
  kirjattu AGENTS.md:hen; keskeneräiset kokeilut säilyvät kehityshaaraan rajattuina.
- codex/android-client-haaran 49 aiempaa committia tarkistettu kokonaisuutena.
  main oli niiden yhteinen esivanhempi eikä haaroissa ollut ristiriitaa.
  Työpuu oli puhdas ja kehityshaaran 820855e löytyi GitHubista.
- Aiemman hyväksyntäraportin host-/natiivi-/selaintestit ja ESP32-käännös
  hyödynnetty ilman perusteetonta uusinta-ajoa. Firmware-/Web-lähteet eivät ole
  muuttuneet hyväksyntäcommitin 695f8b9 jälkeen. Kaikki 34 firmwarelähdettä
  tarkistettu SHA-256:lla aiemman käännöksen verified-sources.json-luetteloa vasten.
- Androidin API 37 -käännös ja debug/release-lint läpäisty aiemmin (0 virhettä,
  2 varoitusta), lupakäsittelyn JVM-regressio ja Android 13:n todellinen
  WLAN-/WebView-puhelinkoe kirjattu. Sovelluskoodi ei ole muuttunut niiden jälkeen.
- Yhdistäminen hyväksytään ohjelmistokehityksen päähaaraan: Android 17:n
  lupakokeet, pilvivarmuuskopiointi/laitesiirto ja fyysiset ESP32-/pumppukokeet
  jäävät KAYTTOONOTTOTESTIT.md:n mukaisesti avoimiksi. Laitteistoa ei ole
  käytettävissä, eikä tämä työ julkaise uutta firmwarebinääriä tai flashaa laitetta.
  Väärän salasanan tilateksti ja kierron sivunpalautus ovat tunnettuja pieniä jatkotöitä.
- Tässä vaiheessa vain toimintatavan ja yhdistämisen dokumentointi muuttuu;
  tarkistus on git diff --check ja lähde-/testitulosten vastaavuuden tarkistus.

## Android 13 -asennus ja WLAN-puhelinkokeet 27.11.2026

- Käyttäjän pyynnöstä asennettu API 37 -APK lähteestä 3afbe8e puhelimeen
  aiemmalla kehitysavaimella ja install -r:llä; host-asetus säilyi.
  Puhelin Xiaomi 2201116SG / Android 13, WebView 157.0.8103.50.
- Käyttäjä valtuutti tietokoneen backend-simulaation, koska laitteistoa ei
  ole käytettävissä. preview-web.cjs käynnistetty tulosjuuren testikääreellä
  porttiin 80; yhteydet rajattu puhelimeen ja tietokoneeseen. Basic Auth
  käyttää vain projektin simulaattorin testitunnuksia. Ei firmwarepäivitystä.
- Todellinen puhelin/WLAN/WebView-koe: kirjautuminen, asetustallennus,
  palautuspiste, käynnistysvahvistus/peruutus, simuloitu kastelu ja stop-all,
  anturit, historian 3 kuvaajaa, yhteyskatko ja automaattinen toipuminen,
  selaimeen siirtyminen, kierto, takaisin-painike ja kylmäkäynnistys.
  Android 17 -lupaa ei pyydetty Android 13:ssa. Lopussa kaikki simulaattoripumput pois.
- Havainnot: väärän salasanan jälkeen tilateksti jää epäselväksi (Päivitä
  mahdollistaa uuden kirjautumisen); näytön kierto avaa etusivun uudelleen.
  Ei todettua kaatumista; WebViewn pageerror-lista tyhjä tarkistetussa jaksossa.
  Sovelluskoodia ei muutettu. Tulokset ja testausvelka KAYTTOONOTTOTESTIT.md:ssä.
- Simulaattori jätetty käyttäjän kokeiltavaksi, puhelin yhdistetty siihen.
  Puhelimen kiertoasetukset palautettu ja väliaikainen CDP-porttiohjaus poistettu.
  APK/XML/kuva-aineisto ja simulaattorin loki tulosjuuren android/phone-tests-2026-11-27-
  kansiossa. Android 17-, pilvivarmuuskopiointi-/laitesiirto- ja fyysiset
  ESP32-/pumppukokeet ovat edelleen tekemättä.

## Androidin compileSdk ja targetSdk 37 27.11.2026

- Käyttäjän hyväksymä päivitys: compileSdk 36 → 37, targetSdk 35 → 37,
  Build Tools 36.0.0 → 37.0.0. Vakaa SDK platforms/android-37.0 (r2) ja
  Build Tools asennettu Googlen Android CLI:llä lähdepuun ulkopuolelle.
  minSdk 33 säilyy, samoin AGP 9.5.3, Gradle 9.6.0 ja JDK 17.
- Tarkistettu Android 16/17:n kohdeversiomuutokset virallisista ohjeista.
  Nykyinen WindowInsets- ja OnBackInvokedDispatcher-toteutus vastaa
  reunasta reunaan -asettelun ja takaisin-navigoinnin rajapintavaatimuksia;
  todellinen ulkoasu ja eleet vaativat vielä laitekokeen.
- Android 17 edellyttää ACCESS_LOCAL_NETWORK-lupaa myös WebView-liikenteeltä.
  Manifesti ilmoittaa luvan, connect tarkistaa ja pyytää sen ennen sivulatausta.
  Myöntäminen jatkaa viimeksi valittuun osoitteeseen; epääminen/peruuttaminen
  näyttää ohjeen. Asetuksista myönnetyn luvan jälkeen Päivitä yrittää uudelleen.
  Android 13–16:ssa lupatarkistus ohitetaan eikä uutta lupaa pyydetä.
- Keskeneräinen lupapyyntö tallentuu Activityn tilaan; samanaikaiset
  yhteysyritykset eivät avaa rinnakkaisia lupapyyntöjä. onResume käsittelee
  poistetun luvan, ja WebView-pyynnöt sekä kirjautumisen aloittaminen estetään
  ilman lupaa. Tallennettu host-avain ja varmuuskopioinnin salliminen säilyvät.
- tests/android-permission-regression.ps1 PASS: suorittaa tuotannon
  lupametodit JVM-fixturessa korvattuja Android-rajapintoja vasten. Kattaa
  vanhat API-versiot, myönnön, epäämisen/peruutuksen, rinnakkaiset yritykset,
  uusintayrityksen, luvan poistamisen, callbackit ja pyynnön tilan tallennuksen.
  Tämä on ohjelmallinen simulaatio, ei Androidin käyttöoikeusjärjestelmän koe.
- assembleDebug lintDebug lintRelease --offline PASS. Molemmat lint-raportit
  0 virhettä / 2 varoitusta: SetJavaScriptEnabled ja IconLauncherShape.
  OldTargetApi ja GradleDependency poistuivat. APK:n allekirjoitus,
  minSdk 33, compileSdk/targetSdk 37 ja lähiverkkolupa tarkistettu aapt/apksignerilla.
- Ei puhelinasennusta, Android 17 -lupadialogi-/verkkokoetta tai fyysistä
  kastelukoetta. Android 13–17:n jatkotestit kirjattu android/README.md:hen.
  Firmwarea tai Web-resursseja ei muutettu, eikä ESP32-käännöstä tai siihen
  liittyviä Node-/natiivitestejä ajettu Android-muutoksen vuoksi.

## Androidin varmuuskopioinnin salliminen 27.11.2026

- Käyttäjä päätti sallia sovelluksen tietojen varmuuskopioinnin kokonaan.
  Manifestiin allowBackup=true; dataExtractionRules sisältää tyhjät
  cloud-backup- ja device-transfer-osiot ilman include-/exclude-rajoituksia.
  Tämä korvaa alla kuvatun aiemman varmuuskopiointikiellon.
- Androidin omat rajat (esim. cache/no-backup-hakemistojen poissulku) ja
  puhelimen varmuuskopiointiasetukset määräävät toteutuvan kopioinnin.
  Muutos ei käynnistä varmuuskopiota tai muuta ESP32:n JSON-varmuuskopiointia.
- assembleDebug lintDebug lintRelease --offline PASS; molemmissa lint-raporteissa
  0 virhettä / 4 aiempaa varoitusta. APK:sta tarkistettu allowBackup=true ja
  molemmat siirtotavat ilman sisällön rajoituksia. git diff --check PASS.
  Puhelinasennusta tai todellista varmuuskopiointi-/palautuskoetta ei tehty.

## Androidin pienet lint-korjaukset 27.11.2026

- Kolme tilatekstiä siirretty strings.xml-resursseihin. Yhteysosoite
  sijoitetaan formatoidun resurssin %1$s-paikkamerkkiin. Näkyvät tekstit,
  tallennetun host-asetuksen nimi ja yhteyden muodostaminen säilyvät.
- Lisätty Android 12+:n dataExtractionRules. Sekä cloud-backup että
  device-transfer sulkevat pois kaikkien yhdeksän tallennusalueen sisällön,
  myös laitesuojatun tallennuksen. Tämä täsmentää allowBackup=false-käytäntöä
  laitesiirrossa. Säännöt eivät poista puhelimen tietoja eivätkä koske ESP32:n
  omia JSON-varmuuskopioita. Android 13:n vähimmäisversio säilyy.
- Sääntöjen XML tarkistettu: jokainen yhdeksästä tallennusalueesta esiintyy
  molemmissa siirtotavoissa kerran ja koko sisällön poissulkevalla polulla.
  Muutokset katselmoitu; pumpunohjausta tai Web-resursseja ei muutettu.
- assembleDebug lintDebug lintRelease --offline PASS. Debug ja release:
  0 virhettä / 4 varoitusta (aiemmin 9). SetTextI18n (4) ja
  DataExtractionRules (1) poistuivat ilman tarkistusten ohituksia.
  Jäljellä OldTargetApi, GradleDependency, SetJavaScriptEnabled ja
  IconLauncherShape. APK:n allekirjoitus, manifestin resurssiviittaus ja
  pakatut pilvi-/laitesiirtosäännöt tarkistettu Androidin työkaluilla.
  Ei puhelinasennusta tai laitesiirto-/varmuuskopiointikoetta; ei ESP32-
  käännöstä, Node-/natiivitestejä tai fyysisiä kastelukokeita tässä työssä.

## Android-työkaluketju ja lint 26.11.2026

- Käyttäjän hyväksymä päivitys: AGP 8.13.2 → 9.5.3, Gradle 8.13 → 9.6.0,
  SDK Build Tools 35.0.0 → 36.0.0. JDK 17, compileSdk 36, targetSdk 35 ja
  minSdk 33 (Android 13) säilyvät. Versiot tarkistettu virallisista
  latauspalveluista ja AGP 9.5:n yhteensopivuustaulukosta.
- Gradle-jakelu ladattu virallisesta palvelusta ja SHA-256 varmennettu.
  Työkalut ja kaikki tulokset pysyvät lähdepuun ulkopuolella. Vanhat työkalut
  säilyvät rinnalla; Set-DevEnvironment.ps1 ja build-android.ps1 valitsevat uuden Gradlen.
- XML-varoituksen lähde tarkistettu paikallisista JAR-tiedostoista:
  AGP:n sdklib 31.13.2 sisältää nykyisen SDK-repository-skeeman versiot 1–3,
  uusi sdklib 32.5.3 myös version 4. Varoitusteksti löytyi repository-kirjaston
  SchemaModuleUtil$NamespaceFallbackFilter-luokasta. Erillinen SDK Manager
  ei määrää Gradlen käyttämän lukijan versiota. Uusi käännös ilman varoitusta.
- Rakennusskriptin -Lint ajaa erikseen lintDebug ja lintRelease; pelkkä lint
  valitsi tässä projektissa vain debug-version. Ensimmäinen ajo verkossa
  lataa riippuvuudet, myöhemmät toimivat -Offline-valinnalla.
- assembleDebug PASS uudella työkaluketjulla; assembleDebug lintDebug
  lintRelease --offline PASS. Molemmat raportit 0 virhettä / 9 varoitusta.
  Varoitukset ja jatkotoimet kirjattu android/README.md:hen; baselinea tai
  tarkistusten poiskytkentää ei lisätty. Lint-raportit ja ajolokit tulosjuuren
  android-kansiossa. SDK-paketin asennuksessa sdkmanager ilmoitti oman
  komentonsa vanhentumisesta (jatkossa Android CLI); käännös ei käytä sitä.
- Lähdekatselmointi ja git diff --check kuuluvat tähän varmennukseen.
  Node-/natiivitestejä tai ESP32-käännöstä ei tarvita Androidin työkalumuutokseen.
  Uutta APK:ta ei asennettu puhelimeen; Android-/WebView-laitekokeet ovat vielä tekemättä.

## Käsikirja 20: laatikkokastelu aiheiden yhteyteen 24.11.2026

- Käyttäjän pyytämä uudelleensijoittelu valmis: yleiskuva 1.1, jako 2.4,
  tilakortit ja käsikäyttö 3.1–3.2, historia 4.3, laskenta ja painotuksen
  käyttötarkoitus 5.2, asetukset 6.2, Serial 6.3, varmuuskopiot 6.6–6.7,
  anturivika/varatoiminta 7.3, ohjaus 11.3 ja rajapinta 14.3.
- Uusi julkaisu docs/Versovahdin_kasikirja_20.pdf: 69 sivua. Sisällysluettelo
  muodostuu uudesta sivutuksesta: 78 otsikkoa, 156 linkkiä ja PDF-kirjanmerkit.
  Vanhojen alalukujen ristiviittaukset päivitetty myös taulukoissa.
- Kaikki 69 sivua renderöity Popplerilla ja tarkistettu kuvina; lopulliset
  muuttuneet sivut tarkistettu uudelleen, muut verrattu PNG-tiivisteillä.
  Yhdeksän alkuperäistä kuvaa säilytetty. Kaikkien kappaleiden ja taulukkosolujen
  tekstin löytyminen PDF:stä, painetut TOC-sivunumerot, 156 linkin kohdesivut
  ja kirjanmerkit tarkistuvat koostajan assert-tarkistuksilla.
- Koostaja tools/build-manual.py käyttää version 18 Word-perusosaa ja aiemmin
  hyväksyttyä chapters-tekstiä tools/build-zone-guide.py-tiedostosta suorittamatta
  vanhaa koostajaa. Muokattavat lähteet ja koostotapa selostettu docs/README.md:ssä.
  Vanhat Word/PDF-julkaisut ja erillinen laatikko-ohje säilyvät muuttumattomina.
- README-linkit päivitetty. Tämä työ koski dokumentteja ja niiden PDF-koostajaa;
  firmwarea tai web-resursseja ei muutettu, eikä laitetta käytetty.
- Koostajan tarkistukset ja git diff --check läpäisivät. Laitekokeiden aiempi
  testausvelka säilyy erillisessä käyttöönottopöytäkirjassa.
- Lopullisen PDF:n SHA-256: `227dac25514de6c1d807520282aa7cdffc375b75453649b109ab3d65a28b619c`.


## Vaiheet 6 ja 7 ohjelmallisesti valmiit 24.11.2026

- Käyttäjän pyyntö toteutettu: vaihe 6 valmistui ja sen jälkeen vaihe 7 ajettiin.
  PerZone käytettävissä Web/Serial-valinnalla, Shared jää vanhan/uuden laitteen
  oletukseksi. Käyttöluvat ja kalibroinnit säilyvät erillisinä ja ennallaan.
- Tilakortit, neljän laatikon yhteinen lomake, laskentatavat/painotus, rajat,
  tauot, vikatoiminta, pysäytysvahvistukset, käyttöönotto ja alueiden käsiohjaus.
  Android käyttää samaa Web-UI:ta ja APK-käännös läpäisi offline-tarkistuksen.
- Aluehistoria tunnistaa yksittäiset lähtömuutokset/syyt ja esittää käyrät/CSV:n
  vanhaa tietuerakennetta muuttamatta. Nimen historiallinen etuliite 24 UTF-8-
  tavua on dokumentoitu; täydellinen nimi säilyy alueasetuksissa 32 tavuun asti.
- Käsikirja 19 PDF (63 sivua), erillinen HTML/PDF-luku ja selainohje samasta
  tekstistä. Painotuksen käyttötarkoitus (juuristo 70 / reuna 30) ja rajoitukset
  selitetty. Uudet PDF-sivut renderöity ja katsottu. Word-perusosa 18 säilyy.
- Koko host/natiivi/selainvaikutusalue PASS, myös vanha yhteiskastelu,
  verkkoasetukset, anturisyöttö, koho, hälytykset, historia, NVS ja JSON-v2.
  Tarkat testit ja määrät docs/KASTELUALUEIDEN_HYVAKSYNTA.md:ssä.
- Löydetyt pidemmän kohdetauon, dormantin karsitun keskiarvon ja uuden
  selainohjetaulukon rajatapaukset korjattu ja regressiotestattu. Ei avoimia
  ohjelmallisia estoja tässä rajauksessa.
- Lopullinen N16R8-käännös PASS: 1 167 435 tavua ohjelmaa (37 %),
  76 676 staattista RAMia (23 %). Kaikki 34 firmwarelähdettä vastaavat
  käännettyä koostetta. Binääri-SHA hyväksyntäraportissa.
- Ei flashausta, ESP32-/Android-laitekoetta tai fyysistä pumppu-/anturikoetta.
  Nämä ovat edelleen tekemättä KAYTTOONOTTOTESTIT.md:n mukaan. Oikean laitteen
  dataa tai kytkentöjä ei muutettu. android/design/ on yhä koskematon.
- Nykyinen polku D:\projektit\Versovahti\irrigation. Haara codex/android-client.
  Ohjelmointityö valmis; seuraava käytännön askel on erikseen sovittava
  laitepäivitys ja vaiheittaiset käyttöönottokokeet laitteiston valmistuttua.

## Vaihe 6 valmis ja vaihe 7 käynnissä 24.11.2026

- Vaihe 6 läpäisi lopputestit ja N16R8-käännöksen: 1 167 403 tavua ohjelmaa,
  76 676 tavua staattista RAMia. 34 firmwarelähdettä vastasivat käännettyä
  koostetta hash-arvoiltaan. Tätä seuraava CSS-viimeistely käännetään vielä.
- Vaihe 7 aloitettu käyttäjän hyväksymässä järjestyksessä. Laaja host-ajo PASS:
  217 regressiotapausta, 3 173 001 kosteuslaskennan ja 197 asetusten tarkistusta,
  122 Web API -tarkistusta, verkko/anturit/rele/koho/hälytykset/huolto/historia.
- Natiiviajon kaikki osat PASS: 73 tilakone, 87 siirtymät (myös uusi wrap/max),
  128 todelliset firmwarepolut, 83 Serial, 131 Web/tilakuva, 33 aluehistoria,
  937 tallennus, 206 JSON/bootstrap, 61 palautus ja vanha tallennustransaktio.
- Selaimista perus-UI 66 PASS. System-testin ensimmäinen ajo oli ajallisesti
  epävakaa; erillisessä ajossa verkko-osuus läpäisi ja uuden ohjeen taulukoista
  löytyi puhelimen vaakaylivuoto. Korjattu rivitys, ei verkon tuotantologiikan
  muutosta. Mock-kytkimen muutokset tarkistetaan deterministisellä poll-kutsulla.
- Jäljellä viimeistelty System/ohje ja loput selaintestit, CSS:n sisältävä
  viimeinen firmware, lopullinen hyväksyntäkirjaus ja GitHub-varmistus.
- PDF-käsikirja 19 valmis ja visuaalisesti tarkistettu, Android-käännös PASS.
  Ei flashausta tai laitekokeita. android/design/ edelleen koskematon.

## Vaiheen 6 välitallennus C ohjeet ja käyttöönotto 24.11.2026

- Käsikirja 19 PDF: 63 sivua, uusi luku 15 sivuilta 58–63. Sama ohjeteksti
  tulee selainohjeeseen ja erilliseen HTML/PDF-lukuun. 70/30-juuristo/reuna-
  esimerkki ja painotuksen tarkoitus mukana. Uusi kansi ja kaikki 6 uutta sivua
  renderöity ja katsottu; 56 vanhaa sisältösivua ovat sisältövirroiltaan samat.
  Vanha Word-perusosa säilytetty muuttumattomana. Muokattavaa Word-versiota 19
  ei toimiteta: ympäristön paketoitu DOCX-renderöinti ei sisällä LibreOfficea.
- Android assembleDebug --offline PASS. Fyysisiä puhelin/WebView-kokeita ei tehty.
- Käyttöönottolippu nyt true. Korjattu dormantin Shared-karsitun keskiarvon
  anturimäärä: PerZone voi käyttää 1–2 anturia; paluu Sharediin vaatii sen
  tarvitsemat anturit. Käynnistys ja palautus eivät ylikirjoita toistensa arvoja.
- Lisäksi kohdetilan pidempi jälkitauko huomioidaan siirtymässä molempiin suuntiin.
  Jatkuvan vähimmäistauon lyhennys estetään ja pidennys säilytetään.
- PASS: 217 host-tapausta, 81 siirtymäkoordinaattorin, 128 todellisen firmware-
  polun, 131 Web/tilakuvan, 83 Serialin, 33 historian, 937 tallennuksen,
  206 JSON/bootstrapin ja 61 palautuksen natiivitarkistusta. Vanha natiivin
  historian tallennustransaktion testi myös PASS.
- Ensimmäinen N16R8-käännös PASS 1 167 095 / 76 676 tavua; tämä EI vielä ole
  lopullisen lähdejoukon tulos (viimeiset tauko-/käynnistyskorjaukset sen jälkeen).
  Lopullinen käännös käynnissä. Sen jälkeen vaiheen 7 laaja regressio ja katselmointi.
- Lopullinen vaihe 6 ei vielä kuitattu. Uudet polut ja ohjeet tallennettu, mutta
  ei flashausta, laitekoetta tai pumppukoetta. android/design/ koskematon.

## Vaiheen 6 välitallennus B selainkäyttö 24.11.2026

- web/zones.js tuo yhteisen neljän laatikon lomakkeen Asetukset- ja
  Käyttöönotto-sivuille sekä tilakortit Tila/Anturit/Pumput-sivuille.
- Koko jako tallennetaan atomisena ehdotuksena; luonnos säilyy päivityksissä,
  muualta muuttunut asetus vaatii nykyarvojen latauksen. Pysäytystarve kysytään
  30 s vahvistusikkunassa. Vahvistuksesta pääsee myös suoraan yleiseen offiin.
- Alueen käsikäyttö käyttää uusia kertalipukkeita; vanhat pumppukomennot
  säilyvät rinnalla. Yhteyskatko estää käynnistyksen; off pysyy tarjolla.
- Historia näyttää aluekäyrät ja tapahtumaselitteet. CSV säilyttää ensimmäiset
  23 kenttää ja lisää aluekentät. Nimet käsitellään tekstinä ja CSV-kaavat suojataan.
- PASS: 52 uutta aluekäyttöliittymän ja 12 aluehistorian selaintarkistusta
  kolmessa koossa; 81 vanhaa asetus-/anturitarkistusta, 49 käyttöönoton
  tarkistusta ja vanha historian selaintesti. Natiivin alue-Web-testin määrä
  131, mukana laajennetun JSON-vastauksen kokoraja.
- Työkalujen paikallinen testilaite on tools/preview-zones.cjs; se ei korvaa
  natiivisti testattua firmwarea tai oikeaa laitetta. Web-resurssit generoitu
  14 lähteestä. Käyttöönottolukko edelleen false.
- Seuraavaksi ohjeet ja käsikirja, Android-käännös, käyttöönoton avaus sekä
  koko firmware. Vaihe 6 kesken, vaiheeseen 7 ei vielä siirrytty.

## Vaiheen 6 välitallennus A tilatiedot ja historia 24.11.2026

- Käyttäjä hyväksyi vaiheen 6 sekä sen jälkeen vaiheen 7, jos vaihe 6 onnistuu.
- zone_status.h lisää read-only-aluekuvan: tila/syy, kosteus ja ikä, varatoiminta,
  käytetyt anturit, oma jäljellä oleva käyntiaika ja jälkitauko. GET ei tee mittausta.
- zone_history.h lisää tietuetyypit 12–15 muuttamatta HistoryRecord-rakennetta,
  vanhojen tyyppien merkityksiä, CRC:tä tai tiedostomuotoa. Alueen lähtömuutokset
  kirjataan GPIO-sovittimen muutoksesta, myös muiden pumppujen vielä käydessä.
- Historiassa mukana alueen ja pumpun tunnus, päätösarvo ja asetukset sekä
  nimen UTF-8-etuliite (enintään 24 tavua; täydellinen nimi säilyy asetuksissa).
- PASS: 130 alue-Web/tilakuva- ja 33 aluehistoriatarkistusta natiivisti sekä
  116 firmwarepolun tarkistusta. Yhteiset regressiot ajetaan tämän tallennuksen
  yhteydessä. Käyttöönotto vielä lukittu, firmwarekäännös tämän vaiheen lopussa.
- Seuraavaksi Web-näkymät, historian tulkinta/CSV, ohjattu käyttöönotto,
  Androidin varmennus ja käsikirjapäivitys. Vaihe 6 on kesken.

## Vaihe 5 valmis: komennot ja hallitut siirtymät 24.11.2026

- Web ja Serial käyttävät samaa validoitua asetusmuutoskoordinaattoria,
  NVS-tallennusta, pumppujen pysäytystä ja jälkitaukojen säilytystä.
- Pysäytystä vaativa muutos tarjoaa hyväksynnän/peruutuksen. Vahvistus sidotaan
  täsmälliseen kohteeseen, lähtötilaan ja kanavaan, ja kulutetaan ennen I/O:ta.
  Pumppujen tuore tila, lukot ja käyttöluvat tarkistetaan toteutushetkellä.
- Uusi paikallinen käsiohjaus ei pidennä muiden alueiden turva-aikaa. Vanha
  on/off-ohjaus säilyttää yhteisen MANUAL-jakson. Pysäytys mitätöi myös uudet
  Web-käynnistyslipukkeet. Virheellinen tai epäselvä tallennus lukitsee kastelun.
- PASS: natiivit C++-tarkistukset 73 (tilakone), 62 (muutoskoordinaattori),
  116 (todelliset firmwarepolut), 111 (Web-aluekomennot), 83 (Serial),
  936 (tallennus), 206 (JSON/bootstrap) ja 57 (palautus).
- PASS: 215 host-tapausta, 122 Web-suojaus/API-tarkistusta, 28 kastelutilan,
  27 hälytysten ja 28 kytkinten tarkistusta sekä anturisyötön, säiliövahdin,
  historian huollon, osiojaon ja Web-resurssien regressiot.
- Koko ESP32-S3 N16R8 -käännös PASS: ohjelma 1 150 503 tavua (36 %),
  staattinen RAM 76 476 tavua (23 %). Työkaluketju ennallaan: esp32 3.3.12,
  ADS1X15 0.6.2, Bounce2 2.71. Kaikki 31 firmwarelähdettä vastasivat
  käännettyä lähdekoostetta hash-vertailussa. Ei flashausta tai fyysisiä kokeita.
- Dokumentointi: docs/KASTELUALUEIDEN_KOMENNOT.md, WEB_API.md sekä
  KAYTTOONOTTOTESTIT.md:n erikseen tekemättömiksi merkityt tulevat laitekokeet.
- Käyttöönottolukitus edelleen false. Seuraava vaihe 6 aloitetaan alueiden
  read-only-tilakuvasta ja historiasta, sitten Web/Android/ohjattu käyttöönotto
  sekä käyttöohjekirjan painotetun keskiarvon tarkoitus (juuristo 70 / reuna 30).
  Sol Korkea sopii backendin yhdistämiseen; tekstit ovat kevyempiä tehtäviä.
- Nykyinen polku D:\projektit\Versovahti\irrigation, haara codex/android-client.
  Älä aloita toteutettuja vaiheita uudelleen. Muutoksiin kuulumaton
  android/design/ on edelleen koskematon ja Gitin ulkopuolella.

## Vaiheen 5 välitallennus E: Serial-komennot 24.11.2026

- zone_serial.h: zones, zone mode, zone on/off, zone set, zone confirm ja
  zone cancel. Tarkat numerot, UTF-8-nimet sekä jaot validoidaan ennen vaikutuksia.
- Toiminnallinen muutos tarjoaa pysäytysvahvistuksen; nimi tallentuu käynnin
  aikana. Uusi paikallinen käsikäyttö säilyttää muiden alueiden ajastimet.
- PASS: 83 Serial-käsittelijän natiivitarkistusta, 116 firmwarepolun tarkistusta,
  215 host-tapausta (myös todellinen parseCommand-reititys) ja 122 Web-tarkistusta.
- Seuraavaksi koko ESP32-S3 N16R8 -firmwarekäännös ja vaiheen 5 loppuregressiot.
  Käyttöönotto edelleen lukittu. Vaihe 6: UI, tilatiedot, historia ja käyttöohje.
  Ei flashausta tai fyysisiä kokeita.

## Vaiheen 5 välitallennus D: Web-rajapinta 24.11.2026

- Uusi GET /api/zones sekä prepare/commit/cancel ja alueen ticket/manual.
  Vahvistus sidotaan tarkkaan kohteeseen, lähtötilaan ja käyttökanavaan.
  Käyttöönottolukko säilyy; uusia selainlomakkeita ei vielä ole.
- Uudet lipukkeet mitätöityvät samoilla pysäytys-/turvatoimilla kuin vanhat.
  Shared-siirtymätauon tilanäyttö ottaa siirretyn jälkitauon huomioon.
- PASS: 111 uuden API-polun natiivitarkistusta oikealla cJSONilla ja
  tuotannon ohjausfunktioilla, 116 firmwarepolun C++-tarkistusta,
  122 Web-suojaus/API-tarkistusta ja 28 kastelutilan tarkistusta.
- Seuraavaksi Serial-komennot, yhteiset regressiot ja koko firmwarekäännös.
  Ei flashausta tai fyysisiä kokeita. android/design/ jätetty koskematta.

## Vaiheen 5 välitallennus C: tuotannon komentojen sovitin 24.11.2026

- zone_commands_runtime.h liittää muutoskoordinaattorin NVS-tallennukseen,
  pumppujen pysäytyksiin ja aluekohtaiseen käsiohjaukseen. Shared-siirtymän
  vähimmäistauko säilyy erillisenä RAM-tietona; käsiohjaus ei poista sitä.
- Shared-tilan toiminnalliset alueasetusten muutokset pysäyttävät vahvistettuina
  koko yhteisen kastelun. PerZone-tilassa pysäytetään vain vaikutusalueen pumput.
  Nimen muutos ja pois käytöstä olevan luonnoksen muutos eivät pysäytä muita.
- Käsikäytössä toistettu on ei nollaa aikaa; uusi paikallinen käsijakso toimii
  muiden automatiikan rinnalla. Vanhan yhteisen MANUAL-jakson aikana uusi
  aluekohtainen käynnistys hylätään, kunnes vanha käsijakso on pysäytetty.
- PASS: 116 todellisen firmwarepolun ja 62 muutoskoordinaattorin C++-tarkistusta
  sekä 211 nykyisen logiikan host-tapausta. Ei vielä koko firmwarekäännöstä.
- Seuraavaksi Web-/Serial-komennot ja tarkat vahvistukset, Shared-tilan
  siirtymätauon näyttö, reittien suojaukset ja lopullinen firmwarekäännös.
  Vaihe 5 on kesken, eikä uusia reittejä vielä ole. Käyttöönotto edelleen lukittu.


## Vaiheen 5 välitallennus B: muutoskoordinaattori 24.11.2026

- Käyttörajan jälkeen jatkettu samasta työpuusta. zone_changes.h sisältää
  puhtaan, I/O-sovittimella testatun asetusten muutoskoordinaattorin.
- Valmistelu sitoo vahvistuksen täsmälliseen kohdeasetukseen ja lähtötilaan.
  Vahvistus on voimassa 30 s. Toteutushetkellä tarkistetaan tuore pumpputila;
  sillä välin alkanut kastelu vaatii pysäytysvahvistuksen. Pyyntö kulutetaan
  ennen pysäytystä/tallennusta eikä uusinta toista vaikutuksia.
- Jälkitaukoja säilytetään sekä pumpun että laatikon vaihdon yli. Tauon
  lyhentäminen tai käsikäytön ohitus ei poista siirrettyä vähimmäistaukoa.
  Nimen muutos ei vaadi kastelun pysäyttämistä. Virheellinen tai vanhentunut
  pyyntö ei tallenna asetuksia; epäselvä kirjoitusvirhe edellyttää kastelulukkoa.
- PASS: 62 muutoskoordinaattorin, 73 aluetilakoneen ja 94 firmwarepolun
  natiivia C++-tarkistusta. Uutta koko firmwarekäännöstä ei vielä tehty.
- Vain testattu komentologiikan pohja on tallennettu. Tuotannon I/O-sovitin,
  jaettu Shared-tilan siirtymätauko, Serial-/Web-reitit sekä niiden testit
  ovat seuraavana. ZONE_CONTROL_IMPLEMENTED=false säilyy. Vaihe 5 on kesken.


## Vaiheen 5 välitallennus A: aluetilakoneen käsikäyttö 23.11.2026

- Käyttäjä pyysi jatkamaan työtä ja tallentamaan usein. Aluetilakoneeseen
  lisätty oma Manual-tila ja startManual: yhden alueen käsikäyttö ei pysäytä
  muita alueita eikä uusittu käynnistys tai auto->manual pidennä pumpun budjettia.
- Paikallinen käsikäyttö ei lopu tavoitekosteuteen tai anturivikaan; pumpun
  käyttölupa, lataus-/huoltolukot ja enimmäisaika pysyvät voimassa. Säiliövahti
  estää vain automatiikan, kuten nykyisissä käsikomennoissa. Paikallisen
  käsijakson lopetus aloittaa alueen oman jälkitauon automatiikkaa varten.
- PASS: 73 puhtaan aluetilakoneen ja 94 nykyisen firmwarepolun C++-tarkistusta.
  Uutta koko firmwarekäännöstä ei vielä tehty. Ei flashausta tai laitekokeita.
- Tämä on rajattu välitallennus, EI vaiheen 5 valmistuminen. Komennot eivät
  vielä kutsu uutta käsikäyttöä, ja ZONE_CONTROL_IMPLEMENTED=false säilyy.
- Seuraavaksi yhteinen komentologiikka: kohteen validointi, odottavan muutoksen
  sitominen täsmälliseen kohdeasetukseen, pysäytysvahvistus, atominen
  pysäytys/vaihto, aikabudjettien/jälkitaukojen siirto ja tallennusvirheiden lukitus.
  Sen jälkeen adapteri, Serial-/Web-reitit ja niiden vahvistukset/testit.


## Tallennuskäytäntö ja tarkka jatkokohta 23.11.2026

- Käyttäjä pyysi tallentamaan edistymisen riittävän usein tokenien tai
  kontekstin loppumisen varalta. Tallenna kehitysmuistioon myös pitkän vaiheen
  sisällä: tehdyt muutokset, ajetut testit, keskeneräiset asiat ja seuraava askel.
  Tee rajattu commit ja push tarkistetusta, testatusta osakokonaisuudesta;
  koko pitkän vaiheen valmistumista ei tarvitse odottaa. Keskeneräistä
  integraatiota ei merkitä valmiiksi tai aktivoida pelkän välitallennuksen vuoksi.
- Projektipolku D:\projektit\Versovahti\irrigation, haara codex/android-client.
  Viimeisin ohjelmakoodin valmis tallennuspiste on 6b0c519 (vaihe 4),
  joka on lähetetty ja varmistettu GitHubista. Vaihetta 5 ei ole aloitettu.
- Seuraavaksi työjärjestyksen vaihe 5: yhteinen komentologiikka, laatikon
  käsikäyttö, hallitut tilanvaihdot, turvallinen asetustallennus ja niiden
  regressiot; tämän jälkeen Serial-/Web-rajapinnat. Sol Korkea on valittu.
- Lue docs/KASTELUALUEIDEN_TYOSUUNNITELMA.md ja
  docs/KASTELUALUEIDEN_OHJAUS.md sekä nykyiset zone_controller.h,
  zone_control_runtime.h, zone_runtime.h ja komento-/vahvistuspolut ennen jatkoa.
- Nykyinen aluetilakone omistaa vain automaattiohjauksen. Vanhojen
  käsikomentojen haltuunotto keskeyttää sen ja käyttää vanhaa yhteistä
  käsijakson ajastinta. Uuden laatikkokohtaisen käsikäytön suunnittelussa
  huomioi muiden alueiden toiminta ja jo kuluneet pumppuajat erikseen.
- Tilaa vaihdettaessa ja asetuksia tallennettaessa validoi kohde ensin,
  vahvista tarvittava pysäytys, estä väliin tuleva automaattikäynnistys ja
  säilytä käyntiaikarajat sekä jälkitauot. Testaa myös peruutus ja toistettu pyyntö.
- ZONE_CONTROL_IMPLEMENTED=false on edelleen tarkoituksella lukittu.
  Älä poista lukitusta ennen komentojen, tilanvaihdon, tilatietojen ja historian
  sovittamista. Vain JSON-v2 on tuettu; käyttäjä poisti v1-vaatimuksen.
- Viimeisin varmennus: 53 tilakoneen ja 94 firmwarepolun natiivia C++-tarkistusta;
  nykyiset kohdennetut regressiot PASS. N16R8-käännös PASS: ohjelma
  1 142 171 tavua, staattinen RAM 75 636 tavua. Ei flashausta tai laitekokeita.
- Natiivikokeita varten aseta ZIG polkuun
  .tools/zig-x86_64-windows-0.15.2/zig.exe sekä ZIG_GLOBAL_CACHE_DIR=
  .build-native/zig-global ja ZIG_LOCAL_CACHE_DIR=.build-native/zig-local
  (käytä absoluuttisia polkuja). CJSON_DIR:n paikallinen oletus on
  .tools/cjson-1.7.19. Riippuvuudet ovat Gitin ulkopuolella.
- Firmwarekäännöksen puhdas lähdekooste on .build-zone-final/irrigation ja
  build-polku .build-zone-final/out. Kopioi muuttuneet root-headerit, .ino
  ja partitions.csv koosteeseen ennen käännöstä; älä kopioi kaikkia työkalu-
  ja aiempia build-hakemistoja. Vertaa lopullinen lähdejoukko käännökseen.
- android/design/ on käyttäjän ennestään keskeneräinen, Gitin ulkopuolinen
  hakemisto. Sitä ei ole muutettu eikä sisällytetä tämän työn committeihin.
- Tämä päivitys on jatkokohdan tallennus, ei vaiheen 5 toteutuksen aloitus.


## Laatikkokohtainen automaattiohjaus, vaihe 4, valmis 23.11.2026

- Käyttäjä pyysi jatkamaan seuraavaan vaiheeseen. zone_controller.h toteuttaa
  puhtaan aluetilakoneen ja zone_control_runtime.h liittää sen automaattisiin
  ADC-kierroksiin, GPIO-ohjaukseen ja nykyisiin turvatarkistuksiin.
- Aluekohtaiset kuivuusvahvistukset, mittausten kelpoisuus, kastelun alkuajat,
  aikabudjetit ja jälkitauot. Uusi käynnistys tai turvarajan nosto ei pidennä
  jo käynnissä olevan pumpun aikaa. Yhteinen anturisyöttö ja lepoväli säilyvät.
- Anturivika estää oletuksena alueen kastelun. Valittu varatoiminta käyttää
  ehjää anturia; module-/I2C-vika estää kaikki siitä riippuvat alueet.
  Kierroksella havaittu muunninvika ei kuittaannu myöhemmän kanavan onnistumisesta.
- Näyttömittaus ei vahvista kuivuutta tai käynnistä pumppuja; sen virhe voi
  pysäyttää tai siirtää käyvän alueen varatoimintaan. Tähän saa käyttää vain
  toisen anturin tuoretta automaattinäytettä sen alkuperäisellä aikaleimalla.
- Tuoreen automaattimittauksen raja on 5 s. Vikaantunut anturi palautetaan
  normaaliin sääntöön kolmella kelvollisella automaattikierroksella vähintään
  1 s välein. Hälytys säilyy toipumiseen asti; mittaamatonta tai pois käytöstä
  olevaa anturia ei merkitä pelkän puuttuvan näytteen vuoksi vialliseksi.
- Vanhat käsiohjauspolut keskeyttävät automaattiohjauksen omistuksen ja
  säilyttävät yhteisen käsijakson turva-ajan. Alueiden uudet käsikomennot
  ja hallitut tilanvaihdot kuuluvat seuraavaan vaiheeseen.
- PASS: 53 natiivia tilakone- ja 94 ADC-/ohjaus-/hälytysintegraatiotarkistusta.
  Integraatiotesti kääntää todelliset .ino-funktiot ja hälytysehtojen keräimen
  simuloidulla ADC:llä, kellolla ja GPIO:lla. Lisäksi nykyiset 211 host-tapausta,
  anturisyöttö, kytkinmockit, säiliövahti, hälytykset, tilatiedot, historian huolto,
  117 Web API -tarkistusta, Web-resurssit ja osiojako PASS.
  Tallennuksen/palautuksen natiivit regressiot 936 + 206 + 57 PASS.
- Koko N16R8-firmwarekäännös PASS: esp32 3.3.12 / ADS1X15 0.6.2 / Bounce2 2.71;
  ohjelma 1 142 171 tavua (36 %), staattinen RAM 75 636 tavua (23 %).
  Lopullinen lähdejoukko verrattiin käännettyyn lähdekoosteeseen.
- Ei flashausta, oikeita anturimittauksia tai pumppu-/relekokeita. Fyysiset
  turvarajat, GPIO:t, releiden napaisuus, NVS-muoto ja historia eivät muuttuneet.
- ZONE_CONTROL_IMPLEMENTED=false säilyy. Laatikkotilaa ei vielä hyväksytä
  käynnistyksessä tai palautuksessa eikä voi ottaa käyttöön käyttöliittymästä.
  Komennot, tilanvaihdot, aluekohtaiset tilatiedot ja historian tapahtumasyyt
  on tehtävä ennen aktivointia. Käyttöliittymä ja käsikirja viimeistellään myöhemmin.
  Lisätiedot: docs/KASTELUALUEIDEN_OHJAUS.md. Seuraavana työjärjestyksen vaihe 5.


## Tarpeeton JSON-v1-palautustuki poistettu 23.11.2026

- Käyttäjän mukaan version 1 varmuuskopioita tai palautuspisteitä ei ole,
  eikä niitä tarvitse pystyä palauttamaan. Tämä korvaa aiemman JSON-v1-
  yhteensopivuusvaatimuksen; historialliset merkinnät säilytetään taustaksi.
- Palautuslukija ja selain hyväksyvät vain version 2. V1-tuonnin oletusten
  muodostus poistettu. Simulaattori, API-kuvaus ja selainohje päivitetty.
  Testit varmistavat edelleen v2-palautuksen ja ei-tuetun version hylkäyksen.
- Tämä koskee JSON-varmuuskopiota, palautuspistettä ja palautuslokin sisältöä.
  Nykyisten NVS-asetusten latausta, alueblobin omaa tietueversiota,
  kalibrointeja tai historian tallennusmuotoa ei muutettu.
- PASS: 57 natiivia C++-varmuuskopio-/palautuslukija-/lokitarkistusta,
  211 host-tapausta, 117 Web API -tarkistusta, 81 asetussivun selaintarkistusta
  kolmessa näyttökoossa ja kaikkien 13 generoidun Web-resurssin vastaavuus.
- N16R8-firmwarekäännös PASS: esp32 3.3.12, ADS1X15 0.6.2 ja Bounce2 2.71.
  Ohjelma 1 138 619 tavua (36 %), staattinen RAM 75 324 tavua (22 %).
  Ei flashausta tai laitekokeita. Seuraava työvaihe on edelleen alueohjaus.


## Alueasetusten integraatio valmis, vaihe 3B, 23.11.2026

- Käyttäjä hyväksyi integraatioluonnoksen soveltamisen, regressiot ja
  firmwarekäännöksen. Aiempi automaattisen tarkistuksen hyväksyntäeste on
  ratkaistu nimenomaisella hyväksynnällä; luonnosta ei tarvitse soveltaa uudelleen.
- Firmware lataa alueet palautuslokin jälkeen ennen ohjauksen aloitusta.
  Pysyvä adopted-merkintä erottaa vanhan asennuksen kadonneesta alueblobista.
  Virheet lukitsevat kastelun. Vahvistettu palautus ja factory voivat korvata
  vioittuneen alueblobin; tavallinen tallennus ei korvaa sitä hiljaisesti.
- Varmuuskopiot ja palautuspisteet käyttävät v2-muotoa. V1-tuonti säilyy ja
  muodostaa yhteistilan aluejaon tuoduilla rajoilla/tauolla. Loki poistetaan
  vasta kaikkien asetusten tallennuksen jälkeen. Palautuslukija erotettiin
  config_restore_reader.h:ksi, jotta tuotannon koodi voidaan testata C++:na.
- Selain hyväksyy v1/v2-tiedostot; palautuksen ja vastauspuskurin raja 12 KiB,
  palautus-JSON:n syvyys enintään 5. Muut komennot ja suojaukset säilyvät.
  Selainohje, WEB_API.md, testilaite ja generoidut Web-resurssit päivitetty.
- PASS: 936 NVS-/käynnistys-/tehdaspalautuksen C++-tarkistusta,
  206 JSON-/bootstrap-tarkistusta ja 58 tuotannon varmuuskopio-/palautuslukijan
  ja palautuslokin C++-tarkistusta. NVS ja tallennusrajapinnat ovat simuloituja;
  cJSON on oikea. Verkkoasetusten validointi testataan omissa regressioissa.
- PASS: 211 refactor-host-tapausta, 117 Web API -tarkistusta, 81 asetussivun
  selaintarkistusta kolmessa näyttökoossa (v1/v2 ja palautuspisteet),
  anturisyöttö-, fyysisten hallintakytkinten mock-, säiliövahti-, hälytys-,
  historian huolto-, kastelutila-, osiojako- ja Web-resurssiregressiot.
- Koko N16R8-firmwarekäännös PASS: esp32 3.3.12, ADS1X15 0.6.2, Bounce2 2.71;
  ohjelma 1 138 667 tavua (36 %), staattinen RAM 75 324 tavua (22 %).
  Käännös tehtiin puhtaasta lähdekoosteesta, jonka headerit ja .ino verrattiin
  lopullisiin lähteisiin. Ei flashausta, oikeita anturimittauksia tai pumppukokeita.
- Vaihe 3 on valmis; seuraavana vaihe 4: laatikkokohtaiset mittaukset ja
  pumppuohjaus. ZONE_CONTROL_IMPLEMENTED=false estää vielä laatikkotilan
  lataamisen ja palautuksen. Nykyinen yhteiskastelu ja sen turvarajat säilyvät.
  Varsinaisen uuden kastelutavan käyttöliittymä ja käsikirja tehdään myöhemmin.


## Vaihe 3B: JSON ja bootstrap testattu, integraatio odottaa hyväksyntää 23.11.2026

- zone_json.h lukee ja kirjoittaa alueasetusten JSON-osion tarkasti validoiden.
  Virhe ei muuta RAM-kohdetta. zone_bootstrap.h erottaa vanhan asennuksen
  alueiden käyttöönotosta; merkintä tehdään ennen ensimmäistä blobia, joten
  katkennut käyttöönotto tai myöhemmin kadonnut blob ei palauta yhteistilaan.
- PASS: 206 C++-tarkistusta oikealla cJSON 1.7.19:llä ja simuloidulla tallennuksella.
  Kirjaston lähteet ladattiin virallisesta DaveGamble/cJSON v1.7.19 -julkaisusta
  Gitin ulkopuoliseen .tools/cjson-1.7.19-hakemistoon vain testiriippuvuudeksi.
  Lisäksi 905 tallennuspohjan C++-tarkistusta ja 116 Web API -regressiota PASS.
- Automaattinen hyväksyntätarkistus esti integroidun muutoskomennon:
  käynnistys, NVS-käyttöönotto, varmuuskopio/palautus, HTTP-rajat ja Web-resurssit
  muodostivat sen mukaan liian laajan pysyvän vaikutusalueen yhteen hyväksyntään.
  Estettyä komentoa ei suoritettu eikä sitä kierretä pienemmiksi soveltamisiksi.
- Turvallisena vaihtoehtona valmisteltiin vain tarkasteltava muutosluonnos:
  docs/KASTELUALUEIDEN_INTEGRAATIO_LUONNOS.patch. git apply --check PASS;
  patchia EI sovellettu. Nykyiset firmwarelähteet ja käyttöliittymä ovat ennallaan.
- Luonnos yhdistää v2-varmuuskopion, v1-palautuksen yhteistilan oletukset,
  alueiden tallennuksen osaksi palautuslokia, käynnistyksen latauksen,
  eksplisiittisen tehdaspalautuksen alueille ja selaimen v1/v2-tuen.
  Laatikkotila pysyy capability-lukittuna, kunnes ohjaus on toteutettu.
- Luonnos ei ole vielä integraatiotestattu tai firmwarekäännetty. Soveltamisen
  jälkeen päivitetään testien riippuvuudet ja rajat, generoidaan Web-resurssit,
  ajetaan palautus-/virheregressiot sekä käännetään N16R8-firmware.
- Ennen luonnoksen soveltamista pyydetään käyttäjältä tarkistuksen edellyttämä
  nimenomainen hyväksyntä. Ei flashausta tai fyysisiä kokeita.


## Alueasetusten tallennuspohja, vaihe 3A, 23.11.2026

- Käyttäjä ilmoitti valinneensa Sol Korkean; tallennuksen työvaihetta jatkettiin.
- zone_storage.h: erillinen 200 tavun versioitu tietue, CRC-32, kanoninen
  esitys, UTF-8- ja semanttinen validointi. Virheellinen dekoodaus ei muuta RAMia.
- zone_nvs.h: oma zonecfg/current-blob, commit ja takaisinluku. Puuttuva tietue
  erotetaan muista virheistä. Virheellistä tai uudemman version tietuetta ei
  ylikirjoiteta. Kirjoitusvirheestä ei luvata rollbackia; uusi tieto voi olla tallessa.
- Ohje ja jatkotyöt: docs/KASTELUALUEIDEN_TALLENNUS.md. Vaihe 3B on edelleen
  avoin: JSON-v2, v1-tuonnin oletukset, palautuspiste/loki ja NVS-käynnistysintegraatio.
  Firmware ei vielä sisällytä uusia moduuleja. Vanhoja NVS-avaimia, varmuuskopioita
  tai historiaa ei muutettu; tämä ei ole koko työjärjestyksen vaiheen 3 valmistuminen.
- PASS: 905 natiivia C++-testiä, mockattu NVS ja oikea tuotannon codec/sovitin.
  Siirrettävä Zig 0.15.2 ladattiin viralliselta ziglang.org-palvelimelta
  Gitin ulkopuoliseen .tools-hakemistoon. Ei järjestelmäasennusta.
- PASS: erillinen ESP32-S3-objektikäännös C++11:llä (NVS-testideklaraatiot),
  197 aluemallin host-tarkistusta, kosteuslaskennan regressiot, 210 refactor-
  host-tapausta, 116 Web API -tarkistusta ja historian huoltoregressiot.
  Ei koko firmwarekäännöstä, flashausta, laiteyhteyttä tai fyysisiä kokeita.


## Aluemallin toinen työvaihe valmis 23.11.2026

- Käyttäjä ilmoitti valinneensa Sol Keskitason ja antoi luvan jatkaa.
- zone_settings.h: eristetty RAM-aluemalli, eksplisiittinen oletusjaon alustus,
  paikallinen ja koko aluejoukon validointi. Ei nykyisen firmwaren integraatiota,
  NVS-/JSON-muutoksia, käyttölupien muutoksia tai pumppuohjausta.
- Vaikutuskartoitus: docs/KASTELUALUEIDEN_VAIKUTUSKARTOITUS.md.
  Erityishuomiot: historian päättymissyy riippuu nykyisestä yhteisestä tilasta
  ja ajastimesta; JSON-palautus hyväksyy tarkasti version 1 ja kenttämäärät.
- PASS: 197 aluemallin host-tarkistusta (rajattu tuotannon C++ -> JS),
  erillinen ESP32-S3-objektikäännös C++11:llä ja varoitukset virheinä.
  Aiemmat kosteus-, refactor-, sensor-power- ja hardware-controls-regressiot PASS.
  Ei natiivia host-C++-suoritusta, koko firmwarekäännöstä tai laitekokeita.
- Pysähdytään ennen työjärjestyksen vaihetta 3. Suositellaan Sol Korkeaa
  asetusten yhteensopivuuden, versionhallinnan ja virheenkestävän palautuksen
  suunnitteluun sekä toteutukseen. Käyttäjälle ilmoitetaan nostokohdasta.


## Laatikkokastelun vaiheistettu aloitus 23.11.2026

- Käyttäjä pyysi työjärjestystä, kevyelle mallille sopivien töiden aloittamista
  ja ilmoitusta ennen enemmän päättelyä vaativaa seuraavaa työtä. Tämä ohje
  korvaa aiemman toteutuksen odotuksen tämän vaiheistuksen osalta.
- Työjärjestys ja jatkamiskohta: docs/KASTELUALUEIDEN_TYOSUUNNITELMA.md.
- Ensimmäinen eristetty vaihe valmis: zone_moisture.h laskee 1–2 anturin
  keskiarvon, kuivimman, märimmän tai painotetun keskiarvon. Virhesyöte antaa
  -1. Yhden anturin varatoimintaa ei tehdä hiljaisesti laskentamoduulissa.
  Nykyinen firmware ei vielä sisällytä tai kutsu moduulia.
- PASS: uusi testi 3 173 001 aritmetiikkatarkistusta tuotannon C++-rungon
  rajatulla JS-käännöksellä. Nykyiset refactor-, sensor-power-, hardware-controls-
  ja web-assets-regressiot läpäisty. Moduulin erillinen objektikäännös ESP32-S3:lle
  läpäisty (C++11, -Wall -Wextra -Werror). Ei natiivia C++-testisuoritusta,
  koko firmwarekäännöstä tai laitekokeita. Julkaistua käyttöohjekirjaa ei muutettu.
- Seuraava työ on vaikutuskartoitus ja aluemallin integroinnin suunnittelu.
  Suositellaan Sol vähintään keskitasoisella päättelyllä, pumppuohjaukseen,
  tallennukseen ja palautumiseen korkeaa päättelytasoa. Pysähdytään tähän
  ennen integraatiotyötä ja kerrotaan käyttäjälle. Mallia ei vaihdettu automaattisesti.


## Hyväksytyt lisäperiaatteet ja toteutuksen odotus 23.11.2026

- Käyttäjä hyväksyi alla olevat neljä ehdotusta mutta ohjeisti:
  ”Älä aloita heti toteutusta.” Laatikkokohtaisen kastelun ohjelmointia
  ei aloiteta tämän hyväksynnän perusteella; odotetaan erillistä
  aloitusohjetta. Tämä uudempi rajaus on voimassa aiemmasta laajasta
  projektivaltuutuksesta huolimatta. Suunnittelupäätökset tallennetaan.
- Pumpun enimmäiskäyntiaika: nykyinen yhteinen turvaraja säilyy.
  Laatikkokohtaisessa tilassa jokaisen pumpun kulunut käyntiaika lasketaan
  erikseen, eikä toisen pumpun käynnistyminen pidennä muiden sallittua aikaa.
  Yhteiskastelun ja nykyisen käsikäytön yhteisen turva-ajastimen säännöt
  säilytetään aiempien yhteensopivuuspäätösten mukaisesti.
- Laatikon käsikastelu: jokaiselle laatikolle oma käynnistys ja pysäytys.
  Nykyiset kaikkien pumppujen käsiohjauskomennot säilyvät.
- Asetusten muuttaminen kastelun aikana: kyseisen laatikon kasteluun
  vaikuttava muutos edellyttää sen pysäyttämistä. Käyttöliittymä tarjoaa
  vahvistettavan pysäytyksen ja tallennuksen yhdessä. Nimeä voi muuttaa
  kastelun aikana. Yhteisiin asetuksiin ja laitejaon muutoksiin vaikuttavat
  alueet huomioidaan toteutussuunnittelussa; muutos ei saa ohittaa turvarajoja.
- Anturin toipuminen: valittuun normaaliin laskentatapaan palataan
  automaattisesti kelvollisten mittausten varmistuttua. Hälytyksen käsittely
  noudattaa nykyisiä kuittaussääntöjä. Tallennetut painot ja päätössäännöt
  säilyvät myös yhden anturin varatoiminnan aikana.
- Toimintatavan vaihdon jälkitaukojen siirto voidaan suunnitella teknisenä
  yksityiskohtana siten, ettei vaihtaminen mahdollista jälkitauon ohittamista
  tai heti uutta kastelua. Erillistä valintaa ei tähän tarvita.
- Toteutusvaiheen tarkistuksiin lisätään erilliset pumppuajat, toistuvat
  käynnistykset, laatikon ja kaikkien pumppujen käsiohjaus, asetusten
  pysäytys/tallennus ja peruuttaminen sekä anturin toipuminen ja paluu
  painotettuun tai muuhun normaaliin laskentatapaan.
- Tämä päivitys koskee vain suunnittelumuistiota. Firmwarea, käyttöliittymiä
  tai julkaistua käyttöohjekirjaa ei vielä muuteta eikä laitekokeita tehdä.


## Hyväksytty toimintatavan vaihto ja ohjattu pysäytys 23.11.2026

- Käyttäjä korjasi aiempaa päätöstä: käyttäjän ei tarvitse tietää pysäyttää
  pumppuja erikseen ennen toimintatavan vaihtamista. Tämä päätös korvaa
  aiemman pelkkään hylkäykseen ja erilliseen pysäytykseen perustuvan käyttökulun.
- Kun yhteiskastelusta vaihdetaan laatikkokohtaiseen tilaan tai päinvastoin
  pumppujen käydessä, käyttöliittymä tarjoaa vahvistettavan toiminnon
  ”Pysäytä kastelu ja vaihda tila” sekä mahdollisuuden perua. Tarjous koskee
  sekä automaatti- että käsikäytössä käynnistettyjä pumppuja.
- Pelkkä tilan valitseminen tai vahvistuksen peruuttaminen ei pysäytä
  kastelua eikä muuta toimintatapaa. Käyttäjän vahvistettua pysäytetään
  kaikki pumput hallitusti ja sen jälkeen vaihdetaan valittuun tilaan.
  Jos pumput ovat jo pysähtyneet, erillistä pysäytystä ei tarvita.
- Varsinainen tilan vaihto tehdään edelleen vain pumppulähtöjen ollessa pois.
  Pysäytys ja vaihto käsitellään yhteisessä ohjauslogiikassa siten, ettei
  automatiikka voi käynnistää pumppuja niiden välissä. Kaikki komentokanavat
  käyttävät samoja sääntöjä ja nykyiset turvalliset vahvistukset säilyvät.
- Kohdetilan asetukset validoidaan ennen vahvistetun siirtymän suorittamista.
  Vahvistamaton vaihtopyyntö käynnissä olevien pumppujen aikana palauttaa
  tiedon pysäytysvahvistuksen tarpeesta. Pumppuja ei pysäytetä hiljaisesti
  eikä vaihtoa jonoteta myöhemmäksi ilman käyttäjän vahvistusta.
- Siirtymä ei saa nollata turvarajoja tai ohittaa voimassa olevia jälkitaukoja.
  Keskeytetyn automaattikastelun edellyttämät jälkitauot huomioidaan myös
  kohdetilassa. Uuden tilan automaattikäynnistys edellyttää kelvollisia
  mittauksia, asetuksia ja kaikkien tavallisten käynnistysehtojen täyttymistä.
- Testeihin sisällytetään pysähtyneenä vaihtaminen, vahvistuksen näyttö ja
  peruminen, vahvistettu siirtymä automaatti- ja käsikäytöstä, virheelliset
  kohdeasetukset, vanhentunut tilakuva, toistettu pyyntö sekä se, ettei
  pysäytyksen ja vaihdon väliin tule käynnistystä tai jälkitauon ohitusta.
- Käyttöohjekirja ja selainohje kuvaavat käyttöliittymän tarjoaman pysäytyksen
  ja vaihdon. Erillistä pysäytyskomennon tuntemista ei edellytetä.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.


## Hyväksytyt laatikoiden laitekytkennät ja oletusjako 23.11.2026

- Käyttäjä hyväksyi 1–4 käytössä olevaa kastelulaatikkoa. Jokaiselle
  määritetään muokattava nimi, yksi pumppu ja yksi tai kaksi kosteusanturia.
  Samaa pumppua tai anturia ei voi liittää useampaan laatikkoon.
- Käyttäjän ehdottama ja hyväksytty oletusjako käyttää nykyisiä nollasta
  alkavia laitetunnuksia järjestyksessä:
  - Laatikko 1: pumppu 0, anturit 0 ja 1.
  - Laatikko 2: pumppu 1, anturit 2 ja 3.
  - Laatikko 3: pumppu 2, anturit 4 ja 5.
  - Laatikko 4: pumppu 3, anturit 6 ja 7.
- Jako on muokattava alkuasetus, ei kiinteä laitteistorajoitus. Käyttäjä
  voi valita eri anturit tai yhden anturin laatikkoa kohden. Laatikon nimi
  ja numero erotetaan käyttöliittymässä pumpun ja anturien laitetunnuksista.
- Oletusjaon muodostaminen ei salli pumppuja tai antureita automaattisesti,
  käynnistä pumppuja eikä vaihda vanhoja asetuksia laatikkokohtaiseen tilaan.
  Käyttöön valittavan laatikon määritykset validoidaan; puuttuvia antureita
  ei ohiteta hiljaisesti oletusjaon takia. Jo tallennetut jaot säilyvät.
- Rajapintojen ja käyttöliittymien yhteinen validointi estää päällekkäiset
  laitevaraukset, saman anturin valinnan kahdesti samaan laatikkoon,
  virheelliset laitetunnukset sekä käytössä olevan laatikon puuttuvan pumpun
  tai anturin. Käyttöluvat ja hyväksytty anturivian toiminta käsitellään
  erikseen laitekytkentöjen määrittelystä.
- Käyttöohjekirjaan, selainohjeeseen ja käyttöönoton ohjaukseen lisätään
  oletusjakotaulukko ja ohje jaon muokkaamiseen. Testeihin kuuluvat
  oletusjako, 1–4 laatikkoa, yhden anturin valinta, muokattu jako,
  päällekkäisyydet, virheelliset tunnukset ja vanhojen käyttölupien säilyminen.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.


## Hyväksytty yhteinen lepomittausten väli 23.11.2026

- Käyttäjä hyväksyi, että levossa tehtävien automaattisten kosteusmittausten
  tarkistusväli säilyy yhteisenä kaikille laatikoille. Laatikkokohtaista
  lepomittausten aikaväliasetusta ei lisätä.
- Kaikkien laatikoiden käyttöön määritetyt ja sallitut anturit mitataan
  samalla mittauskierroksella nykyisen yhteisen anturisyöttöreleen avulla.
  Jokainen laatikko tekee tuloksista oman kastelupäätöksensä valitulla
  laskentatavalla, omilla kosteusrajoillaan ja hyväksytyllä vikatoiminnolla.
- Yhteinen mittausväli ei yhdistä laatikoiden kastelutiloja tai jälkitaukoja.
  Oman jälkitauon aikana laatikko ei aloita uutta automaattikastelua, vaikka
  yhteisellä kierroksella saadaan kuiva tulos. Muiden laatikoiden kastelu
  voi jatkua tai alkaa niiden ehtojen täyttyessä.
- Yhteinen sykli sopii nykyiseen anturisyöttöön ja vähentää erillisten
  mittausjaksojen aiheuttamia relekytkentöjä. Syötön tasaantumisaika,
  kuivuuden vahvistuskierrokset ja jälkipito säilytetään nykyperiaattein.
- Päätös koskee lepomittausten väliä. Se ei hidasta käynnissä olevan
  kastelun kosteusseurantaa tai pumpun turva-ajan tarkistuksia eikä muuta
  käsin pyydettyjen näyttömittausten merkitystä automaattiseksi vahvistukseksi.
- Toteutuksessa tarkistetaan eri tiloissa olevien laatikoiden yhteinen
  mittauskierros, jälkitauon noudattaminen, relejakson jakaminen ja se,
  etteivät mittaukset tai toisen alueen käynnistys pidennä pumpun turva-aikaa.
  Käyttöohjeissa erotetaan yhteinen mittausväli aluekohtaisesta jälkitauosta.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.


## Hyväksytty laatikkokohtainen kastelun jälkitauko 23.11.2026

- Käyttäjä hyväksyi laatikkokohtaisesti säädettävän kastelun jälkitauon.
  Sen tarkoitus on antaa veden imeytyä ja levitä ennen saman laatikon
  seuraavaa automaattikastelua.
- Alueita ensimmäistä kertaa muodostettaessa alkuarvoksi kopioidaan
  nykyinen yhteinen cooldown-asetus, ei välttämättä tehdasoletusta.
  Alueille jo tallennettuja taukoja ei myöhemmin ylikirjoiteta yhteisellä arvolla.
- Jokaisella laatikolla on oma jälkitauon alkuaika. Yhden laatikon kastelu,
  pysäytys tai tauko ei nollaa muiden laatikoiden taukoja eikä estä niiden
  automaattikastelua. Yhteiset turvalukitukset säilyvät kaikkien yläpuolella.
- Jälkitauko ei ole sama asia kuin levossa tehtävien anturimittausten
  tarkistusväli. Mittausten ajastus ja yhteisen anturisyötön hallinta
  sovitetaan nykyiseen mittausjaksoon erikseen.
- Nykyisen yhteiskastelun ja käsikäytön taukokäytännöt säilytetään.
  Aluekohtainen asetus ei muuta yhteistilan cooldown-arvoa.
- Toteutuksessa testataan eripituiset ja eri aikaan alkavat tauot,
  uuden automaattikastelun estyminen oman tauon aikana, muiden alueiden
  toiminnan jatkuminen sekä vanhan asetuksen kopiointi ja säilyminen.
  Käyttöliittymässä ja käyttöohjeissa erotetaan jälkitauko mittausvälistä.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.
  Yhteinen levon mittausväli on hyväksytty yllä omana päätöksenään.


## Hyväksytty pumppujen samanaikaisuus 23.11.2026

- Käyttäjä hyväksyi, että laatikkokohtaisessa tilassa kaikki neljä pumppua
  saavat käydä yhtä aikaa kuten nykyisessä yhteiskastelussa. Kastelujonoa
  tai pienempää samanaikaisesti käyvien pumppujen määrää ei tarvita.
- Kukin laatikko aloittaa ja lopettaa automaattikastelun omien anturiensa,
  valitun laskentatavan, kosteusrajojen ja vikatoiminnon perusteella.
  Yhden laatikon käynnistyminen tai pysähtyminen ei sellaisenaan käynnistä
  eikä pysäytä muiden laatikoiden pumppuja.
- Pumpun käyttölupa, nykyiset turvarajat ja yhteiset lukitukset säilyvät.
  Aluekohtainen toteutus ei saa antaa toiselle pumpulle lisäkäyntiaikaa
  nollaamalla jo käynnissä olevan pumpun turva-ajastinta.
- Yhteiskastelun ja käsikäytön nykyiset toimintasäännöt säilytetään.
  Päätös ei muuta virtalähdettä, GPIO-varauksia tai fyysisiä kytkentöjä.
- Testeissä varmistetaan kaikkien neljän samanaikainen automaattikastelu,
  eri aikaan alkavat ja päättyvät jaksot, yksittäisen alueen pysäytys,
  käyttölupien vaikutus, turva-ajat ja yhteinen pysäytys.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.
  Laatikkokohtainen jälkitauko on hyväksytty yllä omana päätöksenään.


## Hyväksytyt laatikkokohtaiset kosteusrajat 23.11.2026

- Käyttäjä hyväksyi jokaiselle kastelualueelle oman käynnistysrajan ja
  tavoitekosteuden. Alueita ensimmäistä kertaa muodostettaessa alkuarvoiksi
  kopioidaan nykyiset yhteiset kosteusrajat. Tallennettuja aluekohtaisia
  arvoja ei myöhemmin korvata automaattisesti yhteisillä arvoilla.
- Käytännössä rajat voivat olla kaikissa laatikoissa samat. Erillinen säätö
  mahdollistaa eri kasvien ja kasvualustojen tarvitseman kosteustason.
  Nopeammin kuivuva laatikko voi tarvita kastelua useammin myös samoilla
  kosteusrajoilla; suurempi kulutus ei itsessään vaadi korkeampaa tavoiterajaa.
- Rajat kohdistuvat alueen valitulla laskentatavalla muodostettuun,
  kalibroituihin kosteusprosentteihin perustuvaan päätösarvoon. Nykyinen
  kuivuuden vahvistus ja turvarajat säilyvät. Käynnistysrajan tulee olla
  tavoitekosteutta alempi, ja nykyiset sallitut arvoalueet tarkistetaan
  toteutuksessa. Rajojen väli estää edestakaista käynnistelyä rajan tuntumassa.
- Yhteiskastelun nykyiset yhteiset kosteusrajat ja vanhojen asetusten
  toimintatapa säilyvät. Aluekohtainen säätö ei muuta yhteistilan asetuksia.
- Käyttöohjeisiin selitetään kosteustavoitteen ja kastelutiheyden ero sekä
  mahdollisuus käyttää samoja rajoja kaikissa laatikoissa.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.
  Pumppujen samanaikaisuus on hyväksytty yllä; aluekohtaiset odotusajat ovat vielä avoimia.


## Hyväksytty laatikkokohtainen anturivian toiminta 23.11.2026

- Käyttäjä hyväksyi kaksi laatikkokohtaisesti valittavaa vikatoimintoa:
  (1) automaattikastelun estäminen ja hälytys (oletus),
  (2) jatkaminen yhdellä ehjällä anturilla ja hälytys.
- Oletus estää automaattikäynnistyksen ja pysäyttää kyseisen laatikon
  käynnissä olevan automaattikastelun, jos sen päätöksentekoon määritetty
  anturi vikaantuu tai sen lukema ei enää ole kelvollinen.
- Erikseen valitussa varatoiminnassa kahden anturin laatikko voi aloittaa
  tai jatkaa automaattikastelua yhden ehjän anturin perusteella. Ehjän anturin
  paino on tällöin 100 %. Tämä ohittaa valitun kahden anturin päätössäännön
  poikkeustilan ajaksi, ja poikkeustila sekä hälytys näytetään selvästi.
  Tallennettu laskentatapa ja painot säilyvät muuttumattomina.
- Ilman yhtään kelvollista anturia laatikon automaattikastelu estetään ja
  käynnissä oleva automaattikastelu pysäytetään kummassakin vikatoiminnossa.
  Sama koskee yhden anturin laatikkoa sen ainoan anturin vikaantuessa.
- Muiden laatikoiden toiminta jatkuu, jos niiden mittauksiin voi luottaa.
  Yhteinen mittausvika estää kaikkien siitä riippuvien laatikoiden
  automaattikastelun; vikaa ei saa käsitellä vain yhden anturin vikana.
- Puuttuvaa, virheellistä tai vanhentunutta lukemaa ei käsitellä kuivana
  nollatuloksena. Mittausten kelpoisuus ja yhteisen mittausvian vaikutus
  toteutetaan nykyisen mittaus- ja anturisyöttöjakson ehdoilla.
- Pumpun turvarajat ja yhteiset lukitukset pysyvät voimassa myös varatoiminnassa.
  Tämä päätös koskee automaattikastelua; nykyisen käsikäytön sääntöjä ei muuteta.
- Toteutuksen testeihin lisätään kummankin valinnan aloitus- ja käyntitilanteet,
  yhden ja molempien anturien vika, yhden anturin laatikko, painotettu tila,
  vanhentunut lukema, yhteinen mittausvika sekä muiden laatikoiden erillisyys.
  Käyttöohjekirjassa ja selainohjeessa selitetään molempien valintojen vaikutus
  ja se, että varatoiminta pienentää valvottua mittausaluetta.
- Kyseessä on hyväksytty suunnittelupäätös; toimintoa ei ole vielä toteutettu.


## Laatikkokohtaiset päätössäännöt: painotettu keskiarvo 23.11.2026

- Käyttäjä pyysi lisäämään painotetun keskiarvon laatikkokohtaisiin
  päätössääntöihin. Laskentatapa on käyttäjän valittavissa ja kahden anturin
  keskinäinen painotus säädettävissä. Tavallinen keskiarvo säilyy vaihtoehtona.
- Suunniteltu valikoima: keskiarvo, kuivimman kohdan mukaan, molempien oltava
  kuivia ja painotettu keskiarvo. Yhdellä määritetyllä anturilla käytetään
  sen kalibroitua kosteusprosenttia. Anturivian toiminta on hyväksytty yllä omana päätöksenään;
  puuttuvaa lukemaa ei tulkita nollaprosenttiseksi kosteudeksi.
- Painot asetetaan prosentteina, joiden summa on 100 %. Käyttöliittymässä
  yhden anturin painon muuttaminen päivittää toisen vastaavasti. Esimerkiksi
  70/30 tarkoittaa 0,70 * anturin A kosteusprosentti + 0,30 * anturin B
  kosteusprosentti. Painotus tehdään kalibroiduista prosenteista, ei ADC-raaka-arvoista.
  Tasapainotus 50/50 vastaa tavallista keskiarvoa.
- Käyttöohjekirjassa on erityisesti selitettävä käyttötarkoitus: painotettu
  keskiarvo sopii tilanteeseen, jossa antureilla on tarkoituksella erilainen
  merkitys tai sijoitus. Esimerkiksi juuriston läheisen anturin paino voi olla
  70 % ja laatikon reunassa olevan anturin 30 %. Kastelupäätös painottaa tällöin
  juuriston kosteutta, mutta huomioi myös reunan lukeman. Painotus ei korjaa
  huonoa kalibrointia eikä korvaa vikaantunutta anturia. Esimerkki ei ole
  kaikille kasvatuslaatikoille suositeltu yleisasetus.
- Ohje-esimerkki: A = 30 %, B = 60 %, painot 70/30 -> päätösarvo 39 %.
  Tavallinen keskiarvo olisi 45 %. Käynnistysrajalla 40 % painotettu arvo
  täyttää kuivuusehdon, tavallinen keskiarvo ei. Nykyinen kuivuuden vahvistus
  ja turvarajat ovat lisäksi voimassa.
- Suunnitteluehdotus: sama laskentatapa ja samat painot koskevat aloitusta
  ja tavoitekosteuteen perustuvaa lopetusta, erillisillä kosteusrajoilla.
  Painotetun tilan tavoite ei takaa jokaisen mittauskohdan tavoitekosteutta.
- Toteutuksen yhteydessä päivitetään sekä käyttöohjekirja että selaimen
  käyttöohje ja asetussivun opaste. Nykyinen julkaistu käsikirja ja firmware
  eivät vielä sisällä tätä toimintoa; tämä kirjaus tallentaa suunnittelupäätöksen.


## Projektikohtainen valtuutus 23.11.2026

- Käyttäjän ohje: ”Sinulla on rajoitukseton lupa tämän projektin osalta
  kunnes saat toisenlaisen ohjeen.” Tämä korvaa aiemmat tämän keskustelun
  lupaa koskevat rajaukset ja on voimassa, kunnes käyttäjä muuttaa ohjetta.
- Valtuutus kattaa projektityön sekä tarkistettujen muutosten commitoinnin
  ja lähettämisen projektin GitHub-repositorioon. Rutiinitoimille ei pyydetä
  erillistä vahvistusta. Työkalujen tekniset oikeusrajoitukset ovat erillisiä.
- Laaja valtuutus ei muuta tavoitetta säilyttää vanhat toiminnallisuudet,
  tallennettu aineisto ja turvallinen pumppuohjaus. Fyysiset kokeet tehdään
  dokumentoidun käyttöönottomenettelyn mukaisesti ja raportoidaan erikseen.


## Projektipolku ja hyväksytty eteneminen 23.11.2026

- Nykyinen projektihakemisto on `D:\projektit\Versovahti\irrigation`.
  Vanha `D:\Projektit\Kastelujärjestelmä\irrigation` ei ole voimassa.
  Komentotyökalujen käynnistys onnistuu uudessa hakemistossa.
- Tavoite on esimerkiksi neljä laatikkoa, jokaisella oma pumppu ja 1–2
  kosteusanturia. Vanha yhteiskastelu säilytetään valittavana toimintatapana;
  vanhat asetukset jatkavat vanhassa tilassa.
- Käyttäjä hyväksyi toteutusjärjestyksen: (1) nykyisen toiminnan kirjaaminen
  ja yhteensopivuuden varmistaminen, (2) aluemalli ja versioidut asetukset,
  (3) aluekohtainen päätöksenteko ja tilanhallinta, (4) käyttöliittymät,
  rajapinnat, historia ja käyttöohjeet.
- Hyväksytyt tarkistukset: vanhat asetukset; vain kuivan alueen käynnistys;
  alueiden aikojen ja vikojen erillisyys; yhteinen pysäytys; käsikäytön ja
  mahdollisten ajastusten turvarajat; uudelleenkäynnistys; puuttuva anturi;
  virheelliset ja vanhentuneet lukemat; virheelliset asetukset; toimintatavan
  vaihtaminen kesken kastelun. Lisäksi varmistetaan NVS-, varmuuskopio- ja
  historiayhteensopivuus sekä nykyiset vahvistukset ja rajapintasuojaukset.
- Kartoitus kattaa Webin, Serialin ja Androidin, fyysiset kytkimet,
  säiliövahdin, anturisyötön, kalibroinnit, hälytykset ja asetusten palautuksen.
  README:n mukaan laitteisto tukee jo kahdeksaa anturia ja neljää pumppua.
- Alustava koodihavainto: yhteinen kastelutila, kuivuuslaskuri, turva-ajastin
  ja jälkitauko pitää huomioida alueisiin jaettaessa. Nykyisen käsikäytön
  yhteistä turva-aikaa ei voi pidentää uudella käynnistyskomennolla tai
  automatiikasta käsikäyttöön siirtymisellä; tämä säilytetään yhteistilassa.
  Nykyiset keskiarvo-, karsittu keskiarvo- ja mediaanivalinnat säilytetään.
- Kahden anturin päätössääntö, vikatilanteiden toiminta, aluekohtaiset ajat
  ja samanaikaisuus täsmennetään toteutussuunnittelussa. Niitä ei ole vielä
  valittu. GPIO-varauksia, napaisuuksia tai pumpun turvarajoja ei muuteta.
- Tämä kirjaus ei ole valmis toteutus. Ohjelmalliset testit, firmwarekäännös,
  ESP32-laitekokeet ja fyysiset kokeet raportoidaan erikseen. Hyväksyntä ei
  sisällä laitteen flashausta tai oikeiden pumppujen käynnistystä.


## Käsikirjan versio 8 valmis 5.11.2026

- docs/Versovahdin_kasikirja_8.docx kuvaa vapaaehtoisen ohjatun käyttöönoton
  luvussa 2.3 ja etusivun toiminnan selityksen sekä viimeisen kastelujakson
  päättymisen luvussa 3.1. Sivuhakemisto, API-kuvaus ja Web-resurssien määrä
  vastaavat uusia toimintoja. Myös laitteen selainohje web/help.html on päivitetty.
- Kaikki 43 sivua tarkistettu renderöityinä. Sisällysluettelon 68 kohteen
  sivunumerot tarkistettu otsikoiden todellisilta sivuilta. Seitsemän kuvaa
  ja alkuperäiset kuvatiedostot säilyivät muuttumattomina. Versio 7 säilytetty.
- README, docs/README, HARDWARE_IO ja ALARMS osoittavat uusimpaan käsikirjaan.
  Käyttäjä hyväksyi asennetun LibreOfficen käytön tämän taiton tarkistamiseen.
  Muutokset ovat työpuussa; ei committia, pushia tai laiteyhteyttä.

## Käyttöohjeiden ylläpito sovittu 4.11.2026

- Kun muutos vaikuttaa laitteen käyttöön, päivitä samalla sitä koskevat
  käyttöohjeet. Tämä koskee sekä laitteen selainohjetta web/help.html että
  käsikirjan käyttövaiheita ja tarvittaessa teknistä viiteosaa.
- Tarkista dokumentaatiolinkit ja päivitä firmwareen sisältyvät Web-resurssit
  selainohjeen muuttuessa. Säilytä vanhat käsikirjaversiot ja kuvat.
- Pelkkä teknisen API-kuvauksen tai kehitysmuistion päivitys ei riitä, jos
  käyttäjän tekemät vaiheet tai näkemät tilat muuttuvat.

## Vapaaehtoinen ohjattu käyttöönotto 4.11.2026

- `/setup.html` avataan itse etusivun tai käyttöohjeen linkistä. Ei pakollista
  käyttöönottoa, automaattista uudelleenohjausta tai laitteeseen tallennettua
  valmistumismerkintää. Tavalliset sivut ja Serial säilyvät käytettävissä.
- Viisi vapaasti valittavaa vaihetta: valmistelu, anturit ja kalibrointi,
  kasteluasetukset, salasanat sekä pumppujen käyttöluvat ja yhteenveto.
  Lomakkeet käyttävät nykyisiä yhteisiä toimintoja ja tallentavat vain erikseen
  painettaessa. Ohittaminen, eteneminen ja poistuminen eivät muuta asetuksia.
- Oppaan avaaminen ei keskeytä automatiikkaa. Käyttöluvan tallentaminen voi
  sallia automaattikäynnistyksen, ja siitä varoitetaan ennen anturi-/pumppuvalintoja.
  Opas ei sisällä pumpun käynnistyskomentoa tai fyysisen testauksen hyväksyntää.
- Yhteenveto käyttää viimeisintä laitetilaa. Omat tarkistusmerkinnät erotetaan
  siitä ja säilyvät vain sivun ollessa auki; ne nollautuvat myös havaitussa bootissa.
  Salasanan oletustila saadaan kahtena totuusarvona; salasanoja ei haeta oppaaseen.
- Lähteet: web/setup.html, web/setup.js; API-kuvaus: WEB_API.md.
  Kohdennettu testi: `node tests/setup-web-regression.cjs`.
- Varmennus PASS: 49 kohdennettua tarkistusta (salasanatilojen tuotannon
  serialisointi ja selainpolut kolmessa näyttökoossa), nykyisten anturi-/
  asetussivujen 60 ja Järjestelmä-sivun 87 selaintarkistusta, 210 host-tapausta,
  96 API-tarkistusta, 79 verkkotilakoneen tarkistusta sekä kaikkien 13 Web-resurssin
  vastaavuus. Oppaan kuvakaappaukset tarkistettu. Lopullinen N16R8-käännös
  esp32 3.3.12 / ADS1X15 0.6.2 / Bounce2 2.71: ohjelma 1 118 975 tavua (35 %),
  staattinen RAM 57 292 tavua (17 %). Ei laitekoetta, flashausta tai USB-paketin
  uudelleenrakennusta. Muutokset säilyvät työpuussa ilman committia tai pushia.

## Kastelun toiminnan selitys 4.11.2026

- Etusivun selitys tulee laitteen `irrigation`-tilakuvasta. Selain ei laske
  kastelupäätöksiä anturilukemista. Näytetään odotuksen/kastelun syy,
  kuivuuden vahvistus, odotusaika ja viimeisin koko kastelujakson päättyminen.
- Viimeinen pysäytys erotetaan nykyisestä toiminnasta. Osittainen pumppupysäytys
  tai jo pysähtyneen laitteen uusi stop-komento ei korvaa sitä. Tieto on vain
  tämän käynnistyskerran RAMissa; ikä käyttää 64-bittistä monotonista aikaa.
- Yhteyskatkossa kerrotaan selityksen ja aikojen olevan viimeisestä
  tilapäivityksestä. Kasteluehtoja, turvarajoja, asetuksia tai levymuotoja ei muuteta.
- Rajapintakuvaus: WEB_API.md. Kohdennettu host-testi:
  `node tests/irrigation-status-regression.cjs`; selainkattavuus sisältyy
  `tests/web-ui-regression.cjs`-testiin. Ne eivät korvaa laitekoetta.
- Varmennus: 210 host-tapausta, 28 selitystarkistusta, 96 API-tarkistusta,
  anturireleen ja 28 fyysisten hallintakytkinten mock-tarkistusta sekä
  Web-resurssien vastaavuus läpäisty. Selainkokeet: 66 tarkistusta kolmessa
  näyttökoossa; puhelimen kuvakaappaus tarkistettu. N16R8 / esp32 3.3.12 /
  ADS1X15 0.6.2 / Bounce2 2.71 -käännös PASS: ohjelma 1 113 919 tavua,
  staattinen RAM 57 292 tavua. Ei laitekoetta tai flashausta.

## Yhtenäisyystarkistus 1.11.2026

- Verrattu ohjelmaa, selainohjeita, API-kuvausta ja käsikirjan versiota 6:
  pumppuohjaimen kuivat koskettimet, 5 V HIGH-trigger-summerin vaihtokosketin,
  anturireleen 3 h oletusväli, SHT41:n jatkuva syöttö ja 30 s mittaus,
  historiapuskurin tallennusasetukset, N16R8-osiojako ja USB-päivitys.
- Selainohjeista korjattu vanha suora summeriohjaus ja väite puuttuvasta
  tapahtumahistoriasta. Huolto-ohjeessa ensisijainen tapa on virrankatkaisu.
  Lisätty historian käyttöohje ja puuttuvat history-sarjakomennot myös
  käynnistystulosteeseen ja API:n komentoluetteloon.
- Historian aikaväli-, alku/loppuaika- ja käynnistystunnisterajaus koskee nyt
  myös tapahtumataulukkoa. Aiemmin vain kuvaajat noudattivat rajausta.
  CSV vie edelleen koko selaimen hakeman historian, kuten käyttöohjeessa.
- Serialin history-komento peruuttaa odottavan factory/wifi clear -pyynnön
  eikä samalla suorita historian muutosta. Aiempi ennen vahvistuskäsittelyä
  tehty ohjaus jätti poistopyynnön odottamaan myöhempää confirm-komentoa.
- history save ilmoittaa virheen, jos tiedostoalue tai tallennustehtävä ei
  ole käytettävissä; Web ja Serial vastaavat nyt toisiaan tässäkin.
- Tehdasresetin ilmoituksissa kerrotaan historian ja sen asetusten säilyvän.
  Kastelun logiikkaa, releajoituksia tai historia-asetusten oletuksia ei muutettu.
- Käsikirja 6 ja sen seitsemän kuvaa vastaavat tarkistettuja ratkaisuja;
  DOCX:ään ei tarvittu muutoksia. Lähdekoodin henkilökohtaiset muistiinpanot
  säilytettiin alkuperäisinä; ne on jo erotettu toteutuksen kuvauksesta.
- Korjauksille lisätty vahvistuspolun, tallennuksen saatavuuden ja historian
  suodatuksen regressiot. Laitekokeiden tulokset kirjataan edelleen
  [erilliseen työohjeeseen](KAYTTOONOTTOTESTIT.md).
- Varmistettu korjausten host-, API-, historia-, selainohje-, hälytys-, SHT41-,
  anturirele-, web-resurssi- ja USB-pakettitestit. Selainohjeen ulkoasu tarkistettu.
  Lopullinen N16R8-käännös esp32 3.3.12 / ADS1X15 0.6.2 / Bounce2 2.71:
  ohjelma 1 111 163 tavua eli 35 % 3 MiB osiosta, staattinen RAM 57 140 tavua.
  Ohjelmaa ei ladattu laitteeseen.

## Kasikirjan kuvitus ja versio 6 31.10.2026

- Kayttaja haluaa kuvia tekstin rinnalle. Vanhentunut kytkentakuva korvataan
  paivitetylla kuvalla; pelkka kuvan poistaminen ja korvaaminen tekstilla
  ei vastaa toivetta. Tama huomioidaan myos tulevissa kasikirjapaivityksissa.
- docs/Versovahdin_kasikirja_6.docx lisaa nelja uutta kuvaa: toimintalohkot,
  pumppuohjaimen kuivat koskettimet, summerin vaihtokosketin ja SHT41:n putkisuoja.
  Aiemmat kolme yhteensopivaa kuvaa sailytettiin, kuvia on nyt seitseman.
- Muokattavat SVG:t ja PNG:t: docs/kytkentakuvat/*-v6.*.
  Toistettava kuvanmuodostus: tools/render-manual-diagrams.cjs.
- Pumppuohjaimen liittimien nimia tai DIP-asetusta ei keksita kuviin.
  Kuvataan kosketinohjauksen periaate; mallikohtaiset tiedot taydennetaan myohemmin.

## Kasikirjan versio 5 31.10.2026

- Uusi tiedosto docs/Versovahdin_kasikirja_5.docx pohjautuu versioon 4.
  Vanhat versiot sailytetaan. README:n kasikirjalinkki osoittaa uusimpaan.
- Lisatty SHT41, putkisuoja, historia ja sen kayttoasetukset seka USB-paivitys.
  Pumppureleet ohjaavat erillista pumppuohjainta kuivilla koskettimilla.
  Summeri on 5 V HIGH-trigger-moduuli releen COM–NO–NC-ohjauksella.
- Poistettu kasikirjan historialliset PASS-taulukot, toteutusvarmuusluokittelu
  ja kehityksen laitekokeiden selostus. Kayttoonoton ja asennuksen tarpeelliset
  tarkistukset sailytetty. Laitekokeet jatkuvat KAYTTOONOTTOTESTIT.md:ssa.
- Vanhat pumppu- ja summerikytkentakuvat eivat vastaa uusia paatoksia.
  Ne korvattiin kasikirjassa liitantataulukoilla ja tekstilla, eika vanhoja
  kuvatiedostoja kayteta nykykytkennan ohjeena. Tarkat pumppuohjaimen liittimet,
  DIP-asetus ja ehdotettujen huoltokytkinten toteutus ovat edelleen avoimia.

## Muistettava laitteiston valmistuessa – sovittu 31.10.2026

- Fyysinen rakentaminen ja laitekokeet voivat alkaa vasta kuukausien kuluttua.
  Tämä ei estä ohjelmiston tai käsikirjan viimeistelyä nyt.
- Kun käyttäjä kertoo kortin, anturien, releiden tai koko laitteen olevan
  kytkettynä, avaa [laitekokeiden työohje ja tulospöytäkirja](KAYTTOONOTTOTESTIT.md).
  Tarkista aiemmat tulokset ja ehdota juuri sillä kokoonpanolla tehtäviä kokeita.
  Älä jätä käyttäjän vastuulle muistaa testauslistaa tai keksiä koemenetelmiä.
- Ennen kokeita päivitä työohje todellisten moduulien ja ohjelmaversion mukaan.
  Anna konkreettinen seuraava koe, odotettu tulos ja kirjattavat havainnot.
  Seuraa tulokset, poikkeamat, korjaukset ja tarvittavat uusinnat pöytäkirjassa.
  Tietokonetesti ei kuittaa laitekoetta tehdyksi.
- Käsikirja kuvaa rakentamisen, käytön ja huollon. Kehityksen keskeneräisyys,
  testausvelat ja laitekokeiden tilanne kuuluvat tähän muistioon ja työohjeeseen;
  niitä ei toisteta käsikirjassa yleisinä varauksina.
- Pumppureleiden kuivat koskettimet ohjaavat erillisen pumppuohjaimen tuloja,
  eivät pumppujen käyttövirtaa. Ohjaimen tunnistus ja DIP-asetukset selvitetään
  käyttäjän ja Arskan kesken. Oletettu toimintatapa on kosketin kiinni = käy,
  auki = pysähtyy; pysäytys varmistetaan käytännössä. Asia ei estä muuta työtä.
- Huoltokytkimistä on keskusteltu: pumppurelemoduulin syötön katkaisu ja
  maankosteusanturien syötön katkaisu. Lopullinen toteutus on vielä avoin;
  sitä ei kirjata jo rakennetuksi tai ohjelmallisesti tunnistetuksi huoltotilaksi.

## USB-paivityspaketti 31.10.2026

- Kayttaja paatti jattaa OTA:n pois: kotelo on helppo avata ja laite on Arskan
  kotona helposti saatavilla. Kaytetaan valmiiksi kaannetyn ohjelman USB-paivitysta.
- Windows-paketissa Paivita.cmd etsii update.esp:n omasta hakemistostaan,
  myos tikun juuresta. Mukana esptool.exe; Arduino IDEa ei tarvita.
- Ennen kirjoitusta tarkistetaan paketin summat, otetaan koko flashin
  varmuuskopio tietokoneelle ja verrataan laitteen osiotaulua seka app0-valintaa.
  Kirjoitetaan vain ohjelma osoitteeseen 0x10000. Ei ensiasennusta/osiomigraatiota.
- Pakkaaja: tools/build-usb-update.ps1. Ohje: USB_PAIVITYS.md.
- Paketin ja yhteensopivuuden tietokonetestit tehty. Oikean kortin lataus,
  katkenneen latauksen uusinta ja tietojen sailyminen on viela laitetestattava.

## Kayttoohjeisiin lisattava anturimoduulin suojakotelo

- Sovittu 31.10.2026: kayttoohjeisiin tehdaan pieni lisays huoneilman
  lampotila- ja ilmankosteusanturimoduulin suojakotelosta.
- Koteloksi sopii esimerkiksi lyhyt, moduulin kokoon sopiva muoviputken patka.
  Anturin puoleinen pää voidaan jättää avoimeksi, jolloin erillisiä
  ilma-aukkoja ei välttämättä tarvita. Anturi sijoitetaan lähelle avointa päätä.
- Mahdollinen toteutustapa: johdon vedonpoisto liimataan putken toiseen
  päähän, joka voi samalla sulkeutua. Anturimoduuli pidetään putken
  ulkopuolella liimauksen ja kuivumisen ajan, koska liimahöyryt voivat
  heikentää anturin tarkkuutta tai vaurioittaa sitä pysyvästi.
- Johdot jätetään riittävän pitkiksi, jotta moduuli voi olla ulkopuolella
  vedonpoiston ollessa jo paikallaan. Kun liima on täysin kovettunut ja
  tuulettunut, ylimääräiset johdot ja moduuli työnnetään putken sisään.
  Pelkkä liiman pintakuivuus ei riitä.
- Mittauspinta jätetään vapaaksi: sitä ei peitetä liimalla, massalla tai
  tavallisella teipillä. Putken anturinpuoleinen pää jää avoimeksi.
- Putkisuojan ohje sisaltyy kasikirjan versioon 5; versioon 6 lisattiin
  sivuleikkauskuva liimausvaiheesta ja valmiista sijoituksesta.

Tama tiedosto kokoaa keskustelussa sovitut jatkoaiheet. Avoimet ehdotukset
eivat yksinaan ole lupa toteuttaa muutoksia. Muutoksista keskustellaan ja
ne pidetaan rajattuina. Konfiguroitavuus ja selkea, turvallinen peruslogiikka
ovat tarkeita. Kapasiteetti on toistaiseksi 8 anturia ja 4 pumppua;
lopullista kaytossa olevaa lukumaaraa ei ole paatetty.

## Kayttolupien ensikayton oletukset

- DEFAULT_PUMP_ENABLED = false ja DEFAULT_ENABLED_SENSORS = 0. Ensikaytossa
  ja tehdasresetin jalkeen kaikki pumput ja anturit ovat pois kaytosta.
- Kayttaja sallii kytketyt anturit, kalibroi ne, tarkistaa kasteluasetukset
  ja sallii lopuksi tarvittavat pumput. Kayttolupa ei ole sama kuin GPIO:n kayntitila.
- Jo NVS:aan tallennetut p0-p3/s0-s7-valinnat sailytetaan latauksessa;
  puuttuvan avaimen oletus on OFF. Ohjelmapaivitys ei siis nollaa kayttolupia.
- Nolla sallittua anturia ei ole asetusten latausvirhe. Nykyinen automaattikastelun
  anturiturva estaa kastelun. Viimeisen kayttoon otetun anturin poistokielto sailyy.
- Kayttoohjeessa paapaino on kayttoliittyman nimissa, kaytannon verkonvaihdossa
  ja vianetsinnassa. Tekniset yksityiskohdat ovat avattavassa lisatieto-osassa.
  Aikojen yhteydessa naytetaan minuutit/tunnit; syottoyksikko pysyy sekunteina.
  Hylatyt vahvistusideat ja tulevat ominaisuudet eivat kuulu kayttoohjeeseen.

## Kalibrointi

- Anturikohtainen DRY/WET ADS1115-lukemille, alustavat oletukset 24000/12000.
  Kayttajan paatos: automaattikastelu saa kayttaa oletuksia ilman fyysista
  kalibrointia. Tulosteissa oletusten kaytto merkitty DEFAULT CALIBRATION.
- `sensors` nayttaa tasoitetun RAW-luvun ja suhteellisen kosteusprosentin.
- `cal <id> <DRY> <WET>` vaihtaa molemmat arvot yhdessa ja tallentaa automaattisesti.
- Anturitunnukset 0-7; myos pois kaytosta olevan anturin voi kalibroida.
- ADS1115 single-ended RAW-rajat: 0-32767, DRY/WET-ero vahintaan 100.
  Vahimmaisero on tekninen suojaraja, ei mittauksen laatutakuu.
- Molemmat mittaussuunnat sallitaan. Kalibrointia ei muuteta WATERING/MANUAL-tilassa.
- `config` nayttaa jokaisen anturin kalibroinnin.
- Preferences-avaimet ac0-ac7 sisaltavat kumpikin yhden pakatun DRY/WET-parin.
  Vanhoja sisaisen ADC:n c0-c7-avaimia ei lueta: mittausasteikko vaihtui.
  Puuttuva tai virheellinen pari korvataan oletuksilla kaynnistyksessa ja
  merkitsee anturin kalibroimattomaksi.
- Tehdasasetusten palautus nollaa myos kalibroinnit oletuksiin.
- Tallennuksen epaonnistuessa RAM-arvot jaavat voimaan; `save` uusii tallennuksen.
  Koko asetuskokoelman tallennus ei ole yksi atominen tapahtuma.
- Fyysinen kalibrointi samalla mullalla: mittaa hyvin maran ja hyvin kuivan
  mullan arvot vertailukelpoisissa olosuhteissa ja syota pari komennolla.
  Prosentti ei kuvaa absoluuttista maaperan vesipitoisuutta.
- Web-/mobiilikalibrointi kuuluu seuraavaan sovittuun Web-vaiheeseen.

## Paatetty ADS1115-toteutus

- Kortti: ESP32-S3 DevKitC-1, ellei valinta myohemmin muutu.
- Kaksi ADS1115-moduulia, osoitteet 0x48 ja 0x49.
- I2C SDA GPIO8, SCL GPIO9, 100 kHz, 20 ms I2C-aikaraja.
- Pumppupinnit GPIO10, 11, 12, 13; kayttaja hyvaksyi uuden S3-pinnijaon.
  Releiden aktiivisuustaso on vahvistettava ennen fyysista kayttoonottoa.
- AP:n ON/OFF-katkaisija GPIO4, ON = GND. INPUT_PULLUP ja suositeltu ulkoinen
  10 kohm ylosveto 3.3 V:iin. Bounce2 2.71.0 (Thomas Ouellet Fredericks),
  suodatus 50 ms, paivitys kerran loopissa. Kaynnistysasento luetaan heti.
- Yksi yhteinen LED/aktiivinen summeri -lahto GPIO5, Active Low/open-drain.
  Erillinen AP:n toteutuneen tilan LED GPIO14 (Active Low/open-drain).
  AP- ja mykistyskytkinten vierella omat asentovalot ilman lisapinneja:
  kummallekin 3.3 V -> oma etuvastus -> LED -> kytkimen GPIO4/GPIO7-solmu.
  AP:n asentovalo nayttaa pyynnon, GPIO14:n valo accessPointRunning-tilan.
  Kytkennat ja kayttoonottotarkistukset: HARDWARE_IO.md.
  Lahto alustetaan pois. Halytyslogiikka on toteutettu; katso ALARMS.md.
  Yhteista signaalia ei voi hiljentaa vain summerin osalta ohjelmallisesti.
- GPIO6 ohjaa nyt anturien LOW-aktiivista syottoreletta. COM-NO katkaisee pluslinjan.
  Ajastus ja kytkenta: HARDWARE_IO.md.
- Sensor0-3: 0x48 kanavat A0-A3; sensor4-7: 0x49 kanavat A0-A3.
- Mittausalue +/-4.096 V (125 uV/RAW-yksikko), 250 SPS, single-shot.
- Viisi naytetta ja nykyinen 2 ms naytteiden valinen viive sailytetaan.
- Rob Tillaart ADS1X15-kirjasto 0.6.2; ei Adafruit ADS1X15-kirjasto.
- Muunnoksen odotus on rajattu ja I2C-virhe tarkistetaan jokaisesta naytteesta.
- Yhden kaytossa olevan anturin ADC-virhe estaa automaattikastelun tai
  pysayttaa WATERING-tilan. Pois kaytosta olevia antureita ei lueta.
- Pumpun turva-aika tarkistetaan myos naytteiden valilla.
- Kytkenta ja kayttoonottorajoitukset: katso ADS1115.md.

## Wi-Fi ja Web: toteutetut osavaiheet ja seuraava suunnitelma

Ensimmainen osavaihe on nyt toteutettu: network_settings.h sisaltaa
verkkoasetusten validoinnin, NVS-tallennuksen ja Serial-ohjauksen.
Wi-Fi-radio, DHCP-yhteys ja tukiaseman tilakone on nyt toteutettu
network_runtime.h:ssa. Suojattu HTTP API on toteutettu web_api.h:ssa;
Kaikki kuusi Web-nakymaa on toteutettu. API:n reitit ja testaus: WEB_API.md.
wifi connect aktivoi ja tallentaa tunnusparin seka pyytaa yhteysyrityksen
loop-tehtavassa. Kastelulogiikka ei muutu.

- network/settings-avain sisaltaa yhden versioidun blobin: aktiiviset ja
  valmisteltavat kotiverkon tunnukset, AP/Auth-tunnukset, AP-IP/peite ja viiveet.
  RAM vaihdetaan vasta onnistuneen kirjoituksen jalkeen. Latausvirhe estaa
  verkkokayton, ei paikallista kastelua; factory + confirm palauttaa verkkoasetukset.
- Molemmat valmisteltavat tunnukset on annettava ennen aktivointia.
  wifi set password ja sen peraan yksi erotinvalilyonti antaa tyhjan salasanan
  avointa kotiverkkoa varten. Muut Wi-Fi-salasanat: 8-63 tavua, SSID: 1-32 tavua.
- Lisaa AP-asetukset: ap set ssid/password/ip/mask/fallback/close/manual.
  Aika-arvot ovat sekunteja 1-86400. IP/peite validoidaan parina; sallitaan
  /8../30 ja kelvollinen laiteosoite. Kotiverkon paallekkaisyys tarkistetaan
  DHCP-tietojen perusteella myos osoitteen/peitteen vaihtuessa.
- Lisaa HTTP-asetukset: auth set user/password. Tunnus 1-32 tavua ilman
  kaksoispistetta, salasana 8-63 tavua. Arvoja ei kaiuteta; wifi status piilottaa
  kaikki salasanat. HTTP API kayttaa tallennettuja Auth-tunnuksia.
- wifi clear/confirm on toteutettu. Viimeinen factory tai wifi clear -pyynto
  korvaa aiemman; off peruuttaa odotuksen ja pysayttaa pumput. Muu komento
  peruuttaa odotuksen suorittamatta sita, kuten nykyisessa factory-kaytannossa.
- Factory palauttaa nyt myos verkkoasetukset. Kastelu- ja verkkoasetusten
  tallennus ovat kaksi erillista operaatiota, eivat yhteinen atominen reset.
  Virheet ilmoitetaan. Verkkotallennuksen epaonnistuessa vanhat verkkoasetukset
  jaavat RAMiin ja palautusta voi yrittaa uudelleen.

### Wi-Fi-tilakone (toteutettu, laitetestit avoinna)

- updateNetwork ajetaan loopissa kastelun ja anturipaivitysten jalkeen.
  Ei sovelluksen odotussilmukoita, delayta tai kastelutilaa muuttavia
  Wi-Fi-tapahtumakutsuja. SDK:n alustuskutsut voivat silti vieda aikaa;
  niiden todellinen kesto ja watchdog-yhteensopivuus varmistetaan laitteella.
- Kaynnistyksessa kaytetaan vain aktiivista tunnusparia, ei keskeneraista
  valmisteltavaa paria. Wi-Fi-ajurin oma flash-tallennus on pois kaytosta.
- Yhteyden vaihto katkaisee vanhan yhteyden ilman odotusta. Uusi begin-kutsu
  odottaa seuraavia loop-kierroksia, jos vanha yhteys on viela sulkeutumassa.
- Uusintayritysten jakso on erillinen asetus: wifi set retry, oletus 30 sekuntia,
  sallittu 10-86400 sekuntia. Se ohjaa myos epaonnistuneen AP-kaynnistyksen
  uusintayrityksia. Lyhyt fallback ei katkaise yhteysyritysta jatkuvasti. Yritykset
  eivat nollaa yhteyskatkon ajastinta tai siirra palautumistukiaseman avaamista.
- ap on avaa ajastetun kasitilan, ap off poistaa kasitilapyynnon. Palautumisen
  vaatimaa tukiasemaa ei voi sammuttaa ap offilla. Katkaisijan paallapitovaatimukselle
  on rajapinta setAccessPointSwitch; GPIO4 ja Bounce2-luenta on nyt toteutettu.
- Tukiasema on nakyva, WPA2-suojattu ja sallii enintaan kaksi laitetta.
  SDK:n DHCP-asetuksilla valitaan 1-2 osoitetta valitusta aliverkosta ilman AP:n
  omaa osoitetta, verkko- tai broadcast-osoitetta. /30:ssa osoite riittaa yhdelle.
- AP:n SSID/salasana/IP/peite-muutos kaynnistaa paalla olevan AP:n uudelleen.
  Etukateisvaroitus kertoo asiakkaiden katkeamisesta. Aikojen muuttaminen ei
  kaynnista radiota uudelleen. Oletuksia tai aliverkkoa ei muuteta hiljaisesti.
- Jos AP ja kotiverkko ovat paallekkain, ilmoitetaan ristiriidasta ja uusi
  AP-kaynnistys estetaan. Jo paalla olevaa AP:ta ei suljeta pelkan ristiriidan
  vuoksi; reititys voi olla epaselvaa. Muuta IP/peite Serialista tai kotiverkon
  hallinnasta. Palautuminen ei voi ratkaista tata virheasetusta automaattisesti.
- wifi status nayttaa yhteyden, DHCP-IP:n, AP-IP:n, kasitilapyynnon ja ristiriidan,
  mutta ei salasanoja. HTTP API seka Tila-, Pumput-, Anturit- ja Asetukset-sivut
  seka Jarjestelma/Kayttoohjeet vastaavat AP:ssa ja kotiverkossa.
- Testit: node tests/network-runtime-regression.cjs suorittaa myos nykyiset
  host-regressiot. Ajastimet, Wi-Fi-kutsut ja DHCP-valien aritmetiikka testataan
  simuloidusti; oikea radio/DHCP/WPA2 ja muistinkulutus vaativat laitetestit.
- Verkkoasetusten blob-versio on nyt 2 (retrySeconds lisatty loppuun).
  Versio 1 luetaan tunnukset sailyttaen; uusintaviive saa oletuksen 30 sekuntia.
  Migraatio ei kirjoita flashiin kaynnistyksessa; seuraava tallennus kirjoittaa v2:n.

- Ensimmainen versio toimii lahiverkossa. Paaasialliset kayttolaitteet ovat
  puhelin ja tabletti; Serial sailyy rinnakkaisena hallinta- ja palautusreittina.
- Kaikki nykyiset Serial-toiminnot tuodaan webiin. Tarkista komentovalikoima
  lahdekoodista ennen toteutusta, mukaan lukien tallennus, kalibrointi,
  yksittaispumput, anturivalinnat, laskentatilat ja tehdasasetusten palautus.
- Serial ja web kayttavat yhteisia validointi- ja ohjausfunktioita.
  Verkko ei muuta kasteluehtoja. Yhteysyritykset, uusintayritykset ja Web-pyynnot
  eivat saa estaa tilakoneen tai pumpun turva-ajan valvonnan etenemista.
  Paikallinen automaattikastelu toimii myos ilman Wi-Fi-yhteytta.
- Kaikki kayttajan saadettavat asetukset ovat muutettavissa Serialista ja
  webista ilman uudelleenohjelmointia ja tallennetaan Preferences/NVS-muistiin.
  Tama koskee myos verkkoasetuksia, tukiaseman kaynnistysviivetta ja
  verkkotoimintojen viiveita. Pinnijako ja muut laitteistoon sidotut valinnat
  pidetaan erillaan kayttoasetuksista.
- Salasanoja ei kaiuteta, tulosteta tilatietoihin tai lokiteta. Tavallinen
  NVS-tallennus ei itsessaan tarkoita salattua tunnusten tallennusta.
- Yhteyden katkaisevista muutoksista varoitetaan ennen kayttoonottoa.

### Erilliset Web-nakymat ja ohjeet

- Tila: globaali kosteus, tilakone, kastelun eteneminen ja aktiiviset varoitukset.
- Pumput: yhteinen ja pumppukohtainen kasiohjaus seka kayttoonottovalinnat.
- Anturit: kosteusprosentit, RAW-arvot, kalibrointi ja kayttoonottovalinnat.
- Asetukset: kosteusrajat, ajat, laskentatapa ja varoitusten asetukset.
- Jarjestelma: Wi-Fi, kirjautumistunnukset ja tehdasasetusten palautus.
- Kayttoohjeet: kaikkien komentojen ja parametrien tarkoitus, toiminta,
  esimerkit, yksikot, oletukset ja sallitut rajat. Mukaan fyysinen kalibrointi
  alla olevan erillisen ohjevaatimuksen mukaan. Tarkista ohjeet toteutusta vasten.
- Ei yhta pitkaa paasivua. Tiedot ja niihin liittyvat ohjaimet ovat samalla
  nakymalla; kaikkien pumppujen pysaytys on saatavilla jokaisessa nakymassa.
  Sivun vaihtaminen ei keskeyta kastelua. Puhelimeen ehdotettiin alanavigointia,
  tablettiin sivunavigointia; lopullinen asettelu sovitetaan kuuteen nakymaan.
- Yhteyskatkos ja vanhentunut tilatieto ilmaistaan selkeasti.
  Kayttoliittyma ja ohjeet tarjotaan ESP32:lta ilman internetriippuvuuksia.

### Kotiverkko ja Serial-komennot

- Kotiverkkoyhteys kayttaa DHCP:ta: reititin antaa IP-osoitteen automaattisesti.
  Nykyinen osoite naytetaan wifi status -tulostuksessa ja Web-verkkotiedoissa.
- Suunnitellut komennot: `wifi status`, `wifi set ssid <nimi>`,
  `wifi set password <salasana>`, `wifi connect` ja `wifi clear`.
- set-komennot tallentavat valmisteltavan SSID/salasana-parin erilleen
  aktiivisista tunnuksista katkaisematta nykyista yhteytta. wifi connect
  tarkistaa valmisteltavan parin ja ottaa sen kokonaisuutena kayttoon ilman
  ESP32:n uudelleenkaynnistysta. Webissa molemmat annetaan samalla lomakkeella.
  Uudelleenkaynnistys ennen connect-komentoa kayttaa aiempaa aktiivista paria,
  ei esimerkiksi uutta SSID:ta ja vanhaa aktiivista salasanaa. Aktiivinen pari
  tallennetaan yhtena kokonaisuutena, jotta osittainen kirjoitus ei sekoita sita.
  SSID ja salasana voivat sisaltaa valilyonteja. Verkon vaihto ei vaadi clearia.
- wifi clear poistaa kotiverkon aktiivisen ja valmisteltavan tunnusparin
  NVS:sta ja katkaisee
  yhteyden. Kasteluasetukset, kalibroinnit, tukiasema ja HTTP Auth -asetukset
  sailyvat. Ilman kotiverkon tunnuksia kaynnistyy palautumistukiasema.
- Serialissa wifi clear kayttaa samaa vahvistuskaytantoa kuin tehdasreset:
  ensin `wifi clear`, sitten `confirm`. Erillinen isoilla kirjaimilla
  kirjoitettava CONFIRM ja 15 sekunnin aikaraja on poistettu suunnitelmasta.
- Vain yksi vahvistettava toiminto voi olla odottamassa. confirm kohdistuu
  viimeksi pyydettyyn toimintoon; wifi clear ja factory eivat saa vahvistaa
  toisiaan tai toteutua molemmat. Ilman odottavaa pyyntoa confirm ei tee mitaan.
- Webissa kaytetaan vastaavaa vahvistusikkunaa ilman tekstin kirjoittamista.
  Varoitus kertoo kotiverkon tunnusten poistumisesta ja yhteyden katkeamisesta.
  API:n on erotettava vahvistettavat toiminnot samalla tavalla kuin Serialin.

### Palautumistukiasema

- Nakyva oletus-SSID on Versovahti; sita ei piiloteta.
- WPA2-oletussalasana on kastelu2. SSID ja salasana ovat muutettavissa.
- Tukiasema kaynnistyy ilman kotiverkon tunnuksia tai oletuksena 60 sekunnin
  epaonnistuneen yhteydenmuodostuksen/yhteyskatkoksen jalkeen. Lyhyt katkos ei
  avaa tukiasemaa heti. Odotusaika on saadettava, mutta automaattista
  palautumista ei voi poistaa kaytosta: USB-kaapelia ei saa tarvita pelkan
  kotiverkkoyhteyden menettamisen vuoksi. Tukiaseman ei tarvitse olla jatkuvasti
  paalla kotiverkkoyhteyden toimiessa.
- Tukiaseman voi avata kasitilaan kotiverkon kautta Webin Jarjestelma-sivulta
  seka Serialista; komennon syntaksi tarkennetaan toteutuksessa. Kasitila
  sulkeutuu automaattisesti oletuksena 1 tunnin kuluttua avaamisesta;
  kayttaja voi sulkea kasitilan myos aiemmin. Kesto on muutettavissa Serialista
  ja webista. Hallinta kayttaa samaa suojattua
  Web-palvelinta ja samoja kirjautumistunnuksia.
- Vain automaattisesti avattu palautumistukiasema suljetaan kotiverkkoyhteyden
  onnistuttua oletuksena
  60 sekunnin siirtymaajan kuluttua. Jos yhteys katkeaa tana aikana,
  sulkeminen peruutetaan. Sulkemisviive on saadettava.
- Fyysisen painikkeen jatkoidea korvataan ON/OFF-katkaisijalla. ON-asento
  avaa tukiaseman ja pitaa sen paalla ilman aikarajaa, kunnes katkaisija
  palautetaan OFF-asentoon. Web-/Serial-kasitilan aikaraja, sulkemiskomento
  tai kotiverkon palautuminen ei sulje tukiasemaa katkaisijan ollessa ON.
  Katkaisijan tila huomioidaan myos laitteen kaynnistyessa.
- OFF-asento poistaa vain katkaisijan paallapitovaatimuksen. Tukiasema
  sailyy paalla, jos Web-/Serial-kasitilan aika on viela voimassa tai
  automaattinen palautumissaanto sita edellyttaa. Samoin kasitilan aikarajan
  paattyminen ei sulje tukiasemaa, jos katkaisija on ON tai palautuminen
  edellyttaa tukiasemaa. GPIO4-kytkimen ohjelmatoteutus on nyt tehty:
  kytkin maahan, INPUT_PULLUP, Bounce2 50 ms. Fyysinen laitetesti on avoin.
- Ensimmainen versio ei tarvitse automaattisesti avautuvaa captive portalia.
  Puhelimen ilmoitus internetyhteyden puuttumisesta on tukiasemassa normaali.
  IP-asetukset on kuvattu erillisessa tukiasemaosiossa alempana.

### Tehdasasetukset ja toteutusjarjestys

- Vahvistettu tehdasreset palauttaa kaikki kayttoasetukset ja kalibroinnit,
  poistaa kotiverkon tunnukset ja palauttaa tukiaseman seka HTTP Authin oletukset.
  Varoitus kertoo yhteyden ja tunnusten muuttumisesta; palautumistukiasema
  mahdollistaa uuden kayttoonoton. Wi-Fi clear ja factory kayttavat samaa
  confirm-vahvistuskaytantoa, mutta ovat erillisia vahvistettavia toimintoja.
- Toteutusjarjestys: nykyisten komentojen tarkistus; verkkoasetusten NVS/Serial;
  Wi-Fi/tukiaseman tilakone; suojatut API-reitit ja Web-nakymat; kayttoohjeet,
  host-testit, mobiili-/tablettinakymien tarkistus ja ESP32-S3-kaannos.
- Rautatason varmistukset ja fyysinen kalibrointi tehdaan komponenttien
  hankinnan jalkeen. Niiden suunnittelu ei ole seuraavan Web-vaiheen esityo.

## Web- ja etakayton komentoturva

- HTTP API on toteutettu. SDK:n HTTP-palvelin lukee socketit omassa tehtavassaan;
  yksi rajattu tyopaikka valittaa pyynnot loopiin. Kaikki sovelluksen muutokset
  ja anturivalimuistin luvut tehdaan loopissa. Hidas vastaanotto/lahetys ei
  odota kastelutehtavassa. Tilakopio ja tyopaikka suojataan kriittisilla osilla.
- Kaikki tuetut reitit vaativat Basic Authin. POST vaatii CSRF:n ja saman
  alkuperan Originin. Host on laitteen IP. Ei mielivaltaista CORSia. JSON on
  littea, rajattu ja tyypitetty; SDK:n cJSON tekee varsinaisen jasennyksen.
- pump-ticket antaa 128-bittisen satunnaisen kertakayttolipukkeen, kohteeseen
  ja on/off-toimintoon sidottuna. Voimassaolo 5 sekuntia, taulukossa enintaan 8.
  Kulutus ennen ohjausta, myos hylkayksessa. Pysaytykset/yhteysmuutokset,
  tehdasreset ja Auth-vaihto mitatoivat vanhat lipukkeet. Boot ei palauta niita.
  HTTP-tyopaikan odotusraja on 2 sekuntia; vanhentunutta jonopyyntoa ei suoriteta.
- Web-vahvistus on toimintoon sidottu satunnainen kertakayttotunniste,
  ei tekstin kirjoittamista tai 15 sekunnin aikarajaa. Vain yksi odotus.
  Uusi vahvistus, muu POST tai Serial-komento peruuttaa aiemman; GET ei.
  Web ja Serial eivat vahvista toisiaan. Factory palauttaa nyt bool-tuloksen
  API-vastausta varten; Serialin toiminta sailyy.
- API ei ole viela laitteella testattu. Samanaikaiset selaimet, hitaat socketit,
  FreeRTOS, NVS ja ajonaikainen muisti vaativat laitetestit. Selainpuolen
  automaattisten uusintakomentojen esto on toteutettu Tila-/Pumput-UI:ssa.

- Validoitu pumppuohjausrajapinta on toteutettu: controlAllPumps(running) ja
  controlPump(id, running). Tyhja String = onnistuminen, muu teksti = virhe.
  Virheellinen tunnus hylataan ennen taulukkoihin paasya. Kaynnistys tarkistaa
  kayttoluvan ja NVS-latauslukituksen; pysaytys sallitaan myos lukituksen aikana.
  Serial on/off kayttaa samaa rajapintaa kuin tuleva Web. Nykyiset tilasiirtymat
  ja yhteinen turva-aika sailyvat; toistuva on ei pidenna jakson aikarajaa.
  Kutsut sarjoitetaan ohjaustehtavaan. HTTP/Auth/CSRF ja komentojen tuoreus-
  tai kaksoiskappalesuojaus eivat kuulu tahan paikalliseen rajapintaan.

- Vanha kasikaynnistyskomento (`on` tai `on <id>`) ei saa toteutua
  myohemmin yhteyden palautuessa, laitteen uudelleenkaynnistyessa tai
  selaimen/palvelun yrittessa lahettaa aiempaa pyyntoa uudelleen.
  Kaynnistyskomentoja ei saa jonottaa rajattomasti tai palauttaa automaattisesti
  voimaan. Suunnittele komentojen lyhyt voimassaolo ja vanhentuneiden hylkays;
  tarkka toteutus ja aikaraja paatetaan Web-/etakayton suunnittelussa.
- Uusintalahetys tai saman komennon kaksoiskappale ei saa aloittaa uutta
  kastelujaksoa tai pidentaa pumpun turva-aikaa.
- Kayttaja hyvaksyi vanhentuneiden ja kahdentuneiden pumppukomentojen
  suojauksen. Selain ei automaattisesti uusi kaynnistyspyyntoa yhteyskatkon
  jalkeen. ESP32 tarkistaa komentojen tuoreuden ja tunnisteet; tarkka mekanismi,
  voimassaoloaika ja rajattu tunnisteiden muistimaara sovitaan toteutuksessa.
  Suojaus huomioi laitteen uudelleenkaynnistyksen ja useat selaimet.
- Tilaa muuttavat Web/API-pyynnot eivat kayta GET-metodia. Kaikki muuttavat
  reitit suojataan sivustojen valisilta luvattomilta pyynnoilta (CSRF), myos
  asetusten vaihto, pysaytys, tunnusten poisto ja tehdasreset. Tarkistus tehdaan
  ESP32:ssa, ei vain kayttoliittymassa. Toteutuksessa kaytetaan esimerkiksi
  laitteen antamaa CSRF-tunnistetta ja pyynnon alkuperan tarkistusta;
  Basic Auth tai pelkka POST-metodi ei yksin ole CSRF-suojaus.
  Ei sallita mielivaltaisten ulkopuolisten sivustojen CORS-paasya hallintaan.
  Tavoite on kevyt kotikayton perussuojaus, ei raskas kayttajatilijarjestelma.
- Selain erottaa lahetetyn pyynnon, laitteen hyvaksynta-/virhevastauksen ja
  laitteen ilmoittaman nykytilan. Pelkka `off`-pyynnon lahettaminen ei oikeuta
  nayttamaan pumppua sammutettuna. Jos vahvistus puuttuu tai yhteys katkeaa,
  nayta tila vanhentuneena/tuntemattomana, ei oletuksena pois paalta.
- Laitteen ilmoittama ohjaustila ei viela ole fyysinen palaute pumpun
  kaynnista tai veden virtauksesta. Rautatason varmistukset suunnitellaan erikseen.
- Palvelimen komentoturva on toteutettu edella kuvatulla tavalla. Selainpuolen
  kayttaytyminen ja lopulliset laitetestit ovat viela avoimia.

## Web- ja etakayton kirjautuminen: HTTP Basic Auth

PIN-kirjautuminen on hylatty ja korvattu seuraavalla suunnitelmalla.
HTTP API:n kirjautuminen on toteutettu. Vanhan PIN-suunnitelman yrityslukituksen
saantoja ei siirreta automaattisesti uuteen toteutukseen.

- HTTP Basic Auth suojaa kaikki hallintasivut ja API-reitit ESP32:ssa.
  Kirjautuminen tapahtuu selaimen omalla kirjautumisikkunalla.
- Oletuskayttajatunnus on kastelu ja oletussalasana kastelu2.
- Tunnukset voi muuttaa Serialista ja webista ilman uudelleenohjelmointia.
  Ne tallennetaan Preferences/NVS-muistiin; salasanaa ei kaiuteta tai lokiteta.
- Oman tukiaseman WPA2-oletussalasana on myos kastelu2, mutta se on
  erillinen asetus HTTP Auth -salasanasta. Tukiaseman oletus-SSID on
  Versovahti, ja verkon nimi on nakyva, ei piilotettu.
- Tehdasasetusten palautus palauttaa molemmat salasanat ja kayttajatunnuksen
  oletuksiin seka poistaa kotiverkon Wi-Fi-tunnukset.
- Ensimmainen versio toimii lahiverkossa. Basic Auth ei salaa HTTP-liikennetta.
  Oletussalasanat ovat heikkoja; tuleva internetkaytto suunnitellaan erikseen
  VPN:n tai HTTPS-valityspalvelimen kautta, ei suoraan avaamalla HTTP-porttia.

## Toteutetut parannukset ja avoimet jatkoaiheet

- Käsikirjan ohjeiden uudelleenjärjestely on tehty
  [versiossa 14](docs/Versovahdin_kasikirja_14.docx). Säiliövahdin käyttö on
  luvussa 3.4 ja GPIO15-kytkentä luvussa 9.3. Luvut 6.5–6.6 käsittelevät
  palautuspistettä asetuskokeiluun, ladattavaa JSON-tiedostoa kortinvaihtoon
  ja palautuksen eri tilanteita. Yömykistykselle ja puuttuvan kellonajan
  käsittelylle on luku 7.4. Fyysiset varmennukset ovat käyttöönottotestien
  jatkokokeissa.

- Rajattu refaktorointi on toteutettu:
  - Asetusten DEFAULT_*-vakiot ovat yhteiset alkuarvoille, factoryResetille
    ja loadConfigin oletuksille/virhepalautuksille. Nykyiset arvot eivat muuttuneet.
  - applySetting(key, value) ja applySensorCalibration(id, dry, wet) tarkistavat
    ja muuttavat asetukset ilman Serial-komennon tulkintaa. Paluuarvo on tyhja
    String onnistumisessa tai virheteksti hylkayssa. Ne eivat tallenna NVS:aan;
    kutsuja kutsuu saveConfigia onnistumisen jalkeen. Serialin automaattinen
    tallennus sailyy. Pumpun poiskytkentaan liittyvat ohjauslokit sailyvat.
  - readSmoothedAnalog lukee ja tasoittaa RAW:n, eika itse muuta kastelutilaa
    tai varoituksia. Funktio-osoitin mahdollistaa tarkistuksen naytteiden valissa.
    readSensorMoisture antaa sille checkPumpTime-funktion ja kasittelee sen
    jalkeen lukuvirheet, varoitukset ja kalibroinnin entiseen tapaan.
  Tuleva Web-kerros ei saa muuttaa yhteista tilaa rinnakkain loopin kanssa:
  muutokset taytyy sarjoittaa ohjaustehtavaan. Wi-Fi ja HTTP API on toteutettu,
  myos kaikki kuusi Web-nakymaa on toteutettu.
- Host-regressiot: node tests/refactor-regression.cjs. Testi suorittaa rajatun
  C++-osajoukon muunnettuja funktiorunkoja Node-ymparistossa ja simuloi I/O:n.
  Valinnainen toinen argumentti on refaktorointia edeltava lahdekoodi vertailuun.
  Testit eivat ole ESP32-simulaattori eivatka korvaa Arduino-kaannosta/laitetesteja.
- Loop-tehtavan watchdog-valvonta on otettu kayttoon setupin lopussa
  enableLoopWDT()-kutsulla. Arduino kuittaa sen kierrosten valilla.
  Nykyisen Arduino-ESP32 3.3.12 / S3 -kaannoskokoonpanon Task WDT on alustettu
  5 sekunnin rajalla ja resettiin johtavalla panic-asetuksella.
  Pitka estava odotus voi laukaista sen, mutta check/cooldown-tilojen
  aikaleimoihin perustuva odotus ei esta loopin etenemista.
- Vesivahinkojen rautatason varmistukset suunnitellaan myohemmin:
  releiden turvallinen pois-tila bootin/resetin/sahkokatkon aikana ja
  ohjelmasta riippumaton pumppujen katkaisu. Arvioi myos releen juuttuminen,
  mahdollinen lappovirtaus pumpun ollessa pois ja veden maaran rajaaminen.
  Watchdog-reset ei yksin takaa veden virtauksen pysahtymista. Toteutusta
  tai komponentteja ei ole viela paatetty.
- Kalibrointialueen poikkeamavaroitus on toteutettu: `set sensorwarn 0|1`
  ja `set warntol 0-100`, tallennus Preferences-avaimiin swarn/wtol.
  Oletukset OFF ja 10 %. Toleranssi on prosenttia DRY/WET-valin leveydesta.
  Vain itse kalibroidut, kaytossa olevat anturit osallistuvat varoituksiin.
  Kolme perakkaista onnistunutta tasoitettua mittausta vahvistaa varoituksen
  ja myos palautumisen. Sekae automatiikan ettae `sensors`-komennon lukemat lasketaan.
  Vain tilanmuutoksista ilmoitetaan. ADC-virhe katkaisee vahvistusjonon,
  mutta ei kuittaa aktiivista varoitusta. Asetusten/kalibroinnin muuttaminen
  tyhjentaa asiaankuuluvan varoitustilan. Varoitukset eivat muuta kastelua.
  Poikkeamavaroituksen poistaminen kaytosta ei poista ADC-virheiden pysaytysta.
- Halytyslogiikka toteutettu 18.10.2026: ADC-lukuvirheet, vahvistetut
  kalibrointipoikkeamat ja cfg/network-lataus/tallennusvirheet.
  GPIO5 yhteinen LED/aktiivisummeri, 3.3 V low-trigger/open-drain.
  `set alarm 0|1` (fyysisen lahdon oletus OFF), `set alarmrepeat 1-3600`
  (oletus 30 s), 100 ms pulssi ilman delayta. `alarm status/ack/test` seka
  vastaavat web-toiminnot. Kuittaus koskee vain nykyisia syita; uusi tai
  palautumisen jalkeen toistuva vika halyttaa. Ei vaikutusta kastelulogiikkaan.
  Ohjelmalliset ilmoitukset sailyvat lahdon ollessa pois. Ei viela tapahtumalokia.
  Kytkenta ja laitetestit HARDWARE_IO.md ja ALARMS.md. DOCX:n uusi luku 13
  (docs/Versovahdin_kasikirja.docx) sisaltaa kytkentakuvat ja
  liitantaulukot; halytyksen vanhat IO-varauskuvaukset on paivitetty.
  Fyysinen mykistyskytkin lisatty GPIO7-GND-valiin, INPUT_PULLUP ja Bounce2 50 ms.
  Suljettu mykistaa yhteisen LED/summerilahdon ja testin; ei kuittaa syita
  eika muuta asetuksia. Avattaessa kuittaamaton vika halyttaa heti uudelleen.
  Web/Serial nayttavat mykistyksen myos ilman aktiivista vikaa.
  GPIO5:n open-drain-lahtoon on kytketty sisainen ylosveto (PULLUP).
  Ulkoisen vastuksen tarve ja summerimoduulin boot/reset-tila varmennetaan
  laitteella; pelkka osien lukumaara ei varmista low-trigger-version kytkentaa.
- Serial-komennon pituus on rajattu 128 tavuun (aiemmin 80). UTF-8-merkki
  voi vieda useita tavuja. Raja riittaa wifi set password -komentoon myos
  63 tavun salasanalla. parseTextCommandValue-apufunktio on toteutettu:
  se sailyttaa arvon kaikki valilyonnit ja tarkistaa pituuden tavuina.
  Wi-Fi-komennot on toteutettu; ne kutsuvat parseria alkuperaisella
  rawCommand-rivilla. Nykyiset komennot trimmaavat vain oman rivikopionsa.
  Liian pitka rivi hylataan
  kokonaan rivinvaihtoon asti; seuraava rivi kasitellaan normaalisti.
  CRLF-rivinvaihdon CR ohitetaan. Kierroskohtaista sarjakasittelymaaraa ei
  rajata: kayttaja lahettaa komennot kasin. Arvioi tarve uudelleen vain,
  jos sarjaporttia alkaa kayttaa toinen ohjelma automaattisesti.
- Anturivikojen tunnistus: irronnut johto, poikkeava lukema, jumittunut arvo.
  Sovi mittauksen hylkays ja automaattikastelun estaminen ennen toteutusta.
- ADS1115-ratkaisu ja S3-pumppupinnit on toteutettu. Laitetestaus on avoin.
  Alkuperaisen ESP32:n ADC2/Wi-Fi-rajoitus ei sellaisenaan kuvaa S3:a.
- Kalibroinnin CLI/NVS on toteutettu; varmista fyysisesti kalibrointi ja
  sovita rajat uudelleen, jos ADC vaihtuu.
- Asetustallennuksen virheet: kirjoitusten paluuarvot tarkistetaan nyt.
  Osittaisen tallennuksen palautuminen ja NVS-virheiden laitetestit ovat avoimia.
- Kosteusrajojen suhde on tarkistettu: target > th. Ristiriitainen set-komento
  hylataan muuttamatta asetuksia. NVS:sta ladattu virheellinen pari palautuu
  RAMissa oletuksiin 35/55; palautus tallentuu seuraavalla asetustallennuksella.
- Kuivuuslaskuri nollataan, kun th, mode tai anturien kaytossaolo oikeasti
  muuttuu. Saman arvon asettaminen, hylatty komento ja muut asetukset eivat
  nollaa laskuria. Kalibrointi nollaa laskurin entiseen tapaan.
- Releohjauksen oletus on Active Low: LOW paalle, HIGH pois. Napaisuus valitaan
  koodin PUMP_ACTIVE_LOW-vakiolla. Setup esiasettaa pois-tason ennen OUTPUTia.
  Varmista relekortin 3.3 V ohjausyhteensopivuus, tulovirta ja turvallinen
  resetin/bootin aikainen oletustaso ennen pumppujen kytkemista. LOW-ohjauksessa
  GPIO voi ottaa virtaa vastaan (sink); Active Low ei poista GPIO:n virtarajoja.
- Kattavat kayttoohjeet on toteutettu web/help.html:ssa. Laitetestit ovat yha
  tekematta: yksittaispumput, yhteinen turva-ajastin,
  uudelleenkaynnistys, kalibrointi, tallennuksen virheet ja tehdasasetukset.
- Laskentatilat on toteutettu: 0 = Average, 1 = Trimmed average (vahintaan
  kolme kaytossa olevaa anturia), 2 = Median. Parillisella anturimaaralla
  median on kahden keskina olevan arvon keskiarvo kokonaisluvuksi katkaistuna.
  Mode tallentuu NVS:aan ja nakyy help/status/config/sensors-tulosteissa.
  Median ei yksin takaa suojaa kaikilta anturivioilta.
- Average with dry guard, lowest ja dry-biased average on hylatty jatkolistalta:
  viallinen kuiva lukema voisi ohjata kastelua liikaa. Anturien luotettavuuden
  arviointi on avoin jatkoidea, ei uusi sovittu laskentatila.
- .gitattributes on lisatty: `* text=auto eol=lf` yhtenaistaa tekstitiedostojen
  rivinvaihdot LF-muotoon ja jattaa binaaritiedostot muuntamatta.
- Englanninkielinen README on viela avoin dokumentointitehtava.

## Paatokset nykyisen toiminnan sailyttamisesta

- Kasikastelun jalkeen ei lisata cooldownia tai automaattisten mittausten
  estoa. `off` pysayttaa kastelun ja palauttaa IDLE-tilaan; automatiikka
  jatkaa nykyisten tarkistussaantojen mukaan. Kasikastelun jalkeinen
  cooldown ja `off`-komennon automatiikan tauotus poistettiin jatkolistalta
  kayttajan paatoksella.

## Tukiaseman IP-asetukset (toteutettu, Web-muokkaus viela suunnitelma)

- Oman tukiaseman oletus-IP on 192.168.42.1 ja aliverkon peite 255.255.255.0
  (aliverkko 192.168.42.0/24). Web-hallinta avataan osoitteesta
  http://192.168.42.1. Tama vahentaa ristiriidan todennakoisyytta mutta ei
  takaa, ettei kotiverkko kayta samaa aliverkkoa.
- Tukiasema jakaa liittyville puhelimille ja tableteille IP-osoitteet DHCP:lla.
  Kotiverkkoyhteys kayttaa erikseen reitittimen DHCP:ta; sen osoite voi vaihtua.
- Tukiaseman IP-osoite ja aliverkon peite ovat muutettavissa Serialista ja
  webista ilman uudelleenohjelmointia ja tallennetaan Preferences/NVS-muistiin.
  DHCP-osoitealue sovitetaan valittuun aliverkkoon. Virheelliset asetukset
  hylataan. Paallekkaisyys kotiverkon kanssa tarkistetaan, kun kotiverkon
  osoite ja peite ovat tiedossa, myos DHCP-osoitteen vaihtuessa. Ristiriidasta
  annetaan selkea ilmoitus ja ohje tukiaseman osoitealueen muuttamiseen.
  Automaattista aliverkon vaihtamista ei toteuteta ensimmaisessa versiossa.
- Ennen muutoksen kayttoonottoa varoitetaan hallintaosoitteen vaihtumisesta
  ja mahdollisesta yhteyskatkoksesta. Oletusosoite ja osoitteen vaihtaminen
  selitetaan kayttoohjeissa. Serial sailyy palautusreittina.

## Anturitulosten nayttovalimuisti (toteutettu)

- Jokaisella anturilla on RAMissa viimeinen onnistunut RAW/prosentti,
  onnistumisaika seka viimeisen yrityksen aika ja onnistumistila.
  Puuttuva/virheellinen tulos ei ole 0 %; virheen jalkeen vanha arvo on STALE.
- `sensors` tekee edelleen tuoreen diagnostisen kierroksen. `sensors cached`
  nayttaa tulokset ja iat mittaamatta. `sensors refresh` jonottaa yhden
  nayttomittauksen loopissa suoritettavaksi; toistuvat odottavat pyynnot yhdistyvat.
- Onnistunut automaattikierros voi palvella odottavaa paivityspyyntoa ilman
  toista kierrosta. Nayttomittaus ei lisaa kuivuusvahvistuksia tai muuta
  automaattitarkistuksen aikataulua. ADC-virheen nykyinen kuivuuslaskurin nollaus,
  WATERING-pysaytys, varoitukset ja pumpun turva-aika sailyvat.
- Kalibrointi, anturin kaytossaolon muutos ja tehdasreset mitatoivat vanhan
  tuloksen. Tulevat Web-tilakyselyt lukevat vain valimuistia ja nayttavat iat.
  Paivityspyyntoja ja valimuistia kasitellaan samassa ohjaustehtavassa;
  refresh-liput eivat ole eri tehtavien rinnakkaisuuslukitus.

## Web-kayttoliittyman tiedostojen toteutustapa

- Toteutettu: Tila- ja Pumput-sivut, yhteinen mobiilinavigaatio,
  valimuistin tilapaivitys, kaynnistyksen vahvistus ja pysaytys kaikilta sivuilta.
  Myos Anturit-, Asetukset-, Jarjestelma- ja Kayttoohjeet-sivut on toteutettu.
- Jarjestelma: WiFi-tunnusparin valmistelu ja aktivointi, AP-asetukset ja
  kasipyynto, HTTP-tunnusparin vaihto, save, toimintokohtaiset wifi clear/factory
  -vahvistusikkunat. Salasanat piilotettu; onnistunut tallennus tyhjentaa kentan.
  Tunnusvaihdon/yhteyskatkon ohjeet naytetaan, tehdasreset siivoaa paikalliset luonnokset.
- Kayttoohjeet: kayttoonotto, tilakone ja hystereesi, kaikki parametrit/komennot,
  kalibrointi samassa marassa/kuivassa mullassa, verkon vaihto/palautuminen,
  tallennusvirheet ja ohjelmallisen turvallisuuden rajat. Ei internet/CDN-riippuvuutta.
  Kalibrointimittausten ajaksi poistetaan kaikkien pumppujen kayttoluvat:
  pelkka off ei esta automatiikan myohempaa uutta kaynnistysta. Palautus
  vasta mittausten, kasvupaikalle palautuksen ja kosteusrajojen tarkistuksen jalkeen.
- Anturit: RAW, kosteus, mittauksen ika/virhe, kayttolupa, omat DRY/WET-arvot
  ja nayttomittauksen pyynto. Kalibrointi estetty kastelun aikana, myos
  pois kaytosta olevan anturin kalibrointi onnistuu nykyisella API:lla.
- Asetukset: kosteusrajat, ajat, kolme laskentatapaa, varoitukset/toleranssi
  ja pumppujen kayttoluvat. Tallennus asetuskohtaisesti nykyisilla validoinneilla.
  Muokkaukset eivat katoa tilapaivityksessa; nykyinen laitearvo naytetaan erikseen.
  Virhe tai kadonnut vastaus ei poista tallentamattoman muokkauksen merkkia.
- Lahteet web/-hakemistossa; tools/embed-web.cjs tuottaa pakatun web_assets.h:n.
  Generointi on tehtava web-lahteiden muokkauksen jalkeen ennen kaannosta.
- Testit: tests/web-assets-regression.cjs tarkistaa pakattujen resurssien
  vastaavuuden lahteisiin ja tarjoilun suojaukset. tests/web-ui-regression.cjs
  testaa 36 selaintarkistusta puhelin-, tabletti- ja tyopoytakoossa testilaitteella
  (ei oikealla ESP32:lla), mukaan lukien kadonnut komentovastaus ja stop
  kaynnistyslipukkeen haun aikana. Kuvat tallentuvat .build-web-ui/-hakemistoon.
- tests/web-settings-regression.cjs testaa 60 Anturit-/Asetukset-tarkistusta
  samoissa kolmessa nayttokoossa: lomakkeet, Serialia vastaavat hylkaykset,
  keskeneraiset muokkaukset, NVS-virheen simulointi, kaanteinen kalibrointi,
  kastelun aikainen kalibrointiesto ja yhteyskatko. Ei korvaa laitetesteja.
- tests/web-system-regression.cjs testaa verkkoasetusten parit, UTF-8-rajat,
  NVS-virheen simuloinnin, AP-kasipyynnon, salasanan piilotuksen, kertakayttoiset
  vahvistukset, kastelun alkamisen factory-ikkunan aikana ja ohjeiden luettavuuden
  yhteyskatkossa kolmessa nayttokoossa. Basic Authin oikea selaindialogi,
  Wi-Fi/DHCP ja yhteyden todellinen vaihtuminen vaativat laitetestin.

- Sovittu: erilliset HTML-sivut tilalle, pumpuille, antureille, asetuksille,
  jarjestelmalle ja kayttoohjeille. Sivut kayttavat yhteisia CSS- ja
  JavaScript-tiedostoja tarpeettoman monistamisen valttamiseksi.
- Lahdetiedostot pidetaan projektissa erillisina, mutta sisallytetaan
  firmwareen kaannosta varten. ESP32 tarjoaa sivut omista URL-osoitteistaan.
- Ensimmainen versio ei kayta LittleFS:aa eika erillista tiedosto-osiota:
  ohjelma ja kayttoliittyma latautuvat samalla firmwarelatauksella.
- Asetukset sailyvat Preferences/NVS:ssa; niiden muuttaminen Serialista
  tai webista ei vaadi firmwarelatausta. Kayttoliittyman muuttaminen vaatii.
- Tiedostojen rakenne pidetaan sellaisena, etta LittleFS voidaan ottaa
  myohemmin kayttoon, jos erillinen kayttoliittyman paivitys tulee tarpeelliseksi.

## Mittaushistoria ja selainkuvaajat

- 31.10.2026 kayttaja pyysi koko jarjestelman kuvaajien suunnittelua ja
  paatti historian sailyvan myos virrankatkaisun yli. Aiempi alustava
  RAM-historiaehdotus on taman osalta korvattu.
- Suunnittelupohja: [Historiasuunnitelma](docs/HISTORIASUUNNITELMA.md).
- Ehdotukset kattavat mullan yhteis-/anturikohtaiset kosteudet, pumppujen
  kayntijaksot, huoneilman lampotilan ja ilmankosteuden, tapahtumamerkinnat,
  CSV-viennin ja paikallisen pysyvan kiertavan lokin.
- Kuvaajat eivat kaynnista ylimaaraisia mittauksia tai muuta kastelupaatoksia.
- Historia ei ole kriittista: 31.10.2026 tarkennettu suunnittelupohja on
  kayttajan valitsema RAM-puskurointi ja uusien tietueiden erakirjoitus.
  Vaihtoehdot: 1-4 kertaa paivassa (24/12/8/6 h) tai 2, 4 tai 7 paivan
  valein (48/96/168 h). Oletusehdotus 12 h. Myos eri tietoryhmien
  sailytysajat ovat kayttajan muutettavia. Katkossa voidaan
  menettaa koko kirjoittamaton jakso. Kuluminen arvioidaan lohkojen
  pyyhintojen, datamaaran ja tiedostojarjestelman lisakirjoitusten perusteella.
- Historian ensimmainen toteutus on nyt koodissa. Kaytto, rajat ja
  jatkovarmennukset: [HISTORY.md](HISTORY.md). Historialla on yhteinen
  kapasiteettiraja; sailytysasetukset eivat varaa erillisia arkistikiintioita.

## Kayttoohjeisiin lisattava kalibrointiohje

- Lisaa webin Kayttoohjeet-nakymaan vaiheittainen ohje fyysiseen,
  anturikohtaiseen kalibrointiin, ei pelkastaan cal-komennon syntaksia.
- Mittaa jokaisen anturin WET-arvo mahdollisimman samanlaisessa hyvin
  marassa mullassa ja DRY-arvo samalla tai vastaavalla hyvin kuivalla mullalla.
  Tarkastele tasoitettuja RAW-arvoja ja odota lukemien vakiintumista.
- Selita anturin tunnisteen valinta, omien DRY/WET-arvojen syottaminen
  Serialista ja webista, tallennus seka tuloksen tarkistus: DRY noin 0 %,
  WET noin 100 %. Fyysiset lukemat voivat vaihdella mittauskohdan mukaan.
- Kerro, etta kyse on suhteellisesta kosteusasteikosta, ei absoluuttisesta
  maaperan vesipitoisuudesta. Oletusarvot eivat korvaa fyysista kalibrointia.
- Ohjeista pysayttamaan kastelu ennen kalibrointiarvojen muuttamista ja
  tarkistamaan kosteusrajojen sopivuus kalibroinnin jalkeen.

## Kalibroinnin laitetestit (vielae tekematta)

1. Vanha NVS c0-c7-avaimilla: niita ei kayteta, oletukset 24000/12000,
   kaikki anturit DEFAULT CALIBRATION. Ilman tallennettuja kayttolupia kaikki
   pumput/anturit ovat OFF. Salli testin anturit/pumput erikseen; automaatti
   saa edelleen kayttaa oletuskalibrointia ilman omaa DRY/WET-paria.
2. `cal 0 24000 12000`, `config`, uudelleenkaynnistys: arvot ja kalibrointitila sailyvat.
3. Kalibroi sensor7 sen ollessa pois kaytosta: muut anturit ja kaytossaolo eivat muutu.
4. Hylkaa puuttuvat/ylimaaraiset argumentit, sensor8, ei-kokonaisluvut,
   ylivuotavat luvut, negatiiviset arvot, 32768 ja alle 100 yksikon ero.
5. Hyvaksy ero tasan 100 ja kaanteinen pari, kuten `cal 1 1000 3000`.
6. Varmista DRY=0 %, WET=100 %, valiarvot ja rajojen ulkopuolinen 0-100 % rajaus.
7. WATERING/MANUAL-tilassa `cal` hylataan ja pumppujen tila/ajastin sailyvat.
8. `factory`, `confirm`: kalibroinnit palautuvat oletuksiin ja DEFAULT CALIBRATION -tilaan
   myos uudelleenkaynnistyksen jalkeen.
9. Varmista virheellisen tallennetun parin oletuspalautus ja tallennusvirheen ilmoitus.
10. Varmista molempien moduulien kanavat ja sensor4-7:n lukeminen oikealta moduulilta.
11. Irrota kaytossa oleva moduuli: automaattikastelu ei kaynnisty/pumput sammuvat.
12. Toisen moduulin puuttuminen ei esta toimintaa, jos sensor4-7 ovat pois kaytosta.
13. Testaa jumittunut I2C-vaeylae, muunnosaikaraja ja pumpun turva-aika `sensors`-komennon aikana.
14. Varoitukset: oletuksena OFF/10 %, asetukset sailyvat uudelleenkaynnistyksessa,
    tehdasreset palauttaa oletukset. Hylkaa sensorwarn=2 ja warntol=-1/101.
15. DRY=24000/WET=12000, warntol=10: 10800 ja 25200 eivat varoita,
    kolme perakkaista lukemaa 10799 tai 25201 vahvistaa varoituksen vain kerran.
16. Yksi/kaksi poikkeamaa ja normaali lukema eivat vahvista varoitusta.
    Aktiivinen varoitus poistuu kolmen normaalin lukeman jalkeen vain yhdella ilmoituksella.
17. Testaa kaanteinen DRY/WET-pari, toleranssit 0/100, kalibroimattoman ja
    poiskytketyn anturin ohittaminen, ADC-virheen jonon katkaisu ja
    varoituksen poistaminen kaytosta. Kastelupaatokset eivat muutu varoituksista.
18. Keraa kaksi kuivaa havaintoa: todellinen th/mode/sensor-muutos vaatii
    kolme uutta havaintoa. Sama arvo, hylatty muutos ja target/check/maxpump/
    cooldown/pump/varoitusasetukset sailyttavat laskurin.
19. Hylkaa target <= th ja th >= target. Hyvaksy yhden prosenttiyksikon ero
    seka parit 0/1 ja 99/100. Varmista NVS:n ristiriitaisen parin 35/55-palautus.
20. Testaa releet ensin ilman pumppukuormaa: boot/reset/off/maxpump = pois,
    on ja on <id> = oikeat releet paalle. Varmista HIGH/LOW-tasot ja se,
    ettei rele aktivoidu GPIO:n kelluessa ennen setupia.
21. Watchdog: tee erilliseen testiversioon yli 5 sekunnin estava odotus
    loopiin ja varmista watchdog-ilmoitus seka reset ilman pumppukuormaa.
    Varmista normaali toiminta kahdeksalla anturilla, sensors-komennolla ja
    asetustallennuksilla. Tarkista releiden pois-tila myos resetin aikana.

## Anturien syotonohjaus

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

## SHT41 huoneilman mittaus

SHT41 on paatetty ottaa kayttoon asunnon lampotilan ja suhteellisen
ilmankosteuden nayttamiseen. Se ei vaikuta kastelupaatoksiin, pumppuihin,
maankosteusanturien releeseen tai halytyslahtoon.

- 3.3 V jatkuva syotto, yhteinen GND, SDA GPIO8 ja SCL GPIO9.
- Sama 100 kHz I2C-vayla kuin ADS1115:t; SHT41-AD1B osoite 0x44,
  ADS1115:t 0x48 ja 0x49. Ei uusia GPIO-varauksia tai kirjastoriippuvuuksia.
- I2C-ylosvedot vain 3.3 V:iin. Tarkista kaikkien moduulien rinnakkaiset
  vetovastukset. Lyhyt anturikaapeli; pitkan kaapelin toimivuutta ei oleteta.
- room_sensor.h toteuttaa valmistajan 0xFD-mittauksen, 10 ms odotuksen
  loopia pysayttamatta, molempien tulosten CRC-8-tarkistuksen ja muunnokset.
- Mittaus heti kaynnistyksen jalkeen, sen jalkeen 30 s valein.
  Anturin puuttuessa tai virheessa uusitaan samalla 30 s valilla.
  Lammitinta ei kayteta. Wire-kutsut kayttavat yhteista 20 ms aikakatkaisua.
- GET /api/state ja /api/config sisaltavat room-objektin: valid, has_reading,
  last_attempt_valid, temperature_c, humidity_percent ja age_ms.
  Ennen onnistunutta mittausta arvot ja ika ovat null.
  Virheessa viimeinen hyva tulos sailyy mutta valid=false. Myos 90 s vanha
  tulos on vanhentunut. API:n lukeminen ei kaynnista mittausta.
- Etusivun Asunnon olosuhteet nayttaa arvot, mittauksen ian ja virhetilan.
  Selainyhteyden katketessa koko sivun tiedot merkitty mahdollisesti vanhoiksi.
- Anturipaa elektroniikkakotelon ulkopuolelle, suojaan vedelta, auringolta
  ja lammonlahteilta. Muoviputkikotelon ohje kirjattu kehitysmuistioon.
- Kayttoonotto: tarkista mittaus, anturin irrotus, virhemerkinta ja palautuminen
  uudelleenkytkennan jalkeen. Tarkista ettei anturin poissaolo muuta kastelua.
- Host-testi: node tests/room-sensor-regression.cjs. Fyysinen anturi/I2C-testi
  on tehtava oikeilla moduuleilla; ohjelmatestit eivat todista niiden toimintaa.

Lahde: [Sensirion SHT4x datalehti](https://sensirion.com/media/documents/33FD6951/661CD142/HT_DS_Datasheet_SHT4x.pdf).

## Oletettu kohdekortti ja historian muisti 31.10.2026

- Kayttajan tarkennus: ESP32-S3 N16R8 on nyt oletettu kayttoon tuleva kortti.
- partitions.csv: 16 MiB flash, kaksi 3 MiB ohjelmaosiota ja 9.875 MiB
  historian tiedostoalue. NVS:n alkuosoite ja koko sailytetaan.
- Arduino/CLI: FlashSize=16M, PSRAM=opi. OTA-osiot varataan mutta
  OTA-paivitystoimintoa ei ole toteutettu.
- Historian PSRAM-puskuri skaalautuu vapaaseen muistiin. Myos levylokin
  paikkamaara skaalautuu suurempaan tiedostoalueeseen.
- Osiojakoa ei ole ladattu laitteeseen. Ennen siirtymista asetukset ja
  mahdollinen vanha historia varmuuskopioidaan. Katso HISTORY.md.
