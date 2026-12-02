// Browser behavior against a local mock, not ESP32 or physical pump validation.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createPreview}=require('../tools/preview-web.cjs');
const {chromium}=require(process.env.PLAYWRIGHT_PATH||'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async()=>{let browser,checks=0;const dir=require('../tools/project-paths.cjs').buildPath('.build-web-ui');fs.mkdirSync(dir,{recursive:true});
try{browser=await chromium.launch({headless:true,channel:process.env.PLAYWRIGHT_CHANNEL||'msedge'});
for(const width of [390,768,1440]){
 const server=createPreview();await new Promise(r=>server.listen(0,'127.0.0.1',r));const url='http://127.0.0.1:'+server.address().port;
 const page=await browser.newPage({viewport:{width,height:1000}}),errors=[];page.on('pageerror',e=>errors.push(e.message));
 const posts=[];page.on('request',r=>{if(r.method()==='POST'&&r.url().includes('/api/zones/'))posts.push(r.url().split('/').at(-1));});
 try{
 await page.goto(url+'/settings.html');await page.waitForFunction(()=>!document.querySelector('#zone-mode-mode').disabled);
 assert.equal(await page.locator('#zone-settings fieldset').count(),4);assert.equal(await page.locator('#zone-0-sensor0').inputValue(),'0');assert.equal(await page.locator('#zone-1-sensor1').inputValue(),'3');checks++;
 const permissions=server.preview.pumps.map(p=>p.enabled);
 await page.selectOption('#zone-0-calculation','3');await page.fill('#zone-0-weight','70');await page.fill('#zone-0-name','<b>Juuristo</b>');
 await page.locator('#zone-save').click();await page.getByText('Alueasetukset tallennettu.',{exact:true}).waitFor();
 assert.equal(server.preview.zonePreview.settings().zones[0].first_weight_percent,70);assert.equal(server.preview.zonePreview.settings().zones[0].name,'<b>Juuristo</b>');checks++;
 await page.fill('#zone-0-threshold','60');const before=posts.length;await page.locator('#zone-save').click();await page.getByText(/Jokaisen laatikon tavoitekosteuden/).waitFor();assert.equal(posts.length,before);checks++;
 await page.locator('#zone-reload').click();await page.selectOption('#zone-0-sensor1','-1');assert.equal(await page.locator('#zone-0-weight').isVisible(),false);await page.locator('#zone-save').click();await page.waitForFunction(()=>document.querySelector('#zone-settings').dataset.dirty==='false');assert.deepEqual(server.preview.zonePreview.settings().zones[0].sensors,[0]);checks++;
 server.preview.pumps[0].output_on=true;
 await page.selectOption('#zone-mode-mode','per_zone');await page.locator('#zone-save').click();await page.getByRole('dialog',{name:'Pysäytetäänkö kastelu?'}).waitFor();
 await page.getByRole('button',{name:'Peruuta',exact:true}).click();await page.getByText('Muutos peruutettu.',{exact:true}).waitFor();assert.equal(server.preview.zonePreview.settings().mode,'shared');assert.equal(server.preview.pumps[0].output_on,true);checks++;
 await page.locator('#zone-save').click();await page.getByRole('button',{name:'Pysäytä kastelu ja vaihda tila',exact:true}).click();await page.waitForFunction(()=>document.querySelector('#zone-settings').dataset.dirty==='false');
 assert.equal(server.preview.zonePreview.settings().mode,'per_zone');assert.equal(server.preview.pumps[0].output_on,false);assert.deepEqual(server.preview.pumps.map(p=>p.enabled),permissions);assert.equal(await page.locator('[data-key="cooldown"]').isVisible(),false);checks++;
 assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);checks++;
 // A concurrent change must preserve the local draft and require a reload.
 await page.fill('#zone-0-name','Oma luonnos');server.preview.zonePreview.settings().zones[1].name='Muualta muutettu';await page.evaluate(()=>enqueue(poll));
 assert.equal(await page.locator('#zone-0-name').inputValue(),'Oma luonnos');await page.locator('#zone-save').click();await page.getByText(/Laitteen alueasetukset ovat muuttuneet muualta/).waitFor();checks++;
 await page.locator('#zone-reload').click();
 // Expired and cancelled confirmations cannot apply a setting.
 server.preview.pumps[0].output_on=true;await page.fill('#zone-0-threshold','30');await page.locator('#zone-save').click();await page.locator('#zone-change-dialog[open]').waitFor();server.preview.zonePreview.expire();
 await page.locator('#zone-change-accept').click();await page.getByText(/Vahvistus vanhentui/).waitFor();assert.equal(server.preview.zonePreview.settings().zones[0].threshold,35);assert.equal(server.preview.pumps[0].output_on,true);checks++;
 await page.locator('#zone-save').click();await page.locator('#zone-change-dialog[open]').waitFor();await page.getByRole('button',{name:'Pysäytä kaikki nyt',exact:true}).click();await page.getByText('Pysäytyskomento hyväksytty.',{exact:true}).waitFor();assert.equal(server.preview.pumps.some(p=>p.output_on),false);assert.equal(server.preview.zonePreview.settings().zones[0].threshold,35);checks++;
 await page.goto(url+'/pumps.html');await page.waitForSelector('#zone-cards:not([hidden])');const card=page.locator('#zone-cards [data-zone="0"]');
 assert.equal(await card.locator('h3 b').count(),0);assert.match(await card.locator('h3').textContent(),/<b>Juuristo<\/b>/);checks++;
 await card.getByRole('button',{name:'Käynnistä laatikko',exact:true}).click();await page.getByRole('dialog').waitFor();await page.locator('#start-dialog').getByRole('button',{name:'▶ Käynnistä',exact:true}).click();await page.getByText('Laatikon komento hyväksytty.',{exact:true}).waitFor();assert.equal(server.preview.pumps[0].output_on,true);checks++;
 server.preview.pumps[1].output_on=true;await card.getByRole('button',{name:'Pysäytä laatikko',exact:true}).click();await page.waitForFunction(()=>!document.querySelector('#zone-cards [data-zone="0"] [data-zone-action="on"]').disabled);assert.equal(server.preview.pumps[0].output_on,false);assert.equal(server.preview.pumps[1].output_on,true);checks++;
 server.preview.zonePreview.settings().zones[0].sensors=[0,1];server.preview.zonePreview.settings().zones[0].sensor_failure=1;server.preview.sensors[0].valid=false;await page.evaluate(()=>enqueue(poll));
 assert.match(await card.locator('.zone-fallback').textContent(),/Varatoiminta: vain anturi 1/);checks++;
 await page.evaluate(()=>{updatedAt=0;updateControls();});assert.equal(await card.locator('[data-zone-action="on"]').isDisabled(),true);assert.equal(await card.locator('[data-zone-action="off"]').isDisabled(),false);checks++;
 await page.evaluate(()=>enqueue(poll));await page.evaluate(()=>scrollTo(0,0));await page.screenshot({path:path.join(dir,'zones-pumps-'+width+'.png'),fullPage:true});
 await page.goto(url+'/setup.html#vaihe-3');await page.waitForSelector('#zone-settings');await page.waitForFunction(()=>!document.querySelector('#zone-mode-mode').disabled);assert.equal(await page.locator('#zone-settings fieldset').count(),4);assert.equal(await page.locator('[data-zone-action="on"]').count(),0);checks++;
 await page.goto(url+'/settings.html');await page.waitForFunction(()=>!document.querySelector('#zone-mode-mode').disabled);await page.screenshot({path:path.join(dir,'zones-settings-'+width+'.png'),fullPage:true});
 server.preview.config.mode=1;server.preview.sensors.forEach((s,i)=>s.enabled=i<2);await page.evaluate(()=>enqueue(poll));
 await page.selectOption('#zone-mode-mode','shared');await page.locator('#zone-save').click();await page.getByText(/Yhteiskastelun karsittu keskiarvo vaatii/).waitFor();assert.equal(server.preview.zonePreview.settings().mode,'per_zone');checks++;
 await page.locator('#zone-shared-show').click();assert.equal(await page.locator('[data-key="mode"]').isVisible(),true);await page.selectOption('#setting-mode','0');await page.locator('[data-key="mode"] button').click();await page.waitForFunction(()=>document.querySelector('[data-key="mode"]').dataset.dirty==='false');assert.equal(server.preview.config.mode,0);checks++;
 await page.locator('#zone-reload').click();
 server.preview.flags.zoneUnavailable=true;await page.evaluate(()=>enqueue(poll));assert.equal(await page.locator('#zone-mode-mode option[value="per_zone"]').evaluate(e=>e.disabled),true, JSON.stringify({errors,state:await page.evaluate(()=>({available:lastState?.zone_control_available,pendingCommands,option:document.querySelector('#zone-mode-mode option[value="per_zone"]').disabled,selected:document.querySelector('#zone-mode-mode').value}))}));checks++;
 if(width===1440){server.preview.flags.zoneUnavailable=false;await page.evaluate(()=>enqueue(poll));await page.fill('#zone-0-name','Katkossa tallennettu');let commits=0;
 await page.route('**/api/zones/commit',async route=>{commits++;await route.fetch();await route.abort();});
 await page.locator('#zone-save').click();await page.getByText(/Vastausta ei saatu/).waitFor();
 assert.equal(commits,1);assert.equal(server.preview.zonePreview.settings().zones[0].name,'Katkossa tallennettu');assert.equal(await page.locator('#zone-settings').getAttribute('data-dirty'),'true');checks++;
 await page.unroute('**/api/zones/commit');}
 assert.deepEqual(errors,[]);
 }finally{await page.close();await new Promise(r=>server.close(r));}
}
console.log('PASS: '+checks+' zone browser checks at three sizes (mock device).');
}finally{if(browser)await browser.close();}})().catch(e=>{console.error(e);process.exitCode=1;});
