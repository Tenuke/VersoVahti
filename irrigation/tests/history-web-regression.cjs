const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createPreview}=require('../tools/preview-web.cjs');const {chromium}=require('C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async()=>{const server=createPreview();await new Promise(r=>server.listen(0,'127.0.0.1',r));let browser;
try{browser=await chromium.launch({headless:true,channel:'msedge'});for(const width of [390,768,1440]){
 const page=await browser.newPage({viewport:{width,height:1000}});const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.goto(`http://127.0.0.1:${server.address().port}/history.html`);await page.waitForFunction(()=>document.querySelectorAll('#soil-chart svg circle').length>0);
 assert.equal(await page.locator('#temperature-chart svg').count(),1);assert.equal(await page.locator('#humidity-chart svg').count(),1);
 assert.equal(await page.locator('[name="hours"] option').count(),7);assert.equal(await page.locator('#history-events tr').count(),1);
 assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
 page.once('dialog',d=>d.accept());await page.locator('[data-save="raw"]').click();await page.getByText(/Pyyntö hyväksytty/).waitFor();
 await page.locator('#history-save').click();const download=page.waitForEvent('download');await page.locator('#history-export').click();assert.equal((await download).suggestedFilename(),'versovahti-historia.csv');
 await page.screenshot({path:path.join(require('../tools/project-paths.cjs').buildPath('.build-web-ui'),`history-${width}.png`),fullPage:true});
 // Date and boot filters must apply to events as well as measurement charts.
 await page.evaluate(()=>{
   const base=historyRows[0],now=Math.floor(Date.now()/1000);
   historyRows=[];
   for(const [boot,utc] of [[1,now-3600],[1,now-172800],[2,0]])for(const type of [1,3]){
     const row=[...base];row[0]=historyRows.length+1;row[1]=boot;row[3]=utc;row[4]=type;historyRows.push(row);
   }
   document.querySelector('#history-boot').add(new Option('Ilman kellonaikaa','2'));historyDraw();
 });
 assert.equal(await page.locator('#history-events tr').count(),1);
 assert.equal(await page.locator('#soil-chart circle[r="3"]').count(),1);
 await page.selectOption('#history-range','0');
 assert.equal(await page.locator('#history-events tr').count(),2);
 assert.equal(await page.locator('#soil-chart circle[r="3"]').count(),2);
 await page.evaluate(()=>{
   const input=document.querySelector('#history-from');
   input.value=new Date(Date.now()-7200000-new Date().getTimezoneOffset()*60000).toISOString().slice(0,16);
   input.dispatchEvent(new Event('change'));
 });
 assert.equal(await page.locator('#history-events tr').count(),1);
 await page.selectOption('#history-boot','2');
 assert.equal(await page.locator('#history-events tr').count(),1);
 assert.match(await page.locator('#history-events').textContent(),/Käynnistys 2/);
 let raw=30;
 await page.route('**/api/history/status',async route=>{const response=await route.fetch();const data=await response.json();data.settings.raw=raw;await route.fulfill({response,json:data});});
 await page.evaluate(()=>enqueue(historyStatus));
 assert.equal(await page.locator('[name="raw"]').inputValue(),'30');
 await page.locator('[name="raw"]').fill('45');raw=60;
 await page.evaluate(()=>enqueue(historyStatus));
 assert.equal(await page.locator('[name="raw"]').inputValue(),'45');
 assert.match(await page.locator('#history-current-raw').textContent(),/60.*tallentamatta/);
 assert.deepEqual(errors,[]);await page.close();
}console.log('PASS: history charts, responsive layouts, settings, save request and CSV across three screen sizes.');}
finally{if(browser)await browser.close();await new Promise(r=>server.close(r));}})().catch(e=>{console.error(e);process.exitCode=1;});
