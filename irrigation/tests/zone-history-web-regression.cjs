const assert=require('node:assert/strict');const {createPreview}=require('../tools/preview-web.cjs');
const {chromium}=require(process.env.PLAYWRIGHT_PATH||'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async()=>{let browser;const server=createPreview();await new Promise(r=>server.listen(0,'127.0.0.1',r));let checks=0;
try{browser=await chromium.launch({headless:true,channel:'msedge'});for(const width of [390,768,1440]){const page=await browser.newPage({viewport:{width,height:1000}}),errors=[];page.on('pageerror',e=>errors.push(e.message));
await page.goto('http://127.0.0.1:'+server.address().port+'/history.html');await page.waitForFunction(()=>historyRows.length>0);
await page.evaluate(()=>{const now=Math.floor(Date.now()/1000),make=(seq,type,valid,reason,values)=>[seq,1,100+seq,now-100+seq,type,0,0,reason,valid,...values];
const name='=Juuristo',bytes=new TextEncoder().encode(name),words=Array(12).fill(0);bytes.forEach((b,i)=>words[Math.floor(i/2)]|=b<<((i%2)*8));
const v=[0,2,39,40,60,3,70,4,5,600,0,1,1,1];
historyRows=[make(1,15,0,0,[0,bytes.length,...words]),make(2,14,0,0,v),make(3,12,1,0,v),make(4,12,0,7,[...v.slice(0,2),-1,...v.slice(3)]),make(5,13,0,14,v)];historyDraw();document.querySelector('#history-series').value='z:0';historyDraw();});
assert.equal(await page.locator('#soil-chart circle[r="3"]').count(),1);assert.match(await page.locator('#soil-chart circle[r="3"] title').textContent(),/=Juuristo.*pumppu 2.*39/);checks++;
assert.match(await page.locator('#history-events').textContent(),/=Juuristo.*Tavoitekosteus/);assert.match(await page.locator('#history-events').textContent(),/Alueen 0 asetukset/);checks++;
const csv=await page.evaluate(()=>historyCsv());const rows=csv.split('\n');assert.match(rows[0],/zone_id,zone_name,zone_pump/);assert.match(csv,/'=Juuristo/);assert.equal(rows[1].split(',').length,37);assert.match(rows[3],/"0","'=Juuristo","2","39","40","60","3","70","4","5","600","1","1","per_zone"/);checks++;
assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);assert.deepEqual(errors,[]);checks++;await page.close();}
console.log('PASS: '+checks+' zone history chart/event/CSV browser checks.');}finally{if(browser)await browser.close();await new Promise(r=>server.close(r));}})().catch(e=>{console.error(e);process.exitCode=1;});
