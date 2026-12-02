# Versovahti: käyttöönotto ja laitekokeiden tulokset

Tämä on työohje, ei oletus siitä, että käyttäjä muistaisi kokeet itse.
Tee kokeet järjestyksessä ja täytä lopun tulostaulukko. Merkitse myös
kesken jääneet kokeet. Tyhjä ruutu ei tarkoita hyväksyttyä koetta.

Ohje koskee N16R8-korttia, releohjausta, SHT41:tä ja nykyistä historiatoteutusta.
Ohjelmatestit on tehty tietokoneella. ESP32-/pumppulaitteiston kokeita ei ole vielä tehty.
Android-puhelimen ja tietokonesimulaattorin kokeet ovat erillisessä tulosluvussa alla.
Uuden ohjelmaversion jälkeen toista vähintään kokeet 1, 2, 5, 6 ja 7.
USB-päivityspaketin oma käyttö- ja laitetestausohje on [USB_PAIVITYS.md](USB_PAIVITYS.md).

## Android 13 -puhelinkoe ja simuloitu taustapalvelu 27.11.2026

**Rajaus:** oikea Android-puhelin ja todellinen WLAN-yhteys tietokoneeseen.
ESP32, anturit, releet ja pumput eivät olleet käytettävissä. Taustapalveluna
`tools/preview-web.cjs` testikääreellä (HTTP Basic Auth ja yhteyskatkon ohjaus).
Nämä tulokset eivät merkitse tämän dokumentin ESP32-/kastelulaitteiston kokeita tehdyiksi.

- Puhelin: Xiaomi 2201116SG, Android 13 / API 33; Android System WebView
  157.0.8103.50. Sovelluslähde `3afbe8e`, versionName 0.1 / versionCode 1,
  minSdk 33, compileSdk/targetSdk 37. Asennuksessa käytetty aiempaa kehitysavainta.
- Päivitys `adb install -r` onnistui ilman sovellustietojen tyhjennystä.
  Vanha host-asetus säilyi ennen sen vaihtamista simulaattorin osoitteeksi.
- Asennetun puhelin-APK:n SHA-256:
  `34761f08ee1e7d29d51e30478f330160706828d9bf81a2d589bf6ad69350bf1f`.
- UI/XML-kuvat, APK ja simulaattorin pyyntöloki tulosjuuren
  `android/phone-tests-2026-11-27`-kansiossa. WebView-testit tehtiin oikeassa
  puhelimessa ADB:n ja WebView-CDP:n kautta; kyse ei ollut tietokoneselaimen mobiilileveyden emuloinnista.

| Koe | Tulos | Havainto |
| --- | --- | --- |
| Asennus ja käynnistys | PASS | APK päivittyi, sovellus avautui; Android 17:n lähiverkkolupaa ei pyydetty Android 13:ssa. |
| Osoitteen validointi | PASS | 999.1.1.1 hylättiin suomenkielisellä kenttävirheellä. |
| WLAN ja kirjautuminen | PASS | Puhelin avasi tietokoneen simulaattorin ja kirjautui testitunnuksilla. Ei USB-verkkotunnelia. |
| Väärä salasana | OSITTAIN | Pääsy estyi; Päivitä avasi uuden kirjautumisen, mutta ilmoitus jäi epämääräiseksi (alla). |
| Asetuksen tallennus | PASS | Käynnistysraja 35 → 36 välittyi puhelimesta simulaattoriin. |
| Palautuspiste | PASS | Tallennus, esikatselu, peruutus ja palautus 36 → 35 toimivat simulaattorissa. |
| Pumppujen vahvistus | PASS SIMULAATIOSSA | Vahvistuksen avaaminen ja peruutus eivät käynnistäneet mitään; hyväksyntä käynnisti vain kolme sallittua simulaattoripumppua. |
| Pysäytä kaikki | PASS SIMULAATIOSSA | Puhelimen pysäytys sammutti kaikki simulaattoripumput; lopputilassa 0 käynnissä. |
| Anturit ja historia | PASS SIMULAATIOSSA | Anturisivu avautui, historia sai 3 tietuetta ja piirsi 3 SVG-kuvaajaa. |
| Tiedostotoiminnot WebView:ssa | PASS | JSON-lataus/palautus ja CSV-vienti ohjattiin selaimeen; WebView-painikkeet olivat tarkoituksella pois käytöstä. |
| Avaa selaimessa | PASS | Asetuksista avautui Chromeen oikean palvelimen settings.html#varmuuskopio; paluu sovellukseen toimi. Varsinaista tiedoston vientiä/palautusta ei kokeiltu. |
| Palvelinyhteyden katkeaminen | PASS | Simulaattoriyhteyden katkaisu näytti vanhentuneiden tietojen varoituksen ja esti uudet käynnistykset. |
| Yhteyden palautuminen | PASS | Palautui automaattisesti ilman simulaattoripumppujen käynnistymistä. |
| Takaisin-painike | PASS | Androidin takaisin-painike palautti historiasta Anturit-sivulle. Eleohjausta ei kokeiltu. |
| Näppäimistö ja kierto | PASS / HUOMIO | Osoitekenttä ja kirjautuminen käytettävissä näppäimistön kanssa. Pysty-/vaaka-asento toimi ilman vaakaylivuotoa; kierto avasi etusivun uudelleen. Kiertoasetukset palautettu alkuperäisiksi. |
| Kylmäkäynnistys | PASS | Force-stop + käynnistys säilytti osoitteen ja pyysi kirjautumisen uudelleen; kirjautumisen jälkeen yhteys toimi. |
| Virhelokit | PASS rajatussa kokeessa | WebView-testien pageerror-lista tyhjä; viimeisen käynnistyksen sovellusprosessin lokissa ei FATAL EXCEPTION/ANR-havaintoa. |

