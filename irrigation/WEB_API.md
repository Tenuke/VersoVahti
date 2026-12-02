# Versovahdin HTTP API

## Halytykset

GET /api/state ja /api/config sisaltavat `alarms`-taulukon (code, valinnainen
sensor, acknowledged), `alarm_output_enabled`, `alarm_repeat_seconds`,
`alarm_output_on` ja `alarm_test_running`.
GET-vastauksissa on myos `alarm_muted_by_switch`: GPIO7-GND-kytkin
estaa fyysisen lahdon ja testin. Testin virhe on 409/alarm_output_muted.
Kuittaukset ja aktiiviset syyt sailyvat ennallaan mykistysta vaihdettaessa.
POST /api/alarm/ack ja
/api/alarm/test odottavat tyhjaa JSON-objektia ja normaalit Auth/CSRF/Origin-
suojaukset. Testi hylataan 409/alarm_output_disabled, jos lahto on pois.
Asetusavaimet `alarm` (0/1) ja `alarmrepeat` (1-3600 s) kayttavat /api/settings.
Kuittaus ei poista aktiivista syyta eika muuta kastelua. Katso ALARMS.md.

HTTP API ja kaikki seitseman sovittua sivua on toteutettu. Palvelin kaynnistyy
porttiin 80 AP:n tai kotiverkon kautta. Oletus-AP: http://192.168.42.1.
Kotiverkon IP nakyy wifi status -tulosteessa. Juuri / ja /index.html tarjoavat
Tila-sivun; /pumps.html, /sensors.html, /settings.html, /system.html,
/history.html ja /help.html tarjoavat muut sivut. JSON-tila on /api/state.

Ensikaytossa ja tehdasresetin jalkeen kaikkien pumppujen ja anturien
kayttoluvat ovat OFF. Kayttaja sallii anturit Anturit-sivulla ja pumput
Asetukset-sivulla. Aiemmin tallennetut valinnat sailyvat ohjelmapaivityksessa.
Testipalvelimen alkuperainen nayttodata kuvaa valmiiksi kayttoon otettua
laitetta; sen tehdasreset palauttaa oikean, kokonaan OFF-oletustilan.

## Kayttoliittyman kehitys ja lataus

- `/setup.html` on vapaaehtoinen ohjattu käyttöönotto. Linkit ovat etusivulla
  ja käyttöohjeessa; laite ei ohjaa sinne automaattisesti eikä edellytä oppaan
  läpikäyntiä. Vaiheita saa ohittaa ja oppaasta poistua milloin tahansa.
  Vaiheen vaihtaminen ei lähetä muutoskomentoja. Anturi-, kalibrointi- ja
  asetuslomakkeet käyttävät samoja app.js-toimintoja kuin tavalliset sivut.
  Käyttölupien tallennus vaikuttaa automatiikkaan normaalisti heti.
- Oppaan lähteet ovat `web/setup.html` ja `web/setup.js`. Opas hakee
  `/api/config`-tilan ja näyttää yhteenvedon nykyisistä laiteasetuksista.
  Omia fyysisten tarkistusten merkintöjä ei pidetä laitteen varmentamina,
  eikä niitä tallenneta laitteeseen tai selaimen pysyvään muistiin. Merkinnät
  nollautuvat sivun uudelleenlatauksessa ja havaitun laitteen bootin vaihtuessa.
- `/api/config`-vastauksen `network.auth_default_password` ja
  `network.ap_default_password` kertovat vain, vastaako kyseinen salasana
  oletussalasanaa. Salasanoja tai tiivisteitä ei palauteta. Käyttäjätunnuksen
  vaihtaminen yksin ei poista oletussalasanan merkintää. Salasanat vaihdetaan
  Järjestelmä-sivulla; opas voi pysyä avoinna toisessa välilehdessä.
- Opas ei pysäytä nykyistä automatiikkaa, sisällä pumppujen käynnistystä
  tai merkitse käyttöönottoa hyväksytyksi. Tavalliset sivut ja Serial toimivat
  oppaasta riippumatta. Tallennetut asetukset säilyvät oppaasta poistuttaessa;
  tallentamattomat luonnokset säilyvät vain saman sivun vaiheiden välillä.
  Kohdennettu testi: `node tests/setup-web-regression.cjs`.

