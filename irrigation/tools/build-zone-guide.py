from project_paths import build_path
from pathlib import Path
import json, html, subprocess
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib.enums import TA_LEFT
from reportlab.lib import colors
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from pypdf import PdfReader, PdfWriter
ROOT=Path(__file__).resolve().parents[1]
D=ROOT/'docs'; QA=build_path('.build-zone-guide'); QA.mkdir(exist_ok=True)
chapters=[
('15.1 Valitse kastelutapa ja laatikot',[
('p','Versovahti voi kastella kaikki sallitut pumput yhteisen kosteusarvon perusteella tai ohjata 1–4 laatikkoa erikseen. Yhteiskastelu säilyy oletuksena. Laatikkotilassa jokaiselle käytössä olevalle laatikolle valitaan yksi pumppu ja yksi tai kaksi anturia. Kaikki neljä pumppua saavat käydä samanaikaisesti, mutta kukin laatikko aloittaa ja lopettaa omien ehtojensa mukaan.'),
('h','Ota laatikkokohtainen kastelu käyttöön'),
('p','1. Pidä pumppujen käyttöluvat pois päältä määritysten ajan. Avaa Asetukset ja kohta Kastelutapa ja laatikot. Sama lomake löytyy vapaaehtoisen käyttöönoton vaiheesta 3. Oppaan avaaminen ei keskeytä jo käytössä olevaa automatiikkaa.'),
('p','2. Valitse Laatikkokohtainen kastelu. Ota käyttöön haluamasi laatikot, nimeä ne ja tarkista pumppujen sekä anturien numerot. Oletusjako on alla. Pois käytöstä jääviä laatikoita ei tarvitse kytkeä.'),
('table',[['Laatikon tunnus','Pumppu','Anturit'],['0 eli Laatikko 1','0','0 ja 1'],['1 eli Laatikko 2','1','2 ja 3'],['2 eli Laatikko 3','2','4 ja 5'],['3 eli Laatikko 4','3','6 ja 7']]),
('p','3. Valitse Toiseksi anturiksi Ei toista anturia, jos käytät vain yhtä. Käytössä olevat laatikot eivät saa jakaa samaa pumppua tai anturia. Muuta usean laatikon jako samalla lomakkeella ja tallenna se yhdellä painikkeella.'),
('p','4. Tarkista laskentatapa, painot, kosteusrajat, jälkitauko ja anturivian toiminta. Tallenna alueasetukset. Jos muutos vaatii kastelun pysäytyksen, laite tarjoaa pysäytyksen hyväksymisen tai peruutuksen.'),
('p','5. Salli kytketyt anturit Anturit-sivulla ja pumput Asetukset-sivulla, kun olet valmis valvomaan toimintaa. Laatikon Käytössä-valinta ei muuta anturin tai pumpun erillistä käyttölupaa. Käyttölupa voi sallia automaattisen käynnistyksen.'),
('p','Nimi voi sisältää enintään 32 UTF-8-tavua. Ääkkönen vie tavallisesti kaksi tavua. Tila-, Anturit- ja Pumput-sivujen laatikkokorteista näet alueen oman tilanteen. Android-sovellus käyttää näitä samoja laitteen sivuja.')]),
('15.2 Valitse kosteuden laskentatapa',[
('p','Kosteusprosentti on oman anturin kalibroitu suhteellinen asteikko. Jokaisen laatikon käynnistysrajan pitää olla tavoitekosteutta pienempi. Sama laskentatapa ja samat painot koskevat sekä käynnistystä että tavoitteen saavuttamista. Yhdellä määritetyllä anturilla päätösarvo on aina sen arvo.'),
('table',[['Tapa','Kahden kelvollisen anturin päätösarvo'],['Keskiarvo','Anturien yhtä suuri merkitys. Esimerkiksi 30 % ja 60 % tuottavat 45 %.'],['Kuivin kohta','Pienempi arvo. Kuivin mitattu kohta voi aloittaa kastelun; tavoite saavutetaan vasta molempien ollessa vähintään tavoitteessa.'],['Märin kohta','Suurempi arvo. Molempien pitää alittaa käynnistysraja; jo yhden tavoitteen saavuttaminen lopettaa kastelun.'],['Painotettu keskiarvo','Ensimmäisen anturin paino 0–100 %, toisen 100 % miinus ensimmäisen paino. 50/50 vastaa tavallista keskiarvoa.']]),
('h','Mihin painotettu keskiarvo on tarkoitettu'),
('p','Kaksi anturia voi mitata saman laatikon eri kasvupaikkoja. Juuriston lähellä oleva anturi voi edustaa kasvin veden saatavuutta paremmin kuin laatikon reunassa oleva. Valitse silloin juuriston anturi ensimmäiseksi, aseta sen painoksi esimerkiksi 70 % ja anna reunan anturille 30 %. Molemmat havainnot vaikuttavat edelleen, mutta juuriston tilanne merkitsee enemmän.'),
('p','Esimerkki: ensimmäinen anturi näyttää 30 % ja toinen 60 %. Painoilla 70/30 päätösarvo on (30 × 70 + 60 × 30) / 100 = 39 %. Tavallinen keskiarvo on 45 %. Kun käynnistysraja on 40 %, painotettu arvo voi vahvistaa kastelutarpeen, vaikka tasapainoinen keskiarvo ei vielä alita rajaa.'),
('p','Painotus ei ole anturin tarkkuuskorjaus eikä korvaa kalibrointia. Jos anturin lukema on väärä, korjaa kalibrointi tai vaihda anturi. Valitse painot sijainnin ja kasvualustan todellisen käyttäytymisen perusteella. Älä muuta niitä vain saadaksesi halutun näköisen lukeman.'),
('p','Myös nollapainoisen anturin pitää normaalisti toimia. Paino 100/0 ei itsessään ohita anturivikaa. Jos haluat ohjata vain yhdellä anturilla, määritä laatikko yhden anturin laatikoksi tai valitse tietoisesti ehjän anturin varatoiminta.'),
('p','Laskennan kokonaislukutulos katkaistaan alaspäin. Eri kasvilajien laatikoille voi valita eri käynnistysrajat, tavoitteet ja tauot. Samat rajat ovat silti mahdollisia: nopeammin kuivuva laatikko pyytää kastelua useammin omien mittaustensa perusteella.')]),
('15.3 Anturiviat ja mittausten tulkinta',[
('p','Oletuksena anturivika estää kyseisen laatikon automaattikastelun ja pysäyttää sen automaattijakson. Muiden laatikoiden toiminta jatkuu, jos niiden anturit ja yhteiset laitteet toimivat. Käyttöluvan poistaminen anturilta estää sitä tarvitsevan laatikon automatiikan.'),
('h','Valinnainen yhden ehjän anturin varatoiminta'),
('p','Valinta Käytä yhtä ehjää anturia sallii kahden anturin laatikon ohjauksen yhdellä kelvollisella anturilla, jos toinen vikaantuu. Jäljelle jäävän anturin arvo saa tällöin 100 % merkityksen. Tallennettu laskentatapa ja painotus säilyvät myöhempää normaalia toimintaa varten.'),
('p','Varatoiminta voi sekä aloittaa että jatkaa automaattikastelua normaalien vahvistusten ja aikarajojen puitteissa. Se pienentää valvottua mittausaluetta. Jos molemmat anturit tai yhden anturin laatikon ainoa anturi ovat viallisia, kastelu estyy. ADS1115-moduulin tai yhteisen I2C-väylän vikaa ei voi kiertää tämän varatoiminnan avulla.'),
('p','Vikaantuneen anturin pitää tuottaa kolme peräkkäistä hyvää automaattimittausta vähintään sekunnin välein ennen paluuta normaaliin käyttöön. Hälytys ei poistu yhden satunnaisen hyvän lukeman perusteella. Näyttömittaus ei vahvista kuivuutta tai vian korjaantumista.'),
('h','Mitä laatikkokortti kertoo'),
('table',[['Tieto','Tulkinta'],['Tila ja syy','Esimerkiksi kuivuuden vahvistus, automaattikastelu, käsikastelu, jälkitauko tai käynnistyksen esto.'],['Päätöskosteus ja ikä','Viimeinen ohjauslogiikan päätösarvo. Vanhentunut arvo ei kelpaa uuden automaattisen käynnistyksen perusteeksi.'],['Varatoiminta','Kortti ilmoittaa, että vain yksi anturi ohjaa laatikkoa, ja kertoo käytössä olevan anturin tunnuksen.'],['Turva-aika ja jälkitauko','Oman laatikon jäljellä olevat ajat. Toisen laatikon käynnistys ei pidennä niitä.'],['Viimeisin pysäytys','Tämän käynnistyskerran syy ja siitä kulunut aika. Pysyvä tapahtuma löytyy historiasta.']]),
('p','Tila- ja API-kyselyt lukevat välimuistia eivätkä tee uusia ADC-mittauksia. Mittaa nyt pyytää näyttömittauksen; se ei voi yksin käynnistää automaattikastelua. Yhteyskatkossa sivun tiedot voivat olla vanhoja. Näytetty Päällä kertoo GPIO-ohjauksesta, ei veden virtauksesta tai pumpun todellisesta liikkeestä.')]),
('15.4 Ajat ja asetusten turvallinen vaihtaminen',[
('table',[['Asetus','Vaikutus'],['Yhteinen tarkistusväli','Levossa olevien laatikoiden yhteinen automaattimittausväli, 900–86400 s. Oletus 10800 s eli 3 h.'],['Laatikon kosteusrajat','Käynnistys vasta arvon alittaessa rajan kolmessa automaattikierroksessa. Lopetus päätösarvon saavuttaessa tavoitteen.'],['Laatikon jälkitauko','1–86400 s. Ensimmäiset arvot kopioidaan aiemmasta yhteiskastelun tauosta; myöhemmät laatikkoarvot säilyvät.'],['Pumpun enimmäiskäyntiaika','Yhteinen asetusarvo, 1–3600 s, mutta laatikkotilassa jokaisella käynnissä olevalla alueella on oma alkuhetki ja aikabudjetti.']]),
('p','Anturisyöttö ja lepomittausten ajastus säilyvät yhteisinä. Anturit saavat tasaantua noin sekunnin ennen mittausta; kuivuuden kolme vahvistusta otetaan sekunnin välein. Automaattikastelun aikana mitataan sekunnin välein. Laatikon oma jälkitauko estää vain sen uuden automaattisen aloituksen.'),
('h','Hyväksy tai peruuta pysäytys'),
('p','Asetukset-lomake näyttää laitteen tallennetun arvon erikseen omasta luonnoksesta. Tallenna alueasetukset lähettää koko jaon tarkistettavaksi. Virheellinen jako tai tavoitetta suurempi käynnistysraja hylätään ennen pysäytystä. Muualla muutettu asetus ei saa kadota huomaamatta: lataa tarvittaessa laitteen arvot ja tee muutos uudelleen.'),
('p','Jos vaikutusalueen pumppu käy, käyttöliittymä tarjoaa Pysäytä kastelu ja vaihda tila tai Pysäytä tarvittavat pumput ja tallenna. Peruuta jättää asetukset ja käynnin ennalleen. Vahvistus vanhenee 30 sekunnissa alkuperäisestä ehdotuksesta. Vanhentuneen tai yhteyskatkossa epäselväksi jääneen muutoksen jälkeen tarkista laitetila ja aloita uusi tallennus.'),
('p','Toimintatavan vaihto pysäyttää tarvittaessa kaikki pumput. Laatikkotilan toiminnallinen muutos pysäyttää vanhan ja uuden pumpun vaikutusalueella. Yhteistilassa vastaava muutos koskee koko ryhmää. Pelkkä nimen muutos sallitaan käynnin aikana. Automaattikäynnistystä ei tehdä pysäytyksen ja asetuksen käyttöönoton välissä.'),
('p','Siirtymä säilyttää jäljellä olevat tauot laatikon ja pumpun vaihdon yli. Tauon lyhentäminen ei poista jo siirrettyä vähimmäistaukoa. Yhteistilaan vaihdettaessa pisin siirretty tauko estää koko ryhmän automaattikäynnistyksen. Ajastimet ovat RAMissa ja nollautuvat uudelleenkäynnistyksessä kuten aiemmin.'),
('p','Yhteiskastelun vanhoja asetuksia voi katsoa ja muokata Näytä yhteiskastelun asetukset -painikkeella. Jos yhteistilaan on valittu karsittu keskiarvo, paluu siihen vaatii vähintään kolme sallittua anturia. Vaihda tarvittaessa yhteistilan laskentatavaksi Keskiarvo. Tämä ehto ei rajoita laatikkotilan omia yhden tai kahden anturin valintoja.'),
('p','Alueasetuksen epäselvä tallennusvirhe pysäyttää kastelun ja lukitsee uudet käynnistykset. Käynnistä laite uudelleen latauksen uusimiseksi tai käytä kelvollista varmuuskopiota. Kadonnutta vastausta ei tulkita onnistumiseksi eikä muutoskomentoa toisteta automaattisesti.')]),
('15.5 Käsikastelu historia ja varmuuskopio',[
('h','Uusi laatikon käsikäyttö'),
('p','Pumput-sivun laatikkokortin Käynnistä laatikko pyytää vahvistuksen ja käynnistää vain laatikon oman pumpun. Muut laatikot voivat jatkaa automatiikkaansa. Pysäytä laatikko lopettaa vain sen jakson. Uusittu käynnistys tai automatiikasta käsikäyttöön siirtyminen ei aloita jo käyvän pumpun turva-aikaa uudelleen.'),
('p','Käsikäyttö ei lopu tavoitekosteuteen tai anturivikaan. Säiliövahdin automatiikkaa estävä asetus ei estä käsikäyttöä. Pumpun käyttölupa, huoltolukitus, asetusten kelpoisuus ja enimmäiskäyntiaika pysyvät voimassa. Valvo käsikastelua. Paikallisen käsijakson pysäytyksestä alkaa laatikon tavallinen jälkitauko; käsikäyttö ei poista siirrettyä automaattikastelun vähimmäistaukoa.'),
('p','Vanhat Käynnistä kaikki- ja yksittäisten pumppujen käynnistyskomennot käyttävät yhteistä MANUAL-jaksoa ja yhteistä jäljellä olevaa aikaa. Pysäytä vanha yhteisjakso ennen uuden paikallisen käsikäytön aloittamista. Pysäytä kaikki toimii edelleen kaikkien pumppujen pysäytyksenä. Se ei poista käyttölupia, joten pitkä huoltotauko tehdään poistamalla pumppujen käyttöluvat.'),
('h','Historia kertoo myös yksittäisen laatikon pysäytyksen'),
('p','Historia-sivun käyrävalinnasta voi valita anturin, vanhan yhteiskosteuden tai laatikon. Laatikkokäyrä näyttää kirjattua päätöskosteutta sekä käynnistys- ja tavoiterajat. Viallinen päätöskosteus katkaisee käyrän. Tapahtumassa näkyvät laatikon tunnus, pumppu ja pysäytyssyy, vaikka muut pumput jatkaisivat.'),
('p','Nimen historialliseen tietueeseen tallennetaan enintään 24 UTF-8-tavun etuliite. Pidempi nimi merkitään kolmella pisteellä, ja alueen tunnus erottelee laatikot. Asetuksissa täydellinen 32 tavun nimi säilyy. Pumpun ja anturien jako kirjataan tapahtumahetken mukaisena; nykyistä jakoa ei sovelleta vanhaan historiaan.'),
('p','Laatikon minuuttinäytteiden säilytys noudattaa raakamittausten säilytysaikaa. Nykyiset anturien tuntiyhteenvedot ja pumppujen vuorokausiyhteenvedot säilyvät. Aluekohtaisia tuntikoosteita ei muodosteta. CSV säilyttää aiemmat 23 saraketta ja lisää aluekentät loppuun; alueiden tietuetyypeissä alkuperäisen arvotaulukon sisältö on tyyppikohtaista.'),
('h','Tallenna asetukset ennen kokeilua'),
('p','JSON-varmuuskopio ja laitteen palautuspiste sisältävät kastelutavan sekä kaikkien neljän laatikon asetukset. Tuettu JSON-versio on 2. Versiota 1 ei tuoda. Vanhojen NVS-asetusten lataus ja historian vanhat binääritietueet säilyvät yhteensopivina. Varmuuskopio ei sisällä käynnissä olevan kastelun tai jälkitauon RAM-ajastimia. Palautus tehdään vasta pumppujen pysäyttämisen jälkeen ja käynnistää laitteen uudelleen.')]),
('15.6 Serial komennot ja käyttöönoton tarkistus',[
('table',[['Komento','Tarkoitus'],['zones','Näytä laatikkoasetukset ja valittu kastelutapa.'],['zone mode shared | per_zone','Ehdota yhteiskastelua tai laatikkotilaa.'],['zone set <id> <key> <value>','Muuta yhtä kenttää ja tallenna vahvistettuna.'],['zone confirm <request>','Hyväksy tarjottu pysäytys ja asetusmuutos 30 s sisällä.'],['zone cancel','Peruuta odottava alueasetusmuutos.'],['zone on <id> / zone off <id>','Käynnistä tai pysäytä laatikon käsijakso.'],['off','Pysäytä kaikki pumput nykyisellä yhteisellä pysäytyskomennolla.']]),
('p','Laatikon id on 0–3. zone set -kentät ovat name, enabled (0/1), pump (0–3), sensor0 (0–7), sensor1 (-1 eli ei toista, tai 0–7), calculation (0 keskiarvo, 1 kuivin, 2 märin, 3 painotettu), weight (ensimmäisen paino 0–100), threshold, target, cooldown (sekuntia) ja failure (0 estä, 1 ehjä anturi). Esimerkki: zone set 0 weight 70.'),
('p','Serialin vahvistus ei kelpaa Webissä tai päinvastoin. Uusi muutos korvaa aiemman ehdotuksen. zones säilyttää odottavan aluevahvistuksen. Muut vanhat sarjakomennot voivat peruuttaa sen. Yksittäinen kenttämuutos ei salli hetkellistä päällekkäistä laitevarausta; poista laatikko ensin käytöstä tai muuta koko jako Web-lomakkeella.'),
('h','Tarkista toiminta ensin ilman käyttövalmiita pumppuja'),
('p','Varmista releiden ja anturien numerot, bootin ja pysäytyksen pois-tila, jokaisen alueen oma turva-aika, jälkitauko sekä kaikkien pumppujen pysäytys. Kokeile yhtä anturivikaa, molempien anturien vikaa ja moduulin irrotusta. Tarkista ehdotuksen peruutus, vanheneminen ja vahvistettu tilanvaihto.'),
('p','Tee vasta tämän jälkeen erikseen sovitut testit oikeilla pumpuilla ja vedellä. Ohjelmalliset regressiot tai onnistunut firmwarekäännös eivät osoita releiden, veden virtauksen tai anturien fyysistä toimintaa. Tarkka pöytäkirja on projektin KAYTTOONOTTOTESTIT.md-tiedostossa.'),
('p','Laatikkotoiminto ei muuta GPIO-varauksia, releiden napaisuutta, anturisyötön kytkentää tai osiotaulua. Säilytä perusosan laitteisto-ohjeet. Jos nykyinen relekortti tai pumpun ohjain poikkeaa dokumentoidusta, varmista fyysinen ratkaisu ennen käyttöä.'),
('h','Rajapinta kehittäjälle'),
('p','GET /api/zones näyttää asetukset ja tilat. POST /api/zones/prepare ja /commit valmistelevat ja vahvistavat muutoksen, /cancel peruuttaa sen. /ticket ja /manual käyttävät 5 sekunnin kertakäyttöistä pumppulipuketta. Kaikki reitit säilyttävät kirjautumisen sekä Host-, Origin- ja CSRF-tarkistukset. Tarkka skeema ja historian kentät ovat WEB_API.md- ja HISTORY.md-tiedostoissa.')])]
# Same source text for the standalone guide, browser help, and printable manual.
body=[]
for title,items in chapters:
    body.append('<section><h2>'+html.escape(title)+'</h2>')
    for kind,value in items:
        if kind=='table':
            body.append('<table>'+''.join('<tr>'+''.join('<'+('th' if row==0 else 'td')+'>'+html.escape(cell)+'</'+('th' if row==0 else 'td')+'>' for cell in cells)+'</tr>' for row,cells in enumerate(value))+'</table>')
        else:body.append('<'+('h3' if kind=='h' else 'p')+'>'+html.escape(value)+'</'+('h3' if kind=='h' else 'p')+'>')
    body.append('</section>')