**Pieni jatkokorjaus:** väärän HTTP Basic -salasanan jälkeen palvelimen 401-sivu
näkyy ja sovelluksen tilateksti jää "Yhdistetään osoitteeseen...". Päivitä
mahdollistaa uuden yrityksen. Lisää erillinen kirjautumisvirheen tilateksti.
Näytön kierto palauttaa nykyisen sivun sijasta etusivun; sivun säilyttäminen
olisi erillinen käytettävyysparannus. Sovelluskoodia ei muutettu tässä testityössä.

**Vielä tekemättä:** Android 17:n todellinen lupadialogi (myöntö/epäys/peruutus,
toistuva epäys, asetuksista myöntö/poisto ja kierto dialogin aikana), Android
16/17:n ulkoasu ja takaisin-ele, todellinen pilvivarmuuskopiointi/laitesiirto,
JSON-/CSV-tiedostokierros sekä kaikki ESP32:n oman tukiaseman ja fyysisen
kastelulaitteiston kokeet. Aiempi JVM-lupatesti ei korvaa näitä laitekokeita.

## Milloin tähän palataan?

Rakentaminen voi kestää kuukausia. Tämä lista säilytetään projektissa sitä
varten: kokeita ei tarvitse muistaa ulkoa eikä tehdä ennen laitteiston valmistumista.
Kun jokin osa on kytketty, valitaan sen mahdollistamat kokeet ja annetaan
niihin vaiheittainen ohje. Jo tehtyjen kokeiden tulokset luetaan ensin.

| Valmis kokoonpano | Mitä voidaan alkaa kokeilla |
| --- | --- |
| ESP32 ja USB | Käynnistyminen, verkkosivut, asetusten säilyminen, USB-päivitys ja varmuuskopio. |
| ADS1115:t ja maankosteusanturit | Kanavien vastaavuus, kalibrointi, anturireleen ajoitus, syötön katkeaminen, takasyöttö sekä mittausvirheestä palautuminen. |
| SHT41 | Lukemat, puuttuvan anturin ilmaisu, palautuminen ja historiakäyrät. |
| Releet ilman pumppujen käyttövalmiutta | Oikeat kanavat, boot/reset, käsipysäytys, aikaraja ja hälytyksen testi/mykistys. |
| Pumppuohjain ja yksi pumppu testiastiaan | Kuivan koskettimen ohjaustapa, avautumisen pysäytys, DIP-asetus, käyntiaikaraja ja ohjausjännitteen katkeaminen. |
| Koko laite | Kaikki neljä kanavaa, automaattinen kastelujakso ja jälkitauko, virhetilanteet, huoltokytkimet, verkkokatkot ja pitkä seuranta. |
| Historiaa kertynyt | Tallennus katkon yli, puskurin menetys, tallennus ja pysäytys samanaikaisesti sekä pitkä tallennusväli. |