- /api/state ja /api/config sisaltavat ap_switch_on-booleanin (GPIO4:n
  suodatettu asento). Jarjestelma-sivu nayttaa sen erikseen Web/Serial-kasipyynnosta.
  Fyysinen ON pitaa AP-vaatimuksen voimassa, mutta ei ohita verkkoasetusten
  latausvirhetta tai aliverkkoristiriitaa. HARDWARE_IO.md kuvaa kytkennan.

- Lahteet ovat web/index.html, web/pumps.html, web/sensors.html,
  web/settings.html, web/system.html, web/help.html, web/style.css,
  web/history.html, web/app.js, web/system.js ja web/history.js.
  Sivut kayttavat samaa navigaatiota ja kaikkien pumppujen pysaytyspainiketta.
  Kayttoohjeet sisaltavat parametrit, kaikki Serial-komennot, verkon vaihdon,
  palautumisen, virhetilanteet ja vaiheittaisen mullan kalibroinnin.
- Aja `node tools/embed-web.cjs` lahteiden muuttamisen jalkeen ennen
  Arduino-kaannosta. Se luo gzip-pakatun web_assets.h:n; ala muokkaa sita kasin.
  `node tools/embed-web.cjs --check` tarkistaa, etta generoitu tiedosto on ajan tasalla.
- Resurssit ovat firmwareen sisallytettya muuttumatonta flash-dataa, eivat
  LittleFS-tiedostoja. Yksi firmwarelataus paivittaa ohjelman ja sivut yhdessa.
- Kaikki sivut ja resurssit vaativat saman Host-tarkistuksen ja Basic Authin
  kuin API. Sivujen tarjoilu ei jonota ohjaustehtavaa tai lue antureita.
- Selain kysyy valimuistitilan 2,5 sekunnin valein ilman paallekkaisia pyyntoja.
  Yli 8 sekuntia vanha yhteystila estaa kaynnistyksen. Pysaytys on aina tarjolla,
  mutta katkenneessa yhteydessa sen perillemenoa ei voida luvata.
- Anturit-, Asetukset- ja Jarjestelma-sivut hakevat /api/config-vastauksen, jossa on myos
  sama valimuistitila. Sivujen avaaminen tai paivitys ei lue ADC:ta.
- Asetukset tallennetaan yksi kerrallaan nykyisella /api/settings-reitilla.
  Laite tarkistaa mm. target > th, karsitun keskiarvon anturimaaran ja sen,
  ettei pumpun enimmäiskayntiaikaa pidenneta kastelun aikana. Muuta tarvittaessa
  ensin toista kosteusrajaa; selain ei muuta muita asetuksia automaattisesti.
- Lomakkeen muokattu arvo ja laitteen nykyinen arvo naytetaan erikseen.
  Tilakysely ei ylikirjoita keskeneraista muokkausta. Vain onnistunut POST
  poistaa tallentamattoman muokkauksen merkin. Kadonnut vastaus tai
  save_failed_ram_applied ei muutu onnistuneeksi tallennusilmoitukseksi.
- Anturisivu sisaltaa kayttoluvan ja anturikohtaisen kalibroinnin.
  DRY/WET ovat kokonaislukuja 0..32767 ja niiden eron tulee olla vahintaan 100;
  kaanteinen pari on sallittu. Pois kaytosta olevan anturin voi kalibroida.
  Kalibrointi on estetty WATERING/MANUAL-tilassa; laite tarkistaa taman uudelleen.
- Mittaa nyt lahettaa /api/sensors/refresh-pyynnon. Ohjaustehtava suorittaa
  mittauksen; naytto ei merkitse vanhaa lukemaa uudeksi pyynnon perusteella.
  Kayttoluvan tai kalibroinnin muutos mitatoi kyseisen anturin lukeman kuten Serialissa.
- Jarjestelma: wifi-tunnukset tallennetaan yhtena valmisteltavana parina,
  ja Yhdista aktivoi parin erikseen. Tyhja salasana vaatii avoimen verkon valinnan.
  HTTP-tunnukset vaihdetaan parina; salasanoja ei haeta tai laiteta localStorageen.
  Onnistunut tallennus tyhjentaa kyseisen salasanakentan.
- AP:n verkkoasetukset ja aikarajat ovat muokattavissa, kasipyynto on
  erillinen checkbox. Todellinen AP-tila naytetaan erikseen, koska palautumis-AP
  voi jatkaa toimintaansa kasipyynnon poistamisen jalkeen.
