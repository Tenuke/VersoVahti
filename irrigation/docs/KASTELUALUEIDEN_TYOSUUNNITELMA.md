# Laatikkokohtaisen kastelun työjärjestys

## Rajaus ja mallin vaihtokohta

Käyttäjä antoi 23.11.2026 luvan aloittaa kevyelle mallille sopivista töistä.
Tämä korvaa aiemman aloituksen odotusohjeen vain tämän vaiheistuksen osalta.
Pysähdytään ennen seuraavaa, enemmän päättelyä edellyttävää työvaihetta ja
ilmoitetaan käyttäjälle. Mallia tai päättelytasoa ei ole vaihdettu ohjelmallisesti.
Hyväksytyt toimintaperiaatteet ovat KEHITYSMUISTIO.md-tiedostossa.

## 1. Kevyt: eristetty kosteuslaskenta — valmis

- `zone_moisture.h`: yksi tai kaksi kalibroitua kosteusprosenttia; keskiarvo,
  kuivin kohta, märin kohta (molempien oltava kuivia) ja painotettu keskiarvo.
- Ensimmäisen anturin paino 0–100 %, toisen 100 % miinus ensimmäisen paino.
  50/50 vastaa tavallista keskiarvoa. Kokonaislukutulos katkaistaan alaspäin
  kuten nykyisessä yhteiskosteuden laskennassa.
- Virheellinen lukema, määrä, laskentatapa tai paino palauttaa -1. Myös
  nollapainoisen anturin lukeman pitää olla kelvollinen. Vain tuleva ohjauslogiikka
  saa hyväksytyn vikatoiminnon perusteella siirtyä yhden anturin käyttöön.
- Moduuli ei lue antureita, ohjaa pumppuja tai tallenna asetuksia. Nykyinen
  firmware ei vielä sisällytä tai kutsu moduulia. Vanhat laskentatunnukset säilyvät.
- `node tests/zone-moisture-regression.cjs`: tuotannon C++-funktion rungon
  aritmetiikka suoritetaan rajatulla JS-käännöksellä kuten nykyisessä host-testissä.
  Esimerkit, rajat, virheet, symmetria, painon vaikutussuunta ja tuloksen rajat
  katetaan kaikilla 0–100 % anturipareilla ja painoilla.
- Tämä ei ole valmis laatikkokastelu eikä korvaa natiivikokeita, firmwarekäännöstä
  tai laitekokeita. Julkaistuihin käyttöohjeisiin ei vielä lisätä toimimatonta valintaa.

## 2. Nosta päättelytasoa: vaikutuskartoitus ja aluemalli — valmis

Suositus: Sol vähintään keskitasoisella päättelyllä, turvallisuuteen ja
palautumistilanteisiin liittyvissä kohdissa korkealla. Yksi muutos kerrallaan.

- Kirjaa nykyisen logiikan yhteiset tilat ja niiden käyttäjät: firmware,
  mittaus ja anturisyöttö, hälytykset, historia, Web/Serial ja Android.
- Määritä 1–4 alueen RAM-malli, nimet, oletusjako ja yhteinen validointi.
  Oletus: pumppu i ja anturit 2*i sekä 2*i+1. Ei automaattisia käyttölupia.
- Estä päällekkäiset varaukset ja virheelliset asetukset. Säilytä nykyisen
  yhteistilan laskentatavat, käyttölupien säännöt ja käsikäytön turva-ajastin.
- Lisää kohdennetut testit ennen toiminnan kytkemistä nykyiseen silmukkaan.

Vaiheen 2 tulokset ja integraation ehdot: [vaikutuskartoitus](KASTELUALUEIDEN_VAIKUTUSKARTOITUS.md).
Uusi RAM-malli ja sen validointi on testattu erillään firmwaresta.
Käyttäjä ilmoitti valinneensa Sol Keskitason ennen vaiheen aloittamista.

## 3. Korkea päättely: asetusten yhteensopivuus ja palautus — toteutettu

- Suunnittele versiointi ja virrankatkon kestävät tallennusrajat ennen kirjoittamista.
  Vanhojen avainten ja arvojen merkitykset sekä historian binäärimuoto säilyvät.
- Vanhat asetukset avaavat yhteiskastelun. Ensimmäiset alueiden kosteusrajat
  ja jälkitauot kopioidaan nykyisistä asetuksista; myöhemmät arvot säilyvät.
