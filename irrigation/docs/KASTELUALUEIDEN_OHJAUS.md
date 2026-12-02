# Laatikkokohtainen automaattiohjaus, vaihe 4

## Toteutuksen rajaus

zone_controller.h sisältää laitteistosta riippumattoman neljän alueen tilakoneen.
zone_control_runtime.h sovittaa sen nykyisiin ADC-lukuihin, releen tasaantumiseen,
pumppulähtöihin ja yhteisiin lukituksiin. irrigation.ino valitsee yhteis- tai
aluepolun: vanhaa yhteiskastelua ei korvata uudella laskentatavalla.

Käyttöönottolukitus ZONE_CONTROL_IMPLEMENTED=false säilyy. Aluetilaan ei vielä
voi vaihtaa käyttöliittymästä eikä sitä hyväksytä asetusten palautuksessa tai
käynnistyksessä. Testit syöttävät tilan suoraan simuloituun ohjaukseen.
Lukitus poistetaan vasta vaiheiden 5–6 turvallisten komentojen, tilanvaihdon,
tilatietojen ja historian sovittamisen valmistuttua. Tämä vaihe ei vielä ole
käyttäjän käytettävissä oleva laatikkokastelu.

## Mittaus ja päätökset

- Lepomittausten väli ja anturisyöttö ovat yhteiset. Täysi kierros mittaa
  kaikki sallitut anturit. Vahvistuksen tai automaattikastelun aikana luetaan
  enintään yksi kierros sekunnissa. Nykyinen tasaantuminen ja jälkipito säilyvät.
- Kullekin alueelle lasketaan oma arvo sen 1–2 anturista ja valitusta säännöstä.
  Käynnistys vaatii kolme kuivaa automaattikierrosta vähintään sekunnin välein.
  Märkä tai virheellinen tulos sekä päätöksessä käytetyn anturijoukon vaihtuminen
  katkaisevat vahvistuksen. Sama laskentatapa ratkaisee tavoitekosteuteen pysähtymisen.
- Jokaisella alueella on oma kuivuuslaskuri, käyntileima, käyntiaikabudjetti,
  pysäytyksen syy ja jälkitauko. Uusi käynnistys ei pidennä muiden aikaa.
  Käynnissä olevan pumpun budjetti voi lyhentyä, muttei kasvaa asetusta nostamalla.
- Jälkitauko alkaa kyseisen pumpun automaattipysäytyksestä eikä nollaannu
  muiden alueiden tapahtumista tai toistetusta pysäytyksestä. Käytöstä poistettu
  alue ei varaa tai kumoa aktiivisen alueen pumppulähtöä.
- Tilakone saa vain uuden automaattikierroksen tulokset; näytön välimuistia ei
  käytetä käynnistyspäätökseen. Kierroksen järjestysnumero estää toiston tai
  vanhemman kierroksen laskemisen uudeksi vahvistukseksi myös laskurin kiertyessä.

## Anturiviot ja toipuminen

- Oletuksena yksittäinen anturivirhe estää/pysäyttää kyseisen alueen.
  Valittu varatoiminta käyttää yhtä ehjää anturia 100 % painolla; yhtään
  kelvollista anturia ei ole -> automaattikastelu estetään/pysäytetään.
- Anturin käyttölupa on erillinen: poistettu käyttölupa estää alueen
  automaattikastelun eikä sitä kierretä anturivian varatoiminnolla.
- ADS1115-tiedonsiirtovirhe merkitään koko muuntimen viaksi kyseisen kierroksen
  ajaksi. Myöhemmin samalta muuntimelta onnistunut luku ei peru jo havaittua
  vikaa. Kaikki sen antureista riippuvat alueet pysähtyvät, myös varatoiminnassa.
  Koko I2C:n alustuksen puuttuminen pysäyttää molemmista muuntimista riippuvat alueet.
- Jo pelkkä näyttömittauksen lukuvirhe voi pysäyttää alueen tai siirtää käyvän
  alueen sallittuun varatoimintaan. Jälkimmäinen käyttää vain toisen anturin
  tuoretta automaattinäytettä sen omalla aikaleimalla. Näyttömittaus ei pidennä
  sen kelpoisuutta, kerrytä kuivuusvahvistusta tai käynnistä pumppua.
- Automaattinen lukema vanhenee viidessä sekunnissa aktiivisen ohjauksen
  näkökulmasta. Puuttuva tai vanhentunut lukema pysäyttää käyvän pumpun.
  Lepovälin aikana vanha arvo voi jäädä diagnostiikkatiedoksi, mutta sitä ei
  käsitellä kelvollisena eikä sen perusteella käynnistetä kastelua.