- wifi clear ja factory hakevat toiminnon oman noncen, sitten avaavat
  vahvistusikkunan. GET-paivitykset jatkuvat; jonoa ei varata kayttajan odotteluun.
  Peruutus ei laheta /api/confirm-pyyntoa. Stop on myos ikkunassa ja peruuttaa sen.
  Laite tarkistaa factoryn kasteluesteen uudelleen vahvistushetkella.
  Noncea ei toisteta virheessa. Muut asiakkaat/Serial voivat mitatoida sen.
- Auth-vaihto ja factory voivat vaatia uuden Basic Auth -kirjautumisen.
  Wi-Fi/AP-muutokset voivat katkaista yhteyden. Palvelimen kuittaus kertoo
  pyynnon hyvaksynta-/tallennustuloksen, ei onnistunutta radioliittymista.
- Kaynnistys vahvistetaan ennen tuoreen pumppulipukkeen hakemista. POSTeja
  ei uusita automaattisesti. Pysaytys mitatoi selaimen odottavat kaynnistysaikeet.
  Naytto esittaa vain palvelimelta saadun tilan, ei optimistista pumpun tilaa.
- `node tools/preview-web.cjs` tarjoaa vain paikallisen testilaitteen portissa
  8091 (tai PORT-ymparistomuuttujan arvossa). Se ei ohjaa oikeaa ESP32:ta.
  `node tests/web-ui-regression.cjs` testaa selaimen toimintaa ja ottaa kuvat.
  `node tests/web-settings-regression.cjs` testaa asetukset/kalibroinnin,
  muokkausten sailymisen, validoinnin ja tallennusvirheet kolmessa nayttokoossa.
  `node tests/web-system-regression.cjs` testaa verkkoparit, kirjautumisen,
  vahvistukset, tehdasresetin kilpailutilanteen ja ohjeet testilaitteella.
  Oikean laitteen Basic Auth, radiosaatavuus ja pumpun laitetestit tarvitaan erikseen.

## Kirjautuminen ja suojaus

- Kaikki tuetut reitit vaativat HTTP Basic Authin NVS-tunnuksilla.
  Oletus kastelu/kastelu2. HTTP ei salaa tunnuksia: ei suoraa internet-porttia.
- Ensin GET /api/session: vastauksesta luetaan csrf ja boot_id.
- POST vaatii Authorizationin, X-CSRF-Tokenin, Originin ja Content-Typen
  application/json (myos ; charset=utf-8 sallitaan). Origin on laitteen sama
  alkupera, esim. http://192.168.42.1. Host on laitteen nykyinen IPv4, valinnaisesti :80.
- Ei mielivaltaista CORSia eika GET-muutoksia. Nykyinen IPv4/HTTP-rajaus ei
  tue ulkoista domainia/HTTPS-originia; valityspalvelin on erillinen jatkovaihe.
- Tavallinen POST on littea JSON-objekti, enintaan 768 tavua.
  Tavallisissa pyynnöissä ei sallita sisäkkäisiä objekteja tai taulukoita.
  Poikkeus on /api/config/restore: rakenteinen varmuuskopio, enintään 12288 tavua.
  Toistettuja avaimia, NULia tai unicode-NUL-escapea ei sallita.
  Kokonaisluvun paikalla ei sallita tekstia, boolia tai murto-osallista lukua.
- Ei URI-kyselyparametreja. Salasanat palautetaan vain erillisessä
  varmuuskopioviennissä. Auth-vaihto mitatoi
  CSRF:n, pumppulipukkeet ja vahvistuksen. Hae uusi session uusilla tunnuksilla.

## Lukureitit

### Kastelun toiminnan selitys

`GET /api/state` ja `/api/config` sisältävät `irrigation`-objektin.
Laite tuottaa selityksen ohjaustehtävässä ilman uusia anturimittauksia tai
kastelupäätöksiä. Selain kääntää syykoodin tekstiksi; se ei päättele syytä
kosteuslukemasta. Kentät ovat:

- `reason`: `config_error`, `automatic_watering`, `manual_watering`,
  `no_sensors`, `no_pumps`, `cooldown`, `history_maintenance`,
  `sensor_settling`, `confirming_dry`, `checking`, `check_due`,
  `waiting_after_sensor_error` tai `waiting_check`.
- `wait_remaining_ms`: jälkitauon tai seuraavan automaattitarkistuksen
  jäljellä oleva aika tilakuvan hetkellä; muissa tilanteissa 0. Aika ei
  lupaa mittauksen tai käynnistyksen täsmällistä toteutumishetkeä.
