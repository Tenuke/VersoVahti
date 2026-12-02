# Versovahti Androidille

Sovellus edellyttää Android 13:a (API 33) tai uudempaa.

27.11.2026: API 37 -versio asennettu oikeaan Android 13 -puhelimeen ja
testattu tietokoneen simulaattoria vasten todellisen WLAN-yhteyden kautta.
Asennus, kirjautuminen, asetukset, palautuspiste, simuloidut pumppukomennot,
historia, yhteyskatko/palautuminen, kierto ja takaisin-painike tarkistettu.
Tulokset, pienet käytettävyyshavainnot ja vielä puuttuvat Android 17- sekä
ESP32-kokeet: [puhelintestin pöytäkirja](../KAYTTOONOTTOTESTIT.md#android-13--puhelinkoe-ja-simuloitu-taustapalvelu-27112026).

Käännösrajapinta ja kohdeversio ovat API 37 (Android 17). Android 17:ssä
sovellus pyytää lähiverkkoluvan ennen Versovahdin sivun avaamista. Luvan
myöntämisen jälkeen yhteys jatkuu automaattisesti. Jos lupa evätään,
yhteyttä ei avata. Luvan voi sallia puhelimen sovellusasetuksissa ja
yrittää uudelleen **Päivitä**-painikkeella. Android 13–16:ssa uutta lupaa
ei pyydetä. Osoitteen muistaminen ja varmuuskopiointiasetukset säilyvät.

Sovelluksen tietojen pilvivarmuuskopiointi ja siirto uuteen puhelimeen ovat
sallittuja Androidin oletussäännöillä (käyttäjän päätös 27.11.2026).
`allowBackup=true`, eikä `data_extraction_rules.xml` rajaa sisältöä.
Android jättää esimerkiksi välimuistit ja no-backup-hakemistot itse pois;
toteutuminen riippuu puhelimen varmuuskopiointiasetuksista ja palvelusta.
Versovahdin ESP32-laitteen JSON-varmuuskopiointi on erillinen toiminto.

Ensimmäinen toteutus avaa laitteen omat sivut sovelluksen sisällä. Avaa
`android` Android Studiossa. Käytä JDK 17:ää, Gradle 9.6.0:aa,
Android Gradle Plugin 9.5.3:a, Android SDK 37.0:aa ja Build Tools 37.0.0:aa.
Android Studion tulee tukea AGP 9.5:tä. Synkronoinnin jälkeen käynnistä `app` tai käännä
kehitysversio komennolla `gradle :app:assembleDebug`.

Windowsissa työkalut ovat `D:\DevTools\VersoVahti`-kansiossa.
Käännä projektin juuresta:

```powershell
./tools/build-android.ps1 -Offline
```

Käännös ja molempien julkaisutapojen (debug/release) lint-tarkistus:

```powershell
./tools/build-android.ps1 -Offline -Lint
```

Lähiverkkoluvan käsittelyn JVM-regressio:

```powershell
./tests/android-permission-regression.ps1
```

Testi suorittaa Activityn todelliset lupametodit korvattuja Android-rajapintoja
vasten. Se kattaa Android 13–16:n ohituksen, luvan myöntämisen, epäämisen ja
peruuttamisen, rinnakkaiset yhteysyritykset, uudelleenyrityksen asetuksista
myönnetyn luvan jälkeen, luvan poistamisen ja Activityn tilan tallennuksen.
Se ei suorita Androidin lupadialogia tai todellista WebView-verkkoliikennettä.

SDK-asennus virallisella Android CLI:llä:

```powershell
. ./tools/Set-DevEnvironment.ps1
& "$env:ANDROID_HOME/cmdline-tools/latest/bin/android.exe" --no-metrics --sdk "$env:ANDROID_HOME" sdk install 'platforms/android-37.0'
& "$env:ANDROID_HOME/cmdline-tools/latest/bin/android.exe" --no-metrics --sdk "$env:ANDROID_HOME" sdk install 'build-tools/37.0.0'
```

Kohdeversion muutoksista tarkistettu [Android 16](https://developer.android.com/about/versions/16/behavior-changes-16)
ja [Android 17](https://developer.android.com/about/versions/17/behavior-changes-17),
erityisesti [lähiverkkolupa](https://developer.android.com/privacy-and-security/local-network-permission).
Nykyinen käyttöliittymä käsittelee jo järjestelmäpalkkien/näppäimistön reunat
WindowInsets-rajapinnalla ja takaisin-navigoinnin OnBackInvokedDispatcherilla.

27.11.2026: API 37 -päivityksen `assembleDebug lintDebug lintRelease --offline`
ja JVM-luparegressio läpäisivät. Molemmat lint-raportit: **0 virhettä,
2 varoitusta** (SetJavaScriptEnabled ja IconLauncherShape). APK:n
allekirjoitus, minSdk 33, compileSdk/targetSdk 37 ja lähiverkkolupa tarkistettu.
Android 17:n lupadialogia, WebView-yhteyttä ja Android 16/17:n ulkoasua ei
vielä testattu laitteella. Alla olevat vanhemmat lint-tulokset ovat historiaa.

Uuden työkaluketjun ensimmäinen ajo tehdään ilman `-Offline`-valintaa,
jotta Gradle lataa myös lintin riippuvuudet. Lint-raportit ovat tulosjuuren
`android/app/build/reports/lint-results-debug.html`- ja
`lint-results-release.html`-tiedostoissa. Lint-virheet keskeyttävät ajon;
varoituksia ei piiloteta baseline-tiedostolla.

Gradlen jakelupaketin SHA-256 tarkistetaan virallisen latauspalvelun
tarkistussummaa vasten ennen asennusta. SDK-paketit asennetaan Googlen
SDK-työkaluilla. Työkalujen vanhat versiot voidaan säilyttää rinnalla,
mutta rakennusskripti valitsee yllä mainitun Gradle-version.

Yhteensopivuus: [AGP 9.5:n julkaisutiedot](https://developer.android.com/build/releases/agp-9-5-0-release-notes).

Vanhan XML-varoituksen syy oli AGP 8.13.2:n mukana tullut sdklib 31.13.2:
sen nykyisen SDK-repository-skeeman tuki ulottui versioon 3. AGP 9.5.3:n
sdklib 32.5.3 sisältää myös version 4 skeeman. Erillisen SDK Managerin
päivitys ei siis yksin korjaisi Gradlen käyttämää lukijaa.

26.11.2026: uuden työkaluketjun `assembleDebug` sekä offline-ajo
`assembleDebug lintDebug lintRelease` läpäisivät. XML-versiovaroitus poistui.
Molemmat lint-raportit: **0 virhettä, 9 varoitusta**:

| Tarkistus | Määrä | Arvio ja jatkotoimi |
| --- | ---: | --- |
| OldTargetApi | 1 | targetSdk 35 säilytetty; nosto vaatii uusien Android-versioiden toiminta- ja paikallisverkkokokeet. |
| GradleDependency | 1 | compileSdk 36 säilytetty; uudempi API 37 on saatavilla, mutta nykyinen koodi ei tarvitse sitä. |
| SetJavaScriptEnabled | 1 | Laitteen Web-UI tarvitsee JavaScriptin. Lähdekoodissa WebView rajaa pyynnöt valittuun paikallisosoitteeseen, tiedosto- ja sisältöpääsy on pois eikä JavaScript-siltaa lisätä. |
| DataExtractionRules | 1 | Nykyinen allowBackup=false ei yksin määrittele kaikkien valmistajien laitesiirtoa; tarkat Android 12+ siirtosäännöt erillisenä jatkotyönä. |
| IconLauncherShape | 1 | Nykyinen neliökuvake; mukautuva launcher-kuvake erillisenä ulkoasuparannuksena. |
| SetTextI18n | 4 | Kolme tilatekstiä on Java-koodissa, yksi myös yhdistellään osoitteeseen; siirto strings.xml-resursseihin jatkotyönä. |

Tässä päivityksessä tarkistettiin lähteet, rakennusskripti ja lint-raportit.
Uudella työkaluketjulla tuotettua APK:ta ei asennettu puhelimeen eikä
WebView-, radioyhteys- tai fyysisiä kastelukokeita tehty.

27.11.2026, ensimmäinen lint-korjaus (varmuuskopiointikielto korvattu myöhemmin
yllä kuvatulla käyttäjän päätöksellä): tilatekstit siirretty `res/values/strings.xml`-resursseihin.
Yhteysosoite lisätään `%1$s`-paikkamerkillä; suomenkieliset tekstit säilyvät.
Manifestin `dataExtractionRules` viittaa `res/xml/data_extraction_rules.xml`-
tiedostoon, jossa kaikkien yhdeksän tallennusalueen sisältö on suljettu pois
sekä pilvivarmuuskopioista että laitesiirrosta. Tämä täsmentää aiempaa
`allowBackup=false`-käytäntöä Android 12+:ssa. Puhelimen paikallisia tietoja
ei poisteta; Versovahdin laitteen JSON-varmuuskopiointi on erillinen toiminto.
Sääntöjen tausta: [Androidin varmuuskopiointisäännöt](https://developer.android.com/identity/data/autobackup#Android12).

Korjausten jälkeen `assembleDebug lintDebug lintRelease --offline` läpäisi.
Molemmissa lint-raporteissa **0 virhettä, 4 varoitusta**. SetTextI18n- ja
DataExtractionRules-varoitukset poistuivat. Jäljellä ovat OldTargetApi,
GradleDependency, SetJavaScriptEnabled ja IconLauncherShape. APK:n
allekirjoitus ja mukaan pakatut siirtosäännöt tarkistettiin. Puhelimen
käyttöliittymä- tai todellista varmuuskopiointi-/laitesiirtokoetta ei tehty.

APK: `D:\Build\VersoVahti\irrigation\android\app\build\outputs\apk\debug\app-debug.apk`.
Yhteiset polut: `tools/project-paths.json`. Istunnon alustaminen erikseen:
`. ./tools/Set-DevEnvironment.ps1`. Rakennusskripti ohjaa myös Gradlen
projektivälimuistin lähdepuun ulkopuolelle.

Liitä puhelin Versovahdin kotiverkkoon tai tukiasemaan. Syötä laitteen
paikallinen IPv4-osoite tai valitse **Oletustukiasema** (192.168.42.1).
Mukautettu tukiaseman osoite syötetään käsin. Sovellus muistaa osoitteen.
Kirjaudu laitteen omilla tunnuksilla.

Käytä yläpalkin **Avaa selaimessa** -painiketta JSON-varmuuskopion
lataamiseen ja palautukseen sekä CSV-vientiin. Avaa ensin vastaava Asetukset-
tai Historia-sivu sovelluksessa. Laitteen oma palautuspiste toimii
sovelluksen Asetukset-sivulla.

## Varmennettavat käyttötapaukset

- Käännä APK ja varmista asennus Android-puhelimella.
- Testaa kirjautuminen, osoitteen muistaminen ja yhteyden palautuminen
  kotiverkossa ja laitteen tukiasemassa.
- Android 17: testaa lähiverkkoluvan myöntäminen, epääminen, toistuva epääminen,
  asetuksista myöntäminen ja poistaminen sekä näytön kääntö lupadialogin aikana.
  Tarkista, ettei yhteyttä tai kirjautumista tehdä ilman lupaa.
- Android 13 ja 16/17: tarkista järjestelmäpalkit, näppäimistö, takaisin-ele
  ja näytön kääntö; Android 13–16:ssa ei saa näkyä uutta lähiverkkolupapyyntöä.
- Tarkista asetukset, historia, palautuspiste ja selaimeen siirtyminen.
- Varmenna pumppukomentojen vahvistukset ja pysäytys simulaattorissa tai
  sovitulla testilaitteella ilman pumppukuormaa.

## Laatikkokohtainen kastelu

Sovellus näyttää laitteen samat alueasetukset ja tilakortit kuin selain.
Avaa Asetukset ja Kastelutapa ja laatikot. Myös ohjatun käyttöönoton vaihe 3
käyttää samaa lomaketta. Pumput-sivun laatikkokortit ohjaavat yhtä aluetta;
vanhat pumppupainikkeet käyttävät yhteistä MANUAL-jaksoa.

Asetusmuutoksen pysäytysvahvistus on HTML-dialogi laitteen sivulla.
Peruuttaminen, 30 s vanheneminen ja Pysäytä kaikki nyt toimivat myös tässä
näkymässä. Katkennut yhteys estää uuden käynnistyksen. Sovellus ei laske
kastelutarvetta itse eikä säilytä omaa kopiota alueasetuksista.

24.11.2026: assembleDebug --offline PASS nykyisellä työkaluketjulla.
Puhelin-/WebView-laitekokeita ei tehty. Selaimen puhelinleveyden testi
kattaa sivun käytöksen, ei Androidin radioyhteyttä tai WebView-integraatiota.

Launcher-kuvake käyttää robottipuutarhurin kuvaa. Mukana ovat tiheysversiot
mdpi–xxxhdpi sekä Android 8:n ja uudempien mukautuva kuvake. 1.12.2026
rakennettu APK asennettiin Android-puhelimeen päivityksenä; sovellustiedot
säilyivät.