Pumppureleiden koskettimet ohjaavat **erillisen pumppuohjaimen tuloja**.
Ne eivät suunnitelman mukaan syötä pumppujen käyttövirtaa. Ohjaimen ja
huoltokytkinten yksityiskohdat täydennetään tähän ennen kyseisten kokeiden
tekemistä. Releen vapautuminen ei yksin todista pumpun pysähtymistä.

Kehittäjä ylläpitää myös luvun 10 tarkkojen ajoitus- ja tallennusvikakokeiden
listaa. Käyttäjää ei pyydetä osoittamaan niitä pelkällä silmämääräisellä havainnolla.
Jokaisesta kokeesta merkitään ohjelmaversio, kokoonpano, tulos ja mahdollinen
uusintatarve. Näin seuraava testauskerta jatkaa siitä, mihin edellinen jäi.

## Ennen aloittamista

- Varaa puhelin kuvaamiseen ja ajanottoon, selain sekä tarvittaessa yleismittari.
  Oskilloskooppia ei tarvita tämän ohjeen käyttäjäkokeisiin.
- Tee ensin kokeet pumpun sähkösyöttö irrotettuna. Relekortti saa olla päällä:
  kuuntele napsahdusta ja seuraa oikean kanavan merkkivaloa. LED yksin ei
  todista koskettimien eikä pumpun toimintaa.
- Kun käytät pumppuja, johda vesi erilliseen astiaan ja pidä virrankatkaisu
  käden ulottuvilla. Älä kuivakäytä pumppua, ellei sen valmistaja salli sitä.
  Älä tee ensimmäisiä kokeita kasvien tai lattian kasteluna.
- Käytä laitteen pienjännitesyötön katkaisijaa tai virtaliitintä.
  Älä avaa tai käsittele verkkovirtalaitteen sisäosia.
- Ota kuvat nykyisistä kastelu-, pumppu-, anturi- ja historia-asetuksista.
  Kirjaa alkuperäinen pumpun enimmäiskäyntiaika. Palauta kaikki kokeissa
  muutetut asetukset lopuksi. Säilytä verkkosalasanat omissa muistiinpanoissasi.
- Lataa Historia-sivun **Vie CSV** ja nimeä tiedosto
  `ennen-kokeita.csv`, jos laitteella on säilytettävää historiaa.
  CSV sisältää myös vielä tallentamatonta dataa; vienti ei tallenna sitä laitteeseen.
- Älä paina **Tyhjennä historia**, **Alusta historian tiedostoalue** tai
  **Palauta tehdasasetukset** olemassa olevan datan varmistamiseksi.
  Ne eivät ole varmuuskopiointitoimintoja.

Jos pumppu käynnistyy väärästä komennosta tai ei pysähdy, katkaise sen
syöttö heti. Kirjaa tapahtuma ja jätä automaattinen kastelu pois käytöstä,
kunnes syy on selvitetty.

## 1. Kortti, käynnistys ja releet (noin 10 min)

1. Varmista kortin mallista tai myyjän luotettavista tiedoista **N16R8**.
   Käännösasetukset: ESP32S3 Dev Module, Flash Size **16 MB**, PSRAM **OPI PSRAM**.
   Ensimmäinen siirtyminen nykyiseen osiotauluun tehdään USB/sarjaportilla;
   yksityiskohtainen käännösohje on [HISTORY.md](HISTORY.md).
2. Pidä pumppujen syöttö irrotettuna. Käynnistä laite, avaa käyttöliittymä
   ja katso Pumput-sivulta, että pumput ovat pysäytettyinä ennen käsikokeita.
   Kuiva multa ja sallittu automatiikka voivat muuten aiheuttaa oikean
   automaattikäynnistyksen; poista pumppujen käyttöluvat valmistelun ajaksi.
3. Salli vain pumppu 0. Käynnistä se Pumput-sivun omasta painikkeesta,
   vahvista ja paina **Pysäytä kaikki**. Toista erikseen pumpuille 1, 2 ja 3.
4. Poista käyttöluvat uudelleen. Katkaise ja palauta virta kolmesti.
   Tarkkaile releitä erityisesti virran kytkentähetkellä.

**Odotettu:** vain valittu kanava vetää käsikokeessa ja pysäytys vapauttaa sen.
Käyttöluvat säilyvät katkon yli. Estetyt pumput eivät käynnisty eivätkä releet
anna käynnistyspulssia bootissa. Lyhyen pulssin puuttumista ei voi todistaa
pelkällä silmällä: epäselvä napsahdus on selvitettävä, ei ohitettava.