- `dry_confirmed`, `dry_required`: kuivuuden vahvistuslaskuri ja vaatimus.
- `threshold`, `target`: nykyiset kosteusrajat prosentteina.
- `last_stop`: `null`, kun tämän käynnistyskerran aikana ei ole kirjattu
  kastelujakson päättymistä. Muuten `reason` ja `age_ms` tilakuvan hetkellä.
  Syyt: `target_reached`, `max_time`, `sensor_error`, `no_sensors`,
  `config_error`, `command`, `pump_disabled`.

Pysäytystieto koskee koko kastelujakson päättymistä: yhden pumpun pysäytys
muiden jatkaessa ei korvaa sitä. Uusi kastelu ei poista edellistä pysäytystä,
eikä jo pysäytetyn laitteen uusi stop-komento muuta sen syytä tai aikaa.
Pysäytyksen ikä käyttää 64-bittistä monotonista aikaa eikä kierry millis()-ajan
mukana. Tieto on RAMissa, nollautuu bootissa eikä muuta historian levymuotoa.
`waiting_after_sensor_error` kuvaa viimeisintä epäonnistunutta automaattista
tarkistusta; onnistunut seuraava tarkistus poistaa tämän selityksen.
Etusivu erottaa nykyisen toiminnan viimeisimmästä pysäytyksestä ja ilmoittaa
yhteyskatkossa selityksen sekä aikojen olevan viimeisestä tilapäivityksestä.

Kohdennettu testi: `node tests/irrigation-status-regression.cjs`.

### Reitit

| GET | Sisalto |
| --- | --- |
| /api/session | CSRF ja kaynnistyskohtainen boot_id |
| /api/state tai / | Tilakone, pumput, turva-aika, verkko ja anturit |
| /api/config | Kastelu/verkkoasetukset, kalibroinnit ja valinnat, ei salasanoja |
| /api/sensors | Mittausvalimuisti ja iat, ei ADC-kutsuja |
| /api/help | Serial-komennot, asetusavaimet ja tekniset rajat |

Anturin valid, has_reading, has_attempt ja last_attempt_valid ovat eri asioita.
Virheen jalkeen vanha raw/moisture voi olla mukana, mutta valid on false.
Ilman lukemaa arvot ovat null, eivat kuivaa 0 %. age_ms ja last_attempt_age_ms
ovat millisekunteja. Eri anturit voivat olla eri-ikaisia. cached_moisture on
nayttotulos; automatic_moisture on viimeinen kelvolliseksi merkitty automaattitulos.
Pumpun output_on on ohjelman ohjaustila, ei fyysinen virtaus-/kayntipalaute.

### Kasteluvesisäiliö

Säiliövalvonnan asetusavaimet ovat `tank`, `tankstop` ja `tankalarm`
(arvot 0 tai 1). Tila näkyy kentissä `tank_enabled`, `tank_stop_auto`,
`tank_alarm` ja `tank_level` (`off`, `checking`, `enough`, `low`).
Automaattikastelun eston ja pysäytyksen syykoodi on `tank_low`.
Varmuuskopion valinnainen `tank`-objekti sisältää `enabled`, `stop_auto`
ja `alarm`. Vanhemmat tiedostot säilyttävät laitteen nykyiset säiliöasetukset.

### Yömykistys

`quiet` (0 tai 1), `quietstart` ja `quietend` (0–1439 minuuttia
Suomen paikallisesta keskiyöstä) asetetaan normaalilla asetusreitillä.
Tilavastaus sisältää `alarm_quiet_enabled`, `alarm_quiet_start`,
`alarm_quiet_end`, `alarm_quiet_muted` ja `alarm_quiet_clock_known`.
Mykistyksen aikana lähtötesti hylätään koodilla `alarm_output_quiet`,
jos yleinen käyttölupa ja fyysinen mykistyskytkin muutoin sallivat testin.
Varmuuskopion valinnainen `quiet_hours` sisältää `enabled`, `start` ja `end`.

### Asetusten varmuuskopio

