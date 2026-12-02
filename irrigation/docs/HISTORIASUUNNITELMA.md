# Versovahdin mittaushistorian ja kuvaajien suunnitelma

Suunnittelupohja 31.10.2026. Käyttäjä on päättänyt, että historia säilyy
virrankatkaisun yli. Muut alla olevat valinnat ovat toteutusehdotuksia,
kuvaavat alkuperäistä suunnittelua. Toteutuksen nykytila, poikkeamat ja
rajoitukset on kuvattu [HISTORY.md](../HISTORY.md)-tiedostossa.

## Käyttäjälle näkyvät kuvaajat

Etusivulle kaksi pientä 24 tunnin yhteenvetoa: mullan yhteiskosteus ja
huoneilman olosuhteet. Kumpikin avaa erillisen Historia-sivun vastaavasta
kohdasta. Nykyiset viimeisimmät arvot ja mittauksen ikä pysyvät näkyvissä.

Historia-sivulla yhteinen aikavalinta: 24 h, 7 vrk, 30 vrk ja oma aikaväli.
Käytettävissä oleva historia kerrotaan rehellisesti. Puhelimessa kuvaajat
ovat päällekkäin. Piirtäminen toimii myös laitteen tukiasemassa ilman internetiä.

| Kuvaaja | Näytettävät tiedot |
| --- | --- |
| Mullan kosteus | Kastelua ohjaava yhteiskosteus, käynnistysraja ja tavoitekosteus; valittavat anturikohtaiset käyrät 0–7 |
| Kastelut | Samalla aika-akselilla pumppujen 0–3 käyntijaksot; automaatti- ja käsikäyttö erotetaan |
| Huoneilman lämpötila | SHT41, °C, oma pystyakseli |
| Huoneilman ilmankosteus | SHT41, % RH, oma pystyakseli |

Lämpötila ja ilmankosteus esitetään erillisinä samalle aikajanalle kohdistettuina
kuvaajina, jotta kaksi eri yksikköä ei sekoitu. Käyrän pisteen napautus näyttää
aikaleiman, arvon ja mittauksen lähteen. Kastelujakson napautus näyttää
pumput, keston, käyttötavan ja lopetussyyn. Käyntiaika kuvaa GPIO-ohjausta,
ei todistettua veden virtausta; vesimäärää ei esitetä ilman kalibroitua
virtaustietoa. Mittauksia ei käytetä uusiin automaattisiin ohjauspäätöksiin.

## Mittaukset ja esityksen rehellisyys

- Historia ei käynnistä yhtään ylimääräistä maankosteusmittausta eikä muuta
  3 h oletusväliä, anturireleen ohjausta tai kuivuuden vahvistusta.
- Levon jokainen oikea automaattikierros tallennetaan. Yhteiskosteus saadaan
  nimenomaan automatiikan laskennasta, ei myöhemmin uusilla asetuksilla.
- Kolme kuivuusvahvistusta ja kastelun alku-/loppukohdat ovat tärkeitä.
  Niiden arvot säilytetään rajatuissa tapahtumatietueissa.
- Kastelun 1 s mittauksista muodostetaan enintään yksi jatkuvan historian
  tietue minuutissa: minimi, maksimi ja viimeinen yhteiskosteus sekä
  viimeiset anturikohtaiset prosentit. Tapahtumat säilyttävät lyhyidenkin
  kastelujen alut ja loput. Pelkkä minuuttikeskiarvo ei saa piilottaa tavoiterajaa.
- Käsin pyydetty mittaus merkitään diagnostiseksi. Se ei ole automaattinen
  kuivuusvahvistus eikä korvaa automatiikan yhteiskosteutta.
- SHT41 mitataan edelleen 30 s välein. Pysyvään historiaan ehdotetaan
  5 min jaksojen keskiarvoja ja minimi-/maksimiarvoja; mukaan kelvollisten
  mittausten lukumäärä ja puuttuvien mittausten tieto. Viimeisimmät arvot
  etusivulla ovat edelleen varsinaisia viimeisimpiä mittauksia.
