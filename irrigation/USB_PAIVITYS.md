# Versovahdin USB-päivitys Windowsissa

## Käyttäjälle: päivitys tikulta tai ladatusta kansiosta

Tämä on valmiiksi asennetun Versovahdin **ohjelmapäivitys**, ei tyhjän kortin
ensiasennus. Arduino IDEä tai Pythonin asennusta ei tarvita. Mukana on
Windowsin `esptool.exe`. PowerShell 5.1 kuuluu Windows 10/11:een.

Paketin sisältö:

```text
Paivita.cmd
Paivita.ps1
update.esp
LUE-ENSIN.md
HISTORY.md
KAYTTOONOTTOTESTIT.md
tools/
  Update.Common.ps1
  esptool.exe
  esptool-LICENSE.txt
```

1. Kopioi **kaikki** tiedostot ja tools-kansio USB-tikun juureen tai samaan
   kansioon tietokoneelle. Jos sait ZIP-tiedoston, pura se ensin kokonaan.
   `update.esp` on päivityspaketti; sen päätettä ei tarvitse muuttaa tai avata.
2. Paina Versovahdista **Pysäytä kaikki**. Irrota pumppujen sähkösyöttö
   päivityksen ajaksi ja pidä se irrotettuna myös virhetilanteessa.
   Laitteen USB-yhteys voi käynnistää laitteen uudelleen jo ennen päivitystä.
3. Kytke ESP32 tietokoneeseen **USB-datakaapelilla**. Pelkkä latauskaapeli
   ei toimi. Sulje Arduino IDE:n Serial Monitor ja muut sarjaporttia käyttävät
   ohjelmat. Käytä aluksi samaa kortin USB-liitintä kuin aiemmassa latauksessa.
4. Kaksoisnapsauta **Paivita.cmd**. Skripti etsii `update.esp`:n **omasta
   kansiostaan**, ei tietystä aseman kirjaimesta. Näin tikun kirjain saa vaihtua.
5. Tarkista näkyvä ohjelmaversio. Kirjoita **PAIVITA**, kun valmistelut on tehty.
   Tyhjä vastaus peruuttaa. Valitse laitteen portti kirjoittamalla esim. `COM4`.
   Porttia ei valita automaattisesti, koska tietokoneessa voi olla muita laitteita.
6. Odota rauhassa. Ensin kopioidaan koko 16 MiB flash tietokoneelle, mikä voi
   kestää useita minuutteja. Sitten tarkistetaan yhteensopivuus, kirjoitetaan
   ohjelma ja tarkistetaan kirjoitettu sisältö. Älä irrota kaapelia tai katkaise virtaa.
7. Hyväksy onnistumiseksi vain ilmoitus **PAIVITYS VALMIS ja flashin sisalto
   tarkistettu**. Ikkuna jää odottamaan näppäinpainallusta, jotta tuloksen ehtii lukea.
8. Avaa Versovahdin verkkosivu. Tarkista asetukset, pumppujen käyttöluvat ja
   vanhan historian näkyminen. Testaa yhden pumpun ohjaus syöttö irrotettuna.
   Palauta pumppujen syöttö vasta tämän jälkeen. Seuraa ensimmäinen kastelu.

Jos et tiedä porttia: suorita skripti kerran USB irrotettuna ja katso portit;
peruuta, kytke USB ja suorita uudelleen. Uusi portti on yleensä laitteen portti.
Jos porttia ei tule, tarkista datakaapeli ja kortin USB-liitäntä. Joidenkin
korttien USB–sarjamuunnin tarvitsee valmistajansa ajurin; ajuria ei asenneta
tässä paketissa automaattisesti. Älä valitse tuntematonta porttia kokeilemalla
kirjoitusta, vaikka sirutyypin tarkistus vähentää väärän laitteen riskiä.