- Vikaantunut anturi palaa normaaliin laskentaan kolmen kelvollisen,
  vähintään sekunnin välein saadun automaattikierroksen jälkeen. Alkuperäiset
  painot säilyvät. Nykyinen anturivian hälytysbitti säilyy toipumisen ajan;
  kuittaus- ja mykistyssäännöt eivät muutu. Pois käytöstä olevaa tai vielä
  mittaamatonta anturia ei merkitä pelkän puuttuvan näytteen vuoksi vialliseksi.
- Ohjelma ei pysty varmasti tunnistamaan irronnutta anturia, jonka signaali
  näyttää sähköisesti kelvolliselta. Nykyiset kalibrointi- ja varoitussäännöt
  säilyvät, eikä ohjelmallinen testi korvaa fyysistä anturikoetta.

## Yhteiset pysäytykset ja käsikäytön rajaus

Asetusten latausvirhe, historian huolto ja säiliövahdin automaattikastelukielto
estävät alueiden automaattiohjauksen. Pumppujen ja anturien käyttöluvat tarkistetaan
jokaisella ohjauskierroksella. Turva-aikaa tarkistetaan myös ADC-suodatuksen
näytteiden välissä. Tämä on nykyisen ohjelmiston yhteistyöhön perustuva tarkistus,
ei riippumaton laitteistokatkaisu: estävä I2C-operaatio voi viivästyttää sitä.

Nykyiset käsiohjauskomennot keskeyttävät aluetilakoneen omistuksen ennen
pumppujen käsiohjausta. Vanhat yhteisen käsijakson aikarajat, käyttöluvat ja
säiliövahdin vain automatiikkaa koskeva toiminta säilyvät. Yhden automaattisen
pumpun off pysäyttää sen alueen, eikä seuraava automaattikierros kytke sitä heti
takaisin päälle. Varsinaiset uudet laatikon käsikäyttökomennot tehdään vaiheessa 5.

## Tilatiedot ja historia ennen käyttöönottoa

Aluetilassa ei muodosteta yhtä kaikkia pumppuja ohjaavaa globalMoisture-arvoa.
Vanha hasAutomaticMoisture on siksi false. Vanha state on väliaikainen koonti
releen ja nykyisten lukitusten käyttöön; sitä ei tule käyttää alueiden ohjaukseen.

Aluekohtaiset syyt, jälkitauot, varatoiminta ja jäljellä olevat ajat näytetään
vaiheissa 5–6. Historian nykyinen pumpun bittikartta ja binäärimuoto säilyvät,
mutta tapahtumasyyt on sovitettava alueisiin ennen käyttöönottoa. Tästäkin
syystä koko uuden toimintatavan käyttöönoton lukitus säilyy.

## Ohjelmallinen varmennus

- zone-controller-regression.cjs: 53 natiivia C++-tarkistusta tuotannon
  tilakoneelle, ilman laitteistoa.
- zone-control-integration-regression.cjs: 94 natiivia C++-tarkistusta oikeilla
  irrigation.ino-funktioilla ja hälytysehtojen keräimellä, simuloidulla ADC:llä,
  kellolla ja GPIO:lla. Tuotannon ADC-luku, suodatus, turva-aikakutsut ja
  ohjausfunktiot käännetään sellaisinaan; kalibrointimuunnos ja muut ulkopuoliset
  palvelut on rajattu testisovittimiin. Niillä on erilliset nykyiset regressionsa.
- Nykyisen yhteiskastelun 211 host-tapausta, anturisyöttö, fyysisten kytkinten
  mock-kokeet, säiliövahti, hälytykset, tilatiedot, historian huolto, Web API,
  Web-resurssit ja osiojako läpäisivät kohdennetut regressiot.
- Tallennuksen ja palautuksen natiivit kokeet: 936 + 206 + 57 tarkistusta PASS.
- Ei flashausta tai fyysisiä anturi-, pumppu- tai relekokeita.

- Koko N16R8-firmwarekäännös PASS: esp32 3.3.12, ADS1X15 0.6.2, Bounce2 2.71.
  Ohjelma 1 142 171 tavua (36 %), staattinen RAM 75 636 tavua (23 %).
  Lopulliset headerit ja irrigation.ino verrattiin käännettyyn lähdekoosteeseen.
