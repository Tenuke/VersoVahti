# Julkisen Versovahti-jakelurepon päivittäminen

Julkinen repo: **https://github.com/Tenuke/VersoVahti**.
Se sisältää erillisen lähdekoodiotoksen `irrigation/`-kansiossa, oman etusivun
ja Releases-lataukset. Kehitysrepon historiaa ei viedä sinne.

1. Tarkista Git-tila ja julkaistavat lähteet myös yksityisten tietojen varalta.
   Pakkaaja vie vain commitoidut tiedostot, mutta se ei ole salaisuuksien tunnistin.
2. Aja muutokseen soveltuvat testit ja `node tests/web-assets-regression.cjs`.
   Jos Web-resurssit eivät vastaa lähteitä, generoi `node tools/embed-web.cjs`.
3. Commitoi valmis kokonaisuus. Käännä nykyiset lähteet:
   `./tools/build-firmware.ps1` ja `./tools/build-android.ps1 -Offline -Lint`.
   Pakkaaja ei itse käännä eikä todista binäärien vastaavan committia.
4. Valmistele uudella yksilöivällä versionimellä, esimerkiksi:

```powershell
./tools/prepare-public-release.ps1 -Version '2026.12.03-preview.1'
```

Tulokset ovat oletuksena
`D:\Build\VersoVahti\irrigation\public-release-<versio>\`:
`repo/` sisältää julkisen Git-puun ja `assets/` julkaisun lataustiedostot.
Pakkaaja ei kirjoita olemassa olevan julkaisukansion päälle.
`JULKAISU.json` yksilöi kehitysprojektin lähdekoodicommitin ja binäärien tiivisteet.

5. Tarkista pakettien sisältö, Windows-päivityspaketin `-CheckOnly`, APK:n
   allekirjoitus, SHA-256-tiivisteet ja sisällytetyt ohjeet. Säilytä esptoolin lisenssi.
6. Lähetä julkiseen repoon tarkistettu `repo/`-puu omana committina ja luo
   tagiin sidottu julkaisu. Liitä kaikki `assets/`-tiedostot. Julkaisutiedoissa
   kerrotaan lähdecommit, testitulokset ja puuttuvat laitekokeet.
7. Käytä esijulkaisumerkintää, kun oikean ESP32:n ja fyysisen järjestelmän
   olennaiset kokeet puuttuvat. Merkintä ei anna lupaa laitekokeisiin tai flashaukseen.
8. Varmista GitHubista julkinen näkyvyys, päähaaran commit, liitteiden lataus
   ja tarkistussummat. Pelkkä onnistunut lähetyskomento ei ole koko varmennus.

Käsikirjan nykyinen julkaisu on versio 20. Jos sen sisältöä muutetaan,
noudata `docs/README.md`:n koostus- ja tarkistusohjetta. Pelkkä uudelleenjakelu
ei edellytä olemassa olevan tarkistetun PDF:n uudelleenkoostamista.

3.12.2026: julkaisun valmistelussa Web-resurssit generoitiin uudelleen
lähteiden LF-rivinvaihdoilla, koska edelliset pakatut resurssit sisälsivät
CRLF-rivinvaihdot. Sivujen toiminnallista lähdekoodia ei muutettu.
Laitekokeita ei tehty; ohjelmisto ja dokumentaatio voidaan julkaista
päähaarassa, kun fyysisen testauksen puuttuminen näkyy esijulkaisussa.