- Puuttuva, virheellinen ja pois käytöstä oleva anturi erotetaan toisistaan.
  Vanhaa välimuistiarvoa ei koskaan tallenneta uutena mittauksena.
- Harvan mullan mittauksen välit näytetään pisteinä ja tarvittaessa
  katkoviivalla yhdistettyinä; sujuvaa tasoitettua käyrää ei väitetä mitatuksi.
  Virheiden, kalibrointivaihdon ja käynnistyskatkon yli ei piirretä yhdysviivaa.
- Raja-, kalibrointi-, käyttölupa- ja laskentatapamuutokset merkitään
  tapahtumina. Rajat piirretään niiden historiallisen arvon mukaan.
  Vanhoja prosentteja ei lasketa uudelleen uuden kalibroinnin perusteella.

## Käyttäjän valitsemat säilytysajat ja tallennusväli

Päätös 31.10.2026: säilytysajat ovat muutettavia. Eri tietoryhmille
annetaan omat asetukset: tarkat mittaukset, tiivistetyt mittaukset,
yksittäiset pumpputapahtumat, päivittäiset pumppuyhteenvedot ja virhetapahtumat.
Aiemmin ehdotetut 7 vrk tarkalle historialle ja 365 vrk yhteenvedoille ovat
alustavia oletuksia, eivät kiinteitä rajoja. Asetus- ja kalibrointimuutosten
selitystiedot säilytetään niin kauan kuin niitä tarvitsevaa historiaa on jäljellä.

Pysyvän historian kirjoitusvälin valinnat:

| Käyttöliittymän valinta | Tasainen aikaväli |
| --- | --- |
| 4 kertaa päivässä | 6 h |
| 3 kertaa päivässä | 8 h |
| 2 kertaa päivässä | 12 h |
| Kerran päivässä | 24 h |
| Kahden päivän välein | 48 h |
| Neljän päivän välein | 96 h |
| Seitsemän päivän välein | 168 h |

Oletusehdotus on edelleen 12 h. Kyseessä on kulunut aikaväli, ei
kalenteripäivän tai kesäajan mukaan muuttuva kellonaikataulu.
Asetukset muutetaan Webistä ja Serialista ja tallennetaan NVS:aan;
NVS:aan tallennetaan asetukset, ei historiadataa. Kirjoitusväli ei muuta
mittausväliä, historian näytteistystä tai kuvaajien päivitystä.

Käyttöliittymä näyttää viimeisen onnistuneen tallennuksen, seuraavaan
suunniteltuun tallennukseen jäävän ajan, puskurin käytön ja saatavilla olevan
historian aikavälin. CSV-vienti lukee myös kirjoittamattomat tiedot.
Erillinen Tallenna historia nyt -toiminto mahdollistaa tallennuksen ennen
suunniteltua virrankatkaisua. Asetuksen vaihto ei tyhjennä puskuria.

Seitsemän päivän puskuri voi alustavalla 50,7 kB/vrk mittausdatamäärällä
vaatia noin 355 kB jo ennen tapahtumia ja muita lisätietoja. Muistibudjetti
ja mahdollinen PSRAM tarkistetaan ennen toteutusta. Valittua väliä ei saa
hiljaisesti lyhentää: jos muisti ei riitä kyseiselle asetuskokonaisuudelle,
muutos hylätään selityksen kanssa. Poikkeuksellinen puskurin täyttyminen
voi silti käynnistää tietohävikin estävän aikaisemman eräkirjoituksen;
tästä kerrotaan tilatiedoissa ja käyttöohjeessa. Kastelu ei odota kirjoitusta.

Säilytysajan lyhentäminen voi poistaa vanhaa historiaa: vaikutus kerrotaan
ennen muutoksen vahvistamista. Ajan pidentäminen ei palauta jo poistettuja
tietoja. Todellinen säilytys rajautuu myös flash-tilaan, ja kapasiteettiraja
sekä odotettu säilytyskyky näytetään ennen asetuksen hyväksymistä.

