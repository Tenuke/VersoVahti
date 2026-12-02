'use strict';
let historyRows=[],historyBusy=false;
const h$=id=>document.getElementById(id);
const zoneHistoryReasons={0:'Odottaa',1:'Laatikko pois käytöstä',2:'Pumpun käyttölupa poistettu',3:'Anturin käyttölupa puuttuu',4:'Asetusvirhe',5:'Säiliövahti',6:'Historian ylläpito',7:'Anturivika',8:'Mittausmoduulin vika',9:'Mittaus vanhentui',10:'Kuivuuden vahvistus',11:'Kosteutta riittävästi',12:'Jälkitauko',13:'Automaattinen käynnistys',14:'Tavoitekosteus',15:'Turva-aika',16:'Pysäytyskomento',17:'Käsikäynnistys'};
function historyZoneName(row){
 const length=row[10];if(row[4]!==15||!Number.isInteger(length)||length<0||length>24)return '';
 const bytes=[];for(let i=0;i<length;i++)bytes.push((row[11+Math.floor(i/2)]>>((i%2)*8))&255);
 return new TextDecoder('utf-8').decode(new Uint8Array(bytes))+(row[7]?'…':'');
}
function historyZoneNames(){const names=new Map(),byRow=new Map();for(const row of [...historyRows].sort((a,b)=>a[0]-b[0])){
 const key=row[1]+':'+row[9];if(row[4]===15)names.set(key,historyZoneName(row));if(row[4]>=12&&row[4]<=15)byRow.set(row[0],names.get(key)||'Laatikko '+(row[9]+1));}return byRow;}
function historyZoneOptions(){const select=h$('history-series');if(!select)return;const selected=select.value,names=historyZoneNames();for(let id=0;id<4;id++){
 const row=historyRows.findLast(r=>r[4]===12&&r[9]===id);let option=select.querySelector('[value="z:'+id+'"]');
 if(row){if(!option){option=new Option();option.value='z:'+id;select.add(option);}option.textContent=(names.get(row[0])||'Laatikko '+(id+1))+' · alue '+id;}
 else if(option)option.remove();}if([...select.options].some(o=>o.value===selected))select.value=selected;}
