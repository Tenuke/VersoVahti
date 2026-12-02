# Kastelualueiden komennot ja hallitut siirtymät

Vaiheen 5 toteutuskuvaus, 24.11.2026. Myös vaiheet 6–7 ovat nyt ohjelmiston
osalta valmiit ja PerZone-käyttöönotto on avattu. Nykyinen varmennus ja rajaukset:
[KASTELUALUEIDEN_HYVAKSYNTA.md](KASTELUALUEIDEN_HYVAKSYNTA.md).

## Yhteinen käsittely

zone_changes.h valmistelee täsmällisen kohdeasetuksen sekä 200 tavun
vertailukuvan lähtöasetuksista. zone_commands_runtime.h toteuttaa pysäytyksen,
NVS-tallennuksen ja uuden asetuksen käyttöönoton samalla ohjaussilmukalla.
zone_serial.h ja zone_web.h kutsuvat tätä samaa logiikkaa. Webin HTTP-tehtävä
vastaanottaa pyynnön, mutta ei ohjaa pumppuja tai muuta alueiden globaaleja tiloja.

Valmistelu ei pysäytä, tallenna tai käynnistä. Kohde validoidaan kokonaan:
UTF-8-nimi, rajat, laskentatapa, painot, anturimäärä ja aktiivisten alueiden
yksikäsitteiset pumppu-/anturivaraukset. Pumppujen ja anturien nykyisiä
käyttölupia ei muuteta alueiden aktivoinnin sivuvaikutuksena.

Vahvistus on voimassa 30 s alkuperäisestä valmistelusta. Toteutus tarkistaa
lähtöasetukset, käyttökanavan, lukitukset ja tuoreen pumpputilan uudelleen.
Jos tarvittava pumppu on alkanut käydä valmistelun jälkeen, vahvistamaton
pysäytys hylätään. Asiakas voi tarjota silloin pysäytyksen ja lähettää saman
voimassa olevan vahvistuksen hyväksyttynä. Uusi valmistelu korvaa vanhan;
peruutettu, vanhentunut tai kulutettu vahvistus ei toimi uudelleen.

Serial tulostaa pysäytystarpeessa zone confirm -ehdotuksen ja zone cancel
-peruutuksen. Web palauttaa requires_stop-kentän ja odottaa stop-booleania.
Webissä tunniste on satunnainen 32 merkin arvo, ei Serialin juokseva numero.
Vahvistuksia ei voi käyttää ristiin käyttökanavien välillä. Tarkat reitit ja
Serial-kentät on kuvattu [HTTP API -ohjeessa](../WEB_API.md).

## Pysäytyksen rajaus ja tauot

Toimintatavan vaihtaminen vaikuttaa kaikkiin pumppuihin. PerZone-tilassa
alueen toiminnallinen muutos vaikuttaa vanhaan ja uuteen pumppuun; Shared-
tilassa toiminnallinen muutos vaikuttaa yhteiseen ryhmään. Nimen muutos ei
vaadi pysäytystä. Molemmissa asetuksissa pois käytöstä olevan luonnoksen
muutos ei pysäytä muita alueita.

Vahvistettu muutos pysäyttää vaikutusalueen ennen tallennusta. Automaattinen
kastelu ei voi käynnistyä pysäytyksen ja käyttöönoton välissä. Muiden alueiden
käyntien alkuajat ja jäljellä oleva turva-aika säilyvät. Sama asetus ei aiheuta
uutta tallennusta. Pysäytyksen epäonnistuminen tai epäselvä NVS-kirjoitusvirhe
pysäyttää kaiken kastelun ja lukitsee käynnistykset; RAM-asetuksia ei vaihdeta
puolittain. Uudelleenkäynnistys ja olemassa olevat varmennetut palautuspolut
ovat toipumiskeinoja. V1-JSON-palautusta ei tueta.