## 2. Pumpun aikaraja ja verkkoyhteyden katkeaminen (noin 5 min)

1. Pumput pysäytettyinä aseta Asetukset-sivun **Pumpun enimmäiskäyntiaika**
   arvoon **10 s** ja tallenna. Salli yksi pumppu, muut estettyinä.
2. Käynnistä sallittu pumppu käsin. Ota puhelimella videolle käynnistys ja
   releen/pumpun pysähtyminen. Älä paina pysäytystä: anna aikarajan toimia.
3. Toista, mutta katkaise puhelimen/tietokoneen Wi-Fi heti käynnistyksen jälkeen.
   Seuraa fyysistä pumppua tai relettä, älä selaimen vanhaa tilaa.
4. Palauta Wi-Fi. Paina **Pysäytä kaikki** ja tarkista laitteen tila.

**Odotettu:** pumppu pysähtyy noin 10 sekunnissa myös ilman selainyhteyttä.
Yhteyden katoaminen ei ole pysäytyskomento; aikarajan pitää toimia laitteessa.
Jos pumppu käy selvästi yli rajan, katkaise syöttö ja kirjaa videon ajat.
Käyttäjän ajanotto on karkea havainto, ei millisekuntitason mittaus.

## 3. Anturien virtarele ja SHT41 (noin 10–20 min)

1. Pidä pumput estettyinä. Tarkista Anturit-sivulta, että käytössä olevat
   maankosteusanturit antavat uskottavia, kalibrointiin sopivia lukemia.
   Käytä tarvittaessa sivun **Mittaa nyt** -painiketta; älä muuta kalibrointia
   pelkästään tätä koetta varten.
2. Seuraa anturien syöttörelettä mittauksen aikana ja sen jälkeen.
   Sen pitää vapautua mittausten päätyttyä pidon jälkeen, ei napsua jatkuvasti.
   Normaalin pidon oletus on 15 s ja levon mittausvälin oletus 3 h.
3. Jos käytössä on yleismittari, mittaa anturin VCC–GND mittausjakson
   aikana ja releen vapauduttua. Syötön pitäisi olla vastaavasti noin 3,3 V
   ja lähellä 0 V. Jos jännite jää selvästi päälle, kirjaa arvo: anturiin voi
   tulla takasyöttöä signaalijohdosta. Älä oikosulje liittimiä mittapäillä.
4. Avaa etusivu. SHT41:n lämpötilan ja ilmankosteuden pitäisi näkyä noin
   minuutin sisällä ja niiden mittausiän päivittyä noin 30 s välein.
5. Katkaise virta, irrota vain SHT41, käynnistä ja odota minuutti.
   Tarkista puuttuvan mittauksen ilmoitus. Katkaise virta ja kytke anturi
   takaisin. Käynnistä ja tarkista tulosten palautuminen.

**Odotettu:** maankosteusanturien syöttö katkeaa levossa. SHT41:n puuttuminen
ei itsessään käynnistä pumppuja eikä muuta kastelupäätöksiä. Puuttuvia arvoja
ei näytetä nollana. Tämä koe ei korvaa maankosteusantureiden kalibrointia.
Ilman yleismittaria merkitse jännitekoe **ei tehty**, älä hyväksytyksi.

## 4. Historian käyttöönotto, kello ja käyrät (noin 15 min + automaattimittauksen odotus)

1. Avaa Historia. Jos tiedostoalue on alustamatta ja kyseessä on uusi,
   tyhjä asennus, pysäytä pumput ja valitse **Alusta historian tiedostoalue**.
   Vahvista vain, jos alueella ei ole säilytettävää dataa. Muussa tapauksessa
   pysähdy selvittämään tallennusvirhe; alustus voi poistaa dataa.
2. Odota tilapäivitystä (noin 15 s). Alareunassa pitää lukea
   **Tallennus käytössä · OK**. Kirjaa puskurin kapasiteetti ja pudotettujen määrä.
3. Tarkista selaimen laitteen kello. Jos Versovahdin kellonaika ei ole oikea,
   valitse **Aseta kellonaika selaimesta** ja vahvista.
