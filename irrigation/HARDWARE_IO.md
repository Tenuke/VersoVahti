# Versovahdin GPIO-varaukset (ESP32-S3 DevKitC-1)

Kuvalliset kytkennat, liitantaulukot ja kayttoonoton tarkistuslista ovat
kasikirjan luvuissa 9–10: [DOCX-kasikirja](docs/Versovahdin_kasikirja_18.docx).
Kohoanturin kytkentä ja tarkistus kuvataan luvussa 9.3.
Kuvat ovat myos erikseen hakemistossa docs/kytkentakuvat. Moduulikohtaiset
varmistukset ja releohjauksen kayttoonottokokeet kuvataan alla.

| Kaytto | GPIO | Toteutus |
| --- | --- | --- |
| AP:n ON/OFF-katkaisija | 4 | INPUT_PULLUP, ON = GND, Bounce2-suodatus |
| Yhteinen LED/summeri-ohjaus | 5 | Active Low, open-drain; halytyspulssit ja testi |
| Anturien virtakytkimen ohjaus | 6 | Active LOW/open-drain; COM-NO katkaisee anturien pluslinjan |
| Halytyslahdon mykistyskytkin | 7 | INPUT_PULLUP, GND = mykistetty, Bounce2 50 ms |
| ADS1115 ja SHT41 SDA / SCL | 8 / 9 | Yhteinen I2C-vayla, osoitteet 0x48, 0x49 ja 0x44 |
| Pumput 0 / 1 / 2 / 3 | 10 / 11 / 12 / 13 | Nykyinen releohjaus, oletus Active Low |
| Tukiaseman todellinen tilavalo | 14 | Active Low, open-drain, AP kaynnissa = valo palaa |
| Kasteluvesisäiliön kohoanturi | 15 | INPUT_PULLUP, kiinni GND:hen = vettä riittävästi, auki = vesi vähissä tai johto irti |

Kytke valinnainen kaksijohtiminen, potentiaalivapaa koho GPIO15:n ja GND:n
väliin. Valitse asento tai kosketin niin, että yhteys sulkeutuu veden
ollessa riittävän korkealla. Tuloon ei syötetä ulkoista jännitettä.

## Pumppuohjaimen kuivat koskettimet

Pumppujen nelja reletta ohjaavat erillisen pumppuohjaimen tuloja kuivilla
COM–NO-koskettimilla. Pumppujen kayttovirta ei kulje naiden koskettimien kautta.
Ohjaimeen ei syoteta omaa jannitetta koskettimista. Jatkuva kosketinohjaus
on lahtokohta: kiinni = kay, auki = pysahtyy. Ohjaimen liitintunnukset ja
DIP-asetus taydennetaan sen oman mallin mukaan.

## Erilliset merkkivalot

AP-kytkimen ja mykistyskytkimen viereen tulee kummallekin oma asentovalo.
Ne eivat tarvitse uusia GPIO-pinneja. Kytke kumpikin omana haaranaan:

`3.3 V -> 1 kohm etuvastus -> LEDin anodi (+); katodi (-) -> kytkimen GPIO-puoli`

AP-kytkimella solmu on GPIO4, mykistyskytkimella GPIO7. Kytkimen toinen
napa on GND. Suljettu kytkin sytyttaa valon ja vetaa tulon LOW-tilaan;
LEDin virta kulkee kytkimen kautta maahan, ei GPIO:n kautta.
Avoimen kytkimen tulon pitaa HIGH-tilassa sisainen ylosveto.
Jokainen LED tarvitsee oman etuvastuksen: sisainen ylosveto ei korvaa sita.
1 kohm on lahtokohta pienivirtaiselle punaiselle/vihrealle LEDille 3.3 V:lla;
lopullinen kirkkaus riippuu LEDista. Ala kayta 5 V syottoa.

Kolmas, erillinen AP-tilavalo kytketaan:

`3.3 V -> 1 kohm etuvastus -> LEDin anodi (+); katodi (-) -> GPIO14`

GPIO14 ottaa vastaan noin milliampeerin LED-virran (sink). LOW sytyttaa,
HIGH vapauttaa open-drain-lahdon ja sammuttaa LEDin. Lahto alustetaan pois.
Valo seuraa accessPointRunning-tilaa verkon paivityksen jalkeen samassa
ohjaussilmukassa: myos Serial/Web-pyynto ja palautumistukiasema sytyttavat sen.
AP-kytkimen asentovalo kertoo vain kytkimen pyynnosta, ei AP:n toiminnasta.
AP-tilavalo ei kerro internetyhteydesta tai asiakaslaitteiden yhteyksista.
Mykistyksen asentovalo on erillinen GPIO5:n halytys-LEDista ja palaa myos
silloin, kun yhteinen halytyslahto on mykistetty.

## AP-katkaisija

- Pysyva ON/OFF-katkaisija GPIO4:n ja ESP32:n GND:n valiin, ei pulssipainike.
  Avoin = OFF, maahan kytketty = ON. Tulolle suositellaan myos ulkoista
  10 kohm ylosvetovastusta 3.3 V:iin; sisainen INPUT_PULLUP on kaytossa.
- Riippuvuus: Thomas Ouellet Fredericksin Bounce2, Arduino Library Managerin
  versio 2.71.0. Asenna Arduino IDE:n kirjastohallinnasta tai komennolla
  `arduino-cli lib install Bounce2@2.71.0`. ADS1X15-riippuvuus sailyy ennallaan.
- setupHardwareControls lukee kaynnistysasennon attach-kutsun yhteydessa.
  updateHardwareControls kutsuu Bounce2.updatea kerran loop-kierroksessa.
  Myohemmat muutokset vaativat 50 ms vakaan havaitun tilan; ei delay-odotusta.
  Mittaus/Serial/NVS voi hidastaa havaintoa, joten 50 ms ei ole vasteaikatakuu.
