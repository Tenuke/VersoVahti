# Versovahdin koodikatselmointi ja korjaukset

> Ajantasainen tila 2.11.2026: raportin konkreettiset vikakorjaukset on toteutettu ja regressiot läpäisty. Viimeisimmät varmennus- ja luovutustiedot ovat raportin lopussa. Alla olevat vaihekohtaiset tekstit on säilytetty työn lokina; niiden odotusmerkinnät eivät kuvaa nykytilaa.

Päivä: 1.11.2026. Tarkastettu työtila: `D:\Projektit\Kastelujärjestelmä\irrigation`.
HEAD: `94b7d1cbc13c51d8a16a765d908751f5cad4d935`, haara `main`.
Työpuu oli aloitettaessa puhdas. Commitin `1896617` jälkeen vain katselmointiohje ja README ovat muuttuneet.
Projektista, sen alihakemistoista tai tarkastetuista vanhemmista hakemistoista ei löytynyt AGENTS.md-ohjeita.

## Tilanne ja rajaus

Tämä on toimeksiannon ensimmäisen vaiheen väliraportti, ei lopullinen hyväksyntä.
Koodi on kartoitettu ja lähtötason regressiotestit ajettu. Tuotantokoodia tai projektin testejä ei muutettu.
Ei flashausta, laiteyhteyttä, Git-committia eikä refaktorointia.
Kriittisten suorituspolkujen lopullinen arvio jää vaiheeseen 2.
Käyttöliittymän mallia tai päättelyasetusta ei oleteta tunnetuksi.

Tärkeimmät alustavat havainnot:

1. Historian ylläpitopyyntö voi jäädä odottamaan puuttuvaa taustatehtävää ja estää uudet pumppukäynnistykset. P1-ehdokas, varmennettava vaiheessa 2.
2. Historian tyhjennys ohittaa tiedostojen poistovirheet. P2-ehdokas, varmennettava vaiheessa 2.
3. Kalibroinnin muutos voi jäädä muutoshistoriasta pois deterministisen tiivistetörmäyksen vuoksi. P2, rajattu vika osoitettu.
4. Historian asetuslomake ei päivitä toiselta asiakkaalta/Serialista muuttunutta arvoa. P3, rajattu vika toistettu.
5. Historian tallennus- ja rinnakkaisuuspolut jäävät nykyisten testien ulkopuolelle. Testausvelka, ei itsessään todiste niiden virheellisyydestä.

Vakavuudet: P1 = korkea korjausprioriteetti, P2 = normaali toiminnallinen korjaus, P3 = vähäinen käyttöliittymä-/ylläpidettävyyspuute. Ehdokkaiden lopullinen vakavuus vahvistetaan syvätarkastuksessa.

## Toteutuksen kartta

| Osa | Vastuu ja keskeinen suorituspolku |
| --- | --- |
| `irrigation.ino:2294`, `:2342` | Setup asettaa pumput pois, alustaa kytkimet, asetukset, ADC:n ja historian. Loop käsittelee kytkimet → Serial → tilakone → näyttömittaus → anturisyöttö → SHT41 → historia → verkko → Web → hälytykset. |
| `irrigation.ino:1079` | IDLE/CHECK/WATERING/COOLDOWN/MANUAL; mittausvirhe, tavoitekosteus ja yhteinen aikaraja. |
| `irrigation.ino:511`, `:558`, `:617` | ADS1115-näyte → viiden näytteen keskiarvo → kalibrointi/kelpoisuus; aikarajan tarkistuksia näytteiden ympärillä. |
| `irrigation.ino:645`, `:653`, `:442` | Näyttömittauksen jonotus, 10 s raja ja anturisyötön 1 s tasaantuminen / 15 s jälkipito. |
| `irrigation.ino:1003`, `:1022`, `:1768`, `:1833` | Webin ja Serialin yhteiset pumppu-, kalibrointi- ja asetusrajapinnat. |
| `irrigation.ino:2042`, `:2102` | NVS-asetukset; yksittäisten avainten tallennus ei ole koko konfiguraation transaktio. Latauksen avaamisvirhe ja puuttuva nimiavaruus erotellaan. |
| `room_sensor.h:30`, `alarm_runtime.h:100` | SHT41:n mittaus/CRC/vanheneminen sekä loopissa käsiteltävä hälytys ja mykistys. |
| `network_settings.h:138`, `:170` | Versioitu verkkoblob, validointi, v1→v2-siirtymä, RAM-vaihto vasta onnistuneen tallennuksen jälkeen. |
| `network_runtime.h:191` | STA/AP-tilakone, uudelleenyritykset, fyysinen AP-pyyntö, aliverkkotarkistus. |
| `web_api.h:152`, `:436`, `:585` | HTTP-tehtävän tarkistukset, yksi rajattu työpaikka, suoritus loopissa, timeout/peruutus ja vastaus. |
| `history_runtime.h:44`, `:103`, `:131`, `:160` | RAM-rengas, taustakirjoitus, boot-palautus, mittaus-/tapahtuma-/yhteenvetotietueet. |
| `history_web.h:12`, `web/history.js:42` | 20 tietueen sivutus, säilytysraja, selaimen kuvaajat, aikarajaus ja CSV. |
| `web/app.js`, `web/system.js` | Pyyntöjono, tilan tuoreus, pumppulipukkeet, vahvistukset, muokkaamattomien lomakkeiden päivitys. |
| `tools/embed-web.cjs` | 11 resurssin gzip-sisällytys firmwareen. |
| `tools/usb-update/Update.Common.ps1`, `Paivita.ps1` | Paketin rakenne/tarkistussummat, flash-varmuuskopio, osiotaulu/boot-valinta, vain app0-kirjoitus ja varmennus. |

Riippuvuudet dokumentaation mukaan: ESP32-core 3.3.12, ADS1X15 0.6.2, Bounce2 2.71; SHT41-ajuri projektissa. ESP32:n mukana käytetään muun muassa FreeRTOSia, LittleFS:ää, Preferences/NVS:ää, HTTP-palvelinta, cJSONia ja mbedTLS:ää. Node-testit käyttävät Playwrightia ja Edgeä; Node-ajossa versio oli v24.19.0. Tässä vaiheessa ei tehty uutta Arduino-käännöstä eikä tarkistettu kaikkien asennettujen kirjastojen versioita CLI:llä.