4. Odota vähintään 10 min, jotta SHT41-historiaan ehtii useampia pisteitä.
   Tee yksi 3–5 s käsikäynnistys/pysäytys,
   pumppu testiastiaan tai syöttö irrotettuna.
   Maankosteushistoria tallentaa automaattimittaukset: **Mittaa nyt** ei
   yksin takaa historiapistettä. Odota normaalia automaattitarkistusta
   (oletuksena enintään noin 3 h). Pidä pumppujen syöttö irrotettuna tai
   testiastiaan johdettuna. Älä tihennä mittausväliä pelkän käyrän takia.
5. Paina **Päivitä kuvaajat**. Tarkista lämpötila, ilmankosteus,
   maankosteus sekä käynnistys/pysäytystapahtuma. Katso myös etusivun pikkukäyrät.
6. Valitse eri aikaväli ja anturi. Paina **Vie CSV** ja tarkista, että
   tiedosto aukeaa tekstieditorissa tai taulukkolaskennassa ja sisältää rivejä.

**Odotettu:** oikean aikajakson havainnot löytyvät, eikä mittausten välille
keksitä nollatuloksia. Harvoin mitatusta mullasta voi olla vain yksi piste;
se ei ole virhe. CSV:n lämpötila ja RH ovat sadasosia (esim. 2250 = 22,50 °C).

## 5. Valmis tallennus säilyy virrankatkon yli (noin 5 min)

1. Paina Historia-sivulla **Tallenna historia nyt**.
   Ilmoitus pyynnön hyväksymisestä ei vielä tarkoita kirjoituksen valmistumista.
2. Odota vähintään 30 s ja päivitä Historia-sivu. Tarkista **OK**, puskurissa
   **0** tai vain muutama aivan uusi tietue ja seuraava tallennus valitun
   välin päässä. Jos odottavia on paljon, odota ja tarkista uudelleen.
3. Paina **Päivitä kuvaajat** ja **Vie CSV**; nimeä tiedosto `ennen-katkoa.csv`.
   Merkitse näkyviin yksi aiempi käynnistys/pysäytys ja mittaustulos kellonaikoineen.
4. Pumput pysäytettyinä katkaise laitteen virta 10 sekunniksi. Palauta virta,
   avaa Historia, päivitä kuvaajat ja vie `katkon-jalkeen.csv`.
5. Etsi samat aiemmat tapahtumat ja mittaukset. CSV:ssä voit verrata
   rivejä sarakkeiden **sequence** ja **boot** perusteella.

**Odotettu:** aiemmin tallennetut havainnot palautuvat, tallennus on edelleen OK
ja historian asetukset säilyvät. Viimeiset vielä puskurissa olleet rivit saavat
puuttua; kaikkien vanhojen havaintojen katoaminen ei ole odotettu tulos.

## 6. Tallentamattoman jakson katoaminen (noin 5 min)

1. Tee ensin koe 5 hyväksytysti. Säilytä sen CSV:t.
2. Tee uusi 3–5 s käsikäynnistys ja pysäytys. Päivitä kuvaajat ja varmista,
   että uusi tapahtuma näkyy. Älä tallenna historiaa nyt.
3. Katkaise virta, käynnistä ja tarkista historia.

**Odotettu:** kokeen 5 vanha tallennettu historia säilyy. Uusi tapahtuma voi
kadota, koska se oli puskurissa. Jos se säilyy, automaattinen tallennus on
voinut osua väliin: tulos ei silloin osoita puskurin katoamista.
Koe havainnollistaa tietoista valintaa: jopa valitun tallennusvälin verran
uusinta historiaa voidaan menettää katkon yhteydessä.

## 7. Tallennus ja pumpun pysäytys yhtä aikaa (noin 10 min)

1. Kerää ensin historiaa esimerkiksi yön yli. Jätä käsitallennus tekemättä,
   jotta puskurissa on odottavia tietueita. Pidä testin ajan enimmäiskäyntiaika 10 s.
2. Tee vertailukoe ilman käsitallennusta: käynnistä yksi pumppu ja paina
   **Pysäytä kaikki** noin 3 s kuluttua. Kuvaa sekä painallus että fyysinen
   rele/pumppu samalle videolle, jos mahdollista. Toista kolmesti.
