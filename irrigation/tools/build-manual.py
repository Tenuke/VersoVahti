"""Rebuild the integrated PDF manual from the retained Word base and zone guide.
Uses the bundled Python runtime, python-docx, reportlab and pypdf. No firmware edits.
"""
from project_paths import build_path
from pathlib import Path
from io import BytesIO
import ast
import hashlib
import html
import json
import re
from docx import Document
from docx.oxml.ns import qn
from docx.text.paragraph import Paragraph as WordParagraph
from docx.table import Table as WordTable
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, PageBreak, Image, LongTable, TableStyle, KeepTogether
from reportlab.platypus.tableofcontents import TableOfContents
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib import colors
from pypdf import PdfReader

ROOT=Path(__file__).resolve().parents[1]
DOCS=ROOT/'docs'
QA=build_path('.build-manual-v20')
QA.mkdir(exist_ok=True)
SOURCE=DOCS/'Versovahdin_kasikirja_18.docx'
DEST=DOCS/'Versovahdin_kasikirja_20.pdf'
PAGE_W,PAGE_H=595.2756,841.8898
MARGIN=46.5
WIDTH=PAGE_W-2*MARGIN
WORD=Document(SOURCE)
FONTROOT=Path('C:/Windows/Fonts')
for name,file in [('Book','arial.ttf'),('BookBold','arialbd.ttf'),('BookItalic','ariali.ttf'),('BookBoldItalic','arialbi.ttf'),('BookMono','consola.ttf')]:
    pdfmetrics.registerFont(TTFont(name,str(FONTROOT/file)))
pdfmetrics.registerFontFamily('Book',normal='Book',bold='BookBold',italic='BookItalic',boldItalic='BookBoldItalic')

# Inline formatting is retained, with new publication typography and page flow.
def rich(element):
    pieces=[]
    for child in element:
        tag=child.tag.rsplit('}',1)[-1]
        if tag=='r':
            text=rich(child)
            props=child.find(qn('w:rPr'))
            if props is not None:
                b=props.find(qn('w:b'));i=props.find(qn('w:i'))
                if b is not None and b.get(qn('w:val'),'1') not in ('0','false'):text='<b>'+text+'</b>'
                if i is not None and i.get(qn('w:val'),'1') not in ('0','false'):text='<i>'+text+'</i>'
                rf=props.find(qn('w:rFonts'))
                if rf is not None and rf.get(qn('w:ascii'),'').lower() in ('consolas','courier new'):text='<font name="BookMono">'+text+'</font>'
            pieces.append(text)
        elif tag=='t':pieces.append(html.escape(child.text or ''))
        elif tag=='tab':pieces.append(' &#160; ')
        elif tag=='br':pieces.append('\f' if child.get(qn('w:type'))=='page' else '<br/>')
        elif tag in ('hyperlink','smartTag','ins','sdtContent'):pieces.append(rich(child))
        elif tag=='noBreakHyphen':pieces.append('-')
    return ''.join(pieces)

def paragraph(text,style='Normal',source=None,markup=None,break_before=False):
    return {'kind':'p','text':text,'style':style,'source':source,'markup':markup if markup is not None else html.escape(text).replace('\n','<br/>'),'break':break_before}

def make_table(rows,widths=None,source=None):
    return {'kind':'table','rows':rows,'widths':widths,'source':source}

nodes=[]
image_hashes=[]
for index,element in enumerate(WORD.element.body):
    if element.tag==qn('w:p'):
        p=WordParagraph(element,WORD)
        text=p.text
        if text or element.xpath('.//w:br'):
            markup=rich(element)
            chunks=markup.split('\f')
            for n,chunk in enumerate(chunks):
                if n:nodes.append({'kind':'break','source':index})
                if chunk.strip():nodes.append(paragraph(text if len(chunks)==1 else re.sub('<[^>]+>','',chunk),p.style.name,index,chunk,bool(p.paragraph_format.page_break_before) if n==0 else False))
        for item in element.iter():
            if item.tag.rsplit('}',1)[-1]!='blip':continue
            embed=item.get(qn('r:embed'))
            if not embed:continue
            data=WORD.part.related_parts[embed].blob
            ext=element.find('.//{http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing}extent')
            if ext is None:raise RuntimeError('Image size missing')
            image_hashes.append(hashlib.sha256(data).hexdigest())
            nodes.append({'kind':'image','data':data,'width':int(ext.get('cx'))/12700,'height':int(ext.get('cy'))/12700,'source':index})
    elif element.tag==qn('w:tbl'):
        t=WordTable(element,WORD)
        # No vertically merged data is discarded. Repeated horizontal cells become spans.
        rows=[];spans=[]
        for r,row in enumerate(t.rows):
            values=[];previous=None;start=0
            for c,cell in enumerate(row.cells):
                if cell._tc is previous:
                    values.append('')
                    if spans and spans[-1][0]==(start,r):spans[-1]=((start,r),(c,r))
                    else:spans.append(((start,r),(c,r)))
                else:values.append(cell.text);previous=cell._tc;start=c
            rows.append(values)
        widths=[col.width or 1 for col in t.columns]
        node=make_table(rows,widths,index);node['spans']=spans;nodes.append(node)
    elif element.tag==qn('w:sdt'):
        nodes.append({'kind':'toc','source':index})