## Pysyvä tallennus

Ehdotus on paikallinen LittleFS-tiedostoalue, kiinteän kokoiset kiertävät
lokisegmentit ja rajatut RAM-jonot. Historiaa ei kirjoiteta Preferences/NVS:n
asetusavaimiin. Täyttyessä poistetaan vanhimmat kokonaiset segmentit.
Säilytysaika määräytyy käyttäjän asetuksista, mutta tallennuskapasiteetin raja menee sen edelle.
Runsaiden tapahtumien vuoksi lyhentyvä säilytysaika näkyy käyttöliittymässä.

Alustava mitoitus on noin 2 MiB historia-alue. Esimerkiksi 30 päivän
minuuttikohtainen maankosteustietue (32 tavua) vie noin 1,38 MB; huoneilman
5 min tietueet (16 tavua) noin 0,14 MB. Tapahtumille, aikakartoituksille,
indekseille ja tiedostojärjestelmälle varataan loppualue. Nämä ovat
mitoitusarvioita: tietueiden todellinen koko ja toiminta täydellä lokilla
varmistetaan toteutuksessa. Tapahtumapuskurin ylivuoto merkitään näkyväksi,
eikä vanhoja tapahtumia korvaamalla jätetä näennäisesti täydellistä historiaa.

31.10.2026 N16R8 on käyttäjän tarkennuksen perusteella oletettu kohdekortti.
Nykyinen 16 MiB osiojako ja käyttöönotto kuvataan HISTORY.md-tiedostossa. Ennen toteutusta tarkistetaan käytetty flash-koko ja osiojako,
firmwaren sekä mahdollisten OTA-paikkojen tilantarve. PSRAM ei ole pysyvää
muistia, eikä se ole historian säilymisen edellytys.

Mittaukset jonotetaan ohjausloopista ilman tiedostokirjoitusta. Rajattu
kirjoittaja käsittelee jonoa erikseen, eikä käytä I2C-väylää tai ohjaa GPIO:ita.
Suunnittelupohjaksi tarkennettu 31.10.2026: historia ei ole kriittistä tietoa,
joten sekä mittaukset että tapahtumat puskuroidaan ja tallennetaan normaalisti
käyttäjän valitsemalla välillä (6–168 h; oletusehdotus 12 h). Päivänvaihto ei edellytä erillistä tallennusta.
Selain ja CSV-vienti näkevät myös kirjoittamattoman puskurin. Sähkökatkossa
voidaan menettää koko kirjoittamaton jakso, pisimmillään noin seitsemän päivää. Kastelutapahtumatkaan
eivät ohita puskurointia. Rajatun puskurin täyttyminen voi laukaista aiemman
eräkirjoituksen. Kaikkea vanhaa historiaa ei kirjoiteta uudelleen jokaisella
kerralla, vaan vain uudet tietueet lisätään kiertävään lokiin.

Nykyisillä alustavilla tietuekoilla minuuttikohtainen maankosteus ja
5 min huoneilma muodostaisivat enintään noin 50,7 kB/vrk ennen tapahtumia,
otsakkeita ja muita lisätietoja. Levon harvat mittaukset tuottavat tätä
vähemmän. Valitun aikavälin puskuri mitoitetaan erikseen tapahtumien enimmäismäärälle
ja muistiturvamarginaalille; PSRAM voidaan hyödyntää jos sitä on käytettävissä.