Luettu päädokumentaatio: README, HARDWARE_IO, ALARMS, ADS1115, HISTORY, WEB_API, USB_PAIVITYS ja docs/README. Kehitysmuistion ja käyttöönottotestien olennaiset nykytilan/laitekokeiden osuudet käytiin läpi. DOCX-taittoa, kuvia ja vanhaa suunnitteludokumenttia ei auditoitu; historiallisia suunnitelmia ei tulkittu uusiksi vaatimuksiksi.

## Löydökset ja perustelut

### H1 – Ylläpitopyyntö ilman taustatehtävää (alustava P1)

- Kohdat: `web_api.h:485–488`, `history_runtime.h:139`, `:157`, `:106–109`; käynnistysesteet `irrigation.ino:898`, `:1004`, `:1023`.
- Laukaisu: historian puskurivaraus tai xTaskCreate epäonnistuu, jolloin historyTaskHandle jää puuttumaan. Käyttäjä pyytää pysäytetyillä pumpuilla historian alustusta/tyhjennystä.
- Polku: Web tarkistaa vahvistuksen ja pumppujen tilan, mutta ei työntekijän saatavuutta. Se asettaa historyFormat/historyClear-lipun. Vain työntekijä kuittaa lipun. Käynnistysrajapinnat hylkäävät käynnistyksen lipun ollessa päällä.
- Vaikutusehdokas: historiaan rajautuva resurssivika voi muuttua kastelun jatkuvaksi käynnistysestoksi tämän käynnistyksen ajaksi. Nykyiset pysäytyspolut eivät tämän havainnon perusteella esty.
- Näytön taso: lähdekoodista tunnistettu virhepolku; ei vielä vikainjektiolla varmennettu eikä laitteella toistettu. Lopullinen arvio vaiheessa 2.
- Pienin korjausehdotus: hylkää ylläpitopyyntö ennen lippua, kun työntekijä ei ole käytettävissä; tarkista myös rinnakkaiset pyynnöt ja käsittelyn epäonnistuminen. Ei tarvetta vaihtaa tallennusformaattia.
- Varmennus: puskurin/tehtävän luontivirhe, molemmat ylläpitoreitit, Web/Serial/automaattikäynnistys sekä pysäytys. Tarkista että virhevastauksen jälkeen ylläpitoestoa ei jää.

### H2 – Tyhjennyksen poistovirhe jää käsittelemättä (alustava P2)

- Kohta: `history_runtime.h:107–109`, palautus `:145–153`.
- Laukaisu: olemassa olevan historian tiedoston LittleFS.remove epäonnistuu.
- Polku: paluuarvo ohitetaan, RAM-näkymän historyFloor/historySaved siirretään silti ja clear-lippu kuitataan. Virhettä ei aseteta tässä haarassa. Boot lukee säilyneet CRC-kelpoiset tiedostot uudelleen.
- Vaikutusehdokas: poistettu historia voi palata uudelleenkäynnistyksessä eikä käyttäjä saa poistovirheen täsmällistä ilmoitusta. Pelkkä hyväksytty HTTP-pyyntö ei vielä tarkoita valmista poistoa; selain käyttääkin sanamuotoa ”Pyyntö hyväksytty”.
- Näytön taso: tarkistuksen puute osoitettu lähdekoodista; LittleFS-virheiden jälkeinen kokonaiskäyttäytyminen varmennetaan vaiheessa 2.
- Pienin korjausehdotus: erota puuttuva tiedosto todellisesta poistovirheestä, säilytä toimenpiteen tulos ja raportoi osittainen epäonnistuminen. Ratkaise RAM-näkymän kuittaus yhdessä palautumismenettelyn kanssa.
- Yhteensopivuus: ei välttämättä formaattimuutosta; mahdollinen pysyvä poistomerkki vaatii erillisen suunnittelun.
- Varmennus: yksi poistovirhe, useita poistovirheitä, uusinta, reset kesken poiston, uusi tallennus ja boot-palautus.

### H3 – Kalibrointimuutoksia jää kirjaamatta (P2, osoitettu)

- Kohdat: `history_runtime.h:187–189`; hyväksytty kalibrointireitti `irrigation.ino:1768–1785`.
- Laukaisu: jo kirjautuneen kalibroinnin DRY=24000/WET=12000 vaihdetaan arvoihin DRY=12000/WET=24000 muiden asetusten pysyessä samoina. Molemmat parit ovat sallittuja.
- Polku: muutostunniste käyttää kullekin anturille vain summaa dry+wet+enabled. Vaihto säilyttää summan ja siten koko tiivisteen. Tyypin 7 tapahtumaa ei lisätä.
- Vaikutus: kosteuden muunnossuunta voi vaihtua ilman dokumentaation lupaamaa kalibrointimuutoksen historian merkintää. Myös muut samaan summaan päätyvät parit törmäävät. Lisäksi calibrated-lippu puuttuu vertailusta.
- Näyttö: nykyisestä lähdekoodista poimitulla laskennalla sama tulos molemmille pareille. Yhtäsuuruus seuraa summasta myös oikealla uint32-ylivuotosemantiikalla; JavaScript-koe ei väitä suorittavansa C++:aa.
- Pienin korjaus: seuraa kalibrointimuutosta suoraan hyväksytyssä muutosrajapinnassa tai vertaa tarvittavat kentät erikseen. Pelkkä toisen häviöllisen tiivisteen valinta ei anna aukotonta muutostunnistusta.
- Yhteensopivuus: olemassa olevaa tyypin 7 tietuetta voi käyttää; täydellisen kalibroinnin tallentamista ei tarvitse lisätä tähän korjaukseen.
- Varmennus: käänteinen pari, sama summa eri arvoilla, sama pari uudelleen, oletus→vahvistettu kalibrointi, hylätty syöte ja factory. Määritä erikseen, kirjataanko sama arvo uudelleen.

### H4 – Historian asetuskenttä näyttää vanhaa laitearvoa (P3, toistettu)

- Kohta: `web/history.js:39–40`.
- Laukaisu: sivu on ensin ladannut raw=7; käyttäjä vaihtaa säilytysajan Serialilla tai toisessa selaimessa arvoon 30.
- Polku: seuraava historyStatus saa settings.raw=30, mutta dataset.loaded estää kaikkien lomakearvojen päivityksen. Myös Päivitä kuvaajat hakee tilan muuttamatta tätä lippua.
- Vaikutus: koskematon kenttä näyttää edelleen 7. Käyttäjä voi tallentaa vanhan arvon takaisin ymmärtämättä, että laitteessa oli jo 30.
- Näyttö: tuotannon historyStatus-funktio suoritettiin sellaisenaan Node-vm:ssä kahdella peräkkäisellä vastauksella; kenttä pysyi arvossa 7. DOM ja verkkovastaus olivat mockeja.
- Pienin korjaus: erota luonnos laitteen arvosta ja päivitä koskemattomat kentät, kuten muun käyttöliittymän renderForms tekee. Näytä laitteessa oleva arvo myös muokkaamisen aikana.
- Yhteensopivuus: käyttöliittymämuutos; API/NVS ennallaan. Regeneroi web_assets.h ennen mahdollista tulevaa firmwarekäännöstä.
- Varmennus: muutos toiselta asiakkaalta päivittyy, oma kesken oleva syöte säilyy, epäonnistunut tallennus ei näy hyväksyttynä.