- ON vaatii tukiaseman paallaoloa ilman kasitilan aikarajaa. OFF poistaa vain
  katkaisijan vaatimuksen: Web/Serial-kasipyynto tai palautumistukiaseman
  tarve voi edelleen pitaa AP:n auki. Verkkoasetusten latausvirhe ja
  aliverkkoristiriita voivat silti estaa AP:n avaamisen; katkaisija ei ohita niita.
- Tila nakyy `wifi status` -tulosteessa, GET /api/state ja /api/config
  -vastauksen ap_switch_on-kentassa seka webin Jarjestelma-sivulla.

## Yhteinen halytyslahto

- GPIO5 on varattu LEDin ja aktiivisen summerin yhteiselle ohjaukselle.
  Molemmat seuraavat samaa signaalia; ohjelmallinen hiljennys ei voisi
  sammuttaa vain summeria ja jattaa LEDia paalle ilman muuta laitteistoa.
- Open-drain LOW ottaa virtaa vastaan (sink). HIGH vapauttaa linjan;
  se ei tarkoita GPIO:n aktiivisesti syottamaa 3.3 V jannitetta.
- GPIO5 kayttaa OUTPUT_OPEN_DRAIN | PULLUP -tilaa: sisainen heikko ylosveto
  pitaa vapautettua linjaa ylhaalla ohjelman alustuksen jalkeen. Ulkoinen
  3.3 V ylosveto (esim. 10 kohm) lisataan tarvittaessa moduulin tuloasteen,
  hairioiden ja boot/reset-kokeiden perusteella; sisainen vastus ei takaa
  tilaa ennen setupia tai resetissa. GPIO EI OLE 5 V -sietoinen. Ajurin oma
  ylosveto ei saa nostaa GPIO:ta 5 V:iin, vaikka kuorman syotto olisi 5 V.
- LED ja summeri eivat ole GPIO:n suoraan syotettava tehokuorma. Valitse
  3.3 V Active Low / sink-ohjaukseen sopiva ajuri ja LEDille etuvastus
  todellisten komponenttien mukaan. Myos open-drainilla on virtarajat.
- Halytysehdot, 100 ms pulssi, kuittaus ja yhden sekunnin testi on toteutettu.
  Fyysinen lahto sallitaan `set alarm 1` (oletus OFF); pulssivali
  `set alarmrepeat 1-3600` sekuntia (oletus 30). `alarm ack` hiljentaa nykyiset
  syyt, `alarm test` kokeilee lahtoa. Ohjelmalliset ilmoitukset toimivat myos
  lahdon ollessa pois. Katso ALARMS.md ja webin ohje.

Nykyinen summerikytkenta: GPIO5 ohjaa 3.3 V yhteensopivaa LOW-aktiivista
relemoduulia. 5 V HIGH-trigger-summerin VCC -> +5 V, GND -> syoton miinus,
SIG -> releen COM, NO -> +5 V ja NC -> GND. Releen levossa SIG on maassa,
vetaneena +5 V:ssa. 5 V pysyy kosketinpuolella, ei GPIO5:ssa. Halytys-LED
on erillinen 3.3 V -> oma etuvastus -> LED -> GPIO5 -haara. Releita tarvitaan
yhteensa kuusi: nelja pumppuohjaimelle, yksi anturisyotolle ja yksi summerille.

## Halytyslahdon mykistyskytkin

- Pysyva ON/OFF-kytkin GPIO7:n ja mittauspuolen GND:n valiin.
  Suljettu = LED ja summeri mykistetty, avoin = normaali halytystoiminta.
  Sisainen INPUT_PULLUP; suositeltu ulkoinen 10 kohm ylosveto 3.3 V:iin.
  Ei 5 V:n signaaleja. Kyse on GPIO7:sta, ei liitinriman jarjestysnumerosta.
- Oma Bounce2-olio, 50 ms vakaa havaittu tila. Kaynnistysasento luetaan heti.
  Ohjaussilmukan viive voi hidastaa havaintoa; tama ei ole rautakatkaisu.
- Kytkin estaa myos alarm test -toiminnon ja keskeyttaa kaynnissa olevan testin.
  Ei kuittaa virheita eika muuta tallennettua alarm-asetusta tai kastelua.
  Avattaessa kuittaamaton aktiivinen vika aloittaa pulssin heti; kuitattu ei.
- Web ja Serial nayttavat mykistyksen. Kytkimen tila ei tallennu NVS:aan;
  fyysinen asento ratkaisee myos resetin ja tehdasresetin jalkeen.
  Ilman kytkinta GPIO7:n ylosveto sailyttaa normaalin halytystoiminnan.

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

## Laitetestit

Testaa ensin ilman pumppukuormaa: kaynnistys katkaisija ON/OFF, toistuvat
suunnanvaihdot, ap off katkaisijan ollessa ON, kasitilan aikarajan paattyminen
seka kotiverkon katkeaminen/palautuminen. Varmista etta GPIO5 ei aktivoi
ajuria bootissa/resetissa. Testaa alarm test/ack ja syyn palautuminen.
Testaa GPIO6:n OFF bootissa/resetissa, LOW=ON, COM-NO-katkaisu, 1 s
tasaantuminen, 15 s jalkipito ja yhtajaksoinen syotto kastelussa.
Tarkista GPIO14:n valo AP:n kaynnistyessa ja sammuessa seka Serial/Web- ja
palautumistilanteissa. Tarkista asentovalot kummankin kytkimen asennoissa.
Host-testi `node tests/hardware-controls-regression.cjs` tarkistaa vain
sovelluksen kutsuketjun mockatulla Bounce-oliolla, ei fyysista varahtelya.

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