function historyCsv(){const names=historyZoneNames();const escape=value=>{let text=String(value??'');if(typeof value==='string'&&/^[=+\-@\t\r]/.test(text))text="'"+text;return '"'+text.replaceAll('"','""')+'"';};
 const header='sequence,boot,uptime_s,utc_s,type,pumps,state,reason,valid,soil0,soil1,soil2,soil3,soil4,soil5,soil6,soil7,global,temperature_x100,humidity_x100,threshold,target,mode,zone_id,zone_name,zone_pump,zone_moisture,zone_threshold,zone_target,zone_calculation,zone_first_weight,zone_sensor0,zone_sensor1,zone_cooldown_s,zone_failure,zone_enabled,irrigation_mode';
 return header+'\n'+historyRows.map(r=>{const zone=r[4]>=12&&r[4]<=15,setting=zone&&r[4]!==15;const decoded=zone?[r[9],names.get(r[0]),...(setting?[r[10],r[8]&1?r[11]:'',r[12],r[13],r[14],r[15],r[16],r[17],((r[18]&65535)|((r[19]&65535)<<16))>>>0,r[20],r[21],r[22]?'per_zone':'shared']:Array(12).fill(''))]:Array(14).fill('');return [...r,...decoded].map(escape).join(',');}).join('\n');
}
function historyTime(row){return row[3]?new Date(row[3]*1000).toLocaleString('fi-FI'):`Käynnistys ${row[1]} · ${Math.floor(row[2]/60)} min`;}
function historySelectedRows(){
 const selected=h$('history-range')?Number(h$('history-range').value):1;
 const cutoff=Date.now()/1000-selected*86400;
 const from=h$('history-from')?.value ? new Date(h$('history-from').value).getTime()/1000 : 0;
 const to=h$('history-to')?.value ? new Date(h$('history-to').value).getTime()/1000 : Infinity;
 const chosen=h$('history-boot')?.value;const hasUtc=historyRows.some(r=>r[3]);const latestBoot=historyRows.at(-1)?.[1];
 return historyRows.filter(r=>chosen?r[1]===Number(chosen):hasUtc?!!r[3]:r[1]===latestBoot).filter(r=>(!selected||!r[3]||r[3]>=cutoff)&&(!r[3]||(r[3]>=from&&r[3]<=to)));
}
function historyPlot(target,series,type){
 const zone=typeof series==='string'&&series.startsWith('z:');const id=zone?Number(series.slice(2)):null;const zoneNames=historyZoneNames();
 const rows=historySelectedRows().filter(r=>zone?r[4]===12&&r[9]===id:r[4]===type||r[4]===4||r[4]===8||r[4]===9);
 const valid=r=>zone?!!(r[8]&1):!!(r[8]&(1<<series));const reading=r=>zone?r[11]:r[9+series]/(series===9||series===10?100:1);
 const node=h$(target);if(!node)return;node.replaceChildren();
 if(!rows.length){node.textContent='Ei historiaa valitulta aikaväliltä.';return;}
 const ns='http://www.w3.org/2000/svg',svg=document.createElementNS(ns,'svg');svg.setAttribute('viewBox','0 0 800 240');svg.style.width='100%';svg.setAttribute('role','img');svg.setAttribute('aria-label',target);
 // Unknown-time boots are separated into groups. No invented wall-clock anchors.
 const values=rows.filter(valid).map(reading);
 let lo=series===9?Math.floor(Math.min(...values,15)-1):0,hi=series===9?Math.ceil(Math.max(...values,25)+1):100;
 function text(x,y,value){const e=document.createElementNS(ns,'text');e.setAttribute('x',x);e.setAttribute('y',y);e.setAttribute('font-size','13');e.textContent=value;svg.append(e);}
 for(let i=0;i<=4;i++){const y=20+i*45,l=document.createElementNS(ns,'line');l.setAttribute('x1',45);l.setAttribute('x2',780);l.setAttribute('y1',y);l.setAttribute('y2',y);l.setAttribute('stroke','#ddd');svg.append(l);text(0,y+5,(hi-(hi-lo)*i/4).toFixed(1));}
 const times=rows.map(r=>r[3]||r[2]),min=Math.min(...times),span=Math.max(1,Math.max(...times)-min);
 const stride=Math.max(1,Math.ceil(rows.length/1500));let previous=null;
 for(let i=0;i<rows.length;i+=stride){const r=rows[i];if(!valid(r)){previous=null;continue;}const value=reading(r),x=45+735*((r[3]||r[2])-min)/span,y=200-180*(value-lo)/(hi-lo);
 if(previous&&previous.boot===r[1]&&previous.type===r[4]){const line=document.createElementNS(ns,'line');line.setAttribute('x1',previous.x);line.setAttribute('y1',previous.y);line.setAttribute('x2',x);line.setAttribute('y2',y);line.setAttribute('stroke','#81b59c');line.setAttribute('stroke-dasharray','3 5');svg.append(line);}previous={x,y,boot:r[1],type:r[4]};
 const point=document.createElementNS(ns,'circle');point.setAttribute('cx',x);point.setAttribute('cy',y);point.setAttribute('r',3);point.setAttribute('fill',r[4]===8?'#4377ba':r[4]===9?'#b57900':'#16704a');point.setAttribute('tabindex','0');const title=document.createElementNS(ns,'title');title.textContent=`${historyTime(r)}${zone?' · '+zoneNames.get(r[0])+' · pumppu '+r[10]:''}: ${value}${r[4]===4?' · tuntikeskiarvo':r[4]===8?' · tuntiminimi':r[4]===9?' · tuntimaksimi':''}`;point.append(title);point.addEventListener('click',()=>{h$('history-message').textContent=title.textContent;});svg.append(point);
 if(series===8||zone){for(const idx of (zone?[12,13]:[20,21])){const q=document.createElementNS(ns,'circle');q.setAttribute('cx',x);q.setAttribute('cy',200-180*(r[idx]-lo)/(hi-lo));q.setAttribute('r',1.5);q.setAttribute('fill',idx===(zone?12:20)?'#b57900':'#4377ba');svg.append(q);}}
 }
 text(45,230,historyTime(rows[0]));text(450,230,historyTime(rows[rows.length-1]));node.append(svg);
}
function historyDraw(){
 if(!h$('soil-chart'))return;
 historyZoneOptions();const choice=h$('history-series')?.value ?? '8';historyPlot('soil-chart',choice.startsWith('z:')?choice:Number(choice),1);historyPlot('temperature-chart',9,2);historyPlot('humidity-chart',10,2);
 const table=h$('history-events');if(!table)return;table.replaceChildren();
 const zoneNames=historyZoneNames();
 const reasons={1:'Käynnistys',2:'Tavoitekosteus',3:'Turva-aika tai automaattinen pysäytys',4:'Mittausvirhe',5:'Käsin pysäytetty'};
 historySelectedRows().filter(r=>r[4]===3||r[4]===5||r[4]===6||r[4]===7||r[4]===13||r[4]===14).slice(-200).reverse().forEach(r=>{const tr=document.createElement('tr');for(const t of [historyTime(r),r[4]===13?`${zoneNames.get(r[0])} · alue ${r[9]} · pumppu ${r[10]} · ${zoneHistoryReasons[r[7]]||'Tilanmuutos'}${r[8]&2?' · varatoiminta':''}`:r[4]===14?`Alueen ${r[9]} asetukset muuttuivat · pumppu ${r[10]} · rajat ${r[12]}/${r[13]} %`:r[4]===5?`24 h pumppuyhteenveto: ${[0,1,2,3].map(i=>`P${i}: ${r[9+i]*10} s / ${r[13+i]} käynnistystä`).join('; ')}`:r[4]===6?({2:'Vesi vähissä tai kohoanturi irti',3:'Säiliössä taas vettä'}[r[7]]||'Hälytystila muuttui'):r[4]===7?'Asetukset tai kalibrointi muuttui':`${reasons[r[7]]||'Pumpputila'} · päällä: ${[0,1,2,3].filter(i=>r[5]&(1<<i)).join(', ')||'ei pumppuja'}`]){const td=document.createElement('td');td.textContent=t;tr.append(td);}table.append(tr);});
}
async function historyStatus(){const s=await request('/api/history/status');if(h$('history-storage')){h$('history-storage').textContent=`${s.mounted?'Tallennus käytössä':'Tiedostoalue alustamatta tai ei käytettävissä'} · ${s.error?'Tallennusvirhe · tarkista laite':'OK'} · puskurissa ${s.pending}/${s.capacity} · pudotetut ${s.drops} · seuraava tallennus noin ${Math.ceil(s.next_save_s/3600)} h`;
 const form=h$('history-settings');
 for(const [k,v] of Object.entries(s.settings)) {
  const field=form.elements[k];if(!field)continue;
  if(field.dataset.current===undefined || field.value===field.dataset.current)field.value=String(v);
  field.dataset.current=String(v);
  let label=h$('history-current-'+k);
  if(!label){label=document.createElement('small');label.id='history-current-'+k;field.after(label);}
  label.textContent='Laitteessa: '+v+(k==='hours'?' h':' vrk')+(field.value!==String(v)?' · muokattu, tallentamatta':'');
 }}
 return s;}