fragment='\n'.join(body)
css='body{font:17px/1.6 system-ui,sans-serif;color:#18271f;max-width:1000px;margin:2rem auto;padding:0 1.2rem}h1,h2,h3{color:#000}table{border-collapse:collapse;width:100%;margin:1rem 0}td,th{border:1px solid #d9d9d9;padding:.65rem;text-align:left}th{background:#eef1f3}section{margin:2.5rem 0}@media print{section{break-before:page}body{font-size:11pt}}'
(D/'Laatikkokastelun_kayttoohje.html').write_text('<!doctype html><html lang="fi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Versovahdin laatikkokastelun käyttöohje</title><style>'+css+'</style><main><h1>Versovahdin laatikkokastelun käyttöohje</h1><p>Käsikirjan version 19 luku 15 · 24.11.2026. Tämä luku täydentää perusosan yhteiskastelun ohjeita. Lue se ennen laatikkokohtaiseen kasteluun siirtymistä.</p>'+fragment+'</main></html>',encoding='utf-8')
helpfile=ROOT/'web/help.html';original=helpfile.read_text(encoding='utf-8')
if '<!-- ZONE_GUIDE_START -->' in original:
    start=original.index('<!-- ZONE_GUIDE_START -->');end=original.index('<!-- ZONE_GUIDE_END -->')+len('<!-- ZONE_GUIDE_END -->');original=original[:start]+original[end:]