- Käsittele NVS-luku-/kirjoitusvirheet, varmuuskopiointi, palautuspisteet,
  JSON-tuonti/vienti ja tuntemattomat versiot. Testaa virheet ja palautuminen.

Vaihe 3A valmis: erillinen versioitu CRC-tietue, NVS-sovitin ja 905 natiivia
virhetarkistusta alkuvaiheessa. Vaihe 3B on nyt integroitu käyttäjän nimenomaisen
hyväksynnän jälkeen: JSON-v2, palautusloki, käyttöönotto ja käynnistyslukot. Katso [tallennusmuoto ja jatkotyöt](KASTELUALUEIDEN_TALLENNUS.md).
Käyttäjä ilmoitti valinneensa Sol Korkean ennen tämän vaiheen aloittamista.

## 4. Korkea päättely: mittaukset ja aluekohtainen ohjaus — toteutettu, käyttöönotto lukittu

- Yhteiset lepomittaukset ja anturisyöttö; erilliset kuivuuden vahvistukset,
  kastelutilat, käyntiaikaleimat, kosteusrajat ja jälkitauot.
- Kaikki neljä pumppua voivat käydä rinnakkain. Uusi käynnistys ei pidennä
  muiden pumppujen turva-aikaa. Yhteinen enimmäiskäyntiajan arvo säilyy.
- Oletuksena anturivika estää/pysäyttää alueen automaattikastelun; erikseen
  valittu varatoiminta käyttää yhtä ehjää anturia. Ei kelvollista anturia -> esto.
  Yhteinen mittausvika estää kaikki siitä riippuvat alueet. Testaa toipuminen.
- Säilytä säiliövahti, fyysiset kytkimet, hälytykset, huoltolukitukset ja
  turva-ajan tarkistukset myös näytteiden välissä. Ei GPIO- tai napaisuusmuutoksia.

## 5. Korkea päättely: komennot ja hallitut siirtymät — toteutettu

- Laatikoiden käsiohjaus, vanhat kaikkien pumppujen komennot ja yhteinen validointi.
- Toimintatavan vaihdossa tarjotaan ”Pysäytä kastelu ja vaihda tila” / peruutus.
  Vahvistettu siirtymä pysäyttää ennen vaihtoa; automatiikka ei käynnisty välissä.
- Kasteluun vaikuttavien asetusten tallennus tarjoaa tarvittavan pysäytyksen.
  Nimen muutos sallitaan erikseen. Kohdeasetukset validoidaan ennen pysäytystä.
- Säilytä vahvistukset, autentikointi ja CSRF/Origin/Host-suojaukset.
  Vaihtaminen ei ohita turva-aikoja tai jälkitaukoja. Testaa myös toistetut pyynnöt.

## 6. Kevyt rajatuissa osissa: käyttöliittymät ja ohjeet — toteutettu

Aloitetaan vasta kun edeltävät rajapinnat on määritetty ja testattu.

- Web, ohjattu käyttöönotto ja Android: alueiden nimet, jaot, laskentatapa,
  painot, rajat, tauot, vikatoiminto, tilan syyt ja pysäytysvahvistukset.
- Näytä oikean laitteen tilasta myös varatoiminta ja mittausten ikä.
- Historiaan alueen tunnistettavuus vanhaa aineistoa rikkomatta.
- Käyttöohjekirja ja selainohje: erityisesti painotuksen käyttötarkoitus
  (esim. juuristo 70 %, reuna 30 %), rajoitukset ja kalibroinnin merkitys.
- Generoi web_assets.h komennolla `node tools/embed-web.cjs`.
  Kriittiset siirtymät ja koko käyttöliittymän integraatio katselmoidaan
  suuremmalla päättelypanoksella, vaikka yksittäiset tekstit ovat kevyttä työtä.

## 7. Korkea päättely: kokonaisuuden hyväksyntä — ohjelmallinen osa valmis

- Kohdennetut regressiot joka vaiheessa ja lopuksi koko vaikutusalue.
  Katselmoi vanhan toiminnan säilyminen, virheet, palautuminen ja rajapinnat.
- Natiivikokeet sopivalla C++-kääntäjällä sekä N16R8-firmwarekäännös
  projektin nykyisillä riippuvuuksilla. Ei muutoksia osiotauluun.
