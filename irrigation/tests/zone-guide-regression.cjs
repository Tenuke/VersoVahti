const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createPreview}=require('../tools/preview-web.cjs');const {chromium}=require(process.env.PLAYWRIGHT_PATH||'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async()=>{const server=createPreview();await new Promise(r=>server.listen(0,'127.0.0.1',r));let browser,checks=0;
try{browser=await chromium.launch({headless:true,channel:'msedge'});for(const width of [390,768,1440]){
 const page=await browser.newPage({viewport:{width,height:1000}});await page.goto('http://127.0.0.1:'+server.address().port+'/help.html');
 assert.equal(await page.locator('#boxes>section').count(),6);checks++;
 assert.match(await page.locator('#boxes').textContent(),/juuriston anturi ensimmäiseksi.*70 %/);assert.match(await page.locator('#boxes').textContent(),/39 %.*45 %/);checks++;
 assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);checks++;
 const tables=await page.locator('#boxes table').evaluateAll(tables=>tables.every(t=>t.scrollWidth<=t.clientWidth+1));assert.equal(tables,true);checks++;
 await page.locator('#boxes table').first().screenshot({path:path.join(require('../tools/project-paths.cjs').buildPath('.build-web-ui'),'help-zones-table-'+width+'.png')});await page.close();}
 for(const file of ['docs/Versovahdin_kasikirja_19.pdf','docs/Laatikkokastelun_kayttoohje.pdf','docs/Laatikkokastelun_kayttoohje.html'])assert.ok(fs.statSync(path.join(__dirname,'..',file)).size>1000);
 console.log('PASS: '+checks+' zone guide content/layout browser checks and published guide artifacts.');
}finally{if(browser)await browser.close();await new Promise(r=>server.close(r));}})().catch(e=>{console.error(e);process.exitCode=1;});
