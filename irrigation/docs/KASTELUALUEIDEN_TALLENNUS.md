# Alueasetusten tallennus: vaiheet 3A–3B

Tallennus on liitetty firmwareen 23.11.2026. Vanhojen NVS-avainten merkitykset ja
historian binäärimuoto säilyvät. Varmuuskopioiden ja palautuspisteiden uusi vienti
on versiota 2, ja vain sitä hyväksytään palautuksessa. Laatikkokastelun ohjaus ei ole vielä käytössä.

## Tietue

zone_storage.h määrittää 200 tavun tietueen, jonka tavujärjestys ei riipu
C++-rakenteiden koosta, täytteistä tai enumien muistiesityksestä:

- 0–3: VHZC; 4: versio 1; 5: yhteistila 0 / laatikkotila 1;
  6: neljä tallennettua paikkaa; 7: varattu nollaksi.
- Neljä 47 tavun aluetietuetta alkaen kohdasta 8.
- Aluetietue: nimi 33 tavua; käyttövalinta; pumppu; anturimäärä; kaksi anturia;
  laskentatapa; ensimmäisen anturin paino; käynnistysraja; tavoite;
  jälkitauko 4 tavua little-endian; anturivian toimintatapa.
- Toisen anturin tyhjä paikka on 255 (RAMissa -1). Nimen lopun täyte on nollaa.
- 196–199: CRC-32/ISO-HDLC little-endian; kattaa ensimmäiset 196 tavua.
  Tarkistussumma havaitsee korruptiota, ei ole autentikointi tai suoja hyökkääjältä.
- Dekoodaus tarkistaa myös semanttisen validoinnin, UTF-8:n ja kanonisen esityksen.
  Tuntematon versio tai väärä koko hylätään. Virhe ei muuta RAM-kohdetta.

## Tallennus ja virheiden käsittely

zone_nvs.h käyttää omaa zonecfg-nimiavaruutta ja current-blobia. Koko
aluejoukko tallennetaan yhdellä nvs_set_blob-operaatiolla ja nvs_commit-kutsulla.
Onnistuminen edellyttää myös takaisinlukua ja tavujen vastaavuutta.
Tämä ei ole transaktio vanhojen asetusavainten tai palautuslokin kanssa.

loadZoneSettings erottaa Loaded-, Missing-, StorageError-, Invalid- ja
UnsupportedVersion-tulokset. Missing voi oikeuttaa alkuasetusten muodostamiseen
vain, kun asennus on lisäksi todettu vanhaksi. Aiemmin käyttöön otetun alueblobin
puuttuminen on virhe: integraatio tarvitsee pysyvän käyttöönoton merkinnän,
jotta katoamista ei sekoiteta vanhaan asennukseen. Muut virheet edellyttävät
kastelulukkoa; automaattinen tehdasasetuspalautus ei ole sallittu.
Puuttuva tietue ei tässä moduulissa vielä luo oletuksia eikä kirjoita mitään.

saveZoneSettings tarkistaa myös nykyisen tietueen ennen kirjoittamista.
Vioittunutta, lukukelvotonta tai uudemman version tietuetta ei ylikirjoiteta.
Epäonnistunut commit tai takaisinluku ei tarkoita, että muutos olisi peruuntunut:
myös uusi tietue on voinut päätyä muistiin. Kutsujan on pysyttävä turvallisessa
tilassa ja ladattava vahvistettu asetuskokonaisuus ennen kastelua.

NVS:n sisäisestä blob-päivityksestä vastaa ESP-IDF. Pohjana on
[Espressifin NVS-ohje](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/storage/nvs_flash.html).
Ohjelmallinen sovitintesti ei todista oikean flashin virrankatkokestävyyttä.

## Integraatio 23.11.2026

- Käynnistys käsittelee ensin nykyiset asetukset ja keskeneräisen palautuslokin,
  sitten alueiden latauksen ennen ADC- ja normaaliohjauksen aloitusta.
- zone_bootstrap.h käyttää pysyvää adopted-merkintää. Vanhassa asennuksessa
  muodostetaan yhteistilan oletusjako nykyisillä kosteusrajoilla ja jälkitauolla.
  Merkintä kirjoitetaan ja varmennetaan ennen blobia. Kesken jäänyt käyttöönotto
  voi lukita kastelun; se ei saa palata hiljaisesti yhteiskastelun oletuksiin.