- Raportoi lähdekooditarkistus, host/natiivitestit, firmwarekäännös,
  ESP32-laitekokeet ja fyysiset pumppukokeet erikseen.
- Fyysiset kokeet suunnitellaan KAYTTOONOTTOTESTIT.md:n mukaisesti.
  Ohjelmallinen testitulos ei osoita oikeiden pumppujen toimivuutta.

## Vaiheen 1 varmennus

- PASS: 3 173 001 aritmetiikkatarkistusta tuotannon funktion JS-käännöksellä.
- PASS: nykyisen logiikan 210 host-tapausta, anturisyötön regressiot,
  28 mockattua fyysisten hallintakytkinten tarkistusta ja 13 Web-resurssin vastaavuus.
- PASS: erillisen laskentamoduulin objektikäännös ESP32-S3:lle paikallisella
  xtensa-esp32s3-elf-g++ 2511 -kääntäjällä, C++11 ja -Wall -Wextra -Werror.
  Tämä ei ole koko firmwaren käännös tai moduulin suoritus ESP32:lla.
- Natiivia C++-testisuoritusta ja koko ESP32-firmwarekäännöstä ei ole tehty.
- Ei flashausta, anturimittauksia tai pumppujen käynnistyksiä.

## Vaiheen 3B tilanne ennen hyväksyntää 23.11.2026 (historia)

Erillinen JSON-muunnin ja bootstrap on testattu (206 C++-tarkistusta).
Automaattinen hyväksyntätarkistus esti integroidun muutoksen laajan pysyvän
vaikutusalueen vuoksi. Sovellettava luonnos on
[KASTELUALUEIDEN_INTEGRAATIO_LUONNOS.patch](KASTELUALUEIDEN_INTEGRAATIO_LUONNOS.patch).
Soveltuvuus tarkistettu, ei sovellettu. Odottaa käyttäjän nimenomaista hyväksyntää.
Sen jälkeen: NVS-käyttöönoton sovitin, JSON-v2 ja v1-yhteensopivuus, palautuslokin
uudelleentoisto, tehdaspalautus ja käynnistyslukot integroitava ja testattava,
Web-resurssit generoitava ja koko firmware käännettävä. Vaihe 3 on yhä kesken.

Uuden testin ajo: aseta ZIG tai CXX (ja tarvittaessa CC) sekä CJSON_DIR, joka
osoittaa cJSON.c- ja cJSON.h-tiedostoihin. Paikallinen oletus on
.tools/cjson-1.7.19. Aja node tests/zone-json-regression.cjs.

## Integraation hyväksyntä ja toteutus 23.11.2026

Käyttäjä hyväksyi integraatioluonnoksen soveltamisen, regressiot ja firmwarekäännöksen.
Aiempi hyväksynnän odotus on päättynyt. Luonnos säilyy historiallisena aineistona,
eikä sitä tule soveltaa uudelleen. Lopullinen toteutus sisältää myös natiivisti
testattavan palautuslukijan ja vahvistetun palautuksen toipumisen vioittuneesta blobista.
Käyttäjän toimintaohjeet: selainohje ja WEB_API.md. Varsinaisen laatikkokastelun
käyttöliittymä ja painotuksen käyttöohjekirjaosuus tehdään myöhemmässä vaiheessa.

Vaihe 3 valmis ja varmennettu: 936 + 206 + 58 natiivia C++-tarkistusta,
211 nykylogiikan host-tapausta, 117 Web API -tarkistusta, 81 selaintarkistusta,
muut kohdennetut turva-/anturisyöttö-/historiaregressiot ja Web-resurssien vastaavuus.
N16R8-firmwarekäännös PASS: ohjelma 1 138 667 tavua, staattinen RAM 75 324 tavua.
Ei flashausta tai laitekokeita. Työjärjestyksen vaihe 4 on seuraava; varsinaista
laatikkokastelua ei vielä voi käyttää. Sol Korkea sopii seuraavaankin vaiheeseen.

## Käyttäjän tarkennus: vain JSON-v2, 23.11.2026