original_ids={n['source'] for n in nodes if n.get('source') is not None}

# Change existing prose/table references once, before any newly numbered text is added.
renumber={'6.2':'6.3','6.3':'6.4','6.4':'6.5','6.5':'6.6','6.6':'6.7','7.3':'7.4','7.4':'7.5','11.3':'11.4','11.4':'11.5'}
def references(text):
    pattern=r'((?:lu(?:ku|vun|vut|vussa|vuissa|kuun|vusta)|ko(?:hta|hdassa)|Katso)\s+)(\d+\.\d+)((?:\s*(?:[–-]|ja)\s*\d+\.\d+)*)'
    return re.sub(pattern,lambda m:m[1]+re.sub(r'\d+\.\d+',lambda number:renumber.get(number[0],number[0]),m[2]+m[3]),text)
for node in nodes:
    if node['kind']=='p':
        updated=references(node['text'])
        if updated!=node['text']:node.update(text=updated,markup=html.escape(updated).replace('\n','<br/>'))
    elif node['kind']=='table':
        node['rows']=[[references(cell) for cell in row] for row in node['rows']]


# Read the already approved guide data without executing its publication script.
guide_tree=ast.parse((ROOT/'tools/build-zone-guide.py').read_text(encoding='utf-8-sig'))
chapters=next(ast.literal_eval(n.value) for n in guide_tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='chapters' for t in n.targets))

def guide(items):
    result=[]
    for kind,value in items:
        if kind=='table':result.append(make_table(value))
        else:result.append(paragraph(value,'Heading 3' if kind=='h' else 'Normal'))
    return result

def pos(title):
    found=[i for i,n in enumerate(nodes) if n.get('text')==title]
    if len(found)!=1:raise RuntimeError('Missing/ambiguous anchor: '+title)
    return found[0]

def before(title,extra):nodes[pos(title):pos(title)]=extra

def replace_text(old,new):
    matches=[n for n in nodes if n.get('text','').startswith(old)]
    if len(matches)!=1:raise RuntimeError('Missing/ambiguous replacement: '+old)
    n=matches[0];n['text']=new;n['markup']=html.escape(new).replace('\n','<br/>')

# Put each topic where a reader looks for it; keep established main chapter numbers.
replace_text('1.1 Yhteinen kastelupäätös','1.1 Yhteis- ja laatikkokohtainen kastelu')
replace_text('Kaikkien käytössä olevien anturien omilla kalibroinneilla',
 'Yhteiskastelussa sallittujen anturien kalibroiduista prosenteista muodostetaan yksi yhteiskosteus. Kolme peräkkäistä kuivaa automaattimittausta käynnistää kaikki käyttöluvan saaneet pumput. Tässä toimintatavassa antureita ei kohdisteta omiin pumppuihin.')
before('1.2 Mitä laite ei mittaa',[
 paragraph(chapters[0][1][0][1]),
 paragraph('Laatikkokastelussa anturin kalibroitu prosentti → laatikon valitsema laskenta → laatikon kuivuusvahvistus → oma pumppu. Jaot tehdään luvussa 2.4, laskentatavat valitaan luvussa 5.2 ja asetusten vaihto kuvataan luvussa 6.2.')])
replace_text('Anturin analogiasignaali → ADS1115','Yhteiskastelun mittausketju:\nAnturin analogiasignaali → ADS1115 → 5 RAW-näytteen keskiarvo\n→ anturin DRY/WET-muunnos → 0–100 %\n→ yhteiskosteus → kuivuuden vahvistus → pumppujen GPIO-ohjaus')
replace_text('7. Aseta pumpun enimmäiskäyntiaika, kastelurajat ja jälkitauko.',
 '7. Valitse yhteis- tai laatikkokastelu ja määritä tarvittaessa laatikoiden jaot luvun 2.4 mukaan. Aseta pumpun enimmäiskäyntiaika, oikean kastelutavan kosteusrajat ja jälkitauko. Salli lopuksi tarvittavat pumput. Seuraa ensimmäinen kastelu ja varmista veden päätyminen oikeaan kohteeseen.')
setup_items=chapters[0][1][1:]
check_at=next(i for i,(k,v) in enumerate(chapters[5][1]) if k=='h' and v.startswith('Tarkista toiminta'))
api_at=next(i for i,(k,v) in enumerate(chapters[5][1]) if k=='h' and v=='Rajapinta kehittäjälle')
checks=chapters[5][1][check_at:api_at]
before('3 Päivittäinen käyttö',[paragraph('2.4 Kastelutavan valinta ja laatikoiden määritys','Heading 2')]+guide(setup_items)+guide(checks))