`POST /api/config/backup` ottaa tyhjän JSON-objektin `{}` ja vaatii
Basic Authin, sallitun Hostin, saman Originin ja CSRF-tunnisteen.
Pyyntö lukee käyttöhetken asetukset muuttamatta laitteen tilaa.
Vastaus sisältää `backup`-objektin, jonka selain lataa JSON-tiedostoksi.
Vienti käyttää versiota 2: `format: "versovahti-config"`, `version: 2` sekä
`irrigation`-, `pumps`-, `sensors`-, `network`- ja `history`-kentät.
Pumppujen ja anturien `id` vastaa laitteen nollapohjaista tunnusta.
Verkkoasetuksiin kuuluvat aktiiviset ja luonnoksen Wi-Fi-tunnukset,
tukiaseman asetukset sekä Web-kirjautumistunnukset.
Vastaus käyttää `Cache-Control: no-store`.
Versio 2 lisää `zone_control`-objektin: `mode` (`shared` tai `per_zone`) ja
neljän paikan `zones`-taulukon. Kussakin on `id`, `enabled`, `name`, `pump`,
`sensors` (1–2 tunnusta), `calculation` (0 keskiarvo, 1 kuivin, 2 märin,
3 painotettu), `first_weight_percent`, `threshold`, `target`,
`cooldown_seconds` ja `sensor_failure` (0 estä, 1 ehjän anturin varatoiminta).
Laitteen nykyinen välivaihe hyväksyy vain yhteistilan; laatikkotilan palautus
hylätään, kunnes erillinen pumppuohjaus on toteutettu. Tämä ei lisää alueiden
muokkaus- tai käynnistysreittejä.
Vain version 2 varmuuskopiot ja palautuspisteet hyväksytään. Tuonti säilyttää
tallennetut alueasetukset. Version 1 muunnosta ei ole, koska tällaisia tietoja ei ole käytössä.
Vanha firmware ei välttämättä hyväksy version 2 vientiä.

`POST /api/config/restore` ottaa version 2 varmuuskopion suoraan JSON-runkona
(enintään 12288 tavua) samoilla kirjautumis-, Host-, Origin- ja CSRF-tarkistuksilla.
Laite validoi koko sisällön ja hyväksyy pyynnön vain pumppujen ollessa pysäytettyinä.
HTTP 202 tarkoittaa, että palautuspyyntö on tallessa. Laite käynnistyy uudelleen
ja kirjoittaa asetukset ennen normaalia toimintaa. Keskeneräinen palautus
yritetään käynnistyksessä uudelleen. Loki poistetaan vasta, kun myös alueiden
blob ja sen käyttöönottomerkintä on varmennettu. Jos kirjoitus epäonnistuu, kastelu pysyy
estettynä ja toimivalla selainyhteydellä voi lähettää uuden varmuuskopion.

Laitteen yhden palautuspisteen POST-reitit ovat `/api/config/checkpoint/save`,
`/api/config/checkpoint/preview` ja `/api/config/checkpoint/restore`.
Tallennus ja esikatselu ottavat tyhjän objektin. Palautus ottaa esikatselun
`checkpoint.id`-arvon objektissa `{"id":"…"}`. Jos piste on vaihtunut,
palautus hylätään. Tallennus ja palautus edellyttävät pysähtyneitä pumppuja.
Piste sisältää kastelu-, pumppu-, anturi-, hälytys- ja historia-asetukset.
Se tallennetaan laitteen NVS-muistiin ja palautetaan uudelleenkäynnistyksessä.
Verkkoasetukset jäävät palautuspisteen ulkopuolelle. Kortinvaihtoon käytetään
täyttä varmuuskopiotiedostoa.

## Muutosreitit

