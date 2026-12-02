const fs=require('node:fs'),assert=require('node:assert/strict');
const rows=fs.readFileSync('partitions.csv','utf8').split(/\r?\n/).filter(l=>l.trim()&&!l.trim().startsWith('#')).map(l=>{const c=l.split(',').map(x=>x.trim());return {name:c[0],type:c[1],offset:Number(c[3]),size:Number(c[4])};});
for(let i=0;i<rows.length;i++){const r=rows[i];assert.equal(r.offset%4096,0);assert.equal(r.size%4096,0);assert.ok(r.offset+r.size<=0x1000000);if(i)assert.ok(rows[i-1].offset+rows[i-1].size<=r.offset);}
assert.deepEqual(rows.find(r=>r.name==='nvs'),{name:'nvs',type:'data',offset:0x9000,size:0x5000});
for(const name of ['app0','app1']){const r=rows.find(r=>r.name===name);assert.equal(r.offset%65536,0);assert.equal(r.size,3*1024*1024);}
assert.equal(rows.find(r=>r.name==='spiffs').size,0x9e0000);
console.log('PASS: N16R8 partitions, 16 MiB bounds, OTA alignment and preserved NVS.');
