const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { createPreview } = require('../tools/preview-web.cjs');
const { chromium } = require(process.env.PLAYWRIGHT_PATH || 'C:/Users/nukes/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright');
(async () => {
  let browser; let cases = 0;
  const directory = require('../tools/project-paths.cjs').buildPath('.build-web-ui'); fs.mkdirSync(directory, { recursive: true });
  try {
    browser = await chromium.launch({ headless: true, channel: process.env.PLAYWRIGHT_CHANNEL || 'msedge' });
    for (const [name, viewport] of [['phone', { width: 390, height: 844 }], ['tablet', { width: 768, height: 1024 }], ['desktop', { width: 1440, height: 900 }]]) {
      const server = createPreview(); await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
      const url = `http://127.0.0.1:${server.address().port}`;
      const page = await browser.newPage({ viewport }); const errors = []; page.on('pageerror', error => errors.push(error.message));
      try {
        await page.goto(`${url}/settings.html`); await page.waitForFunction(() => document.querySelector('#setting-th').value === '35');
        const form = key => page.locator(`form[data-key="${key}"]`);
        const save = key => form(key).getByRole('button', { name: 'Tallenna', exact: true }).click();
        assert.equal(await page.locator('.setting-row').count(), 20); cases++;
        assert.equal(await page.locator('#setting-quietstart').inputValue(), '22:00');
        assert.equal(await page.locator('#setting-quietend').inputValue(), '07:00');
        await page.locator('#setting-quietstart').fill('21:45'); await save('quietstart');
        await page.getByText('Laitteessa: 21:45').waitFor();
        server.preview.flags.clockUnknown = true;
        await page.locator('#setting-quiet').check(); await save('quiet');
        await page.getByText('Yömykistys aktiivinen · odotetaan kellonaikaa').waitFor(); cases++;
        await page.locator('#setting-tank').check(); await save('tank');
        await page.getByText('Vettä riittävästi', { exact: true }).waitFor(); cases++;
        await page.locator('#setting-th').fill('40'); server.preview.config.target = 60;
        await page.waitForFunction(() => document.querySelector('#setting-target').value === '60');
        assert.equal(await page.locator('#setting-th').inputValue(), '40'); cases++;
        await save('th'); await page.waitForFunction(() => document.querySelector('[data-key="th"]').dataset.dirty === 'false');
        assert.equal(server.preview.config.threshold, 40); cases++;
        await page.locator('#setting-th').fill('60'); await save('th'); await page.getByText('Tavoitekosteuden pitää olla käynnistysrajaa suurempi. Asetuksia ei muutettu.').waitFor();
        assert.equal(server.preview.config.threshold, 40); assert.equal(await form('th').getAttribute('data-dirty'), 'true'); cases++;
        await page.locator('#setting-th').fill('45'); await save('th'); await page.waitForFunction(() => document.querySelector('[data-key="th"]').dataset.dirty === 'false');
        await page.locator('#setting-check').fill('0');
        assert.equal(await page.locator('#setting-check').evaluate(input => input.checkValidity()), false); cases++;
        await page.locator('#setting-check').fill('900'); server.preview.flags.saveFailed = true; await save('check');
        await page.waitForFunction(() => document.querySelector('[data-key="check"] .current-value').textContent.includes('900 s'));
        assert.equal(await form('check').getAttribute('data-dirty'), 'true'); assert.equal(await form('check').getByRole('button').isDisabled(), false); assert.match(await page.locator('#notice').textContent(), /tallennus epäonnistui|tallennus epäonnistui/i); cases++;
        server.preview.flags.saveFailed = false; await save('check'); await page.waitForFunction(() => document.querySelector('[data-key="check"]').dataset.dirty === 'false');
        await page.locator('#setting-mode').selectOption('1'); await save('mode'); await page.waitForFunction(() => document.querySelector('[data-key="mode"]').dataset.dirty === 'false');
        assert.equal(server.preview.config.mode, 1); cases++;
        await page.locator('#setting-sensorwarn').check(); await save('sensorwarn'); await page.waitForFunction(() => document.querySelector('[data-key="sensorwarn"]').dataset.dirty === 'false');
        assert.equal(server.preview.config.sensor_warnings, true); cases++;
        const downloaded = page.waitForEvent('download');
        await page.getByRole('button', { name: 'Lataa varmuuskopio' }).click();
        const backupFile = await downloaded;
        assert.equal(backupFile.suggestedFilename(), 'versovahti-asetukset.json');
        const backup = JSON.parse(fs.readFileSync(await backupFile.path(), 'utf8'));
        assert.equal(backup.format, 'versovahti-config');
        assert.equal(backup.version, 2);
        assert.deepEqual(backup.zone_control.zones[0].sensors, [0,1]);
        assert.equal(backup.irrigation.threshold, 45);
        assert.equal(backup.network.password, 'demo-password');
        assert.equal(backup.network.auth_password, 'kastelu2');
        assert.equal(backup.sensors.length, 8);
        assert.deepEqual(backup.sensors[0], { id: 0, enabled: true, calibrated: false, dry: 24000, wet: 12000 });
        assert.deepEqual(backup.pumps[0], { id: 0, enabled: true });
        assert.equal(backup.history.hours, 12); cases++;
        await page.getByRole('button', { name: 'Tallenna palautuspiste' }).click();
        await page.getByText('Palautuspiste tallennettiin laitteelle.').waitFor();
        const upload = async () => {
          await page.locator('#config-restore-file').setInputFiles({
            name: 'versovahti-asetukset.json', mimeType: 'application/json',
            buffer: Buffer.from(JSON.stringify(backup, null, 2))
          });
          await page.getByRole('dialog', { name: 'Palautuksen esikatselu' }).waitFor();
        };
        backup.irrigation.threshold = 42;
        backup.network.auth_password = 'demo-restored-password';
        await upload();
        assert.match(await page.locator('#config-restore-preview').textContent(), /demo-restored-password/);
        await page.getByRole('button', { name: 'Peruuta', exact: true }).click();
        await page.waitForFunction(() => document.querySelector('#config-restore-preview').textContent === '');
        assert.equal(server.preview.config.threshold, 45);
        assert.equal(await page.locator('#config-restore-preview').textContent(), ''); cases++;
        await upload();
        await page.getByRole('button', { name: 'Palauta ja käynnistä uudelleen' }).click();
        await page.getByText(/Palautuspyyntö hyväksyttiin/).waitFor();
        assert.equal(server.preview.config.threshold, 42); cases++;
        await page.getByRole('button', { name: 'Palauta tallennettu piste' }).click();
        await page.getByRole('dialog', { name: 'Palautuksen esikatselu' }).waitFor();
        const checkpoint = JSON.parse(await page.locator('#config-restore-preview').textContent());
        assert.equal(checkpoint.irrigation.threshold, 45);
        assert.equal(checkpoint.network, undefined);
        await page.getByRole('button', { name: 'Palauta ja käynnistä uudelleen' }).click();
        await page.getByText('Palautuspyyntö hyväksyttiin. Odota laitteen uudelleenkäynnistystä.').waitFor();
        assert.equal(server.preview.config.threshold, 45);
        // An unsupported backup version is rejected before preview or mutation.
        const unsupported=structuredClone(backup);unsupported.version=1;delete unsupported.zone_control;
        await page.locator('#config-restore-file').setInputFiles({name:'unsupported.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(unsupported))});
        await page.getByText('Varmuuskopion asetukset tai tiedostomuoto eivät kelpaa.').waitFor();
        assert.equal(await page.getByRole('dialog', {name:'Palautuksen esikatselu'}).isVisible(), false);
        assert.equal(server.preview.config.threshold,45);cases++;
        const afterCheckpoint = page.waitForEvent('download');
        await page.getByRole('button', { name: 'Lataa varmuuskopio' }).click();
        const fileAfterCheckpoint = await afterCheckpoint;
        assert.equal(JSON.parse(fs.readFileSync(await fileAfterCheckpoint.path(), 'utf8')).network.auth_password,
          'demo-restored-password'); cases++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); cases++;
        await page.evaluate(() => scrollTo(0, 0));
        await page.screenshot({ path: path.join(directory, `settings-${name}.png`), fullPage: true });
        await page.getByRole('link', { name: 'Anturit', exact: true }).click(); await page.waitForFunction(() => document.querySelectorAll('.sensor-item').length === 8);
        assert.equal(await page.locator('.calibration-form').count(), 8); cases++;
        await page.locator('#setting-sensor0').uncheck(); await save('sensor0'); await page.waitForFunction(() => document.querySelector('[data-key="sensor0"]').dataset.dirty === 'false');
        await page.locator('#setting-sensor1').uncheck(); await save('sensor1'); await page.getByText('Karsittu keskiarvo vaatii vähintään kolme käytössä olevaa anturia.').waitFor();
        assert.equal(server.preview.sensors[1].enabled, true); assert.equal(await form('sensor1').getAttribute('data-dirty'), 'true'); cases++;
        // Pois kaytosta oleva anturi saa oman kalibroinnin; kaanteinen pari sallitaan.
        const calibration = page.locator('.calibration-form[data-id="7"]');
        await calibration.locator('[name="dry"]').fill('1000'); await calibration.locator('[name="wet"]').fill('3000'); await calibration.getByRole('button').click();
        await page.waitForFunction(() => document.querySelector('.calibration-form[data-id="7"]').dataset.dirty === 'false');
        assert.equal(server.preview.sensors[7].calibrated, true); assert.equal(server.preview.sensors[7].enabled, false); cases++;
        await calibration.locator('[name="dry"]').fill('3001'); await calibration.getByRole('button').click();
        assert.equal(await calibration.locator('[name="dry"]').evaluate(input => input.checkValidity()), false); assert.equal(server.preview.sensors[7].dry, 1000); cases++;
        await calibration.locator('[name="dry"]').fill('3333'); server.preview.sensors[7].wet = 5000;
        await page.waitForFunction(() => document.querySelector('.calibration-form[data-id="7"] .current-value').textContent.includes('5000'));
        assert.equal(await calibration.locator('[name="dry"]').inputValue(), '3333'); assert.equal(await calibration.locator('[name="wet"]').inputValue(), '3000'); cases++;
        server.preview.pumps[0].output_on = true;
        await page.waitForFunction(() => document.querySelector('.calibration-form[data-id="7"] input').disabled);
        assert.equal(await calibration.getByRole('button').isDisabled(), true); cases++;
        // Stop on myos anturisivulla ja palauttaa kalibroinnin mahdollisuuden.
        await page.locator('#stop-all').click(); await page.waitForFunction(() => !document.querySelector('.calibration-form[data-id="7"] input').disabled);
        assert.equal(server.preview.pumps[0].output_on, false); cases++;
        await page.locator('#refresh-sensors').click(); await page.getByText('Mittauspyyntö hyväksytty.').waitFor();
        await page.waitForFunction(() => document.querySelector('[data-sensor="1"] .reading-age').textContent.includes('0 s'));
        assert.equal(server.preview.sensors[7].has_reading, false); cases++;
        assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), true); cases++;
        await page.evaluate(() => scrollTo(0, 0));
        await page.screenshot({ path: path.join(directory, `sensors-${name}.png`), fullPage: true });
        await page.route('**/api/**', route => route.abort()); await page.waitForFunction(() => document.querySelector('#connection').classList.contains('offline'));
        assert.equal(await calibration.getByRole('button').isDisabled(), true); assert.equal(await page.locator('#refresh-sensors').isDisabled(), true); assert.equal(await page.locator('#stop-all').isDisabled(), false); cases++;
        assert.deepEqual(errors, []); cases++;
      } finally { await page.close(); server.closeAllConnections(); await new Promise(resolve => server.close(resolve)); }
    }
    console.log(`PASS: ${cases} sensor/settings browser checks; screenshots under VERSOVAHTI_BUILD_ROOT/.build-web-ui.`);
  } finally { if (browser) await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