fault_items=chapters[2][1]
card_at=next(i for i,(k,v) in enumerate(fault_items) if k=='h' and v=='Mitä laatikkokortti kertoo')
replace_text('3.1 Tilan lukeminen','3.1 Tilan ja laatikkokorttien lukeminen')
before('3.2 Käynnistä ja pysäytä käsin',guide(fault_items[card_at:]))
manual_items=chapters[4][1]
history_at=next(i for i,(k,v) in enumerate(manual_items) if k=='h' and v.startswith('Historia kertoo'))
backup_at=next(i for i,(k,v) in enumerate(manual_items) if k=='h' and v.startswith('Tallenna asetukset'))
before(next(n['text'] for n in nodes if n.get('text','').startswith('Pumput-sivun Käynnistä valitsee')),guide(manual_items[:history_at])+[paragraph('Vanhat yhteisen käsijakson pumppukomennot','Heading 3')])
replace_text('off <id> pysäyttää yhden pumpun.',
 'Vanhassa yhteiskastelussa off <id> pysäyttää yhden pumpun. Jos automaattikastelun viimeinen pumppu pysähtyy näin, seuraa COOLDOWN. MANUAL-jakson viimeisen pumpun pysäytys palauttaa IDLEen. Yleinen off ja Pysäytä kaikki pysäyttävät kaikki lähdöt. Laatikkotilassa pysäytys säilyttää alueen ja siirtymien vähimmäistauot, vaikka koontitila näyttäisi IDLEä.')
# The guide already explains common manual commands; avoid repeating its short summary.
for n in list(nodes):
    if n.get('text','').startswith('Vanhat Käynnistä kaikki- ja yksittäisten pumppujen'):
        nodes.remove(n)
replace_text('Avaa Historia-sivu. Valitse aikaväliksi',
 'Avaa Historia-sivu. Valitse aikaväliksi 24 h, 7 vrk, 30 vrk, vuosi tai kaikki saatavilla. Voit rajata alku- ja loppuajan sekä valita yhden maankosteusanturin, yhteiskosteuden tai laatikon päätöskosteuden. Kuvaajat näyttävät myös asunnon lämpötilan ja ilmankosteuden. Pisteen napautus näyttää sen ajan ja arvon.')
before('5 Anturit ja kalibrointi',guide(manual_items[history_at:backup_at]))
replace_text('5.2 Laskentatavat ja anturivaroitukset','5.2 Laskentatavat, painotus ja anturivaroitukset')
replace_text('Viimeistä jo sallittua anturia ei voi poistaa käytöstä set-komennolla.',
 'Viimeistä jo sallittua anturia ei voi poistaa käytöstä set-komennolla. Yhteiskastelun karsittu keskiarvo vaatii kolme sallittua anturia: vaihda tarvittaessa mode 0 tai mode 2 ennen anturien vähentämistä. Nolla anturia on mahdollinen ensikäynnistyksessä ja tehdasresetissä, jolloin automatiikka on estetty. Shared-tilan latauksessa kelpaamaton karsittu keskiarvo korvataan keskiarvolla. PerZone säilyttää levossa olevan yhteislaskennan valinnan, eikä se rajoita laatikon yhtä tai kahta anturia; Sharediin paluu tarkistaa vaatimuksen uudelleen.')
before('Poikkeamavaroitus',[paragraph('Laatikon kosteuden laskenta','Heading 3'),paragraph('Laatikkotilan laskentatapa valitaan alueasetuksissa. Sen calculation-tunnukset 0–3 ovat erillisiä yhteiskastelun mode-tunnuksista 0–2. Yhteiskastelun karsittu keskiarvo ja mediaani säilyvät vaihtoehtoina vain yhteiskosteudelle.')]+guide(chapters[1][1]))

# New 6.2 belongs next to the setting index, ahead of command/network/backup indexes.
settings_items=[(k,v) for k,v in chapters[3][1] if not (k=='p' and v.startswith('Anturisyöttö ja lepomittausten ajastus'))]
before('6.2 Sarjakomentojen hakemisto',[paragraph('6.2 Laatikoiden asetukset ja tilanvaihto','Heading 2')]+guide(settings_items))
before('6.3 Verkkoasetusten hakemisto',[paragraph('Laatikoiden Serial-komennot','Heading 3')]+guide(chapters[5][1][:check_at]))
before('6.6 Asetusten palautus',[paragraph('Laatikkotilan sisältö varmuuskopiossa','Heading 3'),paragraph('JSON-varmuuskopio ja laitteen palautuspiste sisältävät kastelutavan sekä kaikkien neljän laatikon asetukset. Tuettu JSON-versio on 2. Täydelliset nimet, jaot, laskentatavat, painot, rajat, tauot ja vikatoiminnat säilyvät. Kopiot eivät sisällä käynnissä olevan kastelun tai jälkitauon RAM-ajastimia. Historian vienti on edelleen erillinen CSV-tiedosto.')])
before('7 Hälytykset ja vianetsintä',[paragraph('Laatikkotilan palautuksen ehdot','Heading 3'),paragraph('Palautus tehdään pumppujen pysäyttämisen jälkeen ja käynnistää laitteen uudelleen. Vain JSON-versio 2 hyväksytään; version 1 tuontia ei tarvita. Vanhojen NVS-asetusten lataus ja historian binääritietueet säilyvät yhteensopivina. PerZone-palautus ei vaadi levossa olevan yhteiskastelun karsitun keskiarvon kolmea anturia. Kun valitset myöhemmin Sharedin, vaatimus tarkistetaan ennen pysäytystä.')])
before('6.1 Asetusten hakemisto',[paragraph('Yhteiset check- ja maxpump-asetukset koskevat molempia kastelutapoja. th, target, cooldown ja mode ovat yhteiskastelun asetuksia. Laatikkotilassa omat rajat, tauot ja laskentatapa tallennetaan erikseen alueasetuksiin. Nykyiset käyttöluvat ja kalibroinnit pysyvät yhteisinä.')])