### H5 – Testausvelka ja luettavuus (ylläpidettävyys)

`tests/history-regression.cjs` testaa säilytysvalintaa, asetusvälejä, muistirajan hylkäystä, asetustallennuksen virhettä ja save-pyynnön saatavuutta. Se ei suorita historyWorkerin tiedostokiertoa, setupHistoryn palautusta eikä todellisia lukituksia. `tools/preview-web.cjs:51–59` palauttaa historian asetuksille/tallennus- ja ylläpitoreiteille yksinkertaistettuja onnistumisia; selaintestit eivät siten todista taustatallennusta.

`history_runtime.h:103–198`, `history_web.h:12` ja `web/history.js` sisältävät useita vastuita ja kokonaisia käsittelyketjuja yhdellä rivillä. Tämä vaikeuttaa virhepolkujen ja lukkojen tarkistamista. Ensimmäinen hyödyllinen refaktorointi on selkeä muotoilu, nimetyt tietuetyypit ja pienet, omistajuudeltaan selvät funktiot. Pelkkä siirto uusiin tiedostoihin ei ratkaise ongelmaa.

`executeWebJob` kokoaa lukuisat reitit yhteen pitkään funktioon; sen jakaminen reittiryhmittäisiin käsittelijöihin voi helpottaa samoihin validointeihin ja virhevastauksiin kohdistuvia testejä. Yhteinen muutosrajapinta kannattaa säilyttää. Joissain kommenteissa Web on edelleen ”tuleva”, ja watchdog-kommentti mainitsee 3.3.10:n dokumentoidun 3.3.12:n sijaan; nämä ovat vanhentuneita kuvauksia, eivät yksin todiste toimintahäiriöstä.

## Lähtötason varmennus

- Projektissa on 15 `*-regression.cjs`-tiedostoa. Kaikki käynnistettiin.
- 10 muuta Node-testitiedostoa läpäisivät alkuperäisessä työtilassa: alarm, hardware-controls, history, network-runtime, partitions, refactor, room-sensor, sensor-power, web-api ja web-assets.
- Tulosteiden keskeiset määrät: 205 yhteistä host-tapausta, 25 alarm-, 28 hardware-controls-, 79 network- ja 96 Web security/API -tarkistusta. Yhteinen 205 tapauksen moduuli ajetaan useiden testien importissa; näitä ei pidä laskea erillisiksi uusiksi kattavuuksiksi.
- Viisi selaintestiä keskeytyi ensimmäisellä ajolla EPERM-virheeseen kuvakaappausten kirjoituksessa projektin `.build-web-ui`-hakemistoon. Tämä oli chatin kirjoitusoikeusraja, ei löydetty sovellusvika.
- Selaintestit uusittiin muuttamattomista Git-seuratuista lähteistä chatin `work/review`-kopiossa. Kaikki viisi läpäisivät: alarm-web 48, history-web (kolme näyttökokoa), web-settings 60, web-system 87 ja web-ui 51 tarkistusta. Näin kaikki 15 Node-testitiedostoa saatiin läpi.
- Windows PowerShellin `tests/usb-update-regression.ps1`: PASS, 15 paketti-/osiojako-/boot-/syntaksitarkistusta. Ei laiteyhteyttä.
- `web-assets-regression.cjs`: kaikki 11 upotettua resurssia vastaavat lähteitä.
- Erillinen, projektin ulkopuolinen `work/review-probes.cjs`: H3 ja H4 toistettu. Koetta ei lisätty projektin regressiotesteihin.
- Uutta firmwarekäännöstä ei ajettu: tuotantokoodi ei muuttunut. Aiemman käännöksen kokoja ei esitetä tämän katselmoinnin mittaamina.
- Ei ESP32-, anturi-, rele-, verkon radio-, sähkökatko- tai pahimman pysäytysviiveen koetta. KAYTTOONOTTOTESTIT.md:n luvun 10 testausvelka säilyy.

## Vaiheen 2 täsmällinen jatkolista

| Kohde | Epäilty polku / avoin kysymys | Tarvittava varmennus |
| --- | --- | --- |
| H1: setupHistory / executeWebJob / controlAllPumps / controlPump / startWatering | Puuttuva työntekijä + ylläpitopyyntö → kuittaamaton käynnistysesto | Tuotantokoodiin kohdistuva resurssivikainjektio; kaikki käynnistys- ja pysäytysreitit. |
| H2: historyWorker clear-haara | Poistovirhe ohitetaan → RAM piilottaa tiedon → reset palauttaa tiedoston | Tiedostojärjestelmän virhesimulointi ja palautus; laitekoe erikseen. |
| historyGet:39–42 / historyWorker:109 | historyFloor luetaan lukon ulkopuolella, työntekijä kirjoittaa lukon sisällä | Jaetun tilan omistajuustaulukko; C++-muistimalli ja tyhjennyksen aikainen lukuskenaario. |
| historyPush:44–52 / historyWorker:110–126 | Tuottaja ylikirjoittaa erän keruun aikana; force-lippu nollautuu uuden pyynnön jälkeen | Pieni kapasiteetti, hidas kirjoitus, sequence-aukot, pudotetut/saved/next-invariantit, toistuvat save/clear/initialize-pyynnöt. |
| historyWorker:120–123 | Lyhyt write, flush/close-virhe, rename-virhe ja kohteen poisto ennen uusintaa | Tarkista paikallisen ESP32/LittleFS-version sopimukset ja tee vikainjektiot; katkojen säilymistakuu laitteella. |
| setupHistory:145–155 / HistoryRecord:9–17 | Tietuerakenne/padding/CRC, vajaa viimeinen tietue, .tmp, suurin sequence, väärä versio | Natiivi C++-testi ja tallennetut binäärifixturet; yhteensopivuus vanhaan tietueeseen ennen muutoksia. |
| historyNext/historySaved / webHistoryQuery:13–17 | uint32 sequence vs INT32_MAX-kursori, wrap ja boot-tunnisteet | Rajatapaukset lähellä INT32_MAX/UINT32_MAX; normaali aikajänne erotettava teoreettisesta rajasta. |
| historySnapshot:54–61 / updateHistory:160–198 | Osittainen automaattikierros, näyttömittaus, tuntiraja, 24 h laskenta ja nopeat pumppumuutokset | Aikajanan testit todelliseen tuotantologiikkaan; määritä odotettu laskentatarkkuus dokumentaation mukaan. |
| historyRetained:95–101 / history_web.h:21 | NTP-/selainkellon siirrot, UTC puuttuu, tuntematon aiempi boot | Eteen/taakse siirtyvä kello, ajattomat tietueet, saman/eri bootin rajat, ei arvattuja katkoaikoja. |
| checkPumpTime:1050 / handleSerial:1497 / readSensorSample:511 / saveConfig:2042 | Serialin rajaton käsittely, tulostus ennen pysäytystä, ADC/I²C- ja NVS-odotukset | Pysäytyksen kutsuketju ja paikallisten kirjastojen estävät kohdat; sarjakuorma ja laiteviivemittaus. |
| network_runtime.h / web_api.h:156–244, :585–617 | Hidas HTTP, cancellation/DONE-kilpailu, verkon vaihto, JSON-muistin loppuminen | Sekvenssikohtainen tarkastelu ja kohdennetut testit; socket-/FreeRTOS-käyttäytymistä ei hyväksytä JS-mockin perusteella. |
| loadConfig:2102 / saveConfig:2042 | Avainkohtainen lukuvirhe vs oletusarvo; osittainen tallennus ja tehdasreset | Todellisen NVS-virheen ja sallitun puuttuvan/vanhan arvon erottelu; käynnistysluvat ja säilyvyys eri katkoskohdissa. |
| USB-skriptit | Katkenneen päivityksen uusinta, paketin ja lähdekoodin vastaavuus, boot-valinta | Tarkista kokonainen julkaisu-/palautuspolku; ei varsinaista latausta tämän toimeksiannon perusteella. |

