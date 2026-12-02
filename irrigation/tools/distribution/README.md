# Versovahti – kastelujärjestelmä

Versovahti on ESP32-S3-pohjainen paikallinen kastelujärjestelmä. Se ohjaa
enintään neljää pumppua ja lukee enintään kahdeksaa maankosteusanturia.
Käyttöliittymä toimii selaimessa; Android-sovellus on valinnainen.

## Lataa ohjelma ja käsikirja

[Avaa ladattavat tiedostot Releases-sivulta](https://github.com/Tenuke/VersoVahti/releases).
Valitse julkaisu ja avaa **Assets**. Ensimmäinen julkaisu on **testiversio**:
ohjelmat on käännetty tietokoneella, mutta ESP32:n ja fyysisen kastelulaitteiston
käyttöönottokokeet ovat vielä tekemättä. Julkaisun tiedoissa kerrotaan tarkat tarkistukset.

| Tiedosto | Käyttö |
| --- | --- |
| `Versovahti-ESP32-N16R8-ensiasennus-<versio>.zip` | Valmis ESP32-ohjelma, käynnistyslataaja, osiotaulu, Windowsin esptool ja ensiasennusohje. Vain N16R8-kortille. |
| `Versovahti-USB-paivitys-<versio>.zip` | Jo asennetun, nykyistä osiojakoa käyttävän laitteen päivitys. Pura koko ZIP ja aloita `LUE-ENSIN.md`-tiedostosta. |
| `Versovahti-Android-<versio>-debug.apk` | Asennettava, kehitysavaimella allekirjoitettu Android-sovellus. Android 13 tai uudempi. |
| `Versovahdin_kasikirja_20.pdf` | Käyttöohje ja tekninen käsikirja. |
| `Versovahti-lahdekoodi-<versio>.zip` | Julkaisua vastaava lähdekoodi kansiossa `irrigation/`, testit, Web-lähteet ja dokumentaatio. |
| `SHA256SUMS.txt` | Julkaisun ladattavien tiedostojen SHA-256-tarkistussummat. |

Lataa ensiasennuspaketti tyhjälle kortille ja USB-päivityspaketti jo käytössä
olevalle laitteelle. Ne eivät ole keskenään sama asia. Älä lataa irrallista
`firmware.bin`-tiedostoa arvaamaasi osoitteeseen. Irrota pumppujen syöttö
ennen USB:n kytkemistä ja pidä se irrotettuna käyttöönoton ensimmäisissä kokeissa.

## Lähdekoodit ja ohjeet

- [ESP32-, Web- ja Android-lähdekoodit sekä testit](irrigation/).
- [Lataa päähaaran koko sisältö ZIP-tiedostona](https://github.com/Tenuke/VersoVahti/archive/refs/heads/main.zip).
- [ESP32:n asennus vaiheittain](irrigation/ESP32_ASENNUS.md).
- [USB-päivitysohje](irrigation/USB_PAIVITYS.md).
- [Kirjastot, käytetyt versiot ja projektien pysyvät linkit](irrigation/KIRJASTOT.md).
- [Laitteisto ja osaluettelo](irrigation/LAITTEISTO.md).
- [GPIO-varaukset ja kytkennät](irrigation/HARDWARE_IO.md).
- [Käsikirja 20 PDF](irrigation/docs/Versovahdin_kasikirja_20.pdf).
- [Laitekokeet ja niiden tämänhetkinen tila](irrigation/KAYTTOONOTTOTESTIT.md).
- [Androidin lähdekoodi ja käännösohje](irrigation/android/README.md).

Pura lähdekoodipaketti kokonaan ja avaa Arduino IDE:llä
**`irrigation/irrigation.ino`**. Kansio sisältää myös tarvittavan `partitions.csv`:n.
Web-lähteet ovat `irrigation/web/`; firmware sisältää ne valmiiksi.
Kirjastoja ja SDK:ita ei kopioida lähdepuuhun: asenna KIRJASTOT.md:n versiot
niiden omista projektipalveluista tai työkalujen pakettihallinnasta.

## Android-APK:n asennus

1. Lataa APK puhelimeen ja avaa se Tiedostot-sovelluksesta tai selaimen latauksista.
2. Salli tarvittaessa asennus tästä lähteestä vain käyttämällesi sovellukselle.
3. Asenna. Jos sama sovellus samalla allekirjoituksella on jo asennettu,
   päivitä sen päälle. Jos allekirjoitus ei täsmää, älä poista vanhaa sovellusta
   ennen kuin olet selvittänyt tietojen säilyttämisen.
4. Yhdistä puhelin laitteen Wi-Fiin tai samaan kotiverkkoon ja anna laitteen
   osoite. Uuden laitteen oletustukiaseman osoite on `192.168.42.1`.

APK on tarkoituksella nimetty debug-versioksi; se ei ole Play-kaupan julkaisu.
Android 17:n lähiverkkoluvan laitetestit ovat vielä tekemättä.

## Julkaisujen sisältö

Tämä repo sisältää kehitysprojektista tehdyn julkisen lähdekoodiotoksen ilman
kehitysrepon Git-historiaa, paikallisia asetuksia, allekirjoitusavaimia tai
laitteen varmuuskopioita. `JULKAISU.json` yksilöi alkuperäisen lähdekoodicommitin.
Julkaisut eivät synkronoidu automaattisesti: kukin julkaisu sisältää erikseen
käännetyt tiedostot ja niiden tarkistussummat.

Laite toimii paikallisverkossa. Älä avaa sen HTTP-palvelua suoraan internetiin.
Käyttöönotossa vaihdetaan oletussalasanat ja kalibroidaan omat anturit.