- Blobin, version, UTF-8:n, käyttöönoton merkin tai tallennuksen virhe lukitsee
  kastelun. Käyntitiloja, ajastimia tai pumpun käyntiä ei palauteta.
- Tavallinen tallennus ei korvaa vioittunutta tai uudemman version tietuetta.
  Erikseen vahvistettu koko asetusten palautus tai factory+confirm saa korvata
  sen validoidulla kokonaisuudella. Tämä käyttää NVS-sovittimen reset-polun
  varmennettua blobin ja käyttöönottomerkinnän kirjoitusta.
- JSON-v2 sisältää zone_control-osion. Version 1 tuontitukea ei tarvita
  käyttäjän 23.11.2026 tekemän tarkennuksen mukaan, eikä sitä hyväksytä. Palautuspiste ei edelleenkään
  muuta verkko- tai kirjautumistunnuksia. Palautuslukija on config_restore_reader.h:ssa.
- Palautusloki poistetaan vasta kaikkien vanhojen asetusten ja alueasetusten
  onnistuneen kirjoituksen jälkeen. Virhe jättää lokin seuraavaan käynnistykseen.
- zone_runtime.h estää per_zone-tilan latauksen ja palautuksen toistaiseksi.
  Tämä välivaihe ei tarjoa laatikkokastelun asetuksia tai pumppuohjausta.
- HTTP-palautuksen ja vastauspuskurin raja on 12288 tavua, palautuksen suurin
  rakennesyvyys 5. Muut POST-komennot säilyvät 768 tavun rajassa ja litteinä.
  Selain hyväksyy vain v2-tiedostot. Vanha firmware voi hylätä uuden v2-tiedoston.

Seuraava työjärjestyksen vaihe on aluekohtainen mittaus- ja pumppuohjaus.
Fyysiset virrankatko-, flash- ja pumppukokeet ovat edelleen tekemättä.

## Testien ajaminen

node tests/zone-storage-regression.cjs käyttää oikeaa C++-codec- ja
NVS-sovitinkoodia simuloidun nvs.h-rajapinnan kanssa. Aseta ZIG tai CXX kuten
nykyisessä native-storage-testissä. Zig ladataan vain .tools-hakemistoon,
ei asenneta järjestelmään eikä lähetetä Gitiin. NVS-mock ei emuloi flashia.

Testit kattavat CRC-vertailuvektorin, kaikki yksittäiset tavukorruptiot ja
katkaistut pituudet, semanttiset virheet oikealla CRC:llä, UTF-8-virheet,
version hylkäyksen, muuttumattoman RAM-kohteen sekä open/query/read/set/commit-
ja takaisinlukuvirheet. Commit-virhettä testataan myös jo muuttuneella tallenteella.

## Varmennustulos 23.11.2026

- PASS: 936 natiivia C++-tarkistusta Zig 0.15.2:lla (mockattu NVS).
- PASS: ESP32-S3-objektikäännös C++11, -Wall -Wextra -Werror, mockatut
  NVS-deklaraatiot. Tämä ei ole SDK-linkitys tai koko firmwarekäännös.
- PASS: zone-settings (197), zone-moisture (3 173 001 aritmetiikkatarkistusta),
  refactor (211 host-tapausta), Web API (117) ja historian huoltoregressiot.
- Firmwareintegraatio on tehty; ei flashausta tai fyysisiä kokeita.

Uusi zone-restore-regression.cjs ajaa tuotannon varmuuskopiokirjoittajan, palautuslukijan
ja palautuslokin funktion oikealla cJSONilla: 57 C++-tarkistusta. Verkkoasetusten
validointi ja tallennusrajapinnat ovat tässä testissä sovittimia; niitä testataan
erikseen nykyisissä regressioissa. Selaimen v2-, version hylkäys- ja palautuspistetestit: 81 tarkistusta.

Lopullinen koko firmwarekäännös PASS: ESP32-S3 N16R8, esp32 3.3.12,
ADS1X15 0.6.2 ja Bounce2 2.71. Ohjelma 1 138 619 tavua (36 % / 3 MiB),
staattinen RAM 75 324 tavua (22 %). Lopulliset headerit ja irrigation.ino
verrattiin käännöksen puhtaaseen lähdekoosteeseen. Osiotaulua ei muutettu.
Aiempi objektikäännös oli vain välivarmennus; tämä tulos kattaa SDK-linkityksen.