| POST | JSON-runko |
| --- | --- |
| /api/settings | {"key":"maxpump","value":80} (samat set-avaimet/rajat) |
| /api/calibration | {"id":0,"dry":24000,"wet":12000} |
| /api/sensors/refresh | {} (jonottaa mittauksen, 202) |
| /api/network/settings | {"key":"ap set ssid","value":"Versovahti"} |
| /api/wifi/credentials | {"ssid":"OmaVerkko","password":"OmaSalasana"} |
| /api/auth/credentials | {"user":"kastelu","password":"UusiSalasana"} |
| /api/wifi/connect | {} |
| /api/ap | {"on":true} tai {"on":false} |
| /api/config/backup | {} – lukee nykyiset asetukset backup-objektiksi. Sisältää verkkotunnukset salasanoineen; säilytä tiedosto suojassa. |
| /api/config/restore | Varmuuskopio suoraan JSON-runkona, enintään 12288 tavua. Vaatii pysäytetyt pumput. 202 = pyyntö tallessa; palautus tehdään uudelleenkäynnistyksessä. |
| /api/config/checkpoint/save | {} – tallentaa yhden palautuspisteen NVS:ään, korvaa vanhan. Vaatii pysäytetyt pumput; ei sisällä verkkotunnuksia. |
| /api/config/checkpoint/preview | {} – palauttaa pisteen esikatselun ja checkpoint.id-tunnisteen. Ei muuta asetuksia. |
| /api/config/checkpoint/restore | {"id":"<checkpoint.id>"} – palauttaa esikatsellun pisteen uudelleenkäynnistyksessä. Vaatii pysäytetyt pumput; vaihtunut piste hylätään. |
| /api/save | {} (kasteluasetukset; verkko tallentuu muutoksista) |
| /api/pump-ticket | {"id":0,"action":"on"} tai "off"; id -1 = kaikki |
| /api/pumps | {"ticket":"palvelimen_antama_tunniste"} |
| /api/pumps/stop | {} (kaikkien pysaytys, Auth/CSRF silti vaaditaan) |
| /api/confirmation | {"action":"wifi_clear"} tai "factory" |
| /api/confirm | {"action":"wifi_clear","confirmation":"annettu_tunniste"} |

wifi/credentials valmistelee molemmat tunnukset yhdella tallennuksella.
Vasta wifi/connect aktivoi parin. Auth-tunnukset vaihdetaan yhtena parina
auth/credentials-reitilla, jotta kirjautumisen vaihto ei katkaise lomakkeen
kahta erillista tallennuspyyntoa. network/settings vastaa Serialin verkkoavaimia.
Kastelutallennuksen virhe voi jattaa RAM-muutoksen voimaan: ram_applied kertoo
taman asetusten/kalibroinnin vastauksessa. Verkkotallennuksen virhe ei vaihda
RAM-asetuksia. Factory voi onnistua osittain; tarkista tila ja asetukset virheen jalkeen.

## Pumppukomennot

1. Hae session ja laitteen nykytila.
2. Kayttajan painalluksesta pyydetaan pump-ticket oikealle kohteelle/toiminnolle.
3. Laheta lipuke pumps-reitille viiden sekunnin sisalla.
4. Nayta hyvaksyntatulos ja varmista tila uudella state-kyselylla.

Lipuke on satunnainen, sitoo kohteen/toiminnon ja kulutetaan ennen ohjausta,
myos hylkayssa. Uusinta ei ohjaa uudelleen. Kahdeksan lipukkeen taulukko ei
korvaa voimassa olevia lipukkeita. Vanhentunut, tuntematon, kaytetty tai aiemman
bootin lipuke hylataan. Pysaytykset (myos Serial/turva-aika/automatiikka),
yhteysmuutokset, tehdasreset ja Auth-vaihto mitatoivat odottavat lipukkeet.

Selain EI saa uusia kaynnistysta automaattisesti, jonottaa sita offlineen tai
hakea uutta lipuketta vanhan painalluksen perusteella. Timeout/katkos tarkoittaa
tuntematonta tulosta: hae tila. Uusi kaynnistys vaatii uuden kayttajan painalluksen.

## Vahvistukset ja tehtavaraja

Web hakee confirmation-reitilta tunnisteen ja nayttaa vahvistusikkunan.
Ei tekstin kirjoittamista eika 15 sekunnin aikarajaa. Confirm vaatii saman
toiminnon ja kertakayttoisen tunnisteen. Uusi vahvistus, muuttava POST tai Serial
peruuttaa aiemman; GET-paivitys ja vain lukeva POST /api/history/query eivat.
Web ja Serial eivat vahvista toisiaan.
Factory hylataan kastelun aikana myos confirm-vaiheessa.

HTTP-tehtava lukee socketit, tarkistaa Auth/CSRF:n snapshotista ja odottaa loopin
vastausta. Vain loop validoi/muuttaa sovellustilaa ja lukee anturivalimuistia.
Yksi tyopaikka, ei rajatonta jonoa. Odotusraja 2 sekuntia: jonossa vanhentunut
pyynto hylataan, mutta jo aloitetun tallennuksen timeout ei peruuta tehtya muutosta.
Vastausta yritetaan lahettaa ennen pyydettya verkon/AP:n vaihtoa.