before('7.3 Yhteys ja tallennusvirheet',[paragraph('7.3 Laatikon anturivika ja varatoiminta','Heading 2')]+guide(fault_items[:card_at]))
replace_text('11.2 Tilakone ja kastelupäätös','11.2 Yhteiskastelun tilakone ja päätös')
before('11.3 Suoritusjärjestys ja aikarajat',[
 paragraph('11.3 Laatikoiden ohjaus ja yhteinen mittausjakso','Heading 2'),
 paragraph('PerZone ylläpitää jokaiselle neljälle alueelle omaa tilaa, kuivuusvahvistusta, käynnistysaikaa ja aikabudjettia. Kaikki alueet saavat saman automaattisen mittauskehyksen, mutta kukin käyttää vain määritettyjä antureitaan ja omaa laskentatapaansa. Yhtä kaikkia pumppuja ohjaavaa globalMoisture-arvoa ei muodosteta.'),
 paragraph(next(v for k,v in chapters[3][1] if k=='p' and v.startswith('Anturisyöttö ja lepomittausten ajastus'))),
 paragraph('Automaattinen aloitus vaatii kolme kuivaa kierrosta vähintään sekunnin välein. Toistettu kehys tai näyttömittaus ei lisää vahvistuksia. Ohjauksen anturitiedot vanhenevat 5000 ms:ssa; epäkelpo tai vanhentunut tieto estää automaattisen jatkon. Yhteisen mittausmoduulin virhettä ei kierretä ehjän anturin varatoiminnalla.'),
 paragraph('Uusi laatikon käsikäyttö ohittaa automaattisen kosteustavoitteen ja anturiehdot, mutta ei pumpun käyttölupaa, asetusten lukkoa tai enimmäiskäyntiaikaa. Vanha yhteinen MANUAL-jakso keskeyttää aluetilakoneen omistuksen. Toistettu käynnistys tai automatiikan haltuunotto ei pidennä jo käyvän pumpun aikabudjettia.'),
 paragraph('Asetusmuutos validoidaan ennen pysäytystä. Hyväksytty pysäytys, NVS-tallennus ja uuden alueasetuksen käyttöönotto tehdään samassa loop-käsittelyssä. Kohdetilan pidempi tauko ja siirretty vähimmäistauko säilytetään; epäselvä tallennusvirhe pysäyttää kaiken ja lukitsee käynnistykset.'),
 paragraph('Lähteet: zone_controller.h, zone_control_runtime.h, zone_changes.h, zone_commands_runtime.h ja zone_status.h.')])
replace_text('HTTP-palvelimen pino ja JSON-vastauspuskuri ovat kumpikin 6144 tavua;',
 'HTTP-palvelimen pino on 6144 tavua ja JSON-vastauspuskuri 12288 tavua. Tavallinen POST-runko on enintään 768 tavua. /api/zones/prepare sallii 4096 tavua ja /api/config/restore 12288 tavua. Historian lukeminen sivutetaan enintään 20 tietueen vastauksiin, joten koko historiaa ei koota yhdeksi JSON-vastaukseksi.')
replace_text('cached_moisture lasketaan sallittujen anturien kelvollisista',
 'Shared-tilan cached_moisture lasketaan sallittujen anturien kelvollisista välimuistitiedoista, jotka voivat olla eri-ikäisiä. automatic_moisture on viimeinen kelvolliseksi merkitty yhteinen automaattitulos. PerZone ei palauta yhtä yhteistä päätöskosteutta: zone_runtime sisältää alueen arvon, kelpoisuuden, iän, käytetyt anturit sekä oman käyntiajan ja tauon. Näyttömittaus ei muuta automaattisen tarkistuksen ajankohtaa tai vahvista kuivuutta.')
replace_text('Automaattisista maankosteusmittauksista tallennetaan enintään yksi tietue minuutissa.',
 'Automaattisista maankosteusmittauksista tallennetaan enintään yksi anturitietue minuutissa. PerZone lisää samalla enintään yhden päätösarvotietueen kutakin käytössä olevaa aluetta kohti. Tallennus ei pyydä uusia mittauksia; Mittaa nyt ei yksin takaa historiapistettä. SHT41:stä tallennetaan onnistunut tulos enintään viiden minuutin välein. Anturi- ja SHT41-mittaukset osallistuvat tunnin minimi-, maksimi- ja keskiarvoihin; alueille ei muodosteta tuntikoosteita.')
replace_text('Käyttöliittymän pumpputila ja loki kuvaavat ohjauslähtöä.',
 'Käyttöliittymän pumpputila ja loki kuvaavat ohjauslähtöä. Ne eivät todista veden virtausta, annostelun määrää tai ohjaimen toteutunutta toimintaa. Yhteistilan erittäin lyhyt, yhden ohjauskierroksen sisällä kokonaan tapahtuva käsikäynnistys ja pysäytys ei välttämättä näy historiassa. Laatikkotilan yksittäiset lähtömuutokset kirjataan erikseen GPIO-sovittimen muutoksista.')