3. Käynnistä pumppu, paina Historia-sivulla **Tallenna historia nyt** ja
   heti perään **Pysäytä kaikki**. Toista kolmesti; uusi koe tarvitsee uusia
   odottavia tietueita. Tyhjän puskurin tallennus ei koettele flash-kirjoitusta.
4. Tee vielä koe, jossa käynnistyksen jälkeen pyydät tallennuksen mutta
   annat pumpun pysähtyä 10 s aikarajaan. Kuvaa fyysinen toiminta.
5. Kirjaa videolta painalluksesta pysähtymiseen kulunut likimääräinen aika
   ja vertaa vertailukokeeseen. Tarkista myös, että historia pysyi OK-tilassa.

**Odotettu käyttäjähavainto:** tallennuksen yhteydessä ei tule selvää uutta
viivettä eikä pumppu jää päälle. Yli sekunnin havaittu pysäytysviive tai selvä
huononeminen vertailusta on syy keskeyttää käyttöönotto ja selvittää asia.
Tämä on käytännön seulontaraja, ei ohjelmistolle todistettu enimmäisvasteaika.
Selain, Wi-Fi ja havaintotapa vaikuttavat tulokseen.

**Raja:** tavallinen käsitallennus voi valmistua ennen pysäytyspainallusta.
Tämä koe ei todista käskyjen ja kirjoituksen osumista samaan hetkeen eikä
flashin pahinta mahdollista viivettä. Tarkka ajoituskoe kuuluu luvun 10
kehittäjäkokeisiin; käyttäjän ei tarvitse arvailla sitä.

## 8. Pitkä tallennusväli ja vuorokauden seuranta

1. Pysäytä pumput ja palauta normaalit kasteluasetukset.
   Valitse historiasta esimerkiksi **2 kertaa päivässä** ja tallenna tallennusväli.
2. Tarkista vähintään seuraavana päivänä: tallennus OK, pudotetut eivät
   kasvaneet ja eilisiä havaintoja näkyy. Odottavien määrän kuuluu vaihdella.
3. Valitse haluamasi pysyvä tallennusväli. Jos haluat varmistaa nimenomaan
   **7 päivän välein** -toiminnan, pidä laite päällä yli 7 vrk ja tarkista
   tilanne päivittäin. Älä käsitallenna kesken tämän kokeen. Näin pitkä koe
   ei ole tehty pelkällä asetuksen onnistuneella tallentamisella.
4. Tarkkaile samalla, ettei anturien rele napsu historian tallennusvälin takia:
   historia ei saa lisätä maankosteuden mittauksia.

**Odotettu:** valittu asetus säilyy ja automaattisia tallennuksia tapahtuu.
Puskurin 90 % täyttyminen saa aiheuttaa aikaisemman tallennuksen. Jos valittu
väli hylätään muistibudjetin vuoksi tai pudotettuja kertyy, kirjaa kapasiteetti,
asetus ja lukemat. Älä kuittaa tilannetta hyväksytyksi.

## 9. Hälytyslähtö ja palautus käyttöön (noin 5 min)

1. Pumput pysäytettyinä tarkista releen ja summerin kytkentä sovitun
   kytkennän mukaan; ESP32:n GPIO:lle ei saa tulla 5 V:ta.
2. Salli hälytyslähtö asetuksista, vapauta fyysinen mykistyskytkin ja paina
   Järjestelmä-sivun **Testaa valo ja summeri**.
3. Tarkista, että valo/summeri toimii testin ajan ja sammuu sen jälkeen.
   Mykistä fyysisellä kytkimellä ja varmista, ettei testi käynnisty.
4. Palauta normaalit asetukset ja pumppujen käyttöluvat valokuviesi mukaan.
   Varmista haluttu hälytyslähdön ja mykistyksen tila.
5. Kokeile lopuksi yhtä pumppua oikealla vedellä testiastiaan ja pysäytä.
   Tarkista oikea letku ja liitosten vuodottomuus. Kytke kastelu kasveille
   vasta tämän jälkeen ja seuraa ensimmäinen automaattinen kastelu itse.

**Odotettu:** sekä sähköinen ohjaus että veden kulku vastaavat valittua
pumppua. Testattu relevalo ei yksin riitä tämän kohdan hyväksymiseen.

## 10. Kehittäjän vastuulla olevat jatkokokeet

Näitä ei merkitä käyttäjän tehtäviksi ilman erikseen valmisteltua testiversiota
ja ohjetta. Nykyinen ohjelma ei sisällä täyttö- tai vikainjektiokomentoja.