## Priorisoitu muutosehdotus jatkoa varten

1. Varmenna H1/H2 ja pysäytyspolut. Korjaa todetut virheet erillisinä muutoksina vasta toteutustoimeksiannolla. Hyväksymiskriteeri: resurssivika ei jätä ylläpitolukkoa, epäonnistunut poisto/tallennus ei näyttäydy onnistuneena, pysäytys toimii sovituissa tilanteissa.
2. Lisää rajattu natiivi C++-testaus historian rengas-/palautuslogiikalle ja tallennusvirheille. Hyöty on oikeiden tyyppien ja tuotantokoodin testaus. Riski: testattavuusmuutos voi muuttaa rakennetta; pidä tietueformaatti ja Arduino-esikäsittely erikseen varmennettuina.
3. Korjaa H3 ja H4 kohdennetuilla regressioilla. Hyväksymiskriteerit on kuvattu löydöksissä; ei tarvetta uusiin kirjastoihin tai formaattiin.
4. Selkeytä historian muotoilu, tyypit, lukkojen vastuut ja työntekijän tulostila; vasta tämän jälkeen mahdollinen `.cpp`-erottelu. Hyväksymiskriteeri: samat ulkoiset rajapinnat ja vanhan historian luettavuus, kohdennetut testit ja lopullisten lähteiden N16R8-käännös.
5. Siivoa reittikäsittely ja vanhentuneet kommentit tarpeen mukaan. Säilytä sama Web/Serial-validointi. UI:n laajentaminen, uusi framework, OTA ja osiojaon muuttaminen eivät kuulu tähän ehdotukseen.

## Mitä kannattaa säilyttää

- Webin ja Serialin yhteiset toiminnalliset rajapinnat vähentävät eriytyviä sääntöjä.
- Pumppukomentojen kertakäyttöiset lipukkeet, pysäytyksen tekemä mitätöinti ja automaattisen POST-uusinnan puuttuminen ovat hyödyllisiä.
- Anturien lukemisen erottaminen tilakyselyistä ja puuttuvan arvon erottaminen nollasta kannattaa säilyttää.
- Käyttöluvat oletuksena pois, kalibrointiparin yhtenäinen tallennus ja verkkoblobin validointi ovat tarkoituksenmukaisia.
- Historian rajattu muistibudjetti, version/CRC:n tarkistus ja käyttäjän hyväksymä pitkä puskurointi ovat järkeviä lähtökohtia; eivät vielä todista toteutuksen kaikkia virhepolkuja oikeiksi.
- Nykyinen USB:n application-only-raja ja osio-/boot-tarkistus kannattaa säilyttää. Osiojaon muuttaminen ei ole katselmoinnin siivoustoimi.
- Olemassa olevat host- ja selaintestit ovat hyödyllisiä nopeita regressiosuojia, kun niiden rajat kerrotaan avoimesti.

## Jatkaminen

Toimeksiannon mukainen vaiheiden välinen pysähdys: käyttäjä nostaa Astran päättelytason korkeaksi ja vahvistaa muutoksen. Sen jälkeen luetaan tämä raportti, tarkistetaan Git-tila ja jatketaan taulukon syvätarkastuksia tekemättä yleiskatsausta uudelleen. Korkea asetus ei valtuuta korjauksiin tai flashaamiseen.


## Keskeytyksestä jatkaminen – 1.11.2026

Käyttäjän ohje: työ voi keskeytyä internetin tai sähkön katketessa. Jatka viimeisestä tallennetusta ja varmennetusta kohdasta; älä aloita katselmointia uudelleen.

Viimeinen valmis vaihe: vaihe 1 kokonaan valmis. Kaikki 15 Node-testitiedostoa ja USB-paketin 15 tarkistusta läpäisivät. Raportti tallennettu projektin docs-kansioon. Tuotantokoodia ei muutettu. Vaihetta 2 ei ole aloitettu; odotetaan käyttäjän vahvistusta päättelyasetuksen nostamisesta ohjeen mukaisesti. Keskeytyksiin varautumista koskeva viesti ei itsessään ole tämä vahvistus.