original=original.replace('<a href="#watering">','<a href="#boxes">Laatikkokastelu</a><a href="#watering">') if 'href="#boxes"' not in original else original
original=original.replace('<section id="watering">','<!-- ZONE_GUIDE_START --><section id="boxes"><h2>Laatikkokohtainen kastelu</h2>'+fragment+'</section><!-- ZONE_GUIDE_END --><section id="watering">')
original=original.replace('<h3>Automaattikastelu</h3>','<h3>Automaattinen yhteiskastelu</h3>').replace('<h3>Kastelu käsin</h3>','<h3>Vanhat pumppujen käsikomennot</h3>')
helpfile.write_text(original,encoding='utf-8')
pdfmetrics.registerFont(TTFont('Guide',r'C:\Windows\Fonts\arial.ttf'));pdfmetrics.registerFont(TTFont('GuideBold',r'C:\Windows\Fonts\arialbd.ttf'))
styles=getSampleStyleSheet();styles.add(ParagraphStyle(name='GuideBody',fontName='Guide',fontSize=10.5,leading=14.2,spaceAfter=8))
styles.add(ParagraphStyle(name='GuideTitle',fontName='GuideBold',fontSize=19,leading=23,spaceAfter=16,textColor=colors.black))
styles.add(ParagraphStyle(name='GuideSub',fontName='GuideBold',fontSize=11.5,leading=15,spaceBefore=8,spaceAfter=7,textColor=colors.black))
styles.add(ParagraphStyle(name='GuideCell',fontName='Guide',fontSize=9.3,leading=12))
styles.add(ParagraphStyle(name='GuideHeader',fontName='GuideBold',fontSize=9.3,leading=12,textColor=colors.white))
def footer(canvas,doc):
    canvas.setFont('Guide',8);canvas.setFillColor(colors.HexColor('#444444'));canvas.drawString(48,28,'Versovahdin käsikirja 19 · laatikkokastelu');canvas.drawRightString(547,28,str(57+doc.page))