replace_text('Tavallisen POST-pyynnön runko on litteä JSON-objekti, enintään 768 tavua:',
 'Tavallisen POST-pyynnön runko on litteä JSON-objekti, enintään 768 tavua: ei sisäkkäisiä objekteja, taulukoita, toistettuja avaimia tai NUL-merkkiä. /api/config/restore ottaa varmuuskopion rakenteisen JSON-objektin suoraan runkona, enintään 12288 tavua. /api/zones/prepare ottaa koko alueasetuksen rakenteisena JSONina, enintään 4096 tavua. Kokonaislukukenttä vaatii luvun, ei merkkijonoa, booleania tai murto-osaa. URI-kyselyparametreja ei sallita.')
before('Liite A Kalibrointipöytäkirja',[
 paragraph('14.3 Laatikkokastelun rajapinta','Heading 2'),
 paragraph(chapters[5][1][api_at+1][1]),
 make_table([['Reitti','Sisältö tai JSON-runko'],['GET /api/zones','zone_control-asetukset, available ja confirmation_ms sekä alueiden tilakuva.'],['POST /api/zones/prepare','Koko {mode,zones}-kohdeasetus. Palauttaa confirmation, requires_stop ja 30 s voimassaoloajan. Ei vielä pysäytä tai tallenna.'],['POST /api/zones/commit','{confirmation,stop}; stop on boolean. Tuore pumpputila ja lähtöasetukset tarkistetaan uudelleen.'],['POST /api/zones/cancel','{confirmation}; peruuttaa täsmällisen ehdotuksen.'],['POST /api/zones/ticket','{id,action}; id 0–3, action on/off. Kertakäyttöinen 5 s lipuke sitoo kohteen ja suunnan.'],['POST /api/zones/manual','{ticket}; suorittaa alueen käsikomennon ja tarkistaa käyttöluvat, lukot ja ajastimen.']]),
 paragraph('GET /api/state ja /api/config sisältävät irrigation_mode-, zone_control_available-, zone_settings_ready- ja legacy_manual-kentät sekä zone_runtime-taulukon. Alueen tilassa ovat vaihe/syy, päätöskosteus ja ikä, varatoiminta, käytetyt anturit, omat jäljellä olevat ajat sekä viimeisin pysäytys. Luku ei käynnistä mittausta tai muuta lähtöjä.'),
 paragraph('Vahvistus sidotaan täsmälliseen kohteeseen, lähtöasetuksiin ja Web/Serial-kanavaan. Tarvittaessa commit palauttaa 409/zone_stop_confirmation_required; sama voimassa oleva ehdotus voidaan silloin hyväksyä stop=true-arvolla. Kadonnutta muutosvastausta ei toisteta automaattisesti. Alueasetuksen epäselvä kirjoitusvirhe lukitsee käynnistykset, toisin kuin vanhan yksittäisen RAM-asetuksen save_failed_ram_applied-tilanne.'),
 paragraph('Historian binäärirakenne ja CRC säilyvät. Lisätyypit 12–15 kirjaavat alueen näytteen, lähtömuutoksen, asetukset ja nimen etuliitteen. CSV:n alkuperäiset 23 kenttää säilyvät ensimmäisinä; aluekentät ovat lopussa. Tarkat skeemat ovat WEB_API.md- ja HISTORY.md-tiedostoissa.')])

# Integrated context for the previously Shared-only descriptions.
replace_text('Tila-sivu näyttää yhteiskosteuden, toimintatilan,',
 'Tila-sivu näyttää kastelutavan, pumppujen ohjauksen, hälytykset ja mittausten iät. Yhteiskastelussa seurataan yhteiskosteutta ja alla kuvattua yhteistä tilaa. Laatikkotilassa kukin kortti näyttää oman päätöskosteuden, vaiheen ja ajastimet. Asunnon olosuhteet -kohdassa näkyvät SHT41:n lämpötila ja suhteellinen ilmankosteus sekä 24 tunnin pikkukäyrät. Sivun avaaminen ei käynnistä mittausta. Käyttölupa ei tarkoita käyvää pumppua.')
replace_text('Käytössä olevan anturin ADC-virhe nollaa kuivuuslaskurin',
 'Yhteiskastelussa käytössä olevan anturin ADC-virhe nollaa kuivuuslaskurin ja mitätöi automaattikosteuden. WATERING pysähtyy ja siirtyy COOLDOWNiin. CHECK ei käynnistä kastelua. MANUAL voi jatkua yhteiseen enimmäisaikaan asti. Laatikkotilan anturivian rajaus ja valinnainen varatoiminta kuvataan luvussa 7.3. Seuraava luku yrittää moduulin yhteyttä uudelleen; koko epäonnistunutta I²C-alustusta ei tehdä uudelleen joka lukukerralla.')
replace_text('Laatikkotoiminto ei muuta GPIO-varauksia,',
 'Laatikkotoiminto säilyttää lukujen 8–10 GPIO-varaukset, releiden napaisuuden ja anturisyötön kytkennän sekä nykyisen osiotaulun. Jos relekortti tai pumpun ohjain poikkeaa dokumentoidusta, varmista fyysinen ratkaisu ennen käyttöä.')
