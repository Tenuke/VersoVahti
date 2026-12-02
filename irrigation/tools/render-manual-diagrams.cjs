// Editable SVG electrical/function diagrams and high-resolution DOCX images.
// Run with the bundled Node runtime and NODE_PATH pointing to its packages.
const fs=require('node:fs'),path=require('node:path'),sharp=require('sharp');
const out=path.resolve(__dirname,'../docs/kytkentakuvat');
const C={ink:'#18312d',line:'#314e48',green:'#207a57',blue:'#236b9a',red:'#b34432',grey:'#697773',pale:'#edf5f0'};
const esc=s=>String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
class Drawing{
 constructor(w,h,title,sub){this.w=w;this.h=h;this.parts=[`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}"><defs><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0L10 5L0 10Z" fill="context-stroke"/></marker></defs><rect width="100%" height="100%" fill="white"/><g font-family="Arial, sans-serif" fill="${C.ink}">`];this.text(35,48,title,36,true);this.text(35,84,sub,22);}
 text(x,y,s,size=25,bold=false,color=C.ink){this.parts.push(`<text x="${x}" y="${y}" font-size="${size}" font-weight="${bold?'700':'400'}" fill="${color}">${esc(s)}</text>`);return this;}
 rect(x,y,w,h,fill='white',stroke=C.line,rx=10){this.parts.push(`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${rx}" fill="${fill}" stroke="${stroke}" stroke-width="2"/>`);return this;}
 line(x1,y1,x2,y2,color=C.line,arrow=false,dash=false){this.parts.push(`<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="${color}" stroke-width="3" ${arrow?'marker-end="url(#arrow)"':''} ${dash?'stroke-dasharray="8 7"':''}/>`);return this;}
 dot(x,y,color=C.line){this.parts.push(`<circle cx="${x}" cy="${y}" r="6" fill="white" stroke="${color}" stroke-width="3"/>`);return this;}
 path(p,color=C.line,dash=false){this.parts.push(`<path d="${p}" fill="none" stroke="${color}" stroke-width="3" ${dash?'stroke-dasharray="8 7"':''}/>`);return this;}
 box(x,y,w,h,title,lines,fill=C.pale){this.rect(x,y,w,h,fill);this.text(x+18,y+36,title,27,true);lines.forEach((s,i)=>this.text(x+18,y+73+i*32,s,23));return this;}
 svg(){return this.parts.join('')+'</g></svg>';}
}
const drawings=[];
{
 const d=new Drawing(1200,1050,'Versovahdin toimintalohkot','ESP32-S3 N16R8 • neljä pumppukanavaa • SHT41 huoneilman mittaukseen');
 d.box(35,170,285,220,'ESP32-S3 N16R8',['GPIO8 = SDA','GPIO9 = SCL','3,3 V ohjauslogiikka']);
 d.line(320,235,430,235,C.blue,true).text(332,211,'I²C',24,true,C.blue);
 d.line(430,165,430,435,C.blue);
 d.line(430,165,490,165,C.blue,true).line(430,300,490,300,C.blue,true).line(430,435,490,435,C.blue,true);
 d.box(490,110,670,120,'ADS1115 #0  •  0x48',['Anturit 0–3  →  A0–A3','Muuntimen VDD: jatkuva 3,3 V']);
 d.box(490,245,670,120,'ADS1115 #1  •  0x49',['Anturit 4–7  →  A0–A3','Muuntimen VDD: jatkuva 3,3 V']);
 d.box(490,380,670,105,'SHT41  •  0x44',['Lämpötila ja ilmankosteus  |  jatkuva 3,3 V']);
 d.text(35,925,'Maankosteusanturien VCC: 3,3 V → anturireleen COM–NO → anturit',23,true);
 d.text(35,960,'GPIO6 ohjaa anturirelettä. Anturien GND pysyy yhteisenä ADS1115:ien kanssa.',22);
 d.line(175,390,175,555,C.green,true).text(195,546,'GPIO10–13',24,true,C.green);
 d.box(35,570,295,135,'4 pumppurelettä',['LOW = rele vetää','3,3 V sopivat IN-tulot']);
 d.line(330,637,450,637,C.green,true).text(343,602,'Kuivat',22,true,C.green).text(343,628,'kärjet',22,true,C.green);
 d.box(455,570,330,135,'Pumppuohjain',['Koskettimet ohjaavat','moduulin omia tuloja']);
 d.line(785,637,850,637,C.line,true);
 d.box(865,570,295,135,'Pumput 0–3',['Käyttövirta tulee','pumppuohjaimelta']);
 d.box(35,755,330,120,'GPIO5 → hälytysrele',['Vaihtokosketin ohjaa SIG:iä']);
 d.line(365,815,450,815,C.green,true);
 d.box(465,755,320,120,'5 V summeri',['HIGH-trigger-moduuli']);
 d.box(865,755,295,120,'Kytkimet ja valot',['GPIO4 / 7 / 14']);
 d.text(35,1015,'Nuolilla kuvataan toimintayhteyksiä. Tarkat kosketinkytkennät ovat omissa kuvissaan.',22);
 drawings.push(['kokonaiskytkenta-v6',d]);
}
{
 const d=new Drawing(1200,800,'Pumppuohjaimen kuivat koskettimet','Yksi kanava esimerkkinä • toista sama periaate pumpuille 0–3');
 d.box(35,180,270,200,'ESP32',['Pumpun 0 ohjaus','GPIO10','LOW = rele vetää']);
 d.rect(405,135,380,310,C.pale).text(425,173,'3,3 V sopiva relemoduuli',25,true);
 d.line(305,280,445,280,C.blue,true).text(325,252,'GPIO10',23,true,C.blue).text(415,320,'IN',23);
 d.rect(460,253,60,55,'white',C.blue,0).line(520,280,610,280,C.grey,false,true);
 d.text(425,411,'Kelasyöttö moduulin mukaan',22);
 d.dot(625,315,C.green).dot(725,220,C.green).line(625,315,695,237,C.green);
 d.text(559,348,'COM',23,true).text(665,207,'NO',23,true);
 d.line(725,220,890,220,C.green).line(625,315,890,315,C.green);
 d.box(890,135,275,310,'Pumppuohjain',['Jatkuva','kosketinohjaus']);
 d.dot(890,220,C.green).dot(890,315,C.green);
 d.text(915,278,'Kaksi ohjausliitintä',21).text(915,364,'Liitinnimet ja DIP-',21).text(915,395,'asetus mallin mukaan',21);
 d.text(35,495,'Releen koskettimiin ei syötetä ESP32:n 3,3 V:ta tai ulkoista 5 V:ta.',26,true);
 d.box(35,540,550,145,'Rele levossa  →  kosketin auki',['Pumppuohjaimen ohjaus katkeaa.','Jatkuvassa ohjaustilassa pumppu pysähtyy.'],'#f2f4f3');
 d.box(615,540,550,145,'Rele vetää  →  kosketin kiinni',['Pumppuohjain saa käyntipyynnön.','Pumppu käy koskettimen ollessa kiinni.']);
 d.text(35,748,'GPIO10 / 11 / 12 / 13  →  relekanavat 0 / 1 / 2 / 3',25,true);
 drawings.push(['pumppuohjain-v6',d]);
}
{
 const d=new Drawing(1200,850,'Summerin ohjaus vaihtokoskettimella','5 V HIGH-trigger-aktiivisummeri • kuva esittää releen lepoasentoa');
 d.box(35,230,270,190,'ESP32',['GPIO5 open-drain','LOW = rele vetää','3,3 V ohjaus']);
 d.rect(405,135,395,365,C.pale).text(425,174,'LOW-aktiivinen relemoduuli',25,true);
 d.line(305,325,447,325,C.blue,true).text(338,301,'IN',24,true,C.blue);
 d.rect(455,300,60,50,'white',C.blue,0).line(515,325,596,325,C.grey,false,true);
 d.dot(615,325,C.green).dot(715,245,C.green).dot(715,410,C.red);
 d.line(615,325,715,245,C.green).line(615,325,707,403,C.grey,false,true);
 d.text(568,365,'COM',22,true).text(658,220,'NC',22,true).text(658,446,'NO',22,true);
 d.line(715,245,762,245,C.green).text(724,279,'GND',22,true);
 d.line(715,410,762,410,C.red).text(724,477,'+5 V',23,true,C.red);
 d.rect(875,160,285,325,C.pale).text(893,196,'Summerimoduuli',27,true);
 d.text(893,232,'HIGH-trigger',23).text(893,269,'VCC',25).text(893,334,'SIG',25).text(893,414,'GND',25);
 // Labelled power nets keep the isolated contact diagram free of crossing wires.
 d.text(816,267,'+5 V',22,true,C.red).line(860,260,875,260,C.red);
 d.line(615,325,875,325,C.green).dot(875,325,C.green);
 d.line(848,405,875,405,C.green).text(806,440,'GND',22,true);
 d.text(425,535,'COM → SIG  |  NO → +5 V  |  NC → GND',25,true);
 d.box(35,575,550,125,'Lepo  •  COM yhdistyy NC:hen',['SIG = GND  →  summeri hiljaa.','Tulo ei jää kellumaan.'],'#f2f4f3');
 d.box(615,575,550,125,'Rele vetää  •  COM yhdistyy NO:hon',['SIG = +5 V  →  summeri soi.','GPIO5 ei liity summerin SIG-tuloon.']);
 d.text(35,756,'Hälytys-LED erikseen: 3,3 V → etuvastus → LED → GPIO5.',25);
 d.text(35,804,'Summerin 5 V pysyy kosketinpuolella. Releen IN-tulon on sovittava 3,3 V GPIO:lle.',22,true);
 drawings.push(['halytysrele-v6',d]);
}
{
 const d=new Drawing(1200,780,'SHT41 anturin pieni putkisuoja','Sivuleikkaus • anturin mittauspinta jää vapaaksi lähelle avointa päätä');
 d.text(35,142,'1  Liimaa vedonpoisto ja anna sen kovettua sekä tuulettua',28,true);
 d.rect(495,192,555,116,'#eef2f4',C.grey,0).line(495,192,495,308,'white');
 d.rect(960,192,90,116,'#cbbba4',C.grey,0);
 d.rect(120,220,145,65,'#c7e2d0',C.green,2).rect(145,232,36,36,'white',C.grey,2);
 d.path('M265 250 C320 250 320 355 380 355 S440 250 495 250 L1125 250',C.line);
 d.text(85,203,'Anturi putken ulkopuolella',24,true);
 d.text(475,355,'Johdot jätetään riittävän pitkiksi',24);
 d.text(912,175,'Vedonpoisto',23).text(930,340,'Liimakohta',23);
 d.text(35,423,'2  Työnnä anturi ja ylimääräiset johdot putkeen vasta kuivumisen jälkeen',27,true);
 d.rect(190,495,860,125,'#eef2f4',C.grey,0).line(190,495,190,620,'white');
 d.rect(960,495,90,125,'#cbbba4',C.grey,0);
 d.rect(230,525,145,65,'#c7e2d0',C.green,2).rect(249,536,36,36,'white',C.grey,2);
 d.path('M375 558 C430 558 430 600 490 600 S535 520 590 520 S635 598 695 598 S750 558 800 558 L1125 558',C.line);
 d.line(70,550,212,550,C.blue,true).line(70,580,212,580,C.blue,true);
 d.text(35,659,'Avoin pää',24,true,C.blue).text(220,659,'Mittauspinta',24,true).text(930,659,'Suljettu pää',24);
 d.text(35,721,'Ilma pääsee anturille avoimesta päästä. Mittauspintaan ei liimaa, teippiä tai massaa.',24);
 drawings.push(['sht41-putkisuoja-v6',d]);
}
(async()=>{
 for(const [name,d] of drawings){const svg=d.svg();fs.writeFileSync(path.join(out,name+'.svg'),svg);await sharp(Buffer.from(svg)).resize(d.w*2,d.h*2).png().toFile(path.join(out,name+'.png'));console.log(name);}
})().catch(e=>{console.error(e);process.exitCode=1;});
