# Versovahdin halytykset

## Rajaus

Valinnainen yömykistys estää GPIO5:n summerin, LEDin ja lähtötestin
asetettuna aikana. Oletusaika on 22.00–07.00 Suomen paikallisaikaa,
kesäaika mukaan lukien. Sama alku- ja loppuaika mykistää koko vuorokauden.
Jos yömykistys on käytössä ja kello puuttuu, lähtö pysyy hiljaisena.
Hälytysten tilat ja kuittaukset säilyvät käytössä. Kuittaamaton aktiivinen
hälytys voi pulssittaa, kun yömykistys päättyy.

Halytys ei muuta kastelua. ADC-virheen nykyinen automaattipysaytys sailyy
ennallaan; MANUAL kayttaa edelleen yhteista maxpump-aikarajaa.
Ei uusia anturivikojen tunnistusmenetelmia, pumppupalautetta tai vesiturvaa.

Valinnaisen kohoanturin veden vähyystila käyttää GPIO5-lähtöä, kun
säiliön hälytysvalinta ja lähdön yleinen käyttölupa ovat päällä.
Kuittaus ja mykistyskytkin toimivat tavalliseen tapaan. Automaattikastelun
keskeytys on erillinen säiliöasetus.

Syyt ovat anturikohtainen viimeisen lukuyrityksen virhe, olemassa oleva
vahvistettu kalibrointipoikkeama, cfg-lataus/tallennusvirhe ja
verkkoasetusten lataus/tallennusvirhe. Kalibrointipoikkeama edellyttaa edelleen
sensorwarn-asetusta ja omaa kalibrointia. Pois kaytosta tai viela mittaamaton
anturi ei ole virhe. Tavallinen Wi-Fi-katkos, puuttuvat kotiverkkotunnukset,
nolla sallittua anturia/pumppua ja maxpump-lopetus eivat halyta.

## Ohjaus ja asetukset

- `set alarm 0|1`: fyysinen GPIO5-lahto. Oletus 0, kunnes kytkenta testataan.
  Ei poista Serialin tai webin virheilmoituksia.
- `set alarmrepeat 1-3600`: pulssien vali sekunteina, oletus 30 s.
- `alarm status`: nykyiset syyt, kuittaukset ja lahdon asetukset.
- `alarm ack`: hiljentaa nyt aktiiviset syyt; ei korjaa tai piilota niita.
- `alarm test`: yhden sekunnin testi, vaatii `set alarm 1`.
  Toistuva testikasky ei pidenna jo kaynnissa olevaa testia.

Uusi vika aiheuttaa heti uuden pulssin. Normaali pulssi on 100 ms. Kun vika
poistuu, sen kuittaus poistuu; saman vian paluu halyttaa uudestaan.
Kuittaus ja testitila ovat RAMissa ja nollautuvat resetissa. Asetukset
tallentuvat cfg-avaimiin `alarm` ja `arep`. Puuttuvat/virheelliset arvot
palautuvat oletuksiin; factory palauttaa fyysisen lahdon pois kaytosta.

LED ja summeri seuraavat samaa GPIO5-signaalia. Kuittaus sammuttaa siis myos
merkkivalon pulssit; aktiivinen syy nakyy edelleen webissa/Serialissa.
Tama ei ole erillinen summerin mykistys jatkuvasti palavalla LEDilla.

Kaikki paivitykset tehdaan loop-tehtavassa. Ei uusia tehtavia tai delayta.
Muun ohjauskierroksen viive voi pidentaa pulssia tai testia: 100/1000 ms
ovat ohjelmallisia aikoja, eivat rautatason takuita. Tiloista ilmoitetaan
Serialiin vain muuttuessa. Halytysmaskin muutoksia kirjataan yhteiseen
historiaan; tallennusasetukset ja rajat kuvataan HISTORY.md:ssa.

## Fyysinen mykistyskytkin

GPIO7-GND-valiin kytketty pysyva kytkin mykistaa yhteisen LED/summerilahdon,
myos uudet halytykset ja yhden sekunnin testin. INPUT_PULLUP ja Bounce2 50 ms;
ulkoinen 10 kohm ylosveto 3.3 V:iin on suositeltu. Avoin on normaali tila.
Kaynnistysasento luetaan heti. Ei NVS-tallennusta eika automaattista kuittausta.
Mykistyksen poistaminen aloittaa pulssin heti, jos kuittaamaton vika on voimassa.
Kuitatut viat pysyvat kuitattuina. Fyysinen kytkin ei ohita `set alarm 0` -asetusta.

Mykistys nakyy kaikilla web-sivuilla myos ilman aktiivisia vikoja ja Serialin
alarm status/status/config -tulosteessa. `alarm test` ja POST /api/alarm/test
hylataan mykistyksen aikana; HTTP-virhe on 409/alarm_output_muted.
GET /api/state ja /api/config palauttavat `alarm_muted_by_switch`-totuusarvon.
Kytkin keskeyttaa kaynnissa olevan testin. Testi ei jatku mykistyksen poistuttua.
Tehdasreset ei muuta kytkimen fyysista asentoa tai ohita mykistysta.

## Web

Asetukset-sivulla fyysinen lahto ja pulssivali, Jarjestelma-sivulla testipainike.
Aktiiviset syyt ja kuittauspainike nakyvat jokaisella sivulla omassa alueessaan,
eivat tallennuskuittausten paalla. Kuitattu vika jaa listaan.

GET /api/state ja /api/config: `alarms` (code, valinnainen sensor, acknowledged),
`alarm_output_enabled`, `alarm_repeat_seconds`, `alarm_output_on`,
`alarm_test_running`. POST /api/alarm/ack ja /api/alarm/test odottavat tyhjaa
JSON-objektia ja samoja Auth/Host/Origin/CSRF-suojauksia kuin muut POSTit.
Testi palauttaa 409/alarm_output_disabled, jos fyysinen lahto ei ole sallittu.

## Laitetesti

5 V HIGH-trigger-aktiivisummerimoduuli ohjataan releella: VCC -> +5 V,
GND -> syoton miinus, SIG -> releen COM, NO -> +5 V ja NC -> GND.
Releen vetaytyessa SIG on +5 V ja levossa maassa. GPIO5 ei liity SIG:iin,
vaan 3.3 V yhteensopivan LOW-aktiivisen relemoduulin IN-tuloon.
GPIO5 on open-drain ja LOW aktiivinen. Moduulin tulo ei saa nostaa GPIO:ta
yli 3.3 V:n. Halytys-LED kytketaan 3.3 V:sta oman etuvastuksen kautta
GPIO5:een. Summerin kayttovirta ei kulje GPIO:n kautta.

Testaa boot/reset/lahetyksen aika, alarm test/ack, uusi vika kuitatun rinnalle,
palautuminen ja sama vika uudelleen. Testaa ensin pumppukuormat irrotettuina.
Verkon latausvirheessa web ei ole kaytettavissa: kayta Serialia.

Nykyinen kasikirja: [versio 18](docs/Versovahdin_kasikirja_18.docx), luvut 7
ja 10.6. Uusi relekytkennan kuva on docs/kytkentakuvat/halytysrele-v6.png,
muokattava lahde samannimisessa SVG:ssa. Vanha halytyslahto.png kuvaa aiempaa
suoraa 3.3 V summeriohjausta. Laitekokeiden tyolista on
[KAYTTOONOTTOTESTIT.md](KAYTTOONOTTOTESTIT.md).