before('Vanhat yhteisen käsijakson pumppukomennot',[
 paragraph('Pysäytä vanha yhteinen MANUAL-jakso ennen laatikon paikallisen käsikäytön aloittamista. Pysäytä kaikki toimii kummassakin kastelutavassa, mutta ei poista käyttölupia. Pitkä huoltotauko tehdään poistamalla pumppujen käyttöluvat.')])

# Scope statements that formerly described the only irrigation mode.
for n in nodes:
    if n['kind']=='p':
        text=n['text']
        if text.startswith('Mode 1') or text.startswith('Yksikin käytössä olevan anturin ADC-virhe'):
            n.update(text='Yhteiskastelussa '+text[0].lower()+text[1:],markup=html.escape('Yhteiskastelussa '+text[0].lower()+text[1:]))
        if text.startswith('Esimerkin tavallinen keskiarvo on'):
            updated=text.replace('Yksikin käytössä olevan anturin ADC-virhe','Yhteiskastelussa yksikin käytössä olevan anturin ADC-virhe')
            n.update(text=updated,markup=html.escape(updated))
        if text.startswith('4 Kastele käsin'):pass
        if text.startswith('Varmista käyttöluvat Asetukset-sivulta ja käynnistä haluttu pumppu'):
            updated='Varmista käyttöluvat Asetukset-sivulta. Laatikkotilassa käynnistä haluttu laatikko omasta kortistaan; muut alueet voivat jatkaa automatiikkaansa. Vanhoilla pumppupainikkeilla käytetään yhteistä käsijaksoa. Enimmäiskäyntiaika koskee molempia, eikä käsikastelu lopu tavoitekosteuteen. Katso luku 3.2.'
            n.update(text=updated,markup=html.escape(updated))
    if n['kind']=='table':
        if n.get('source')==179:
            for row in n['rows'][1:]:
                if row[0].startswith('sensor<id>'):row[2]=row[2].replace('mode 1 vaatii ≥3.','Yhteiskastelun mode 1 vaatii ≥3.')
        if n.get('source')==463:
            for row in n['rows'][1:]:
                row[1]=row[1].replace('Mode 1 ja <3 anturia palauttaa mode 0:n.','Shared-tilan mode 1 ja <3 anturia palauttaa mode 0:n; PerZone säilyttää levossa olevan valinnan.')
            n['rows'].insert(2,['zonecfg','current: versioitu 200 tavun CRC32-suojattu alueasetus. adopted ilmaisee käyttöönotetun aluetallennuksen; puuttuva tai vioittunut tieto ei silloin palauta hiljaisesti yhteiskasteluun.'])
        if n.get('source')==526:
            n['rows'].append(['L19','zone_settings.h, zone_storage.h, zone_nvs.h, zone_bootstrap.h, zone_controller.h, zone_control_runtime.h, zone_commands_runtime.h, zone_status.h ja web/zones.js: laatikkoasetukset, ohjaus ja käyttöliittymä.'])
        if n.get('source')==233:
            for row in n['rows'][1:]:
                row[2]=row[2].replace('th ja yhteiskosteus','oikean kastelutavan käynnistysraja ja päätöskosteus').replace('target ja käyttöluvat','kohteen tavoite ja käyttöluvat').replace('Automaattikierros katkeaa ensimmäiseen virheeseen.','Yhteiskastelun kierros katkeaa ensimmäiseen virheeseen; laatikon varatoiminta kuvataan luvussa 7.3.')
        if n['rows'][0]==['Tieto','Arvo']:
            for row in n['rows']:
                if row[0]=='Dokumentti':row[1]='Versio 20 - 24.11.2026'
                if row[0]=='Sisältö':row[1]='Yhteis- ja laatikkokastelun käyttö, käyttöönotto, huolto ja tekninen viiteosa.'
        for row in n['rows']:
            if row and row[0]=='/api/config/restore':row[1]=row[1].replace('4096','12288')
            if row and row[0]=='/api/state':row[1]+=' Laatikkotilassa zone_runtime ja alueiden omat ajat.'
        if n['rows'][0]==['GET reitti','Sisältö']:n['rows'].append(['/api/zones','Alueasetukset ja niiden read-only-tilakuva.'])

# Renumber headings after insertion anchors have been used. New headings are final.
for n in nodes:
    if n['kind']=='p' and n.get('source') is not None and n['style']=='Heading 2':
        match=re.match(r'^(\d+\.\d+)(\s)',n['text'])
        if match and match[1] in renumber:
            updated=renumber[match[1]]+n['text'][len(match[1]):]
            n.update(text=updated,markup=html.escape(updated))

# Put reading routes ahead of the generated TOC, not on an otherwise empty tail page.
toc_index=next(i for i,n in enumerate(nodes) if n['kind']=='toc')
front_part=pos('Osa I Käyttö')
tail=nodes[toc_index+1:front_part]
nodes[toc_index:front_part]=tail+[nodes[toc_index]]
replace_text('Sisällysluettelon sivunumerot vastaavat tämän käsikirjan sivutusta.',
 'Sisällysluettelo muodostetaan tämän julkaisun otsikoista ja sivutuksesta. Otsikot ja sivunumerot ovat linkkejä oikeisiin lukuihin. Laatikkokastelun ohjeet löytyvät samoista aiheista kuin yhteiskastelun ohjeet.')