Jälkitauko säilytetään sekä pumpun että laatikon vaihdon yli. Juuri pysäytetyn
alueen kohdalla säilytetään vanhan ja uuden jälkitauon pidempi arvo. Kesken
olevan tauon lyhentäminen ei poista jäljellä olevaa vähimmäistaukoa; pidennys
lasketaan alkuperäisestä pysäytyshetkestä. Shared-tilaan siirtyessä pisin
siirretty tauko estää koko ryhmän automaattikäynnistyksen. Shared-tilan Web-
tilanäyttö käyttää myös tätä taukoa. Siirretty tauko on RAM-tietoa, kuten
nykyisetkin käynti- ja jälkitaukoajastimet, eikä säily sähkökatkossa.

## Uusi alueen käsikäyttö ja vanhat komennot

zone on / zone off sekä alueen Web-lipukekomennot ohjaavat yhtä aluetta.
Käynnistys edellyttää aluetilaa, käytössä olevaa aluetta, pumpun käyttölupaa
ja onnistuneesti ladattuja asetuksia. Huoltolukitukset ja enimmäiskäyntiaika
säilyvät. Toistettu käynnistys tai automatiikasta käsikäyttöön siirto ei pidennä
jo käyvän pumpun aikabudjettia. Muiden alueiden automatiikka voi jatkua.

Käsikäyttö ohittaa automaattisen tavoitekosteuden, anturiviat ja säiliövahdin
automaattisen eston kuten vanha käsikäyttö. Ohitus ei poista siirrettyä
automaattikastelun vähimmäistaukoa. Paikallisen käsijakson pysäytyksestä alkaa
alueen tavallinen jälkitauko. Off on sallittu myös käynnistyksen estävän
asetusten latausvirheen aikana, kun alueen määritys on kelvollinen.

Vanhat on/off- ja pumppukohtaiset on/off-komennot säilyttävät yhteisen
MANUAL-jakson ja ajastimen. Uutta paikallista käynnistystä ei voi sekoittaa
käynnissä olevaan vanhaan yhteiseen MANUAL-jaksoon; vanha jakso pysäytetään
ensin. Yleinen off säilyy kaikkien pumppujen pysäytyksenä.

Web-aluekomento tarvitsee kertakäyttöisen 5 s lipukkeen, joka sitoo alueen ja
suunnan. Lopullinen komento sisältää vain lipukkeen. Asetusten toiminnallinen
muutos, pysäytys ja kirjautumistunnusten vaihto mitätöivät myös nämä lipukkeet,
jotta viivästynyt käynnistyspyyntö ei ohita pysäytystä. Käyttöluvat ja ajastin
tarkistetaan myös lopullisessa komennossa. Nykyiset Host/Basic Auth/Origin/
CSRF-tarkistukset, istuntoversio ja ohjausjonon tuoreusraja säilyvät.

## Varmennus

- 73 aluetilakoneen ja 62 muutoskoordinaattorin natiivia C++-tarkistusta.
- 116 todellisen firmwarepolun natiivitarkistusta simuloiduilla GPIO/ADC/NVS:llä.
- 111 Web-aluekomentojen tarkistusta oikealla cJSONilla ja tuotannon funktioilla.
- 83 Serial-käsittelijän tarkistusta rajatulla Arduino String -testisovittimella.
- 936 tallennuksen, 206 JSON/bootstrapin ja 57 palautuksen C++-tarkistusta.
- 215 vanhan logiikan host-tapausta, 122 Web-suojaus/API-tarkistusta sekä
  anturisyötön, säiliövahdin, kytkinten, hälytysten, huollon ja tilatietojen
  kohdennetut regressiot. Web-resurssien vastaavuus ja osiojako tarkistettu.

Nämä ovat ohjelmatestejä. Laitekokeita, flashausta ja pumppukokeita ei tehty.
Koko ESP32-S3 N16R8 -firmwarekäännös PASS (esp32 3.3.12, ADS1X15 0.6.2,
Bounce2 2.71): ohjelma 1 150 503 tavua (36 %), staattinen RAM 76 476 (23 %).
Kaikki 31 root-headeria/sketchiä/osiotaulua verrattiin hash-arvoilla
käännettyyn lähdekoosteeseen. Osiotaulua tai laitteiston määrityksiä ei muutettu.