Varmuuskopio ja loki tallentuvat **tietokoneelle**, eivät tikulle:
`%LOCALAPPDATA%\Versovahti\varmuuskopiot\<aika-tunniste>\`.
Polku näkyy päivitysikkunassa. Varmuuskopio sisältää myös verkkotunnuksia
ja kirjautumistietoja: säilytä se omana tietonasi, älä lähetä sitä julkisesti.
Jokainen yritys käyttää uutta kansiota. Tikku voi olla kirjoitussuojattu.

## Jos päivitys keskeytyy

- Pidä pumppujen syöttö irrotettuna. Ota talteen virheilmoitus ja lokin polku.
- Puuttuva/viallinen paketti, väärä siru, erilainen osiojako tai odottamaton
  käynnistysosion valinta pysäyttää päivityksen ennen ohjelman kirjoitusta.
  Skripti ei muuta osiojakoa niiden korjaamiseksi.
- Jos kaapeli irtosi **kirjoituksen aikana**, ohjelma voi jäädä keskeneräiseksi.
  Kytke kaapeli uudelleen ja yritä sama päivitys uudelleen. Tarvittaessa pidä
  kortin **BOOT** painettuna, paina **RESET/EN**, vapauta RESET ja sitten BOOT;
  käynnistä skripti. Kortin tarkka painikemenettely varmistetaan laitekokeessa.
- Älä valitse muuta osiota, tyhjennä flashia tai palauta koko varmuuskopiota
  arvaamalla. Palautusskriptiä ei vielä ole; palautus tehdään kehittäjän ohjeella.
- Jos Windows estää ladatun skriptin tai työkalun, älä poista suojausta koko
  koneelta. Tarkistetaan paketin alkuperä ja eston tarkka ilmoitus erikseen.

## Mitä päivitys tekee ja mitä se edellyttää?

`update.esp` on ZIP-muotoinen paketti omalla päätteellä. Sen manifestissa
ovat versio, kohde, kirjoitusraja ja SHA-256-tarkistussummat. Paketti puretaan
vain muistissa nimettyihin tiedostoihin; paketin omia polkuja tai ohjelmia
ei suoriteta. Lataustyökalu tulee jakelukansion tools-hakemistosta.
Tarkistussummat tunnistavat vioittumista, **eivät todista lähettäjän aitoutta**.
Käytä vain luotetusta lähteestä saamaasi koko päivityskansiota.

Päivitys hyväksyy vain ESP32-S3:n ja 16 MiB flashin. Varmuuskopiosta luettu
osiotaulu pitää olla tavulleen paketin osiotaulu ja käynnistysvalinnan pitää
vastata app0:aa. Nykyinen raja on 3 MiB ohjelmaa osoitteessa `0x10000`.
Skripti kirjoittaa vain tämän ohjelman ja sen vaatimat flash-sektorit.
Se ei kirjoita osiotaulua, käynnistyslataajaa, NVS-asetuksia tai historia-aluetta
eikä tee koko flashin tyhjennystä.

Asetus- ja historiatiedostojen säilyminen flashissa ei yksin takaa uuden
ohjelmaversion ymmärtävän niiden formaattia. Julkaisija varmistaa sen ennen
jakelua. Ensiasennus, osiojaon muutos, palautus ja formaattimuutokset tarvitsevat
omat ohjeensa. Kesken kirjoituksen katkennut USB-päivitys ei palaudu itsestään
vanhaan ohjelmaan; se voidaan joutua lataamaan uudelleen USB:n kautta.

Tämä ei lisää laitteeseen OTA-toimintoa. Paketin päivittäminen tikulla ei
itsessään päivitä laitetta: käyttäjä käynnistää skriptin tietokoneella.

## Kehittäjälle: uuden paketin tekeminen

Käännä ensin nykyinen lähdekoodi N16R8-asetuksilla [HISTORY.md](HISTORY.md):n
ohjeen mukaan. Pakkaaja ei käännä lähdekoodia eikä todista, että valittu
build-hakemisto vastaa uusinta lähdekoodia. Anna yksilöivä versio, esimerkiksi
Git-commit ja mahdollisen työversion tunniste. Älä jaa testiversiota vakaana.

Esimerkki projektin juuresta PowerShellissä (vaihda esptoolin asennuspolku):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build-usb-update.ps1 `
  -BuildPath D:/Build/VersoVahti/irrigation/.build-firmware `
  -EsptoolPath "$env:LOCALAPPDATA/Arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool.exe" `
  -Version "oma-version-tunniste" `
  -OutputPath D:/Build/VersoVahti/irrigation/.build-usb-update
```

Tuloksena on valmis kansio. Kopioi sen **sisältö** tikulle tai jaa koko kansio
ZIP-pakettina. Esptoolin mukana toimitetaan sen LICENSE. Kohdekansiota ei
ylikirjoiteta; valitse seuraavalle paketille uusi nimi.

Paketin ja lataustyökalun tarkistus ilman USB-yhteyttä:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File D:/Build/VersoVahti/irrigation/.build-usb-update/Paivita.ps1 -CheckOnly
```

Testit: `powershell -NoProfile -ExecutionPolicy Bypass -File tests/usb-update-regression.ps1`.
Ennen jakelua testaa oikealla kortilla: portin valinta, varmuuskopion syntyminen,
tavallinen päivitys, väärä osiojako, päivityksen uusinta kesken katkenneen
kirjoituksen jälkeen sekä asetusten/historian säilyminen ja pumpun ohjaus.
Tietokoneen paketti- ja rajatestit eivät korvaa näitä laitekokeita.

Tekninen lähde: [Espressif esptool: read-flash, write-flash ja flash-sektorit](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html).