styles={
 'Normal':ParagraphStyle('Body',fontName='Book',fontSize=10.5,leading=14,spaceAfter=7,allowWidows=0,allowOrphans=0),
 'Title':ParagraphStyle('Title',fontName='BookBold',fontSize=28,leading=34,spaceAfter=18,textColor=colors.black),
 'Subtitle':ParagraphStyle('Subtitle',fontName='Book',fontSize=13,leading=18,spaceAfter=12,textColor=colors.black),
 'Heading 1':ParagraphStyle('H1',fontName='BookBold',fontSize=19,leading=24,spaceAfter=14,keepWithNext=True,textColor=colors.black),
 'Heading 2':ParagraphStyle('H2',fontName='BookBold',fontSize=13,leading=17,spaceBefore=13,spaceAfter=8,keepWithNext=True,textColor=colors.black),
 'Heading 3':ParagraphStyle('H3',fontName='BookBold',fontSize=11,leading=15,spaceBefore=10,spaceAfter=6,keepWithNext=True,textColor=colors.black),
 'PartHeading':ParagraphStyle('Part',fontName='BookBold',fontSize=12,leading=17,spaceAfter=14,keepWithNext=True,textColor=colors.black),
 'GuideFront':ParagraphStyle('Front',fontName='BookBold',fontSize=21,leading=27,spaceAfter=12,keepWithNext=True,textColor=colors.black),
 'Caption':ParagraphStyle('Caption',fontName='Book',fontSize=9,leading=12,spaceBefore=5,spaceAfter=10),
}
cellstyle=ParagraphStyle('Cell',fontName='Book',fontSize=9,leading=11.8,allowWidows=0,allowOrphans=0)
headerstyle=ParagraphStyle('CellHeader',parent=cellstyle,fontName='BookBold',textColor=colors.white)

class Manual(BaseDocTemplate):
    def __init__(self):
        super().__init__(str(DEST),pagesize=(PAGE_W,PAGE_H),leftMargin=MARGIN,rightMargin=MARGIN,topMargin=48,bottomMargin=45,allowSplitting=True,title='Versovahdin käyttö ja tekninen käsikirja 20',author='Versovahti')
        self.addPageTemplates(PageTemplate(id='book',frames=Frame(MARGIN,45,WIDTH,PAGE_H-93,leftPadding=0,rightPadding=0,topPadding=0,bottomPadding=0),onPage=self.paint))
        self.heading_pages=[];self.passes=0
    def beforeDocument(self):self.heading_pages=[];self.passes+=1
    def paint(self,canvas,doc):
        canvas.setFillColor(colors.black);canvas.setFont('Book',8)
        canvas.drawString(MARGIN,25,'Versovahdin käsikirja 20')
        canvas.drawRightString(PAGE_W-MARGIN,25,str(doc.page))
    def afterFlowable(self,flowable):
        if not hasattr(flowable,'manual_title'):return
        title=flowable.manual_title;level=flowable.manual_level;anchor=flowable.manual_anchor
        self.canv.bookmarkPage(anchor)
        self.canv.addOutlineEntry(title,anchor,level=level,closed=False)
        self.notify('TOCEntry',(level,title,self.page,anchor))
        self.heading_pages.append({'title':title,'level':level,'page':self.page,'anchor':anchor})

story=[];rendered_images=0;last_break=True;after_part=False
rendered_sources=set()
for index,n in enumerate(nodes):
    if n.get('source') is not None:rendered_sources.add(n['source'])
    kind=n['kind']
    if kind=='break':
        if not last_break:story.append(PageBreak());last_break=True
        continue
    if kind=='toc':
        toc=TableOfContents();toc.dotsMinLevel=0
        toc.levelStyles=[ParagraphStyle('TOC0',fontName='BookBold',fontSize=10.2,leading=13.5,spaceBefore=4,leftIndent=0,firstLineIndent=0,rightIndent=0),ParagraphStyle('TOC1',fontName='Book',fontSize=9.7,leading=12.8,spaceBefore=0,leftIndent=12,firstLineIndent=0,rightIndent=0)]
        story.append(toc);last_break=False;continue
    if kind=='p':
        style=n['style'];needs_break=n['break'] or style=='Heading 1' and not after_part
        if needs_break and not last_break:story.append(PageBreak());last_break=True
        if style=='PartHeading' and not last_break:story.append(PageBreak());last_break=True
        p=Paragraph(n['markup'],styles.get(style,styles['Normal']))
        if style in ('Heading 1','Heading 2'):
            p.manual_title=n['text'];p.manual_level=0 if style=='Heading 1' else 1;p.manual_anchor='section-'+str(index)
        story.append(p);last_break=False;after_part=style=='PartHeading'
    elif kind=='image':
        width=n['width'];height=n['height'];scale=min(1,WIDTH/width,620/height)
        picture=Image(BytesIO(n['data']),width=width*scale,height=height*scale,hAlign='CENTER')
        story.append(picture);story.append(Spacer(1,6));rendered_images+=1;last_break=False
    elif kind=='table':
        rows=n['rows'];count=max(len(row) for row in rows)
        if n['widths'] and len(n['widths'])==count:
            total=sum(n['widths']);widths=[WIDTH*w/total for w in n['widths']]
        else:
            ratios={2:[.32,.68],3:[.34,.24,.42],4:[.26,.13,.37,.24],6:[.09,.19,.18,.18,.18,.18]}.get(count,[1/count]*count)
            widths=[WIDTH*r for r in ratios]
        if count==6:
            widths=[45,80]+[(WIDTH-125)/4]*4
        data=[[Paragraph(html.escape(str(cell)).replace('\n','<br/>'),headerstyle if r==0 else cellstyle) for cell in row]+['']*(count-len(row)) for r,row in enumerate(rows)]
        table=LongTable(data,colWidths=widths,repeatRows=1,hAlign='LEFT',spaceBefore=4,spaceAfter=12,splitByRow=1)
        commands=[('GRID',(0,0),(-1,-1),.45,colors.HexColor('#D9D9D9')),('BACKGROUND',(0,0),(-1,0),colors.HexColor('#364152')),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,colors.HexColor('#F3F5F7')]),('VALIGN',(0,0),(-1,-1),'MIDDLE'),('LEFTPADDING',(0,0),(-1,-1),6),('RIGHTPADDING',(0,0),(-1,-1),6),('TOPPADDING',(0,0),(-1,-1),6),('BOTTOMPADDING',(0,0),(-1,-1),6)]
        if n.get('source')==463:
            commands += [('TOPPADDING',(0,0),(-1,-1),5),('BOTTOMPADDING',(0,0),(-1,-1),5)]
        commands += [('SPAN',a,b) for a,b in n.get('spans',[])]
        table.setStyle(TableStyle(commands))
        story.append(KeepTogether([table]) if n.get('source') is None and len(rows)<=6 else table)
        last_break=False

