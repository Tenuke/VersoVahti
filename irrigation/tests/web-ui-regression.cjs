const assert = require('node:assert/strict');
const path = require('node:path');
const fs = require('node:fs');
const { createPreview } = require('../tools/preview-web.cjs');
// PLAYWRIGHT_PATH mahdollistaa eri kehityskoneen kirjastopolun.
const { chromium } = require(process.env.PLAYWRIGHT_PATH || 'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async () => {
  const server = createPreview(); await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  const url = `http://127.0.0.1:${server.address().port}`;
  let browser; let cases = 0;
  try {
    browser = await chromium.launch({ headless: true, channel: process.env.PLAYWRIGHT_CHANNEL || 'msedge' });
    const directory = require('../tools/project-paths.cjs').buildPath('.build-web-ui'); fs.mkdirSync(directory, { recursive: true });
    for (const [name, viewport] of [['phone', { width: 390, height: 844 }], ['tablet', { width: 768, height: 1024 }], ['desktop', { width: 1440, height: 900 }]]) {
      const page = await browser.newPage({ viewport }); const errors = []; page.on('pageerror', error => errors.push(error.message));
      await page.goto(url); await page.getByText('Yhteys kunnossa').waitFor();
      assert.equal(await page.locator('#sensors tr').count(), 8); cases++;
      let diagnostic = { reason: 'confirming_dry', dry_confirmed: 2, dry_required: 3,
        threshold: 35, target: 55, wait_remaining_ms: 0, last_stop: null };
      await page.route('**/api/state', async route => {
        const response = await route.fetch(), data = await response.json();
        await route.fulfill({ response, json: { ...data, irrigation: diagnostic } });
      });
      await page.getByText('Kuivuus vahvistettu 2/3 mittauksella.', { exact: true }).waitFor();
      assert.match(await page.locator('#irrigation-stop').textContent(), /Ei pysäytystietoa/); cases++;
      diagnostic = { ...diagnostic, reason: 'cooldown', wait_remaining_ms: 123000,
        last_stop: { reason: 'target_reached', age_ms: 120000 } };
      await page.getByText('Jälkitauko: veden annetaan levitä kasvualustaan.', { exact: true }).waitFor();
      assert.match(await page.locator('#irrigation-detail').textContent(), /2 min 3 s/);
      assert.match(await page.locator('#irrigation-stop').textContent(), /Tavoitekosteus saavutettiin.*2 min sitten/); cases++;
      diagnostic = { ...diagnostic, reason: 'manual_watering', wait_remaining_ms: 0,
        last_stop: { reason: 'max_time', age_ms: 200000 } };
      await page.getByText(/Kosteustavoite ei pysäytä käsikastelua/).waitFor();
      assert.match(await page.locator('#irrigation-stop').textContent(), /turva-aika täyttyi/); cases++;
      await page.evaluate(() => connected(false));
      assert.match(await page.locator('#irrigation-freshness').textContent(), /viimeisestä tilapäivityksestä/); cases++;
      diagnostic = undefined;
      await page.getByText('Laitteen toiminnan selitystä ei ole saatavilla.', { exact: true }).waitFor(); cases++;
      await page.unroute('**/api/state');
      await page.getByText('Odotetaan seuraavaa automaattitarkistusta.', { exact: true }).waitFor();
      assert.match(await page.locator('#room-temperature').textContent(), /22,4/); cases++;
      assert.match(await page.locator('#room-humidity').textContent(), /46,5/); cases++;
      server.preview.room.valid = false;
      await page.getByText(/Vanha mittaus/).waitFor(); cases++;
      server.preview.room.has_reading = false;
      await page.waitForFunction(() => document.querySelector('#room-temperature').textContent === '—'); cases++;
      Object.assign(server.preview.room, { valid: true, has_reading: true });
      await page.getByText(/Mittaus kunnossa/).waitFor(); cases++;

      assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); cases++;
      await page.screenshot({ path: path.join(directory, `state-${name}.png`), fullPage: true });
      await page.getByRole('link', { name: 'Pumput', exact: true }).click(); await page.getByText('Yhteys kunnossa').waitFor();
      assert.equal(await page.locator('.pump-row').count(), 4); cases++;
      assert.equal(await page.locator('[data-id="3"] [data-action="on"]').isDisabled(), true); cases++;
      await page.locator('[data-id="0"] [data-action="on"]').click(); await page.getByRole('button', { name: 'Peruuta', exact: true }).click();
      assert.equal(await page.locator('[data-id="0"] .pump-status').textContent(), 'Pois päältä'); cases++;
      await page.locator('[data-id="0"] [data-action="on"]').click(); await page.locator('dialog button[value="start"]').click();
      await page.waitForFunction(() => document.querySelector('[data-id="0"] .pump-status').textContent === 'Päällä'); cases++;
      await page.locator('#stop-all').click(); await page.waitForFunction(() => [...document.querySelectorAll('.pump-status')].every(x => x.textContent === 'Pois päältä')); cases++;
      await page.screenshot({ path: path.join(directory, `pumps-${name}.png`), fullPage: true });
      assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); cases++;
      // Stop lipukkeen hakemisen aikana estaa sita seuraavan kaynnistys-POSTin.
      let release; let ticketSeen; const seen = new Promise(resolve => ticketSeen = resolve); let commands = 0;
      await page.route('**/api/pump-ticket', async route => { ticketSeen(); await new Promise(resolve => release = resolve); await route.continue(); });
      page.on('request', request => { if (request.url().endsWith('/api/pumps')) commands++; });
      await page.locator('[data-id="1"] [data-action="on"]').click(); await page.locator('dialog button[value="start"]').click(); await seen;
      await page.locator('#stop-all').click(); release(); await page.waitForTimeout(800); assert.equal(commands, 0); cases++;
      await page.unroute('**/api/pump-ticket');
      // Laite suoritti komennon mutta vastaus katosi: selain ei laheta sita uudelleen.
      let lostReplies = 0;
      await page.route('**/api/pumps', async route => { lostReplies++; await route.fetch(); await route.abort(); });
      await page.locator('[data-id="2"] [data-action="on"]').click(); await page.locator('dialog button[value="start"]').click();
      await page.waitForFunction(() => document.querySelector('[data-id="2"] .pump-status').textContent === 'Päällä');
      assert.equal(lostReplies, 1); assert.match(await page.locator('#notice').textContent(), /voinut toteutua/); cases++;
      await page.unroute('**/api/pumps'); await page.locator('#stop-all').click();
      await page.waitForFunction(() => [...document.querySelectorAll('.pump-status')].every(x => x.textContent === 'Pois päältä'));
      // Yhteyskatko poistaa kaynnistysmahdollisuuden mutta jattaa stopin tarjolle.
      await page.route('**/api/**', route => route.abort());
      await page.waitForFunction(() => document.querySelector('#connection').classList.contains('offline'), { timeout: 10000 });
      assert.equal(await page.locator('#start-all').isDisabled(), true); assert.equal(await page.locator('#stop-all').isDisabled(), false); cases++;
      assert.deepEqual(errors, []); cases++; await page.close();
    }
    console.log(`PASS: ${cases} browser UI checks; screenshots under VERSOVAHTI_BUILD_ROOT/.build-web-ui.`);
  } finally { if (browser) await browser.close(); await new Promise(resolve => server.close(resolve)); }
})().catch(error => { console.error(error); process.exitCode = 1; });