Jatkajan työjärjestys:
1. Lue KOODIKATSELMOINNIN_OHJE.md ja tämä raportti.
2. Tarkista HEAD ja työpuun muutokset suhteessa raportin committiin 94b7d1cbc13c51d8a16a765d908751f5cad4d935. Raportti on uusi, vielä commitoimaton tiedosto; älä poista sitä.
3. Säilytä aiemmat tulokset. Jos lähteet eivät muuttuneet, älä toista läpäistyä lähtötason testikierrosta.
4. Käyttäjän vaiheenvaihtovahvistuksen jälkeen jatka vaiheen 2 taulukosta, ensin H1/H2:n virhepolut ja jaetun tilan omistajuus.
5. Päivitä tähän raporttiin jokaisen merkittävän tarkastuskokonaisuuden jälkeen valmistunut työ, näytön taso, testitulokset, avoimet asiat ja seuraava konkreettinen tehtävä. Merkitse käynnissä ollut testi keskeneräiseksi, kunnes sen lopputulos on saatu. Katkossa menetettyä tallentamatonta työtä ei oleteta tehdyksi.

Lisäaineisto tässä chatissa: C:\Users\nukes\Documents\Codex\2026-11-01\tarkista-koodi\work\review-probes.cjs sisältää H3/H4-toistot; work\review on muuttamattomista Git-seuratuista lähteistä tehty selaintestikopio. Varsinainen tarkastuskohde on edelleen D:\Projektit\Kastelujärjestelmä\irrigation. Raportin jakelukopio on chatin outputs\KOODIKATSELMOINTI.md.

# Vaihe 2 – syvätarkastuksen tulokset 1.11.2026

Käyttäjä vahvisti päättelyasetuksen nostamisen. HEAD on edelleen 94b7d1cbc13c51d8a16a765d908751f5cad4d935; ainoa työpuun lisäys on tämä raportti. Alla olevat johtopäätökset täydentävät ja korvaavat vaiheen 1 alustavat arviot. Tuotantokoodia ei muutettu.

## Varmennetut ja tarkentuneet löydökset

**H1, P1: puuttuva historian työntekijä lukitsee käynnistykset ylläpitopyynnön jälkeen.** Molemmat web_api.h:485–488:n haarat suoritettiin tuotannosta poimittuina JS-mockissa historyTaskHandle=null-tilassa. Molemmat asettivat ylläpitolipun ilman hylkäystä. setupHistoryn varausvirheen paluu (history_runtime.h:139) ja tehtävän luontivirhe (:157) johtavat tähän saavutettavaan tilanteeseen. controlAllPumps/controlPump/startWatering estävät käynnistyksen, eikä ilman työntekijää ole lipun kuittaajaa. Tämä on nyt osoitettu ohjelmalogiikan vika, ei vain epäily. Koe ei simuloi FreeRTOSia tai muistin loppumista fyysisesti. Pienin korjaus ja hyväksymiskriteerit H1:n yllä olevassa kuvauksessa.

**H2, P2: epäonnistunut tyhjennys kuitataan ilman virhettä.** Tuotannosta poimittu clear-haara ajettiin LittleFS.remove=false-mockilla: historyClear muuttui falseksi, historyFloor nousi 9:ään, historySaved 8:aan ja historyError pysyi falsena. Levylle jääneen kelvollisen tietueen boot-palautus seuraa setupHistoryn koodista. Poistovirheen käsittelemättä jääminen on osoitettu; oikean laitteen katkokoe jää avoimeksi.

**H6, P2: historyFloorin luku on suojaamaton.** history_runtime.h:40 lukee tavallista uint32_t-muuttujaa ennen historyMux-lukkoa. Työntekijä kirjoittaa samaa muuttujaa rivillä 109. Lukko vain kirjoittajalla ei suojaa lukijaa. Web-historian kysely samanaikaisen clearin kanssa muodostaa C++-datakilpailun; 32-bittisen konekäskyn mahdollinen atomisuus ei poista sitä. Lisäksi clear voi valmistua floor-tarkistuksen ja tietuekopion välissä, jolloin poistettu tietue voi näkyä vielä lukukutsussa. Pienin korjaus on floor-tarkistuksen ja tietuekopion yhteinen kriittinen osuus. Yhteensopivuusvaikutusta formaattiin ei ole. Varmennus: ajoitettu clear/get-interleaving sekä rinnakkaisuustesti tuotantokoodilla, ei pelkkä mock-lukko.

**H7, P2: write-tulos ei kata synkronoinnin virheitä.** history_runtime.h:121–123 merkitsee erän tallennetuksi write-pituuden ja rename-paluuarvon perusteella. Paikallisen ESP32-core 3.3.12:n libraries/FS/src/vfs_api.cpp:395–402 kutsuu fflush/fsync mutta ohittaa tulokset; close (:337–349) ohittaa fclose-tuloksen. Virhe voi siis jäädä sovellukselta havaitsematta, ja historySaved edetä ilman varmennettua pysyvyyttä. Tämä on kirjaston ja sovelluksen rajapinnasta osoitettu virheenhavaitsemisen aukko; ei väite siitä, että jokainen flush-virhe hukkaisi tietoa. Korjaus: käytä virheen välittävää synkronointipolkua/rajattua tallennusadapteria ja kuittaa erä vasta sen onnistuttua. Säilytä formaatti. Testaa erikseen write-, fflush/fsync-, close- ja rename-virheet sekä katko oikealla laitteella.

**H8, P2: rename-uusinta voi poistaa vanhan ehjän erän ennen uuden julkaisemista.** history_runtime.h:122 poistaa kohteen ensimmäisen rename-virheen jälkeen riippumatta virheen syystä. Jos toinen rename epäonnistuu tai virta katkeaa väliin, vanha tiedosto on jo menetetty ja uusi jää vh.tmp:ksi, jota setupHistory ei palauta. Laukaisuna esimerkiksi nimeämisen resurssi-/I/O-virhe. Tämä on perusteltu tallennuksen palautumisriski, ei laitteella toistettu katkovika. Korjaus: säilytä vanha erä uuden julkaisun varmistumiseen asti, määritä väliaikaistiedoston palautusprotokolla ja tarkista todellinen LittleFS:n korvaavan renamen sopimus ennen toteutusta. Varmennus: katko jokaisessa publish-vaiheessa; myös molempien rename-yritysten virhe. Mahdolliset uudet tiedostonimet/metatiedot on käsiteltävä päivityksen yhteensopivuudessa.