Flash-kestävyyden arvio tehdään varsinaisen muistipiirin datalehden sekä
käytetyn tiedostojärjestelmän/osioinnin perusteella. Tallennuskertojen lasku
ei yksin riitä: sama datamäärä tarvitsee suunnilleen saman määrän datalohkoja
riippumatta siitä kirjoitetaanko se 1 vai 2 erässä vuorokaudessa. Harvempi
synkronointi voi vähentää metatietojen ja vajaiden lohkojen lisäkirjoituksia.
Arvioon kuuluvat pyyhintäkestävyys lohkoa kohti, tehokas kiertävä alue,
kirjoitusvahvistus ja metatietolohkojen kulumisen tasaus. Toteutuksessa
mitataan raskaan käytön pyyhintämääriä ja arvioidaan kuumimmat lohkot;
ilman näitä ei luvata tiettyä pahimman tapauksen käyttöikää.

Tietueissa käytetään versiota, sekvenssinumeroa ja tarkistussummaa.
Kesken jäänyt viimeinen tietue tunnistetaan käynnistyksessä. Historia-alueen
vika ei saa estää kastelua; tiedostojärjestelmää ei alusteta automaattisesti
virheen perusteella. Käyttöliittymä kertoo tallennusvirheestä ja jonon
ylivuodosta. Vienti CSV:ksi ja erikseen vahvistettava historian tyhjennys
sisällytetään suunnitelmaan. Tehdasasetusten palautus säilyttää historian;
asetusmuutokset kirjataan tapahtumiksi. Historian tyhjennys on oma toiminto.

## Kellonaika ja sähkökatkot

Ensisijainen kellonaika saadaan verkon NTP-palvelusta. Tapahtumat tallennetaan
myös käynnistyskohtaisella tunnisteella ja 64-bittisellä monotonisella ajalla,
jotta ajan korjaus tai millis-laskurin kiertyminen ei muuta järjestystä.
UTC tallennetaan; selain näyttää ajat paikallisessa aikavyöhykkeessä.
Kellonkorjaukset kirjataan, eikä vanhojen tietojen aikaleimoja muokata hiljaa.

Ilman verkkoa voidaan tarjota selaimen ajan asettamista käyttäjän toiminnolla.
Jos käynnistyksen jälkeen ei ole saatu luotettavaa kellonaikaa, historia
säilyy mutta näkyy aluksi käynnistyksestä kuluneena aikana. Saman käynnistyksen
aiempi historia voidaan ankkuroida myöhemmin saatuun aikaan. Eri käynnistysten
välistä sähkökatkon kestoa ei arvata. Tarkka kellonaika ilman verkkoa ja
käyttäjän apua edellyttäisi myöhemmin paristovarmennettua RTC-moduulia.

## Suorituskyky ja testaus

Historia-API käyttää nykyistä kirjautumista. Pyyntö sisältää aikavälin,
sarjavalinnan ja pistebudjetin; vasteet sivutetaan. Nykyistä 6144 tavun
JSON-vastetta ei kasvateta koko historian kokoiseksi. Laite ei pura koko
lokia RAMiin. Selainnäkymä hakee vain tarvittavan jakson; pitkissä näkymissä
minimi-/maksimitietoa säilyttävä harvennus pitää piikit näkyvissä.
Kaaviokirjasto toimitetaan laitteen mukana, ei CDN-palvelusta.

Toteutusvaiheiden ehdotus:
1. Tietueet, aikaleimat, rajatut jonot ja pysyvän lokin palautuminen.
2. Kastelu-/asetusmuutostapahtumat, lukurajapinta ja CSV-vienti.
3. Historia-sivu ja etusivun pienet kuvaajat.
4. Selain-, kuormitus- ja laitetestit.

Testattavaa: katko kesken kirjoituksen, täysi historia-alue, irrotetut anturit,
kellonkorjaus, käyttö ilman verkkoa, uudelleenkäynnistys kastelun aikana,
kuivuusvahvistuksen erottaminen diagnostiikasta, asetusten vaihtuminen sekä
puhelimen kuvaajien käytettävyys. Tallennuksen ja viennin kuormitus ei saa
venyttää pumpun pysäytysvasteita hyväksymättömästi. Ohjelmiston lisäksi tämä
varmistetaan oikealla ESP32:lla.