async function historyLoad(){if(historyBusy)return;historyBusy=true;try{await ensureSession();historyRows=[];let after=0;for(let page=0;page<4096;page++){const data=await enqueue(()=>request('/api/history/query',{after}));historyRows.push(...data.rows);if(!data.more)break;if(data.cursor<=after)throw Error('Historian sivutus ei edennyt');after=data.cursor;}
 await enqueue(historyStatus);const bootSelect=h$('history-boot');if(bootSelect){const selected=bootSelect.value;bootSelect.replaceChildren(new Option('Kellonajalliset mittaukset',''));for(const boot of new Set(historyRows.filter(r=>!r[3]).map(r=>r[1])))bootSelect.add(new Option(`Käynnistys ${boot} · ilman kellonaikaa`,String(boot)));bootSelect.value=selected;}historyDraw();if(h$('history-message'))h$('history-message').textContent=`${historyRows.length} tietuetta saatavilla. Vihreä: mittaus tai keskiarvo, sininen: tuntiminimi, oranssi: tuntimaksimi. Katkoviiva vain yhdistää pisteet.`;
 }catch(e){if(h$('history-message'))h$('history-message').textContent=e.message;}finally{historyBusy=false;}}
async function historyAction(path,body){try{await ensureSession();await enqueue(()=>request(path,body));h$('history-message').textContent='Pyyntö hyväksytty. Tallennus käsitellään taustalla.';await enqueue(historyStatus);}catch(e){h$('history-message').textContent=e.message;}}
if(h$('history-refresh')){
 h$('history-refresh').onclick=historyLoad;h$('history-range').onchange=historyDraw;h$('history-boot').onchange=historyDraw;h$('history-series').onchange=historyDraw;h$('history-from').onchange=historyDraw;h$('history-to').onchange=historyDraw;
 h$('history-time').onclick=()=>{if(confirm('Asetetaanko laitteen kellonaika selaimesta?'))historyAction('/api/history/time',{utc:Math.floor(Date.now()/1000)});};
 h$('history-save').onclick=()=>historyAction('/api/history/save',{});
 for(const action of ['clear','init'])h$(`history-${action}`).onclick=()=>{if(confirm(action==='clear'?'Poistetaanko koko historia?':'Alustetaanko historian tiedostoalue? Epäonnistuva alustus voi poistaa alueen aiemmat tiedostot. Asetus-NVS säilyy.'))historyAction(`/api/history/${action==='init'?'initialize':'clear'}`,{confirm:'YES'});};
 document.querySelectorAll('[data-save]').forEach(b=>b.onclick=()=>{const key=b.dataset.save,form=h$('history-settings');const value=Number(form.elements[key].value);if(!Number.isInteger(value)||value<1||value>3650)return; if(key!=='hours'&&!confirm('Säilytysajan lyhentäminen voi piilottaa tai poistaa vanhaa historiaa. Jatketaanko?'))return;historyAction('/api/history/settings',{key,value});});
 h$('history-export').onclick=()=>{const csv=historyCsv();const url=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));const a=document.createElement('a');a.href=url;a.download='versovahti-historia.csv';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);};
 historyLoad();
}

if(h$('soil-chart')&&!h$('history-refresh')) historyLoad();

if(h$("soil-chart"))setInterval(historyLoad,300000);
if(h$("history-storage"))setInterval(()=>{if(!historyBusy)enqueue(historyStatus).catch(()=>{});},15000);