**H9, P2: avainkohtainen asetusten lukuvirhe voi muuttua oletusarvoksi ilman kastelulukkoa.** irrigation.ino:2102 eteenpäin lukitsee nimiavaruuden avausvirheessä, mutta onnistuneen avauksen jälkeen getInt/getULong/getBool-kutsujen virheitä ei erotella puuttuvasta avaimesta. Paikallisen Preferences.cpp:n getUInt:416–425 palauttaa oletusarvolla alustetun muuttujan nvs_get_u32-virheen jälkeen; getULong käyttää sitä. Esimerkiksi maxp-avaimen todellinen lukuvirhe voi palauttaa 80 s:n oletuksen, vaikka tallennettu raja oli lyhyempi, muiden käyttölupien latautuessa normaalisti. Näytön taso: lähdekoodista osoitettu virheiden erottelun puute; toteutuvan NVS-vian vaikutus testattava injektiolla. Korjaus: erottele NOT_FOUND/migraatio sallitusta oletuksesta ja varsinaiset lukuhäiriöt suorilla NVS-paluuarvoilla. Puuttuvien vanhojen avainten yhteensopivuus on säilytettävä. Testaa yksi viallinen avain muiden onnistuessa, puuttuva uusi avain sekä väärä tallennettu tyyppi.

H3 (kalibrointimuutoksen tiivistetörmäys) ja H4 (vanha historian lomakearvo) säilyvät vaiheessa 1 osoitetuiksi löydöksiksi.

## Rinnakkaisuus ja palautuminen: muut johtopäätökset

- historyRecords-varaus, capacity ja boot asetetaan ennen työntekijän käynnistämistä eikä niitä vapauteta ajossa. Niistä ei löytynyt use-after-free-polkua. Tietuekopio ja tuottajan ylikirjoitus käyttävät samaa historyMuxia; yksittäinen kopio ei repeä näiden kutsujen välillä. Koko erä ei kuitenkaan ole yhdellä lukolla suojattu snapshot.
- historyNext/Saved/Drops/Force/Clear/Format/Mounted/Error ovat atomisia. Tämä poistaa yksittäisten muuttujien datakilpailun, mutta ei tee usean muuttujan tilakuvasta tai lippuprotokollasta atomista.
- Työntekijä kuittaa historyForce=false tallennuskierroksen lopussa. Tämän aikana tullut uusi save-pyyntö tai tuottajan force-asetus voi hävitä; tallennus käsittelee alussa luetun next-rajan. Suositus: kuluta pyyntö ennen työtä tai käytä sukupolvilaskuria, ja arvioi jäljellä oleva puskurimäärä uudelleen. Vaikutus on pyydetyn uuden tallennuksen viive, ei itsessään osoitettu tietuekorruptio.
- historySettingsin worker-luku ja kirjoitus ovat saman lukon sisällä; muut asetusten lukijat ovat loopissa. Tästä ei löytynyt vastaavaa suojaamatonta rinnakkaiskirjoittajaa kuin historyFloorista.
- LittleFS.begin(true) tarkoittaa format-on-mount-failure. Paikallinen LittleFS.cpp:49–87 palauttaa jo liitetylle tiedostojärjestelmälle true ilman formatointia. Siten initialize-painiketta ei pidä korjata ehdottomaksi formatoinniksi tulkitsemalla muuttujan nimi vaatimukseksi: dokumentaatio sanoo ”voi formatoida”. Tämä epäily ei ole itsenäinen todettu vika.
- CRC:n läpäisevät täydet tietueet palautuvat; vajaa loppu ohitetaan. Raaka struct sisältää ABI/padding-riippuvuuden, eikä sizeof<=80 yksin lukitse levymuotoa. Nykyistä ABI:ta vaihtavaa korjausta ei pidä tehdä ilman täsmällistä serialisointia ja vanhojen tietueiden fixturetestiä.
- sequence on uint32, API-kursori enintään INT32_MAX. Erittäin pitkän käytön raja on todellinen mutta matalan käytännön prioriteetin jatkokehitys; wrap-rutiinia ei ole. Sen korjaamista ei pidä yhdistää huomaamatta ylläpitovirheiden korjaukseen.
- Tuntemattoman aiemman bootin UTC-aikaa ei arvata; retention sallii tiedon, jonka ikää ei tunneta. Tämä vastaa sovittua rajaa. Saman bootin ajattomien tietueiden arvioitu aika voi siirtyä uuden kellon mukana; jo tallennettu UTC ei muutu. Tulevaisuuteen jääviä eri bootin tietueita ei poisteta ennen kuin nykyhetki saavuttaa niiden ajan. Kellokorjausten käyttäjäkokemus tarvitsee rajatut aikajanatestit.
- Vuorokausiyhteenveto on käyntiajan jakso, ei kalenterivuorokausi. Sekunnin näytteistys ja lopun 10 s kvantisointi eivät todista yksittäisten lyhyiden käyntien täsmällistä kestoa. Dokumentoitu yhden loopin sisällä tapahtuvien muutosten katoaminen ei ole uusi löydös.

## Pysäytyspolkujen arvio

Pysäytyksen ohjelmallinen saavutettavuus ja enimmäisviive ovat eri asioita. controlAllPumps(false) sekä controlPump(id,false) eivät tarkista latausvirhettä tai historian ylläpitolippuja estävinä ehtoina. Serial off käsitellään ennen vahvistusodotusta. Käyttöluvan poisto kutsuu stopManualPumpia. checkPumpTime käyttää unsigned-erotusta ja säilyttää yhteisen jakson aikarajan; uudelleenkäynnistyskäsky ei nollaa käyvää ajastinta. ADC-virhe pysäyttää WATERINGin; MANUAL jatkaa tarkoituksellisesti aikarajalla. Nämä rajaukset kannattaa säilyttää.

Pysäytysviiveelle ei voida antaa hyväksyttyä ylärajaa:
- handleSerial:1497 tyhjentää vastaanottoa ilman kierrosbudjettia ja suorittaa kaikki kokonaiset komennot. Jatkuva tuottaja voi viivyttää updateSystemiä.
- checkPumpTime:1052 ja readSensorMoisture:627 tulostavat ennen fyysistä sammutusta. Hidas Serial voi siten siirtää GPIO:n vapautusta. Pienin parannus: lähtö pois ensin ja raportointi sen jälkeen; lisäksi rajattu Serial-työmäärä. Vaikutus lokin järjestykseen huomioitava.
- ADC:n 30 ms muunnosraja ei kata kaikkia Wire-kutsuja yhtenä yhteisenä määräaikana. Näytteiden välinen callback auttaa mutta ei keskeytä yhtä estävää kutsua.
- saveConfig tekee useita NVS-operaatioita loopissa. Myös verkon SDK-kutsut voivat kestää, vaikka oma Wi-Fi-tilakone ei käytä odotussilmukkaa.
- Historian flash-työ on erillisessä tehtävässä; se ei todista ettei flash/cache/PSRAM vaikuta loopiin. Watchdog-reset ei ole sama kuin ajallaan toteutuva pumppupysäytys eikä korvaa bootin fyysistä pois-tilaa.