V1-varmuuskopioita tai palautuspisteitä ei käyttäjän mukaan ole, joten niiden
tuontituki poistetaan. Nykyinen suunnitelma ja toteutus hyväksyvät vain v2:n.
Aiemmat v1-yhteensopivuusmaininnat ovat historiaa. NVS-avainten lataus, historian
muoto ja alueiden tietueen oma versionumero eivät muutu tämän tarkennuksen vuoksi.

## Vaihe 4 valmis 23.11.2026

Aluetilakone ja ADC-/pumppusovitin on liitetty firmwareen. Toteutus, rajaukset
ja varmennus: [KASTELUALUEIDEN_OHJAUS.md](KASTELUALUEIDEN_OHJAUS.md).
53 puhtaan tilakoneen ja 94 todellisen firmwarepolun C++-tarkistusta PASS,
nykyiset kohdennetut regressiot PASS, koko N16R8-käännös PASS.
Käyttöönoton lukitus säilyy, kunnes vaiheiden 5–6 komennot, tilanvaihdot,
tilatiedot ja historia ovat valmiit. Sol Korkea sopii seuraavaan vaiheeseen.

## Vaihe 5 valmis 24.11.2026

Yhteinen asetusmuutoskoordinaattori, tuotannon NVS-/pumppusovitin ja Web-/
Serial-komennot on liitetty firmwareen. Pysäytysvahvistus, lähtötilan tarkistus,
käyttökanavan sidonta, kertakäyttöisyys sekä jälkitaukojen siirto on testattu.
Uusi alueen käsikäyttö toimii muiden alueiden rinnalla omalla aikabudjetilla.
Vanhat käsikomennot ja yhteinen MANUAL-jakso säilyvät.
Katso [komentojen toteutus ja varmennus](KASTELUALUEIDEN_KOMENNOT.md).

PASS: 73 + 62 + 116 + 111 + 83 ohjauksen ja komentojen natiivitarkistusta,
936 + 206 + 57 tallennuksen ja palautuksen tarkistusta sekä 215 host-tapausta,
122 Web-tarkistusta ja kohdennetut vanhan toiminnan regressiot.
N16R8-käännös PASS: ohjelma 1 150 503 tavua (36 %), staattinen RAM 76 476 (23 %).
31 firmwarelähdettä verrattiin hash-arvoilla käännettyyn lähdekoosteeseen.
Ei flashausta, laite- tai pumppukokeita. Kokeiden tuleva lista on
KAYTTOONOTTOTESTIT.md:ssä, eikä sitä ole merkitty suoritetuksi.

ZONE_CONTROL_IMPLEMENTED=false säilyy vaiheeseen 6: aluekohtaiset tilatiedot,
historian tapahtumasyyt, Web/Android/ohjattu käyttöönotto ja käyttöohje.
Seuraava rajattu työ on alueiden read-only-tilakuva ja sen testit, sitten
historian yhteensopiva esitys, ja vasta niiden jälkeen selainlomakkeet ja ohje.
Sol Korkea sopii tilanäytön ja historian yhdistämiseen. Rajatut tekstit ja
lomakkeiden viimeistely voidaan tehdä kevyemmällä tasolla.

## Vaiheet 6 ja 7 ohjelmiston osalta valmiit 24.11.2026

Alueiden tilatiedot, Web-lomake, ohjattu käyttöönotto, Androidin Web-sivujen
käyttö, historian lisätyypit/CSV ja käyttöohje on toteutettu. Käyttöönottolippu
on true; vanhan laitteen Shared-oletus ja erilliset käyttöluvat säilyvät.
Uusi käsikirja 19 PDF sisältää 63 sivua ja painotuksen käyttötarkoituksen.

Koko vaikutusalueen host-/natiivi-/selainregressiot, Android-käännös ja
lopullinen ESP32-S3 N16R8 -firmwarekäännös PASS. Ohjelma 1 167 435 tavua,
staattinen RAM 76 676 tavua. 34 firmwarelähteen hash-vertailu PASS.
Yksityiskohtaiset kokeet, korjaukset, binääritarkiste ja rajaukset:
[KASTELUALUEIDEN_HYVAKSYNTA.md](KASTELUALUEIDEN_HYVAKSYNTA.md).

Vaihe 7 ei tarkoita tehtyjä laitekokeita. Ei flashausta tai oikeita
anturi-/rele-/pumppukokeita. Ne sovitaan erikseen käyttöönottopöytäkirjan mukaan.
