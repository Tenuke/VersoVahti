const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { createPreview } = require('../tools/preview-web.cjs');
const { chromium } = require(process.env.PLAYWRIGHT_PATH || 'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async () => {
  const browser = await chromium.launch({ headless: true, channel: process.env.PLAYWRIGHT_CHANNEL || 'msedge' });
  let cases = 0;
  fs.mkdirSync(require('../tools/project-paths.cjs').buildPath('.build-web-ui'), { recursive: true });
  try {
    for (const [name, viewport] of [['phone', { width: 390, height: 844 }], ['tablet', { width: 768, height: 1024 }], ['desktop', { width: 1440, height: 900 }]]) {
      const server = createPreview(); await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
      const page = await browser.newPage({ viewport }); const errors = [];
      page.on('pageerror', error => errors.push(error.message));
      try {
        const url = `http://127.0.0.1:${server.address().port}`;
        await page.goto(url + '/system.html');
        await page.waitForFunction(() => document.querySelector('#alarm-output-status').textContent === 'Pois käytöstä');
        assert.equal(await page.locator('#alarm-test').isDisabled(), true); cases++;
        assert.equal(await page.locator('#alarms').isVisible(), false); cases++;
        server.preview.flags.alarmMutedBySwitch = true; server.preview.config.alarm_output_enabled = true;
        await page.waitForFunction(() => !document.querySelector('#alarm-muted-note').hidden);
        assert.equal(await page.locator('#alarms').isVisible(), true);
        assert.equal(await page.locator('#alarm-test').isDisabled(), true); cases++;
        const session = await (await fetch(url + '/api/session')).json();
        const rejected = await fetch(url + '/api/alarm/test', { method: 'POST', headers: { 'Content-Type': 'application/json', 'X-CSRF-Token': session.csrf }, body: '{}' });
        assert.equal(rejected.status, 409); assert.equal((await rejected.json()).error, 'alarm_output_muted'); cases++;
        await page.screenshot({ path: path.join(require('../tools/project-paths.cjs').buildPath('.build-web-ui'), `alarm-muted-${name}.png`), fullPage: true });
        server.preview.flags.alarmMutedBySwitch = false;
        await page.waitForFunction(() => document.querySelector('#alarm-muted-note').hidden);
        assert.equal(await page.locator('#alarms').isVisible(), false); cases++;
        server.preview.sensors[0].last_attempt_valid = false;
        await page.waitForFunction(() => document.querySelector('#alarm-list').textContent.includes('anturi 0'));
        assert.equal(await page.locator('#alarms').isVisible(), true); cases++;
        await page.screenshot({ path: path.join(require('../tools/project-paths.cjs').buildPath('.build-web-ui'), `alarm-${name}.png`), fullPage: true });
        await page.locator('#alarm-ack').click();
        await page.waitForFunction(() => document.querySelector('#alarm-list').textContent.includes('kuitattu'));
        assert.equal(await page.locator('#alarm-ack').isDisabled(), true); cases++;
        server.preview.sensors[1].last_attempt_valid = false;
        await page.waitForFunction(() => !document.querySelector('#alarm-ack').disabled);
        assert.equal(await page.locator('#alarm-list li').count(), 2); cases++;
        server.preview.sensors[0].last_attempt_valid = true;
        await page.waitForFunction(() => !document.querySelector('#alarm-list').textContent.includes('anturi 0'));
        server.preview.sensors[0].last_attempt_valid = false;
        await page.waitForFunction(() => document.querySelector('#alarm-list').textContent.includes('anturi 0'));
        assert.equal((await page.locator('#alarm-list').textContent()).includes('kuitattu'), false); cases++;
        server.preview.config.alarm_output_enabled = true;
        await page.waitForFunction(() => !document.querySelector('#alarm-test').disabled);
        await page.locator('#alarm-test').click();
        await page.getByText('Yhden sekunnin hälytystesti käynnistetty.').waitFor(); cases++;
        await page.goto(url + '/settings.html');
        await page.waitForFunction(() => document.querySelector('#setting-alarm')?.checked);
        assert.equal(await page.locator('#setting-alarmrepeat').inputValue(), '30'); cases++;
        await page.locator('#setting-alarmrepeat').fill('12');
        await page.locator('[data-key="alarmrepeat"] button').click();
        await page.waitForFunction(() => document.querySelector('[data-key="alarmrepeat"]').dataset.dirty === 'false');
        assert.equal(server.preview.config.alarm_repeat_seconds, 12); cases++;
        await page.locator('#setting-alarm').uncheck(); await page.locator('[data-key="alarm"] button').click();
        await page.waitForFunction(() => document.querySelector('[data-key="alarm"]').dataset.dirty === 'false');
        assert.equal(server.preview.config.alarm_output_enabled, false); cases++;
        assert.equal(await page.locator('#alarms').isVisible(), true); cases++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); cases++;
        assert.deepEqual(errors, []); cases++;
      } finally { await page.close(); await new Promise(resolve => server.close(resolve)); }
    }
  } finally { await browser.close(); }
  console.log(`PASS: ${cases} alarm browser checks across phone/tablet/desktop.`);
})().catch(error => { console.error(error); process.exitCode = 1; });