Nämä ovat perusteltuja vasteaikariskejä. Käytännön vaikutuksen mittaus jää käyttöönottotestien lukuun 10. Ei väitettä mitatusta vaarallisesta viiveestä. Ohjelmistokorjausten hyväksymiskriteeri tarvitsee sovitun vasteajan ja kuormitus-/vikakokeet.

## Web, testit ja USB

HTTP käsittelee rajattua työpaikkaa, loop suorittaa komennot ja tuottaa vastauksen. WAITING/WORKING/CANCELLED/DONE-siirtymissä käytetään webMuxia. Timeout ei lupaa peruuttaa jo aloitettua muutosta; selain ilmoittaa epäselvästä tuloksesta eikä uusi POSTia automaattisesti. Katselmointi ei osoittanut erillistä vastauspuskurin ylikirjoitusvikaa: DONE säilyttää työpaikan varattuna lähetyksen ajan. Tämä ei korvaa todellista FreeRTOS/socket-kuormituskoetta.

JSONin juurivarauksen virhe tarkistetaan. Kaikkien lapsisolmujen luontivirheitä ei käsitellä yksittäin; niukka heap voi tuottaa osittaisen vastauksen ennen tulostusta. Tämä jää rajatuksi muistivikakokeeksi ja perustelluksi riskiksi, ei oletetuksi kaatumiseksi. Host/Origin/CSRF, litteä JSON, duplicate-key-tarkistus ja lipukkeiden mitätöinti kannattaa säilyttää.

USB-päivitys lukee varmuuskopion ennen kirjoitusta, tarkistaa osio/boot-sisällön ja kirjoittaa vain app0:n. Katkenneen app0-päivityksen automaattista rollbackia ei luvata; uusintalataus on dokumentoitu. Pakkaaja ei todista buildin vastaavan lähteitä, ja hashit tarkistavat eheyden eivät julkaisijan identiteettiä. Nämä ovat kuvattuja jakelurajoja, eivät peruste lisätä OTAa tai muuttaa osiotaulua.

Uusi koe: work/deep-probes.cjs, PASS (kaksi ylläpitoreittiä ilman työntekijää ja epäonnistuneen poiston kuittaus). Käyttää tuotannosta poimittuja haaroja ja mockeja; ei natiivi C++-/FreeRTOS-testi. Paikallisen LittleFS/FS/Preferences 3.3.12 -lähteen tarkistus tehtiin suoraan asennetusta kirjastosta. Vaiheen 1 läpäistyjä testejä ei uusittu muuttumattomille lähteille. Firmwarekäännöstä tai laitekokeita ei tehty.

## Lopullinen priorisointi ja jäljellä oleva todistusvelka

Korjausjärjestys: (1) H1 ja H6, (2) H2/H7/H8:n tallennusprotokolla ja H9:n NVS-lukuhäiriöiden erottelu, (3) pysäytyksen ennen-lokia-järjestys ja Serial-budjetti, (4) H3/H4, (5) muotoilu ja vastuiden selkeytys testien tuella. Jokainen toteutus erikseen varmennettavaksi; käyttäjän korjaustoimeksianto tarvitaan ennen tuotantokoodin muutoksia. Alkuperäiset löydöskohtaiset pienimmät korjaukset ja yhteensopivuusrajat säilyvät.

Lähdekatselmointi ja käytettävissä olleet rajatut host-kokeet ovat valmiit. Tämä ei ole laitteen turvallisuus- tai virheettömyyshyväksyntä. Natiivi C++-rinnakkaisuuskoe, tarkka binääriformaatin ABI-fixture, kaikki tallennusvaiheiden vikainjektiot, JSON-heap-vika sekä fyysiset sähkökatko-/pysäytysviivekokeet ovat edelleen tekemättä. Näitä ei merkitä suoritetuiksi lähdekoodin lukemisen perusteella.

## Uusin jatkamiskohta

Vaihe 2:n lähdekatselmointi ja yllä olevat rajatut toistot valmistuivat 1.11.2026. Käyttäjän vaiheenvaihtovahvistus on saatu; vanha ”odottaa tehojen nostoa” -merkintä kuvaa vain aiempaa tilannetta. Seuraava työ on käyttäjän valitsema korjauskokonaisuus tai yllä eriteltyjen lisäkokeiden valmistelu. Projektissa vain raportti lisätty; lähteitä, asetuksia tai laitetta ei muutettu. Säilytä work/deep-probes.cjs ja work/review-probes.cjs toistojen aineistona.

## Korjauserä 1 – käynnissä 1.11.2026
Käyttäjä valtuutti korjaukset. H1 ja H6 toteutettu: puuttuva työntekijä ja päällekkäinen ylläpito hylätään ennen lipun asettamista; historyFloor luetaan saman lukon alla kuin tietue kopioidaan. Uusi tests/history-maintenance-regression.cjs sekä history- ja web-api-regressiot läpäisivät. N16R8-käännös vielä kesken; älä merkitse hyväksytyksi ennen lopputulosta. Muut raportin löydökset ovat edelleen avoimia. Ei flashausta tai committia.

## Korjausten tilanne 2.11.2026
Erä 1 (H1/H6) läpäisi N16R8-käännöksen: 1 111 251 tavua, staattinen RAM 57 140 tavua. Erä 2: H3 korjattu tarkalla 35 kentän vertailulla (mukana calibrated-lippu), H4 korjattu lomakkeen laitearvon ja luonnoksen erottelulla. Uudet history-maintenance-regression-testit sekä laajennettu history-web-regression kolmessa näyttökoossa läpäisivät. Myös history-regression ja web-assets-regression läpäisivät. web_assets.h generoitu. Erän 2 lopullinen N16R8-käännös vielä käynnissä. H2/H7/H8/H9 ja pysäytysvasteen parannukset edelleen avoimia; ei laitekoetta, flashausta tai committia. Jatka ensin käännöksen tuloksen tarkistuksesta, älä toista valmiita kokeita ilman muutosta.

### Varmennettu jatkamiskohta 2.11.2026
Erän 2 lopullinen N16R8-käännös PASS: ohjelma 1 111 451 / 3 145 728 tavua (35 %), staattinen RAM 57 276 tavua. H1, H6, H3 ja H4 korjattu ja edellä kuvatut testit läpäisty. Työpuun muutokset ovat tallessa, eivät commitoituja. Seuraava kokonaisuus on H2/H7/H8:n tallennusvirheiden käsittely ja sen jälkeen H9. Nykyinen USB-jakelupaketti ei sisällä näitä muutoksia. Laitekoe ja flashaus tekemättä.