assert rendered_images==len(WORD.inline_shapes)==9
assert original_ids<=rendered_sources
manual=Manual();manual.multiBuild(story,maxPasses=8)
reader=PdfReader(DEST)
headings=manual.heading_pages
assert len({h['title'] for h in headings})==len(headings),'Duplicate TOC heading'
assert all(not re.match(r'^15(?:\.|\s)',h['title']) for h in headings)
for heading in headings:
    # Read the actual target page, not just the generator's heading list.
    actual=reader.pages[heading['page']-1].extract_text()
    normalized=lambda value:re.sub(r'\s+',' ',value).strip()
    assert normalized(heading['title']) in normalized(actual),(heading,actual)
actual_outline=[]
def check_outline(items):
    for item in items:
        if isinstance(item,list):check_outline(item)
        else:actual_outline.append((item.title,reader.get_destination_page_number(item)+1))
check_outline(reader.outline)
assert actual_outline==[(h['title'],h['page']) for h in headings]
# All TOC links must resolve to pages of this document. Footer numbering is painted afresh.
link_count=0
for page in reader.pages:
    for ref in page.get('/Annots',[]):
        annotation=ref.get_object()
        if annotation.get('/Subtype')=='/Link':link_count+=1
assert link_count==len(headings)*2
page_numbers={page.indirect_reference.idnum:i+1 for i,page in enumerate(reader.pages)}
link_targets=[]
for page in reader.pages:
    for ref in page.get('/Annots',[]):
        annotation=ref.get_object()
        if annotation.get('/Subtype')=='/Link':
            link_targets.append(page_numbers[annotation['/Dest'][0].idnum])
assert link_targets==[h['page'] for h in headings for _ in range(2)],'Incorrect TOC link target'


known={h['title']:h['page'] for h in headings}
printed=[]
for page in reader.pages[2:headings[0]['page']-1]:
    pending=None
    for line in page.extract_text().splitlines():
        if line.count('.')>8:
            match=re.search(r'(\d+)\s*$',line)
            if match:pending=int(match[1])
        elif line.strip() in known:
            assert pending==known[line.strip()],(line,pending,known[line.strip()])
            printed.append(line.strip());pending=None
assert printed==[h['title'] for h in headings], 'Printed TOC entries/numbers differ'
# Every retained paragraph and table cell must appear in the resulting PDF.
compact=lambda value:re.sub(r'\s+','',value)
whole=compact(''.join(page.extract_text() for page in reader.pages))
for n in nodes:
    values=[n['text']] if n['kind']=='p' else [cell for row in n['rows'] for cell in row] if n['kind']=='table' else []
    for value in values:
        assert compact(value) in whole,('Missing PDF text',value)

text='\n'.join(p.extract_text() for p in reader.pages)
for required in ('70/30','39 %','Laatikon anturivika','14.3 Laatikkokastelun rajapinta','2.4 Kastelutavan valinta'):
    assert required in text,required
assert 'Anturille ei määritetä omaa pumppua eikä kasvikohtaista kastelualuetta.' not in text
assert len(reader.pages)<100
manifest={'version':20,'pages':len(reader.pages),'toc_entries':headings,'toc_links':link_count,'images':rendered_images,'image_sha256':image_hashes,'source_docx_sha256':hashlib.sha256(SOURCE.read_bytes()).hexdigest(),'guide_source_sha256':hashlib.sha256((ROOT/'tools/build-zone-guide.py').read_bytes()).hexdigest(),'passes':manual.passes}
(QA/'pagination.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('PASS: manual 20:',len(reader.pages),'pages;',len(headings),'TOC entries;',link_count,'links;',rendered_images,'retained images;',manual.passes,'pagination passes')
print('OUTPUT',DEST)