story=[]
for n,(title,items) in enumerate(chapters):
    if n:story.append(PageBreak())
    story.append(Paragraph(html.escape(title),styles['GuideTitle']))
    for kind,value in items:
        if kind=='table':
            data=[[Paragraph(html.escape(cell),styles['GuideHeader' if row==0 else 'GuideCell']) for cell in cells] for row,cells in enumerate(value)]
            widths=[135,364] if len(value[0])==2 else [190,105,204]
            table=Table(data,colWidths=widths,repeatRows=1,hAlign='LEFT');table.setStyle(TableStyle([('GRID',(0,0),(-1,-1),.5,colors.HexColor('#D9D9D9')),('BACKGROUND',(0,0),(-1,0),colors.HexColor('#364152')),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,colors.HexColor('#F3F5F7')]),('VALIGN',(0,0),(-1,-1),'MIDDLE'),('LEFTPADDING',(0,0),(-1,-1),8),('RIGHTPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),7),('BOTTOMPADDING',(0,0),(-1,-1),7)]));story.extend([table,Spacer(1,9)])
        else:story.append(Paragraph(html.escape(value),styles['GuideSub' if kind=='h' else 'GuideBody']))
chapter=D/'Laatikkokastelun_kayttoohje.pdf';SimpleDocTemplate(str(chapter),pagesize=(595.28,841.89),leftMargin=48,rightMargin=48,topMargin=45,bottomMargin=46).build(story,onFirstPage=footer,onLaterPages=footer)
# Keep the historical, already rendered base pages unchanged; replace its cover.
cover=QA/'cover.pdf';coverstory=[Paragraph('Versovahdin käyttö ja tekninen käsikirja',styles['GuideTitle']),Paragraph('Versio 19 · 24.11.2026',styles['GuideSub']),Spacer(1,18)]
for text in ['Tämä käsikirja sisältää yhteiskastelun ja uuden laatikkokohtaisen kastelun käyttöohjeet sekä ESP32-S3 N16R8 -laitteiston teknisen perusosan. Laatikkoja voi olla 1–4, jokaisella oma pumppu ja yksi tai kaksi anturia.',
             'Luvut 1–14 ja liitteet säilyttävät version 18 perusohjeet. Niiden yhteistä kastelupäätöstä ja yhteistä käsijaksoa koskevat kuvaukset tarkoittavat Yhteiskastelu-tilaa ja vanhoja pumppukomentoja. Laatikkotilan oma päätöksenteko, alueiden käsikäyttö ja siirtymät on kuvattu uudessa luvussa 15.',
             'Uusi luku 15 alkaa PDF:n sivulta 58. Siinä ovat jaot, laskentatapojen valinta, painotetun keskiarvon käyttötarkoitus, anturiviat, pysäytysvahvistukset, historia ja alueiden Serial-komennot. Perusosan sisällysluettelon sivunumerot säilyvät ennallaan.',
             'Aloita ensikäyttöönotossa luvusta 2 ja tarkista laatikkotilan asetukset luvusta 15. Pidä pumppujen käyttöluvat pois päältä määritysten ja fyysisten tarkistusten ajan. Ohjelmapäivitys tai tilanvaihto ei korvaa kytkentöjen ja todellisen pumpun pysähtymisen tarkistamista.',
             'Näytetty pumpun tila kuvaa GPIO-ohjausta. Kosteusprosentti on kalibroitu suhteellinen asteikko. Ohjelmallinen turva-aika ei ole riippumaton suoja vesivahinkoa vastaan. Oikean laitteen kokeet kirjataan erikseen käyttöönoton testipöytäkirjaan.']:
    coverstory.append(Paragraph(html.escape(text),styles['GuideBody']))
SimpleDocTemplate(str(cover),pagesize=(595.28,841.89),leftMargin=48,rightMargin=48,topMargin=70,bottomMargin=50).build(coverstory)
base=PdfReader(D/'Versovahdin_kasikirja_18.pdf');new=PdfReader(chapter);writer=PdfWriter();writer.clone_document_from_reader(base);writer.remove_page(0);writer.insert_page(PdfReader(cover).pages[0],0)
for page in new.pages:writer.add_page(page)
writer.add_outline_item('15 Laatikkokohtainen kastelu',57)
writer.add_metadata({'/Title':'Versovahdin käyttö ja tekninen käsikirja 19','/Subject':'Yhteiskastelu ja laatikkokohtainen kastelu','/Author':'Versovahti'})
with (D/'Versovahdin_kasikirja_19.pdf').open('wb') as out:writer.write(out)
check=PdfReader(D/'Versovahdin_kasikirja_19.pdf');assert len(check.pages)==57+len(new.pages)
for i in range(1,57):assert check.pages[i].get_contents().get_data()==base.pages[i].get_contents().get_data()
print('PASS: manual',len(check.pages),'pages; added guide',len(new.pages),'pages; 56 base content pages preserved byte-for-byte')