Tilakoodit: 200 onnistui, 202 mittaus jonotettu, 400 syote, 401 kirjautuminen,
403 Host/CSRF/Origin, 404 reitti, 405 metodi, 409 vanhentunut/ristiriitainen,
429 lipuketaulukko taynna, 503 resurssi/tallennus, 504 tulos tuntematon (hae tila).

## Testit

node tests/network-runtime-regression.cjs ja node tests/web-api-regression.cjs.
Host-testit ovat rajatun C++-osajoukon Node-muunnoksia, eivat socket/FreeRTOS-
emulaattori. Laitetestit: Auth/CSRF kaikilla reiteilla, tunnusten vaihto, useat
selaimet, hitaat/katkenneet POSTit, lipukkeiden mitatointi kaikista pysaytyksista,
NVS-virheet, reset/clear, verkon/AP:n vaihdot ja turva-ajastin verkkokuormassa.
Testaa ensin ilman pumppukuormaa. Mittaa vapaa ajonaikainen RAM.

## Anturien releohjaus 29.10.2026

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

## Historia

Historian rajapinta, tallennusasetukset ja kapasiteettirajat on kuvattu
[HISTORY.md](HISTORY.md#rajapinta-ja-testaus)-ohjeessa. Historia käyttää samoja
tunnistautumis- ja CSRF-tarkistuksia kuin muut Web-toiminnot.


### Historian ylläpidon tulos (2.11.2026)

GET /api/history/status sisältää lisäksi maintenance_pending ja maintenance_error.
Yleinen error on tosi myös viimeisen tyhjennyksen epäonnistuttua. Onnistunut
uusi tyhjennys poistaa maintenance_error-tilan. Clear/initialize hylätään
503/history_storage_unavailable, jos työntekijä puuttuu, ja
409/history_maintenance_pending, jos ylläpito on jo kesken. HTTP-hyväksyntä
kuittaa vain pyynnön; valmis tulos luetaan status-reitiltä.

## Kastelualueiden rajapinta

`GET /api/zones` palauttaa `zone_control`-asetukset, `available=true`,
`confirmation_ms=30000` ja alla kuvatun alueiden tilakuvan. Asetusmuoto on
sama kuin JSON-v2-varmuuskopion `zone_control`: `mode` ja neljä `zones`-alkiota.
Yhteiskastelu säilyy uuden/asetuksiltaan vanhan laitteen oletustapana.

- `POST /api/zones/prepare`: koko `{mode,zones}`-kohdeasetus, enintään 4096 tavua.
  Vastaus sisältää `confirmation`-tunnisteen, `requires_stop`-ehdotuksen ja
  `valid_for_ms=30000`. Valmistelu ei pysäytä pumppuja eikä tallenna.
- `POST /api/zones/commit`: `{confirmation,stop}`; `stop` on boolean. Käyttäjän
  hyväksymä pysäytys välitetään arvona true. Tuore pumpputila tarkistetaan
  uudelleen; false palauttaa tarvittaessa 409/zone_stop_confirmation_required.
  Sama voimassa oleva tunniste voidaan silloin vahvistaa true-arvolla.
  Onnistunut, vanhentunut tai muuten hylätty muutos kuluttaa vahvistuksen.
- `POST /api/zones/cancel`: `{confirmation}` peruuttaa täsmällisen ehdotuksen.
- `POST /api/zones/ticket`: `{id,action}`, id 0–3 ja action on/off. Palauttaa
  kertakäyttöisen 5 s `ticket`-lipukkeen (enintään neljä odottavaa).
- `POST /api/zones/manual`: `{ticket}` toteuttaa lipukkeeseen sidotun alueen
  ja suunnan. Muita kenttiä ei hyväksytä. Käynnistys tarkistaa luvat, lukot ja
  ajastimen uudelleen. Off toimii myös asetusten latausvirheen aikana.

Kaikki reitit käyttävät nykyisiä Host/Basic Auth/Origin/CSRF-tarkistuksia ja
samaa loopin ohjausjonoa. Asetusvahvistus on sidottu kohteeseen, lähtötilaan ja
Web-kanavaan; Serialin tunniste ei kelpaa Webissä tai päinvastoin. Uusi
muutospyyntö tai muu ohjaus peruuttaa vanhan ehdotuksen. GET ei peruuta.
Pysäytys, toiminnallinen alueasetusten muutos sekä tunnusten vaihto mitätöivät
myös alueiden pumppulipukkeet. Nimen muutos voi säilyttää käynnissä olevan
kastelun. Muut asetukset pysäyttävät tarvittaessa vain vaikutusalueen pumput;
yhteiskastelussa pysäytetään koko ryhmä. Vaihto säilyttää jälkitauot.
Epäselvä tallennusvirhe pysäyttää kaiken kastelun ja lukitsee käynnistykset.

Selainlomakkeet, alueiden tilatiedot ja historia on toteutettu vaiheessa 6. Natiivitesti: `node tests/zone-web-regression.cjs` (ZIG/CXX ja cJSON).

### Alueiden Serial-komennot

`zones` näyttää alueasetukset. `zone mode shared|per_zone` ehdottaa toimintatavan
vaihtoa. `zone on <id>` / `zone off <id>` käyttävät yhden alueen käsiohjausta;
vanhat `on`, `off`, `on <pump>` ja `off <pump>` säilyvät ennallaan. Uusi paikallinen
käsiohjaus vaatii aluetilan, ja vanha yhteinen MANUAL-jakso on ensin pysäytettävä.

`zone set <id> <key> <value>` tallentaa yhden kentän. Avaimet:

- name: 1–32 UTF-8-tavua, enabled: 0/1, pump: 0–3.
- sensor0: 0–7, sensor1: -1 (yksi anturi) tai 0–7 (toinen anturi).
- calculation: 0 keskiarvo, 1 kuivin, 2 märin, 3 painotettu keskiarvo.
- weight: ensimmäisen anturin paino 0–100 %, toisen 100−weight.
- threshold ja target: 0–100, target suurempi kuin threshold.
- cooldown: 1–86400 sekuntia; failure: 0 estä tai 1 käytä ehjää anturia.

Jos muutos vaatii käyvän pumpun pysäyttämisen, mitään ei vielä muuteta. Serial
tulostaa `zone confirm <request>`-ehdotuksen (30 s alkuperäisestä pyynnöstä) ja
`zone cancel`-peruutuksen. `zones` ei peruuta ehdotusta; uusi muutos tai muu
ohjaus peruuttaa. Kaikki kentät ja laitevaraukset validoidaan ennen pysäytystä.
Yksittäiset kenttämuutokset eivät salli hetkellistä päällekkäistä laitevarausta:
poista alue tarvittaessa käytöstä ennen uudelleenjakoa tai vaihda koko jako
yhdellä Web-ehdotuksella. Yhteiskasteluun paluu tarkistaa lisäksi vanhan karsitun keskiarvon vaatimat kolme anturia.

### Alueiden tilakuva

GET /api/state, /api/config ja /api/zones sisältävät irrigation_mode
(shared/per_zone), zone_control_available, zone_settings_ready, legacy_manual
sekä zone_runtime-taulukon. Config ja zones palauttavat myös zone_control-
asetukset. Tilakuvan muodostus ei tee mittauksia, ohjaustickeja tai GPIO-kutsuja.

Alkiossa ovat id, name, enabled, pump, output_on, phase, reason, fallback,
moisture, moisture_valid, measurement_age_ms, dry_confirmed, dry_required,
threshold, target, pump_remaining_ms, cooldown_remaining_ms, used_sensors
sekä last_stop (reason, age_ms tai null). Mittaamaton päätösarvo/ikä ovat null.
Vanhentunut arvo voi säilyä näyttöarvona, mutta moisture_valid=false.
Mittauksen tuoreusraja on 5000 ms; tätä näyttörajaa ei voi käyttää käynnistyskäskynä.
Yhteistilassa alkion phase/reason=shared, legacy_manual erottaa vanhan yhteisjakson.

Pumps-alkioiden remaining_ms kertoo pumpun oman jäljellä olevan turva-ajan.
Vanha pump_remaining_ms säilyy yhteistilassa entisellään; aluetilassa se on
käyvien pumppujen pienin jäljellä oleva aika. Uusi käyttöliittymä näyttää omat
ajat alueittain. irrigation.reason=per_zone ohjaa näyttämään alueiden selitykset.

shared_trimmed_requires_three_sensors hylkää Shared-kohteen ennen pysäytystä,
jos vanha yhteislaskenta on karsittu keskiarvo ja antureita on sallittu alle kolme.
Se ei rajoita valitun PerZone-tilan omia anturimääriä. Aluetilan JSON-v2-palautus
säilyttää myös tällaisen levossa olevan yhteistilan laskentatavan.
