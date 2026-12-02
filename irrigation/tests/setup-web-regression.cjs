// Optional setup navigation and shared forms against the local mock device.
// No ESP32, radio, physical pumps or flash are used.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { createPreview } = require('../tools/preview-web.cjs');
const { body, compile, pumpApiEnvironment } = require('./refactor-regression.cjs');
const { chromium } = require(process.env.PLAYWRIGHT_PATH || 'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
let checks = 0;
// Execute the firmware config serializer, including both password comparisons.
const api = fs.readFileSync(path.join(__dirname, '..', 'web_api.h'), 'utf8');
const network = fs.readFileSync(path.join(__dirname, '..', 'network_settings.h'), 'utf8');
const defaultPassword = /DEFAULT_NETWORK_PASSWORD\[\] = "([^"]+)"/.exec(network)[1];
const config = compile(body(api, 'webConfig').replace(/cJSON\* network/g, 'let network'), ['result']);
const irrigationSettings = compile(body(api, 'webIrrigationSettings'), ['result']);
for (const [auth, ap, user, expected] of [
  [defaultPassword, defaultPassword, 'kastelu', [true, true]],
  [defaultPassword, 'custom-ap-secret', 'changed-user', [true, false]],
  ['custom-auth-secret', defaultPassword, 'kastelu', [false, true]],
  ['custom-auth-secret', 'custom-ap-secret', 'changed-user', [false, false]]
]) {
  const env = pumpApiEnvironment();
  env.DEFAULT_NETWORK_PASSWORD = defaultPassword;
  env.networkSettings = { authUser: user, authPassword: auth, apPassword: ap };
  env.webState = () => {};
  env.cJSON_AddNullToObject = (o,k) => o[k] = null;
  env.restoreFailed = false;
  env.webIrrigationSettings = result => irrigationSettings(env, result);
  env.cJSON_AddObjectToObject = (object, key) => object[key] = {};
  env.cJSON_AddBoolToObject = env.cJSON_AddNumberToObject = env.cJSON_AddStringToObject = (object, key, value) => {
    object[key] = value;
    return true;
  };
  const result = {}; config(env, result);
  assert.deepEqual([result.network.auth_default_password, result.network.ap_default_password], expected);
  for (const secret of [auth, ap]) assert.equal(JSON.stringify(result).includes(secret), false);
  checks++;
}
(async () => {
  const browser = await chromium.launch({ headless: true, channel: process.env.PLAYWRIGHT_CHANNEL || 'msedge' });
  const directory = require('../tools/project-paths.cjs').buildPath('.build-web-ui'); fs.mkdirSync(directory, { recursive: true });
  try {
    for (const [name, viewport] of [['phone', { width: 390, height: 844 }], ['tablet', { width: 768, height: 1024 }], ['desktop', { width: 1440, height: 900 }]]) {
      const server = createPreview(); await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
      const url = `http://127.0.0.1:${server.address().port}`;
      const context = await browser.newContext({ viewport });
      const page = await context.newPage(), errors = [], posts = [];
      page.on('pageerror', error => errors.push(error.message));
      page.on('request', request => {
        // History uses a read-only POST query when the existing home page opens.
        const route = new URL(request.url()).pathname;
        if (request.method() === 'POST' && route !== '/api/history/query') posts.push([route, request.postDataJSON()]);
      });
      const step = async value => {
        await page.locator(`[data-setup-step="${value}"]`).click();
        await page.locator(`[data-step="${value}"]`).waitFor({ state: 'visible' });
      };
      const save = async key => {
        await page.locator(`[data-key="${key}"] button`).click();
        await page.waitForFunction(key => document.querySelector(`[data-key="${key}"]`).dataset.dirty === 'false', key);
      };
      try {
        await page.goto(url); await page.getByText('Yhteys kunnossa', { exact: true }).waitFor();
        assert.equal(new URL(page.url()).pathname, '/'); assert.equal(posts.length, 0); checks++;
        await page.getByRole('link', { name: 'Avaa vapaaehtoinen ohjattu käyttöönotto', exact: true }).click();
        await page.waitForFunction(() => document.querySelectorAll('.sensor-item').length === 8);
        assert.equal(await page.locator('.setup-step:visible').count(), 1);
        assert.equal(await page.locator('[data-setup-step="1"]').getAttribute('aria-current'), 'step');
        await step(5); assert.equal(posts.length, 0, 'Skipping every step must not send commands');
        assert.equal(server.preview.pumps.some(pump => pump.output_on), false); checks++;
        await step(1); await page.locator('#setup-wiring').check();
        await page.locator('#setup-next').click(); await page.locator('[data-step="2"]').waitFor({ state: 'visible' });
        assert.equal(await page.locator('#setup-title-2').evaluate(element => element === document.activeElement), true); checks++;
        await page.locator('#setting-sensor4').check(); await save('sensor4');
        assert.equal(server.preview.sensors[4].enabled, true); assert.equal(server.preview.sensors[4].has_reading, false); checks++;
        await page.locator('#refresh-sensors').click(); await page.getByText('Mittauspyyntö hyväksytty.', { exact: true }).waitFor();
        await page.waitForFunction(() => document.querySelector('[data-sensor="4"] .sensor-raw').textContent !== '—'); checks++;
        const calibration = page.locator('.calibration-form[data-id="0"]');
        await calibration.locator('[name="dry"]').fill('24000'); await calibration.locator('[name="wet"]').fill('11000');
        await calibration.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('.calibration-form[data-id="0"]').dataset.dirty === 'false');
        assert.equal(server.preview.sensors[0].calibrated, true); checks++;
        await step(3); await page.locator('#setting-th').fill('34');
        await step(5); await page.getByText(/Tallentamattomia lomakkeita: 1/).waitFor();
        assert.match(await page.locator('#setup-summary').textContent(), /Oma merkintä/);
        await step(3); assert.equal(await page.locator('#setting-th').inputValue(), '34'); await save('th');
        assert.equal(server.preview.config.threshold, 34); checks++;
        await step(4); await page.getByText('Oletussalasana on käytössä · vaihda salasana.', { exact: true }).first().waitFor();
        const popupPromise = page.waitForEvent('popup');
        await page.getByRole('link', { name: 'Vaihda kirjautumissalasana Järjestelmä-sivulla uudessa välilehdessä', exact: true }).click();
        const popup = await popupPromise;
        await popup.waitForFunction(() => document.querySelector('#auth-form [name="user"]').value === 'kastelu');
        await popup.locator('#auth-form [name="password"]').fill('test-auth-password');
        await popup.locator('#auth-form button').click();
        await popup.waitForFunction(() => document.querySelector('#auth-form').dataset.dirty === 'false');
        await page.waitForFunction(() => document.querySelector('#setup-auth-password').textContent === 'Oletussalasana on vaihdettu.');
        assert.match(await page.locator('#setup-ap-password').textContent(), /Oletussalasana on käytössä/); checks++;
        await popup.locator('#network-2').fill('test-ap-password'); await popup.locator('[data-network-key="ap set password"] button').click();
        await popup.waitForFunction(() => document.querySelector('[data-network-key="ap set password"]').dataset.dirty === 'false');
        await page.waitForFunction(() => document.querySelector('#setup-ap-password').textContent === 'Oletussalasana on vaihdettu.');
        await popup.close();
        // Auth changes invalidate CSRF. Reload as instructed; never retry a POST automatically.
        await page.reload(); await page.getByText('Yhteys kunnossa', { exact: true }).waitFor(); checks++;
        await step(5); server.preview.flags.saveFailed = true;
        await page.locator('#setting-pump3').check(); await page.locator('[data-key="pump3"] button').click();
        await page.waitForFunction(() => document.querySelector('#notice').textContent.includes('tallennus epäonnistui'));
        assert.equal(await page.locator('[data-key="pump3"]').getAttribute('data-dirty'), 'true');
        assert.match(await page.locator('#setup-summary').textContent(), /Asetusten tallennus on epäonnistunut/);
        server.preview.flags.saveFailed = false; await save('pump3');
        assert.equal(server.preview.pumps[3].enabled, true); assert.equal(server.preview.pumps.some(pump => pump.output_on), false); checks++;
        assert.equal(posts.some(([route]) => ['/api/pump-ticket', '/api/pumps', '/api/confirm'].includes(route)), false, 'Guide must never start pumps or confirm resets');
        assert.equal(await page.evaluate(() => localStorage.length), 0); checks++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); checks++;
        await page.evaluate(() => scrollTo(0, 0));
        await page.screenshot({ path: path.join(directory, `setup-summary-${name}.png`), fullPage: true });
        await step(1); await page.evaluate(() => scrollTo(0, 0));
        await page.screenshot({ path: path.join(directory, `setup-start-${name}.png`), fullPage: true });
        await page.reload(); await page.getByText('Yhteys kunnossa', { exact: true }).waitFor();
        assert.equal(await page.locator('#setup-wiring').isChecked(), false);
        assert.equal(server.preview.config.threshold, 34); checks++;
        await page.route('**/api/**', route => route.abort());
        await page.waitForFunction(() => document.querySelector('#connection').classList.contains('offline'));
        await step(5);
        assert.match(await page.locator('#setup-live').textContent(), /ei vahvista nykyistä laitetilaa/);
        assert.equal(await page.locator('#setting-pump3').isDisabled(), true);
        assert.equal(await page.locator('#stop-all').isDisabled(), false); checks++;
        await page.locator('#setup-exit').click();
        assert.equal(new URL(page.url()).pathname, '/');
        assert.deepEqual(errors, []); checks++;
      } catch (error) {
        console.error({ viewport: name, notice: await page.locator('#notice').textContent(), routes: posts.map(([route]) => route), errors });
        throw error;
      } finally { await context.close(); await new Promise(resolve => server.close(resolve)); }
    }
    console.log(`PASS: ${checks} optional setup checks; screenshots under VERSOVAHTI_BUILD_ROOT/.build-web-ui.`);
  } finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