| Koe | Miten se on valmisteltava ja mitä hyväksytään |
| --- | --- |
| Virran katkeaminen kesken kirjoituksen | Testiversio ilmaisee todellisen flash-kirjoituksen alun ja lopun erillisellä merkillä. Virta katkaistaan toistetusti tämän ikkunan eri kohdissa. Aiemmin vahvistetut tiedot säilyvät, keskeneräisiä rivejä ei näytetä oikeina, laite palautuu ja jatkaa tallennusta. Käsin satunnaisesti tehty katko ei todista osumista kirjoitukseen. |
| Täyttyvä ja kiertävä historia | Testiversio tuottaa tunnistettavat, CRC-kelpoiset tietueet normaalin tallennuspolun kautta, kunnes levyloki kiertää vähintään kahdesti. Myös tiedostoalueen vapaan tilan loppuminen pakotetaan erikseen: kiertävä loki ei itsessään välttämättä täytä levyä. Vanhimmat tiedot vaihtuvat hallitusti, uudet palautuvat bootissa, virhe näkyy tilassa ja kastelu jatkaa toimintaansa. Testissä käytetään tyhjennettävää koelaitetta ja sen omaa dataa. |
| Pahin pysäytysviive flashin käytön aikana | Merkitään pysäytyspyynnön saapuminen laitteelle ja relelähdön vapautus mitattaviksi tapahtumiksi. Mitataan samanaikaisesti kirjoitus, levyn kierto ja tilan loppuminen. Selainpainalluksen aika erotetaan laitteen käsittelyviiveestä. Enimmäisviive raportoidaan, hyväksyttävä raja päätetään ja tarvittaessa ohjelmaa korjataan. |
| Tallennusvirhe ja toipuminen | Pakotetaan tiedoston avauksen/kirjoituksen/uudelleennimeämisen epäonnistuminen. Virhe ilmaistaan eikä toiminto ilmoita virheellisesti onnistumista. Pumpun aikaraja ja pysäytys toimivat, ja tallennus toipuu tai antaa selkeän pysyvän virheen. |
| Asetusvarmuuskopion palautus | Käytä testikorttia ilman pumppukuormaa. Tarkista vanhan varmuuskopion kalibroinnit, käyttöluvat ja kirjautuminen uudelleenkäynnistyksen jälkeen. Katkaise testiversiossa virta kunkin asetusryhmän kirjoituksen aikana ja varmista, että laite jatkaa palautusta ennen kastelun sallimista. Pakota pysyvä kirjoitusvirhe ja tarkista, että pumppulähdöt pysyvät pois ja selaimessa näkyy palautusvirhe. |
| Valinnainen kohoanturi | Kokeile ilman pumppukuormaa. Varmista GPIO15:n tilat kiinni GND:hen ja auki. Varmenna viiden minuutin viive, 30 sekunnin palautuminen ja johtokatkos. Kokeile automaattikastelun keskeytystä ja GPIO5-hälytystä erikseen sekä kuittausta ja mykistystä. Tarkista, että käsikäyttö toimii veden vähyystilassa. |
| Yömykistys | Tarkista GPIO5 testilaitteella mykistysjakson alussa ja lopussa, myös keskiyön yli. Käynnistä laite ilman verkkoa ja varmista, että käytössä oleva yömykistys estää lähdön kellon puuttuessa. Aseta aika selaimesta ja tarkista, että kuittaamaton hälytys palaa jakson jälkeen. Varmista kuittaus, fyysinen mykistys ja lähtötestin esto. |

Nykytilanne: kaikki tämän luvun kokeet ovat **tekemättä**. Niitä ei voi
korvata tietokoneen regressiotestien läpäisyllä. Jos käyttöönottoa arvioidaan
ennen niiden valmistumista, tämä rajoitus pitää jättää näkyviin tuloksiin.

## Tulospöytäkirja ja mitä minulle lähetetään

Kortin tarkka malli: ______  Ohjelmaversio/commit ja latauspäivä: ______

Puskurin kapasiteetti: ______  Tallennusväli: ______

