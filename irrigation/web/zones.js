'use strict';
// Rendering and user intent only. The firmware validates and executes every change.
(() => {
  const names = ['Keskiarvo', 'Kuivin kohta', 'Märin kohta · molempien oltava kuivia', 'Painotettu keskiarvo'];
  const reasons = { idle:'Odottaa automaattitarkistusta', disabled:'Laatikko pois käytöstä', pump_disabled:'Pumpun käyttölupa puuttuu',
    sensor_disabled:'Anturin käyttölupa puuttuu', config_error:'Asetusvirhe estää kastelun', tank_low:'Säiliövahti estää automaattikastelun',
    maintenance:'Historian ylläpito estää kastelun', sensor_error:'Anturivika estää automaattikastelun', module_error:'Mittausmoduulin vika',
    stale:'Automaattimittaus vanhentui', confirming:'Kuivuutta vahvistetaan', wet:'Kosteus ei alita käynnistysrajaa', cooldown:'Kastelun jälkitauko',
    watering:'Automaattikastelu', target_reached:'Tavoitekosteus saavutettiin', max_time:'Pumpun turva-aika täyttyi', command:'Pysäytyskomento',
    manual:'Laatikon käsikastelu', legacy_manual:'Vanha yhteinen käsijakso', shared:'Yhteiskastelun asetukset ovat käytössä' };
  let config = null, baseline = '', boot = null, showShared = false;
  const editor = $('zone-editor'), cards = $('zone-cards');
  function node(tag, text, className) { const e = document.createElement(tag); if (text) e.textContent = text; if (className) e.className = className; return e; }
  function field(parent, id, key, label, choices, min, max) {
    const wrap=node('label',label), input=node(choices?'select':'input');input.name=key;input.id='zone-'+id+'-'+key;
    if(choices)choices.forEach(([value,text])=>{const option=node('option',text);option.value=value;input.append(option);});
    else {input.type=key==='name'?'text':key==='enabled'?'checkbox':'number';if(input.type==='text')input.maxLength=32;
      else if(input.type==='number'){input.min=min;input.max=max;input.step=1;input.inputMode='numeric';}input.required=input.type!=='checkbox';}
    wrap.append(input);parent.append(wrap);return input;
  }
  function createEditor() {
    const title=node('h2','Kastelutapa ja laatikot');title.id='alueet';editor.append(title);
    editor.append(node('p','Yhteiskastelu käyttää nykyisiä yhteisiä asetuksia. Laatikkokastelussa jokainen laatikko käyttää omaa pumppua ja 1–2 anturia. Muutokset tallennetaan yhdessä.'));
    const reveal=node('button','Näytä yhteiskastelun asetukset');reveal.type='button';reveal.id='zone-shared-show';reveal.onclick=()=>{showShared=!showShared;reveal.textContent=showShared?'Piilota yhteiskastelun asetukset':'Näytä yhteiskastelun asetukset';if(lastState)render(lastState);};editor.append(reveal);
    const current=node('p');current.id='zone-current';current.setAttribute('role','status');editor.append(current);
    const form=node('form');form.id='zone-settings';form.dataset.dirty='false';
    field(form,'mode','mode','Kastelutapa',[['shared','Yhteiskastelu'],['per_zone','Laatikkokohtainen kastelu']]);
    const grid=node('div',null,'zone-grid');
    for(let id=0;id<4;id++) {
      const box=node('fieldset');box.dataset.zone=id;box.append(node('legend','Laatikko '+(id+1)+' · tunnus '+id));
      field(box,id,'enabled','Laatikko käytössä');field(box,id,'name','Laatikon nimi');
      field(box,id,'pump','Pumppu',[0,1,2,3].map(v=>[v,'Pumppu '+v]));
      field(box,id,'sensor0','Ensimmäinen anturi',[0,1,2,3,4,5,6,7].map(v=>[v,'Anturi '+v]));
      field(box,id,'sensor1','Toinen anturi',[[-1,'Ei toista anturia'],...[0,1,2,3,4,5,6,7].map(v=>[v,'Anturi '+v])]);
      field(box,id,'calculation','Kosteuden laskenta',names.map((n,i)=>[i,n]));
      const weight=field(box,id,'weight','Ensimmäisen anturin paino %',null,0,100);weight.parentElement.className='zone-weight';
      const ratio=node('p',null,'zone-ratio');box.append(ratio);
      field(box,id,'threshold','Käynnistysraja %',null,0,99);field(box,id,'target','Tavoitekosteus %',null,1,100);
      field(box,id,'cooldown','Jälkitauko sekuntia',null,1,86400);
      field(box,id,'failure','Anturivian toiminta',[[0,'Estä automaattikastelu'],[1,'Käytä yhtä ehjää anturia']]);
      const saved=node('p',null,'zone-saved');box.append(saved);grid.append(box);
    }
    form.append(grid);
    const help=node('p','Painotus kuvaa anturien sijainnin merkitystä, esimerkiksi juuristo 70 % ja reuna 30 %. Se ei korjaa väärää kalibrointia. Yhdellä anturilla käytetään sen arvoa.');form.append(help);
    const draft=node('p');draft.id='zone-draft';draft.setAttribute('role','status');form.append(draft);
    const save=node('button','Tallenna alueasetukset');save.type='submit';save.id='zone-save';
    const reset=node('button','Lataa laitteen arvot');reset.type='button';reset.id='zone-reload';form.append(save,reset);editor.append(form);
    reset.onclick=()=>{if(config){fill(config);controls();}};
    form.addEventListener('input',()=>{form.dataset.dirty='true';draft.textContent='Muokattu · tallentamatta';updateRatios();controls();});
    form.addEventListener('submit',saveSettings);
    const dialog=node('dialog');dialog.id='zone-change-dialog';dialog.setAttribute('aria-labelledby','zone-change-title');
    const decision=node('form');decision.method='dialog';const heading=node('h2','Pysäytetäänkö kastelu?');heading.id='zone-change-title';
    const detail=node('p');detail.id='zone-change-detail';const cancel=node('button','Peruuta');cancel.value='cancel';
    const accept=node('button');accept.id='zone-change-accept';accept.value='apply';const stop=node('button','Pysäytä kaikki nyt');stop.type='button';stop.className='stop';stop.onclick=()=>$('stop-all').click();decision.append(heading,detail,cancel,accept,stop);dialog.append(decision);document.body.append(dialog);
  }
  function input(id,key){return $('zone-'+id+'-'+key);}
  function updateRatios(){if(!editor)return;for(let i=0;i<4;i++){
    const single=Number(input(i,'sensor1').value)===-1,weighted=Number(input(i,'calculation').value)===3;
    input(i,'weight').parentElement.hidden=single||!weighted;
    editor.querySelector('[data-zone="'+i+'"] .zone-ratio').textContent=single?'Päätös perustuu ainoan anturin arvoon.':weighted?('Ensimmäinen '+input(i,'weight').value+' % · toinen '+(100-Number(input(i,'weight').value))+' %.'):'';
  }}
  function fill(value){
    $('zone-settings').elements.mode.value=value.mode;
    value.zones.forEach((z,i)=>{for(const key of ['enabled','name','pump','calculation','threshold','target']){
      const e=input(i,key);if(key==='enabled')e.checked=z.enabled;else e.value=z[key];}
      input(i,'sensor0').value=z.sensors[0];input(i,'sensor1').value=z.sensors[1]??-1;
      input(i,'weight').value=z.first_weight_percent;input(i,'cooldown').value=z.cooldown_seconds;input(i,'failure').value=z.sensor_failure;
    });
    baseline=JSON.stringify(value);$('zone-settings').dataset.dirty='false';$('zone-draft').textContent='';updateRatios();
  }
  function candidate(){
    const value={mode:$('zone-settings').elements.mode.value,zones:[]},pumps=new Set(),sensors=new Set();
    for(let id=0;id<4;id++) {
      const get=key=>Number(input(id,key).value),second=get('sensor1');
      const z={id,enabled:input(id,'enabled').checked,name:input(id,'name').value,pump:get('pump'),sensors:[get('sensor0')],calculation:get('calculation'),first_weight_percent:get('weight'),threshold:get('threshold'),target:get('target'),cooldown_seconds:get('cooldown'),sensor_failure:get('failure')};
      if(second>=0)z.sensors.push(second);
      if(!z.name || new TextEncoder().encode(z.name).length>32 || /[\x00-\x1f\x7f]/.test(z.name))throw Error('Laatikon nimi saa sisältää enintään 32 UTF-8-tavua eikä ohjausmerkkejä.');
      if(z.target<=z.threshold)throw Error('Jokaisen laatikon tavoitekosteuden pitää olla käynnistysrajaa suurempi.');
      if(z.sensors.length===2 && z.sensors[0]===z.sensors[1])throw Error('Valitse laatikolle eri anturit.');
      if(z.enabled){if(pumps.has(z.pump)||z.sensors.some(s=>sensors.has(s)))throw Error('Käytössä olevat laatikot tarvitsevat eri pumput ja anturit.');pumps.add(z.pump);z.sensors.forEach(s=>sensors.add(s));}
      value.zones.push(z);
    }
    if(value.mode==='per_zone'&&!value.zones.some(z=>z.enabled))throw Error('Ota vähintään yksi laatikko käyttöön.');
    return value;
  }
  async function stopDecision(changingMode,deadline,intent){
    const dialog=$('zone-change-dialog');if(intent!==epoch||Date.now()>=deadline)return false;
    $('zone-change-detail').textContent='Muutos tarvitsee käynnissä olevan kastelun pysäytyksen. Vain tarvittavat pumput pysäytetään. Jälkitauot säilyvät. Vahvistus on voimassa enintään 30 sekuntia alkuperäisestä ehdotuksesta.';
    $('zone-change-accept').textContent=changingMode?'Pysäytä kastelu ja vaihda tila':'Pysäytä tarvittavat pumput ja tallenna';
    dialog.returnValue='cancel';dialog.showModal();
    const timeout=setTimeout(()=>{if(dialog.open)dialog.close('expired');},Math.max(0,deadline-Date.now()));
    const choice=await new Promise(resolve=>dialog.addEventListener('close',()=>resolve(dialog.returnValue),{once:true}));clearTimeout(timeout);
    if(choice==='expired')throw Error('Vahvistus vanhentui. Tarkista asetukset ja aloita tallennus uudelleen.');
    return choice==='apply'&&intent===epoch;
  }
  async function saveSettings(event){
    event.preventDefault();if(pendingCommands||!fresh()||!$('zone-settings').reportValidity())return;
    let target;try{target=candidate();if(JSON.stringify(config)!==baseline)throw Error('Laitteen alueasetukset ovat muuttuneet muualta. Lataa laitteen arvot ennen uutta muokkausta.');}catch(e){notice(e.message);return;}
    const intent=epoch,changingMode=target.mode!==config.mode;let token=null,deadline=0,applied=false;
    pendingCommands++;updateControls();
    const send=(path,body)=>enqueue(async()=>{await ensureSession();if(intent!==epoch||!fresh())throw Error('Yhteys tai laitetila muuttui. Tarkista tila ennen uutta tallennusta.');return request(path,body);});
    try {
      const began=Date.now(),prepared=await send('/api/zones/prepare',target);token=prepared.confirmation;deadline=began+prepared.valid_for_ms;
      let stop=false;
      if(prepared.requires_stop){stop=await stopDecision(changingMode,deadline,intent);if(!stop){notice('Muutos peruutettu.');return;}}
      if(Date.now()>=deadline)throw Error('Vahvistus vanhentui. Aloita tallennus uudelleen.');
      try {await send('/api/zones/commit',{confirmation:token,stop});}
      catch(e){if(e.code!=='zone_stop_confirmation_required'||stop)throw e;
        stop=await stopDecision(changingMode,deadline,intent);if(!stop){notice('Muutos peruutettu.');return;}
        await send('/api/zones/commit',{confirmation:token,stop:true});}
      applied=true;$('zone-settings').dataset.dirty='false';notice('Alueasetukset tallennettu.',true);
    }catch(e){notice(e.message);}
    finally {
      if(token&&!applied&&intent===epoch&&fresh())await enqueue(()=>request('/api/zones/cancel',{confirmation:token})).catch(()=>{});
      await enqueue(poll);pendingCommands--;updateControls();
    }
  }
  function renderCards(data){
    if(!cards)return;cards.hidden=data.irrigation_mode!=='per_zone';if(cards.hidden)return;
    if(!cards.children.length)for(let id=0;id<4;id++){
      const card=node('article',null,'zone-card');card.dataset.zone=id;card.append(node('h3'),node('p',null,'zone-reason'),node('p',null,'zone-reading'),node('p',null,'zone-timing'),node('p',null,'zone-fallback'),node('p',null,'zone-stop'));
      if(document.body.dataset.page==='pumps')for(const action of ['on','off']){const b=node('button',action==='on'?'Käynnistä laatikko':'Pysäytä laatikko');b.type='button';b.dataset.zoneAction=action;b.onclick=()=>manual(id,action);card.append(b);}
      cards.append(card);
    }
    (data.zone_runtime||[]).forEach(z=>{const card=cards.querySelector('[data-zone="'+z.id+'"]');if(!card)return;
      card.querySelector('h3').textContent=z.name+' · pumppu '+z.pump;
      card.querySelector('.zone-reason').textContent=(reasons[z.reason]||z.reason)+(z.reason==='confirming'?' '+z.dry_confirmed+'/'+z.dry_required:'');
      card.querySelector('.zone-reading').textContent=z.moisture===null?'Ei päätöskosteuden mittausta':('Päätöskosteus '+z.moisture+' % · mittaus '+age(z.measurement_age_ms)+' sitten'+(!z.moisture_valid?' · vanhentunut':''));
      card.querySelector('.zone-timing').textContent='Rajat '+z.threshold+' / '+z.target+' %'+(z.output_on?' · turva-aikaa '+Math.ceil(z.pump_remaining_ms/1000)+' s':z.cooldown_remaining_ms?' · jälkitaukoa '+Math.ceil(z.cooldown_remaining_ms/1000)+' s':'');
      card.querySelector('.zone-fallback').textContent=z.fallback?'Varatoiminta: vain anturi '+z.used_sensors.join(', ')+' ohjaa automatiikkaa.':'';
      card.querySelector('.zone-stop').textContent=z.last_stop?'Viimeisin pysäytys: '+(reasons[z.last_stop.reason]||z.last_stop.reason)+' · '+age(z.last_stop.age_ms)+' sitten.':'';
    });
  }
  async function manual(id,action){
    if(pendingCommands||action==='on'&&!fresh())return;
    const z=lastState?.zone_runtime?.find(z=>z.id===id);if(!z)return;
    const intent=epoch;
    if(action==='on') {
      const dialog=$('start-dialog');$('start-target').textContent=z.name+' · pumppu '+z.pump+'. Muut laatikot voivat jatkaa kastelua.';
      dialog.returnValue='cancel';dialog.showModal();const choice=await new Promise(resolve=>dialog.addEventListener('close',()=>resolve(dialog.returnValue),{once:true}));
      if(choice!=='start'||intent!==epoch||!fresh())return;
    }
    pendingCommands++;updateControls();await enqueue(async()=>{try{await ensureSession();if(intent!==epoch)return;
      const ticket=await request('/api/zones/ticket',{id,action});if(intent!==epoch)return;
      await request('/api/zones/manual',{ticket:ticket.ticket});notice('Laatikon komento hyväksytty.',true);
    }catch(e){notice(e.message);}finally{await poll();pendingCommands--;updateControls();}});
  }
  function render(data){
    if(boot&&boot!==data.boot_id&&editor){$('zone-settings').dataset.dirty='false';baseline='';}
    boot=data.boot_id;renderCards(data);
    if(editor&&data.zone_control){config=structuredClone(data.zone_control);const form=$('zone-settings');
      if(form.dataset.dirty!=='true')fill(config);
      $('zone-current').textContent='Laitteessa: '+(config.mode==='per_zone'?'Laatikkokohtainen kastelu':'Yhteiskastelu')+(data.zone_control_available?'':' · laatikkotilan käyttöönotto ei ole vielä saatavilla.');
      config.zones.forEach((z,i)=>editor.querySelector('[data-zone="'+i+'"] .zone-saved').textContent='Laitteessa: '+z.name+' · pumppu '+z.pump+' · anturit '+z.sensors.join(', ')+' · rajat '+z.threshold+'/'+z.target+' % · tauko '+z.cooldown_seconds+' s');
      if(form.dataset.dirty==='true'&&baseline!==JSON.stringify(config))$('zone-draft').textContent='Laitteen asetukset muuttuivat muualta. Oma luonnos säilyy; lataa laitteen arvot ennen tallennusta.';
    }
    const perZone=data.irrigation_mode==='per_zone';
    document.querySelectorAll('[data-shared-settings]').forEach(e=>e.hidden=perZone&&!showShared);
    const sharedCooldown=$('setting-cooldown')?.closest('form');if(sharedCooldown)sharedCooldown.hidden=perZone&&!showShared;
    if($('zone-shared-show'))$('zone-shared-show').hidden=!perZone;
    if($('zone-shared-note'))$('zone-shared-note').hidden=!perZone;
  }
  function controls(){
    const allowed=fresh()&&!pendingCommands&&!lastState?.config_load_failed;
    if(editor){const form=$('zone-settings'),blocked=!allowed||!config||!lastState?.zone_settings_ready;
      form.querySelectorAll('input,select').forEach(e=>e.disabled=blocked);
      form.elements.mode.querySelector('[value="per_zone"]').disabled=!lastState?.zone_control_available;
      $('zone-save').disabled=blocked||form.dataset.dirty!=='true';$('zone-reload').disabled=!!pendingCommands||!config;
    }
    if(cards)cards.querySelectorAll('[data-zone-action]').forEach(b=>{const id=Number(b.closest('[data-zone]').dataset.zone),z=lastState?.zone_runtime?.find(z=>z.id===id),p=lastState?.pumps?.find(p=>p.id===z?.pump);
      b.disabled=b.dataset.zoneAction==='on'?(!allowed||!z?.enabled||!p?.enabled||z.output_on||lastState?.legacy_manual):!!pendingCommands;});
  }
  if(editor)createEditor();
  if($('start-dialog')){const stop=node('button','Pysäytä kaikki nyt');stop.type='button';stop.className='stop';stop.onclick=()=>$('stop-all').click();$('start-dialog').append(stop);}
  window.irrigationZones={render,controls};if(lastState){render(lastState);controls();}
})();
