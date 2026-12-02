const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { createPreview } = require('../tools/preview-web.cjs');
const { chromium } = require(process.env.PLAYWRIGHT_PATH || 'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async () => {
  let browser, checks = 0;
  const directory = require('../tools/project-paths.cjs').buildPath('.build-web-ui'); fs.mkdirSync(directory, { recursive: true });
  try {
    browser = await chromium.launch({ headless: true, channel: process.env.PLAYWRIGHT_CHANNEL || 'msedge' });
    for (const [name, viewport] of [['phone', { width: 390, height: 844 }], ['tablet', { width: 768, height: 1024 }], ['desktop', { width: 1440, height: 900 }]]) {
      const server = createPreview(); await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
      const url = `http://127.0.0.1:${server.address().port}`;
      const page = await browser.newPage({ viewport }); const errors = [], posts = []; page.on('pageerror', error => errors.push(error.message));
      page.on('request', req => { if (req.method() === 'POST') posts.push([new URL(req.url()).pathname, req.postDataJSON()]); });
      try {
        await page.goto(`${url}/system.html`); await page.waitForFunction(() => document.querySelector('#network-0').value === '30');
        assert.equal(await page.locator('nav a').count(), 7); checks++;
        server.preview.flags.apSwitchOn = true;
        await page.evaluate(()=>enqueue(poll));
        await page.waitForFunction(() => document.querySelector('#ap-status').textContent.includes('fyysinen kytkin ON'));
        assert.match(await page.locator('#ap-status').textContent(), /192\.168\.42\.1/); checks++;
        server.preview.flags.apSwitchOn = false;
        await page.evaluate(()=>enqueue(poll));
        await page.waitForFunction(() => document.querySelector('#ap-status').textContent.includes('fyysinen kytkin OFF'));
        checks++;
        const wifi = page.locator('#wifi-form');
        await wifi.locator('[name="ssid"]').fill('Uusi verkko'); await wifi.locator('[name="password"]').fill('uusiSalasana'); await wifi.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('#wifi-form').dataset.dirty === 'false');
        assert.equal(server.preview.network.ssid, 'Demo WiFi'); assert.equal(server.preview.network.draft_ssid, 'Uusi verkko'); assert.equal(await wifi.locator('[name="password"]').inputValue(), ''); checks++;
        await page.locator('#wifi-connect').click(); await page.waitForFunction(() => document.querySelector('#active-ssid').textContent === 'Uusi verkko');
        assert.equal(server.preview.network.draft_ssid_set, false); checks++;
        await wifi.locator('[name="ssid"]').fill('Avoin verkko'); await wifi.locator('[name="open"]').check(); await wifi.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('#wifi-form').dataset.dirty === 'false');
        assert.deepEqual(posts.filter(([p]) => p === '/api/wifi/credentials').at(-1)[1], { ssid: 'Avoin verkko', password: '' }); checks++;
        await wifi.locator('[name="ssid"]').fill('ä'.repeat(17)); await wifi.getByRole('button').click();
        assert.equal(await wifi.locator('[name="ssid"]').evaluate(x => x.checkValidity()), false); checks++;
        await wifi.locator('[name="ssid"]').fill('Säilyvä luonnos');
        const retry = page.locator('[data-network-key="wifi set retry"]'); await retry.locator('input').fill('45'); await retry.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('#network-0').value === '45');
        assert.equal(server.preview.network.retry_seconds, 45); assert.equal(await wifi.locator('[name="ssid"]').inputValue(), 'Säilyvä luonnos'); checks++;
        // Verkko-NVS-virhe ei muuta palvelimen arvoa tai siivoa paikallista muokkausta.
        server.preview.flags.networkSaveFailed = true; await retry.locator('input').fill('50'); await retry.getByRole('button').click();
        await page.getByText('Verkkoasetusta ei hyväksytty tai tallennettu. Tarkista arvo, IP/peite-pari ja aliverkkojen päällekkäisyys.').waitFor();
        assert.equal(server.preview.network.retry_seconds, 45); assert.equal(await retry.getAttribute('data-dirty'), 'true'); checks++;
        server.preview.flags.networkSaveFailed = false;
        const ap = page.locator('#ap-form'); await ap.locator('input').check(); await ap.getByRole('button').click(); await page.waitForFunction(() => document.querySelector('#ap-form').dataset.dirty === 'false');
        assert.match(await page.locator('#ap-status').textContent(), /192\.168\.42\.1/); checks++;
        const auth = page.locator('#auth-form'); await auth.locator('[name="user"]').fill('uusi'); await auth.locator('[name="password"]').fill('salasana123'); await auth.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('#auth-form .current-value').textContent.includes('uusi'));
        assert.equal(await auth.locator('[name="password"]').inputValue(), ''); assert.equal(await page.locator('#login-change').isVisible(), true); assert.equal(await page.locator('#login-reload').isVisible(), true); checks++;
        const savedConfig = await (await fetch(`${url}/api/config`)).json();
        assert.equal(JSON.stringify(savedConfig).includes('salasana123'), false); assert.equal(JSON.stringify(savedConfig).includes('uusiSalasana'), false); checks++;
        // Vahvistuksen peruminen ei poista tunnuksia.
        await page.locator('#wifi-clear').click(); await page.locator('#system-dialog').waitFor(); await page.locator('#system-dialog button[value="cancel"]').click();
        assert.equal(server.preview.network.ssid, 'Uusi verkko'); checks++;
        // Muun asiakkaan/Serialin mitatoima nonce ei saa silti toteuttaa poistoa.
        await page.locator('#wifi-clear').click(); await page.locator('#system-dialog').waitFor(); server.preview.cancelConfirmation();
        await page.locator('#system-dialog button[value="confirm"]').click(); await page.getByText('Vahvistus ei ole enää voimassa. Aloita toiminto uudelleen.').waitFor();
        assert.equal(server.preview.network.ssid, 'Uusi verkko'); checks++;
        await page.locator('#wifi-clear').click(); await page.locator('#system-dialog').waitFor(); await page.locator('#system-dialog button[value="confirm"]').click();
        await page.waitForFunction(() => document.querySelector('#active-ssid').textContent === 'Ei asetettu');
        assert.equal(server.preview.network.auth_user, 'uusi'); assert.equal(server.preview.network.retry_seconds, 45); assert.equal(await wifi.locator('[name="ssid"]').inputValue(), ''); checks++;
        server.preview.pumps[0].output_on = true;
        await page.waitForFunction(() => document.querySelector('#factory-reset').disabled); checks++;
        await page.locator('#stop-all').click(); await page.waitForFunction(() => !document.querySelector('#factory-reset').disabled);
        await page.locator('#factory-reset').click(); await page.locator('#system-dialog').waitFor(); server.preview.pumps[0].output_on = true;
        await page.locator('#system-dialog button[value="confirm"]').click(); await page.getByText('Pysäytä kastelu ennen tehdasresettiä.').waitFor();
        assert.equal(server.preview.network.auth_user, 'uusi'); checks++;
        await page.locator('#stop-all').click(); await page.waitForFunction(() => !document.querySelector('#factory-reset').disabled);
        await page.locator('#factory-reset').click(); await page.locator('#system-dialog').waitFor();
        // Stop on tarjolla myos vahvistusikkunassa ja peruuttaa resetin.
        await page.locator('#dialog-stop').click(); await page.waitForFunction(() => !document.querySelector('#system-dialog').open);
        assert.equal(server.preview.network.auth_user, 'uusi'); checks++;
        await page.locator('#factory-reset').click(); await page.locator('#system-dialog').waitFor(); await page.locator('#system-dialog button[value="confirm"]').click();
        await page.waitForFunction(() => document.querySelector('#auth-form .current-value').textContent.includes('kastelu'));
        assert.equal(server.preview.network.retry_seconds, 30); assert.equal(server.preview.config.threshold, 35); assert.equal(await retry.getAttribute('data-dirty'), 'false'); checks++;
        assert.ok(server.preview.pumps.every(p => !p.enabled && !p.output_on));
        assert.ok(server.preview.sensors.every(s => !s.enabled)); checks++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); checks++;
        await page.evaluate(() => scrollTo(0, 0)); await page.screenshot({ path: path.join(directory, `system-${name}.png`), fullPage: true });
        // Factory is the same uncommissioned OFF state as first startup.
        await page.getByRole('link', { name: 'Pumput', exact: true }).click(); await page.getByText('Yhteys kunnossa').waitFor();
        assert.equal(await page.locator('#start-all').isDisabled(), true);
        assert.equal(await page.locator('[data-action="on"]:disabled').count(), 4); checks++;
        await page.getByRole('link', { name: 'Anturit', exact: true }).click();
        await page.waitForFunction(() => document.querySelectorAll('.sensor-item').length === 8);
        assert.equal(await page.locator('#setting-sensor0').isChecked(), false);
        await page.locator('#setting-sensor0').check(); await page.locator('[data-key="sensor0"]').getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('[data-key="sensor0"]').dataset.dirty === 'false');
        assert.equal(server.preview.sensors[0].enabled, true); checks++;
        await page.getByRole('link', { name: 'Asetukset', exact: true }).click(); await page.getByText('Yhteys kunnossa').waitFor();
        assert.equal(await page.locator('#setting-pump0').isChecked(), false);
        await page.locator('#setting-pump0').check(); await page.locator('[data-key="pump0"]').getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('[data-key="pump0"]').dataset.dirty === 'false');
        assert.equal(server.preview.pumps[0].enabled, true); assert.equal(server.preview.pumps[0].output_on, false); checks++;
        await page.getByRole('link', { name: 'Käyttöohjeet', exact: true }).click(); await page.getByRole('heading', { name: 'Käyttöohjeet', exact: true }).waitFor();
        assert.equal(await page.locator('#calibration ol li').count(), 7); assert.equal(await page.locator('#stop-all').isVisible(), true); checks++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); checks++;
        await page.evaluate(() => scrollTo(0, 0)); await page.screenshot({ path: path.join(directory, `help-${name}.png`), fullPage: true });
        await page.screenshot({ path: path.join(directory, `help-top-${name}.png`) });
        await page.locator('#boxes table').first().screenshot({path:path.join(directory,`help-zones-table-${name}.png`)});
        await page.locator('#technical summary').click();
        assert.equal(await page.locator('#technical details').getAttribute('open'), '');
        await page.locator('#technical summary').click(); checks++;
        await page.route('**/api/**', route => route.abort()); await page.waitForFunction(() => document.querySelector('#connection').classList.contains('offline'));
        assert.equal(await page.locator('#calibration').isVisible(), true); assert.equal(await page.locator('#stop-all').isDisabled(), false); checks++;
        assert.deepEqual(errors, []); checks++;
      } catch(error) {
        console.error({viewport:name,errors,apStatus:await page.locator('#ap-status').textContent().catch(()=>''),connection:await page.locator('#connection').getAttribute('title').catch(()=>''),snapshot:await page.evaluate(()=>({ap:lastState?.ap_switch_on,updatedAt,epoch,pendingCommands})).catch(()=>null)});
        throw error;
      } finally { await page.close(); server.closeAllConnections(); await new Promise(resolve => server.close(resolve)); }
    }
    console.log(`PASS: ${checks} system/manual browser checks; screenshots under VERSOVAHTI_BUILD_ROOT/.build-web-ui.`);
  } finally { if (browser) await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