| Koe | Päivä | Tulos: OK / poikkeama / ei tehty | Havainto ja tiedostonimi |
| --- | --- | --- | --- |
| 1 Kortti, kanavat ja boot | | | |
| 2 Aikaraja ja Wi-Fi-katko | | | |
| 3 Anturit ja syöttörele | | | |
| 3 Anturisyötön jännitemittaus | | | |
| 4 Käyrät, kello ja CSV | | | |
| 5 Tallennettu historia katkon yli | | | |
| 6 Tallentamaton jakso | | | |
| 7 Pysäytys tallennuksen yhteydessä | | | |
| 8 Vuorokausiseuranta | | | |
| 8 Valittu pitkä tallennusväli | | | |
| 9 Hälytyslähtö ja oikea vesi | | | |
| 10 Kehittäjäkokeet | | Ei tehty | |

Voit lähettää täytetyn taulukon tai kirjoittaa esimerkiksi:

> Versovahti, versio __. Kokeet 1–6 OK. Koe 7: ilman tallennusta noin __ s,
> tallennuksen yhteydessä noin __ s. Puskurissa ennen koetta __/__.
> Pudotetut ennen/jälkeen __/__. Koe 8 kesken. Liitteenä CSV:t ennen ja
> jälkeen katkon sekä video __. Poikkeama: tein __, odotin __, tapahtui __.

Älä liitä salasanoja. Pelkkä tulos **ei tehty** riittää kertomaan, että
koetta tarvitaan vielä; kaikkea ei tarvitse muistaa selittää omin sanoin.

## Kastelualueiden laitekokeet (ei tehty)

PerZone-ominaisuudet ovat nyt ohjelmassa. Seuraavat fyysiset kokeet tehdään
erikseen sovitun laitepäivityksen jälkeen. Ohjelmatestit eivät merkitse niitä tehdyiksi. Aloita releillä ilman käyttövalmiita pumppuja.

1. Varmista Shared-tilan vanha automatiikka, käsikomennot, käyttölupien
   estot, säiliövahti ja turva-aikaraja ennen uutta toimintatapaa.
2. Tarkista oletusjaot pumppu 0 + anturit 0/1 jne. Aseta eri rajoja eri
   laatikoille ja varmista oikea lähtö, itsenäinen käynti ja kolmen kuivan
   automaattikierroksen vahvistus. Näyttömittaus ei saa käynnistää pumppua.
3. Käynnistä eri alueet eri aikaan; varmista jokaisen oma turva-aika.
   Toistettu käynnistys, toisen alueen käynnistys tai nimen tallennus ei
   saa pidentää jo käyvän alueen aikaa. Yleinen off pysäyttää kaikki.
4. Muuta toimintatapaa tai käytössä olevan alueen jakoa kastelun aikana.
   Peruutus ei muuta asetuksia tai pysäytä. Hyväksytty ehdotus pysäyttää
   tarvittavat lähdöt ennen tallennusta; muut alueet säilyttävät ajastimensa.
   Testaa myös vanhentunut vahvistus, yhteyskatko ja sama pyyntö uudelleen.
5. Varmista, että PerZone/Shared-vaihto, pumpun uudelleenjako ja jälkitauon
   lyhentäminen säilyttävät siirretyn tauon. Käsikäyttö saa ohittaa
   automaattisen odotuksen, mutta ei saa poistaa siirrettyä vähimmäistaukoa.
6. Irrota yksi anturi ja sitten koko ADS1115-moduuli: oletus estää alueen,
   valittu varatoiminta käyttää vain kelvollista anturia. Moduulivikaa ei
   ohiteta varatoiminnalla. Varmista kolmen hyvän kierroksen toipuminen,
   varatoiminnan näkyminen ja muiden alueiden toiminta.
7. Aja Serial- ja Web-komentoja rinnakkain sekä vaihda kirjautumistunnukset.
   Vanha vahvistus tai käynnistyslipuke ei saa toimia muutoksen/pysäytyksen
   jälkeen. Vahvistus toisesta käyttökanavasta ei saa kelvata.
8. Tee hallittu tallennus-/virrankatkokoe kehittäjäohjeella. Tarkista lukitus,
   varmuuskopion ja palautuspisteen alueasetukset sekä historian ja vanhojen
   kalibrointien säilyminen. Älä tyhjennä NVS:ää kokeen oikaisemiseksi.

Kirjaa firmwareversio, käytetyt aluejaot, todelliset ajat ja tulos jokaiseen
kokeeseen. Toistaiseksi kaikkien yllä olevien kokeiden tulos on **ei tehty**.