## Erä 3 – toteutettu, varmennus kesken 2.11.2026
H2: poistovirheiden tarkistus ja erillinen maintenance_error; epäonnistunut poisto ei siirrä RAM-rajaa. H7/H8: history_storage.h tarkistaa write/fflush/fsync/fclose/rename, eikä poista vanhaa kohdetta. NVS:n CheckedConfigReader erottaa NOT_FOUND-tilan muista lukuvirheistä (H9). Tallennuspyyntö kulutetaan exchange(false)-kutsulla ennen työtä. Serial-budjetti 64 tavua / enintään yksi komento kierroksessa; pysäytys ennen syyn lokia. Regressiot tähän asti PASS 210 host-tapausta ja kohdennetut historia/Web/anturitestit. Natiivi tests/native/storage.cpp ja N16R8-käännös käynnissä; älä merkitse niitä läpäisseiksi ilman tulosta. Seuraavaksi natiivikokeen tulos, koko regressiokierros, lopullisten lähteiden käännös, dokumentaatio ja diff-tarkistus. Lähdekoodin tietueformaatti säilyy. Ei flashausta tai committia.

## Korjausten lopputarkistus 2.11.2026

H1–H4 ja H6–H9 on korjattu. H5:n osalta historian työntekijän tallennuspolku on selkeytetty ja tuotannon tallennus- sekä NVS-lukukoodi erotettu suoraan käännettäviin testeihin; koko ohjelman laaja muotoiluremontti jää jatkokehitykseksi. Lisäksi tallennuspyynnön katoamisriski, rajoittamaton Serial-käsittely ja pysäytystä edeltävät syylokit on korjattu. Avaimet, tallennetut tyypit, historiatietueen rakenne ja osiotaulu säilyvät ennallaan; migraatiota ei tarvita.

Varmennus: kaikki 16 JavaScript-regressiotiedostoa läpäisivät, mukaan lukien 210 ohjauslogiikan host-tapausta ja selainkokeet eri näyttökoissa. Uusi natiivi C++17-testi läpäisi sekä suorana käännöksenä että tests/native-storage-regression.cjs-ajurilla (Zig 0.13.0). Se suorittaa tuotannon history_storage.h- ja config_reader.h-toteutuksia ja injektoi avaus-, kirjoitus-, flush-, sync-, close-, rename- ja poistovirheitä sekä NVS-lukuvirheitä. Mockit eivät ole todellinen flash tai FreeRTOS. USB-regressio: 15 tarkistusta PASS, ei laiteyhteyttä. git diff --check PASS (vain rivinvaihtojen normalisointivaroituksia).

ESP32-S3 N16R8 / Arduino-ESP32 3.3.12 -käännös PASS: ohjelma 1 111 779 / 3 145 728 tavua (35 %), staattinen RAM 57 276 / 327 680 tavua (17 %). Viimeinen inkrementaalinen käännös lopullisista lähteistä ja USB-paketin luonti ovat tämän merkinnän hetkellä käynnissä; niiden lopputulos kirjataan seuraavaan kohtaan.

Laitekokeet eivät kuulu suoritettuihin tarkistuksiin: sähkökatkot, todelliset flash/NVS-viat, rinnakkaisuus ja pysäytyksen enimmäisviive kuormitettuna jäävät KAYTTOONOTTOTESTIT.md:n mukaisiin kokeisiin. ABI-fixture, JSON-heap-vikainjektio, kellon poikkeustapaukset ja erittäin pitkän käytön sequence-ylivuoto jäävät raportin kuvaamaksi jatkokehitykseksi. Epäonnistunut historian tyhjennys voi poistaa osan levytiedostoista; virhe näkyy tilassa ja RAM-historia säilyy. Tätä toimintoa ei väitetä atomiseksi.

Katkosta jatkaminen: lähdekoodi ja testit ovat tallessa projektissa, muutokset eivät ole commitoituja. Varmistetut testit eivät tarvitse uusintaa ilman lähdemuutoksia. Tarkista viimeisen käännöksen ja uuden USB-paketin valmistuminen ennen luovutusta. Vanhojen tilannekirjausten avoimet korjauskohdat on korvattu tällä tilalla.

## Valmis luovutustila 2.11.2026

Valtuutettu ohjelmistokorjauskokonaisuus on valmis. Myös viimeinen lopullisista lähteistä tehty N16R8-käännös läpäisi samoilla kokoluvuilla (1 111 779 tavua ohjelmaa, 57 276 tavua staattista RAMia). Kaikki yllä luetellut testit läpäisty; avoinna ei ole käynnissä olevaa ohjelmistotestiä tai pakkausta.

Uusi jakelu: Versovahti-USB-94b7d1c-review-20261102-kehitys.zip. Paketti rakennettiin .build-code-review-käännöksestä, purettiin erilliseen .build-usb-review-20261102-check-kansioon ja tarkistettiin Paivita.ps1 -CheckOnly -komennolla: PASS, ei laiteyhteyttä. SOURCE-HASHES.json yksilöi lähteet, pohjacommitin ja käännösasetukset. Kehitysversio sisältää työpuun commitoimattomat korjaukset; sitä ei esitetä julkaistuna Git-versiona. Ei flashausta, committia tai pushia.

Katkoksen jälkeinen jatkamiskohta: korjauksia ei tarvitse aloittaa uudelleen. Tuotantolähteet ja testit ovat projektissa, raportin luovutuskopio ja USB-ZIP chatin outputs-kansiossa. Seuraava erillinen työ on raportissa rajattu laitevarmennus; nykyinen ohjelmistotyö on valmis. Aiemmat keskeneräisyysmerkinnät jäävät vain työvaiheiden historiaksi.

USB-ZIP SHA-256: 2bdba741d3169d9b0003aaa01e38757c7332455e47faf4e99c43ba0507a57625

## Käsikirjan päivitys 2.11.2026
Käsikirjan versio 7 valmis: historian ylläpito ja virhetilanteet, asetusluonnokset, NVS-lukuvirheen lukitus, Serial-budjetti ja aikarajat sekä API-tilat päivitetty. Seitsemän kuvaa säilyivät muuttumattomina; versio 6 säilytetty. Kaikki 41 sivua tarkistettu renderöityinä, sisällysluettelon sivutus säilyi. README-linkit päivitetty. Projektikopio docs/Versovahdin_kasikirja_7.docx ja luovutuskopio chatin outputs-kansiossa. Ei muutoksia firmwareen eikä tarvetta uuteen firmwarekäännökseen tämän dokumenttipäivityksen vuoksi.
