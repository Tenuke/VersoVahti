'use strict';
// Kaikki verkkopyynnot kulkevat jonon kautta: ESP32:ssa on yksi API-tyopaikka.
// POST-komentoja ei toisteta automaattisesti, koska kadonnut vastaus ei todista
// etteiko laite olisi jo suorittanut komentoa.
const $ = id => document.getElementById(id);
let session = null, lastState = null, updatedAt = 0, epoch = 0, pendingCommands = 0;
let queue = Promise.resolve();
const enqueue = task => { const result = queue.then(task); queue = result.catch(() => {}); return result; };
const states = { IDLE: 'Odottaa', CHECK: 'Tarkistaa', WATERING: 'Automaattikastelu', COOLDOWN: 'Tauko', MANUAL: 'Käsikastelu' };
const modeNames = ['Keskiarvo', 'Karsittu keskiarvo', 'Mediaani'];
const settings = [
  { key: 'quiet', property: 'alarm_quiet_enabled', label: 'Yömykistys', group: 'quiet', binary: true },
  { key: 'quietstart', property: 'alarm_quiet_start', label: 'Mykistys alkaa', group: 'quiet', time: true },
  { key: 'quietend', property: 'alarm_quiet_end', label: 'Mykistys päättyy', group: 'quiet', time: true },
  { key: 'tank', property: 'tank_enabled', label: 'Kohoanturin valvonta', group: 'tank', binary: true },
  { key: 'tankstop', property: 'tank_stop_auto', label: 'Keskeytä automaattikastelu, kun vesi on vähissä', group: 'tank', binary: true },
  { key: 'tankalarm', property: 'tank_alarm', label: 'Käytä hälytyslähtöä, kun vesi on vähissä', group: 'tank', binary: true },
  { key: 'alarm', property: 'alarm_output_enabled', label: 'Hälytyslähtö GPIO5', group: 'alarm', binary: true },
  { key: 'alarmrepeat', property: 'alarm_repeat_seconds', label: 'Hälytyspulssien väli', group: 'alarm', min: 1, max: 3600, unit: 's' },
  { key: 'th', property: 'threshold', label: 'Käynnistysraja', group: 'moisture', min: 0, max: 100, unit: '%' },
  { key: 'target', property: 'target', label: 'Tavoitekosteus', group: 'moisture', min: 0, max: 100, unit: '%' },
  { key: 'check', property: 'check_seconds', label: 'Automaattitarkistuksen väli', group: 'time', min: 900, max: 86400, unit: 's' },
  { key: 'maxpump', property: 'maxpump_seconds', label: 'Pumpun enimmäiskäyntiaika', group: 'time', min: 1, max: 3600, unit: 's' },
  { key: 'cooldown', property: 'cooldown_seconds', label: 'Kastelun jälkeinen tauko', group: 'time', min: 1, max: 86400, unit: 's' },
  { key: 'mode', property: 'mode', label: 'Laskentatapa', group: 'mode', options: modeNames },
  { key: 'sensorwarn', property: 'sensor_warnings', label: 'Poikkeamavaroitukset', group: 'warning', binary: true },
  { key: 'warntol', property: 'warning_tolerance', label: 'Kalibrointialueen ylitystoleranssi', group: 'warning', min: 0, max: 100, unit: '%' }
];
const errors = {
  shared_trimmed_requires_three_sensors: 'Yhteiskastelun karsittu keskiarvo vaatii kolme sallittua anturia. Näytä yhteiskastelun asetukset ja valitse tarvittaessa Keskiarvo.',
  zone_confirmation_expired: 'Vahvistus vanhentui. Aloita tallennus uudelleen.',
  zone_confirmation_mismatch: 'Vahvistus ei vastaa nykyistä ehdotusta. Aloita uudelleen.',
  zone_settings_changed: 'Laitteen alueasetukset ovat muuttuneet. Lataa nykyiset arvot.',
  invalid_zone_settings: 'Tarkista alueiden rajat, nimet sekä pumppujen ja anturien jako.',
  zone_storage_failed: 'Alueasetusten tallennus epäonnistui. Kastelu lukittiin. Tarkista laitteen tila.',
  zone_stop_failed: 'Tarvittavaa pysäytystä ei voitu vahvistaa. Kastelu lukittiin.',
  zone_mode_unavailable: 'Laatikkokohtainen kastelu ei ole saatavilla tässä ohjelmaversiossa.',
  zone_control_locked: 'Laatikon käynnistys on lukittu. Tarkista asetukset ja huoltotila.',
  zone_settings_locked: 'Alueasetukset ovat lukittuja. Tarkista laitteen tila.',
  zone_or_pump_disabled: 'Laatikko tai sen pumppu on pois käytöstä.',
  stop_legacy_manual_first: 'Pysäytä vanha yhteinen käsijakso ennen laatikon käsikäynnistystä.',
  'alarm_output_disabled': 'Ota hälytyslähtö käyttöön Asetukset-sivulla ennen testiä.',
  'alarm_output_muted': 'Fyysinen mykistyskytkin on päällä. Vapauta mykistys ennen testiä.',
  'alarm_output_quiet': 'Yömykistys estää hälytyslähdön testin.',
  'save_failed_ram_applied': 'Muutos tuli voimaan, mutta tallennus epäonnistui. Se ei välttämättä säily käynnistyksen yli.',
  'Error: target must be greater than threshold; settings unchanged': 'Tavoitekosteuden pitää olla käynnistysrajaa suurempi. Asetuksia ei muutettu.',
  'Error: trimmed average requires at least 3 enabled sensors': 'Karsittu keskiarvo vaatii vähintään kolme käytössä olevaa anturia.',
  'Error: at least 1 sensor must remain enabled': 'Vähintään yhden anturin pitää jäädä käyttöön.',
  'Error: stop watering before calibration': 'Pysäytä kastelu ennen kalibrointia.',
  'Error: stop watering before increasing maxpump': 'Pysäytä kastelu ennen enimmäiskäyntiajan pidentämistä.',
  'result_unknown_refresh_state': 'Tulos jäi epäselväksi. Tarkista laitteen tila ennen uutta käskyä.',
  'network_setting_rejected_or_not_saved': 'Verkkoasetusta ei hyväksytty tai tallennettu. Tarkista arvo, IP/peite-pari ja aliverkkojen päällekkäisyys.',
  'credentials_not_saved': 'Verkkotunnuksia ei tallennettu.',
  'auth_credentials_not_saved': 'Kirjautumistunnuksia ei tallennettu.',
  'confirmation_mismatch': 'Vahvistus ei ole enää voimassa. Aloita toiminto uudelleen.',
  'stop_watering_before_factory': 'Pysäytä kastelu ennen tehdasresettiä.',
  'stop_watering_before_restore': 'Pysäytä kastelu ennen asetusten palautusta.',
  'invalid_backup': 'Varmuuskopion asetukset tai tiedostomuoto eivät kelpaa.',
  'restore_history_capacity': 'Laitteen historiapuskuri ei riitä varmuuskopion tallennusvälille.',
  'restore_stage_failed': 'Palautuspyyntöä ei saatu tallennettua.',
  'restore_retry_required': 'Palautus jäi kesken. Käynnistä laite uudelleen tai palauta kelvollinen varmuuskopio.',
  'checkpoint_missing': 'Laitteelle ei ole vielä tallennettu palautuspistettä.',
  'checkpoint_changed': 'Palautuspiste on vaihtunut. Avaa esikatselu uudelleen.',
  'checkpoint_storage_failed': 'Palautuspistettä ei voitu tallentaa tai lukea.',
  'stop_watering_before_checkpoint': 'Pysäytä kastelu ennen palautuspisteen tallentamista.',
  'reset_or_clear_failed_check_state': 'Palautus tai poisto epäonnistui kokonaan tai osittain. Tarkista laitteen asetukset.'
};
function notice(text, success = false) { $('notice').textContent = text; $('notice').hidden = !text; $('notice').classList.toggle('success', success); }
function connected(ok) {
  $('connection').textContent = ok ? 'Yhteys kunnossa' : 'Yhteys katkennut · tiedot voivat olla vanhoja';
  $('connection').classList.toggle('offline', !ok);
  if ($('irrigation-freshness')) $('irrigation-freshness').textContent = ok
    ? 'Selitys päivittyy laitteen tilatiedon mukana.'
    : 'Yhteys katkennut. Selitys ja pysäytyksestä kulunut aika ovat viimeisestä tilapäivityksestä.';
}
function fresh() { return updatedAt && Date.now() - updatedAt < 8000; }
async function request(path, body, raw = false) {
  const controller = new AbortController(), timeout = setTimeout(() => controller.abort(), 4500);
  try {
    const response = await fetch(path, { method: body === undefined ? 'GET' : 'POST', cache: 'no-store', credentials: 'same-origin', signal: controller.signal,
      headers: body === undefined ? {} : { 'Content-Type': 'application/json', 'X-CSRF-Token': session?.csrf || '' },
      body: raw || body === undefined ? body : JSON.stringify(body) });
    const data = await response.json();
    if (response.status === 401 || response.status === 403) session = null;
    if (session && data.boot_id && session.boot_id !== data.boot_id) { session = null; epoch++; throw new Error('Laite käynnistyi uudelleen. Päivitä tila ennen ohjausta.'); }
    if (!response.ok || !data.ok) { const error = new Error(errors[data.error] || data.error || `HTTP ${response.status}`); error.code = data.error; throw error; }
    return data;
  } catch (error) {
    if (error.name === 'AbortError' || error instanceof TypeError) throw new Error('Vastausta ei saatu. Komento on voinut toteutua; tarkista tila ennen uutta käskyä.');
    throw error;
  } finally { clearTimeout(timeout); }
}
async function ensureSession() { if (!session) session = await request('/api/session'); }
function age(ms) { if (ms === null) return '—'; if (ms < 60000) return `${Math.floor(ms / 1000)} s`; if (ms < 3600000) return `${Math.floor(ms / 60000)} min`; return `${Math.floor(ms / 3600000)} h`; }
function cell(row, text) { const td = document.createElement('td'); td.textContent = text; row.append(td); }
function renderRoom(room) {
  if (!$('room-temperature')) return;
  const available = room?.has_reading && Number.isFinite(room.temperature_c) && Number.isFinite(room.humidity_percent);
  const valid = available && room.valid && Number.isFinite(room.age_ms) && room.age_ms < 90000;
  $('room-temperature').textContent = available ? `${room.temperature_c.toLocaleString('fi-FI', { minimumFractionDigits: 1, maximumFractionDigits: 1 })} °C` : '—';
  $('room-humidity').textContent = available ? `${room.humidity_percent.toLocaleString('fi-FI', { maximumFractionDigits: 1 })} % RH` : '—';
  $('room-status').textContent = available ? `${valid ? 'Mittaus kunnossa' : 'Vanha mittaus · anturin yhteys tai mittaus tarkistettava'} · mittauksen ikä ${age(room.age_ms)}` : 'Ei mittausta · SHT41 puuttuu tai mittausta odotetaan';
}
function renderIrrigation(status) {
  if (!$('irrigation-reason')) return;
  const reasons = {
    per_zone: 'Laatikot ohjaavat kastelua omien anturiensa ja asetustensa mukaan. Tilat näkyvät alla.',
    config_error: 'Asetusten latausvirhe estää kastelun.',
    tank_low: 'Säiliövalvonta estää automaattikastelun.',
    automatic_watering: 'Automaattikastelu on käynnissä.',
    manual_watering: 'Käsikastelu on käynnissä. Kosteustavoite ei pysäytä käsikastelua.',
    no_sensors: 'Automaattikastelu odottaa: yhtään anturia ei ole sallittu.',
    no_pumps: 'Automaattikastelu odottaa: yhtään pumppua ei ole sallittu.',
    cooldown: 'Jälkitauko: veden annetaan levitä kasvualustaan.',
    history_maintenance: 'Historian ylläpito estää uuden kastelun käynnistyksen.',
    sensor_settling: 'Anturien virta on kytketty. Odotetaan mittauksen tasaantumista.',
    confirming_dry: `Kuivuus vahvistettu ${status?.dry_confirmed}/${status?.dry_required} mittauksella.`,
    checking: 'Anturien kosteutta tarkistetaan ennen kastelupäätöstä.',
    check_due: 'Seuraava automaattitarkistus on ajankohtainen.',
    waiting_after_sensor_error: 'Viimeisin automaattitarkistus epäonnistui mittausvirheeseen. Odotetaan seuraavaa tarkistusta.',
    waiting_check: 'Odotetaan seuraavaa automaattitarkistusta.'
  };
  const stops = {
    target_reached: 'Tavoitekosteus saavutettiin.', max_time: 'Pumpun turva-aika täyttyi.',
    sensor_error: 'Anturin mittausvirhe.', no_sensors: 'Yhtään anturia ei ollut sallittu.',
    config_error: 'Asetusten latausvirhe.', command: 'Käyttäjän pysäytyskomento.', tank_low: 'Vesi vähissä tai kohoanturi irti.',
    pump_disabled: 'Viimeisen käyvän pumpun käyttölupa poistettiin.'
  };
  $('irrigation-reason').textContent = reasons[status?.reason] || 'Laitteen toiminnan selitystä ei ole saatavilla.';
  const detail = [];
  if (Number.isFinite(status?.wait_remaining_ms) && status.wait_remaining_ms > 0) {
    const seconds = Math.ceil(status.wait_remaining_ms / 1000), minutes = Math.floor(seconds / 60);
    const time = minutes >= 60 ? `${Math.floor(minutes / 60)} h ${minutes % 60} min`
      : minutes > 0 ? `${minutes} min ${seconds % 60} s` : `${seconds} s`;
    detail.push(`${status.reason === 'cooldown' ? 'Jälkitaukoa' : 'Tarkistukseen'} noin ${time}.`);
  }
  if (status?.reason !== 'per_zone' && Number.isFinite(status?.threshold) && Number.isFinite(status?.target))
    detail.push(`Käynnistysraja ${status.threshold} % · tavoitekosteus ${status.target} %.`);
  $('irrigation-detail').textContent = detail.join(' ');
  const stop = status?.last_stop;
  $('irrigation-stop').textContent = stop
    ? `Viimeisin kastelun päättyminen: ${stops[stop.reason] || 'Muu pysäytyssyy.'}${Number.isFinite(stop.age_ms) ? ` ${age(stop.age_ms)} sitten.` : ''} Tämän käynnistyskerran tieto.`
    : 'Ei pysäytystietoa tältä käynnistyskerralta.';
}
function render(data) {
  if ($('quiet-status')) $('quiet-status').textContent = quietStatus(data);
  for (const key of ['tankstop', 'tankalarm']) {
    const row = $(`setting-${key}`)?.closest('form');
    if (row) row.hidden = !data.tank_enabled;
  }
  if ($('tank-status')) {
    const labels = { checking: 'Tarkistetaan veden määrää', enough: 'Vettä riittävästi', low: 'Vesi vähissä tai kohoanturi irti' };
    $('tank-status').hidden = !data.tank_enabled;
    $('tank-status').textContent = data.tank_enabled ? labels[data.tank_level] || 'Tilatieto puuttuu' : '';
  }
  if ($('config-restore-error')) $('config-restore-error').hidden = data.restore_failed !== true;
  renderIrrigation(data.irrigation);
  renderRoom(data.room);
  lastState = data; updatedAt = Date.now(); connected(true);
  renderAlarms(data);
  $('state').textContent = data.irrigation_mode === 'per_zone' && !data.legacy_manual ? `Laatikkokastelu · ${data.pumps.filter(p => p.output_on).length} käynnissä` : states[data.state] || data.state;
  $('updated').textContent = new Date(updatedAt).toLocaleTimeString('fi-FI');
  $('remaining').textContent = data.irrigation_mode === 'per_zone' && !data.legacy_manual ? 'Laatikoiden omat ajat näkyvät aluekohtaisissa tiedoissa' : data.pump_remaining_ms ? `Turva-aikaa jäljellä ${Math.ceil(data.pump_remaining_ms / 1000)} s` : 'Pumput pysäytetty';
  if (data.config_load_failed) notice('Asetusten lataus epäonnistui. Kastelun käynnistys on estetty.');
  else if (data.config_save_failed) notice('Asetusten tallennus epäonnistui. Muutokset eivät välttämättä säily käynnistyksen yli.');
  if ($('moisture')) {
    $('moisture').textContent = data.cached_moisture === null ? '—' : `${data.cached_moisture} %`;
    $('mode').textContent = data.mode_name;
    $('running').textContent = `${data.pumps.filter(p => p.output_on).length} / ${data.pumps.length}`;
    $('wifi').textContent = data.wifi_connected ? data.home_ip : 'Ei yhteyttä';
    $('ap').textContent = data.ap_on ? `${data.ap_ip}${data.ap_conflict ? ' · osoiteristiriita' : ''}` : 'Pois päältä';
    $('uptime').textContent = age(data.uptime_ms);
    $('sensors').replaceChildren();
    data.sensors.forEach(sensor => { const row = document.createElement('tr');
      cell(row, `Anturi ${sensor.id}`); cell(row, sensor.moisture === null ? '—' : `${sensor.moisture} %`); cell(row, sensor.raw ?? '—'); cell(row, age(sensor.age_ms));
      cell(row, sensorStatus(sensor)); $('sensors').append(row); });
  }
  if ($('pumps')) {
    // Luodaan rivit vain kerran, jotta paivitys ei vie nappaimiston kohdistusta.
    if (!$('pumps').children.length) data.pumps.forEach(pump => {
      const row = document.createElement('article'); row.className = 'pump-row'; row.dataset.id = pump.id;
      const name = document.createElement('div'), title = document.createElement('h2'), description = document.createElement('small'); title.textContent = `Pumppu ${pump.id}`; name.append(title, description);
      const status = document.createElement('span'); status.className = 'pump-status';
      const actions = document.createElement('div'); actions.className = 'pump-actions';
      for (const action of ['on', 'off']) { const button = document.createElement('button'); button.type = 'button'; button.dataset.action = action; button.textContent = action === 'on' ? '▶ Käynnistä' : '■ Pysäytä'; button.addEventListener('click', () => action === 'on' ? confirmStart(pump.id) : command(pump.id, 'off')); actions.append(button); }
      row.append(name, status, actions); $('pumps').append(row);
    });
    data.pumps.forEach(pump => { const row = $('pumps').querySelector(`[data-id="${pump.id}"]`); row.querySelector('small').textContent = pump.enabled ? 'Käytössä' : 'Pois käytöstä'; const status = row.querySelector('.pump-status'); status.textContent = pump.output_on ? 'Päällä' : 'Pois päältä'; status.classList.toggle('on', pump.output_on); });
  }
  if ($('pump-settings') && !$('pump-settings').children.length) data.pumps.forEach(pump => {
    addSettingForm($('pump-settings'), { key: `pump${pump.id}`, label: `Pumppu ${pump.id}`, binary: true });
  });
  if ($('sensor-list')) renderSensors(data);
  renderForms(data);
  window.irrigationSystem?.render(data);
  window.irrigationSetup?.render(data);
  window.irrigationZones?.render(data);
  updateControls();
}
function updateControls() {
  if ($('alarm-ack')) $('alarm-ack').disabled = !fresh() || !!pendingCommands || !(lastState?.alarms || []).some(a => !a.acknowledged);
  const allowed = fresh() && !pendingCommands && !lastState?.config_load_failed;
  document.querySelectorAll('[data-action="on"]').forEach(button => { const pump = lastState?.pumps.find(p => p.id === Number(button.closest('[data-id]').dataset.id)); button.disabled = !allowed || !pump?.enabled || pump.output_on; });
  document.querySelectorAll('[data-action="off"]').forEach(button => { button.disabled = !!pendingCommands; });
  if ($('start-all')) $('start-all').disabled = !allowed || !lastState?.pumps.some(p => p.enabled && !p.output_on);
  document.querySelectorAll('.setting-row,.calibration-form').forEach(form => {
    const calibrating = form.classList.contains('calibration-form');
    const blocked = !fresh() || !!pendingCommands || (calibrating && watering());
    form.querySelectorAll('input,select').forEach(field => field.disabled = blocked);
    form.querySelector('button').disabled = blocked || form.dataset.dirty !== 'true';
  });
  if ($('refresh-sensors')) {
    $('refresh-sensors').disabled = !fresh() || !!pendingCommands || !!lastState?.refresh_pending;
    $('refresh-sensors').textContent = lastState?.refresh_pending ? '↻ Mittaus odottaa' : '↻ Mittaa nyt';
  }
  window.irrigationSystem?.controls();
  window.irrigationSetup?.controls();
  window.irrigationZones?.controls();
}
async function poll() {
  try { await ensureSession(); render(await request(['settings', 'sensors', 'system', 'setup'].includes(document.body.dataset.page) ? '/api/config' : '/api/state')); }
  catch (error) { updatedAt = 0; epoch++; connected(false); $('connection').title = error.message; updateControls(); }
}
function watering() { return lastState?.state === 'WATERING' || lastState?.state === 'MANUAL'; }
function sensorStatus(sensor) {
  if (!sensor.enabled) return 'Pois käytöstä';
  if (!sensor.has_attempt) return 'Ei mitattu';
  if (!sensor.valid) return sensor.has_reading ? 'Mittausvirhe · vanha arvo' : 'Mittausvirhe · ei arvoa';
  return sensor.warning ? 'Poikkeamavaroitus' : sensor.calibrated ? 'OK' : 'Oletuskalibrointi';
}
// Oma ilmoitusalue: tallennuskuittaukset eivat peita aktiivisia halytyksia.
function renderAlarms(data) {
  let panel = $('alarms');
  if (!panel) {
    panel = document.createElement('section'); panel.id = 'alarms'; panel.setAttribute('aria-label', 'Hälytykset');
    panel.setAttribute('aria-live', 'polite');
    const title = document.createElement('h2'); title.textContent = 'Hälytykset';
    const muted = document.createElement('p'); muted.id = 'alarm-muted-note'; muted.textContent = 'Fyysinen hälytyslähtö mykistetty · LED ja summeri';
    const list = document.createElement('ul'); list.id = 'alarm-list';
    const ack = document.createElement('button'); ack.id = 'alarm-ack'; ack.type = 'button'; ack.textContent = '✓ Kuittaa hälytykset';
    ack.addEventListener('click', () => mutate('/api/alarm/ack', {}, null, 'Nykyiset hälytykset kuitattu. Syyt jäävät näkyviin.'));
    panel.append(title, muted, list, ack); $('notice').after(panel);
  }
  const names = { sensor_read_failed: 'Anturin luku epäonnistui', sensor_out_of_range: 'Anturin kalibrointialueen poikkeama',
    config_load_failed: 'Kasteluasetusten lataus epäonnistui', config_save_failed: 'Kasteluasetusten tallennus epäonnistui',
    network_load_failed: 'Verkkoasetusten lataus epäonnistui', network_save_failed: 'Verkkoasetusten tallennus epäonnistui',
    tank_low: 'Vesi vähissä tai kohoanturi irti' };
  const alarms = data.alarms || [];
  const content = alarms.map(a => `${names[a.code] || a.code}${a.sensor === undefined ? '' : ` · anturi ${a.sensor}`}${a.acknowledged ? ' · kuitattu' : ''}`);
  if (JSON.stringify(content) !== panel.dataset.content) {
    $('alarm-list').replaceChildren(...content.map(text => { const li = document.createElement('li'); li.textContent = text; return li; }));
    panel.dataset.content = JSON.stringify(content);
  }
  $('alarm-muted-note').hidden = !data.alarm_muted_by_switch;
  panel.hidden = !alarms.length && !data.alarm_muted_by_switch;
  $('alarm-ack').disabled = !fresh() || !!pendingCommands || !alarms.some(a => !a.acknowledged);
}
function dirtyForm(form) {
  form.dataset.dirty = 'true'; form.querySelector('.draft-label').textContent = 'Muokattu · tallentamatta'; updateControls();
}
function settingValue(key, data) {
  const definition = settings.find(item => item.key === key);
  if (definition) return Number(data[definition.property]);
  const collection = key.startsWith('sensor') ? data.sensors : data.pumps;
  return Number(collection.find(item => item.id === Number(key.replace(/\D/g, '')))?.enabled);
}
// Jokainen lomake lahettaa vain yhden asetuksen. Laite tarkistaa myos muiden
// asetusten ja tilakoneen ehdot; selaimen min/max ovat vain syottoapu.
function addSettingForm(parent, definition) {
  const form = document.createElement('form'); form.className = 'setting-row'; form.dataset.key = definition.key; form.dataset.dirty = 'false';
  const metadata = document.createElement('div'); metadata.className = 'setting-label';
  const label = document.createElement('label'); label.htmlFor = `setting-${definition.key}`; label.textContent = definition.label;
  const current = document.createElement('small'); current.className = 'current-value'; current.textContent = 'Laitteessa: —';
  const draft = document.createElement('span'); draft.className = 'draft-label'; metadata.append(label, current, draft);
  const control = document.createElement('div'); control.className = 'setting-control';
  const input = document.createElement(definition.options ? 'select' : 'input'); input.id = label.htmlFor; input.name = 'value'; input.disabled = true;
  if (definition.options) definition.options.forEach((name, value) => { const option = document.createElement('option'); option.value = value; option.textContent = name; input.append(option); });
  else if (definition.binary) input.type = 'checkbox';
  else if (definition.time) { input.type = 'time'; input.required = true; input.step = '60'; }
  else { input.type = 'number'; input.required = true; input.min = definition.min; input.max = definition.max; input.step = '1'; input.inputMode = 'numeric'; }
  control.append(input);
  if (definition.unit) { const unit = document.createElement('span'); unit.textContent = definition.unit; control.append(unit); }
  const save = document.createElement('button'); save.type = 'submit'; save.textContent = 'Tallenna'; save.disabled = true;
  form.append(metadata, control, save); parent.append(form);
  input.addEventListener('input', () => dirtyForm(form));
  form.addEventListener('submit', event => { event.preventDefault(); if (!form.reportValidity()) return;
    const value = input.type === 'checkbox' ? Number(input.checked) :
      input.type === 'time' ? input.valueAsNumber / 60000 : Number(input.value);
    mutate('/api/settings', { key: definition.key, value }, form, 'Asetus tallennettu.');
  });
  return form;
}
function formatLocalMinute(value) {
  if (!Number.isInteger(value)) return '';
  return [Math.floor(value / 60), value % 60].map(part => String(part).padStart(2, '0')).join(':');
}
function quietStatus(data) {
  if (!data.alarm_quiet_enabled) return 'Yömykistys pois käytöstä';
  if (!data.alarm_quiet_clock_known) return 'Yömykistys aktiivinen · odotetaan kellonaikaa';
  return data.alarm_quiet_muted ? 'Yömykistys aktiivinen' : 'Yömykistys ajastettu';
}
function renderForms(data) {
  document.querySelectorAll('.setting-row[data-key]').forEach(form => {
    const value = settingValue(form.dataset.key, data), input = form.elements.value;
    const definition = settings.find(item => item.key === form.dataset.key);
    const shown = input.type === 'time' ? formatLocalMinute(value) : value;
    const text = input.type === 'checkbox' ? value ? 'käytössä' : 'pois käytöstä' : definition?.options ? definition.options[value] : `${shown}${definition?.unit ? ' ' + definition.unit : ''}`;
    form.querySelector('.current-value').textContent = `Laitteessa: ${text}`;
    if (form.dataset.dirty !== 'true') { if (input.type === 'checkbox') input.checked = !!value; else input.value = shown; }
  });
  document.querySelectorAll('.calibration-form').forEach(form => {
    const sensor = data.sensors.find(item => item.id === Number(form.dataset.id));
    form.querySelector('.current-value').textContent = `Laitteessa: DRY ${sensor.dry} · WET ${sensor.wet}`;
    if (form.dataset.dirty !== 'true') { form.elements.dry.value = sensor.dry; form.elements.wet.value = sensor.wet; }
  });
}
function renderSensors(data) {
  $('sensor-global').textContent = data.cached_moisture === null ? 'Kosteus —' : `Kosteus ${data.cached_moisture} %`;
  $('sensor-mode').textContent = data.irrigation_mode === 'per_zone' ? 'Laatikoiden omat laskentatavat' : modeNames[data.mode] || data.mode_name;
  $('calibration-status').textContent = watering() ? 'Kalibrointi estetty kastelun aikana' : '';
  if (!$('sensor-list').children.length) data.sensors.forEach(sensor => {
    const item = document.createElement('article'); item.className = 'sensor-item'; item.dataset.sensor = sensor.id;
    const heading = document.createElement('div'); heading.className = 'sensor-heading';
    const title = document.createElement('h2'); title.textContent = `Anturi ${sensor.id}`;
    const readingAge = document.createElement('span'); readingAge.className = 'reading-age'; heading.append(title, readingAge);
    const metrics = document.createElement('dl'); metrics.className = 'sensor-metrics';
    for (const [label, name] of [['Kosteus', 'sensor-moisture'], ['RAW', 'sensor-raw']]) { const pair = document.createElement('div'); const dt = document.createElement('dt'), dd = document.createElement('dd'); dt.textContent = label; dd.className = name; pair.append(dt, dd); metrics.append(pair); }
    const status = document.createElement('p'); status.className = 'sensor-status';
    item.append(heading, metrics, status); $('sensor-list').append(item);
    addSettingForm(item, { key: `sensor${sensor.id}`, label: 'Anturi käytössä', binary: true });
    const tag = document.createElement('p'); tag.className = 'calibration-tag'; item.append(tag);
    const form = document.createElement('form'); form.className = 'calibration-form'; form.dataset.id = sensor.id; form.dataset.dirty = 'false';
    for (const [name, text] of [['dry', 'DRY · kuiva'], ['wet', 'WET · märkä']]) {
      const label = document.createElement('label'); label.textContent = text; const input = document.createElement('input'); input.type = 'number'; input.name = name; input.required = true; input.min = '0'; input.max = '32767'; input.step = '1'; input.inputMode = 'numeric'; input.disabled = true; label.append(input); form.append(label);
      input.addEventListener('input', () => { form.elements.dry.setCustomValidity(''); dirtyForm(form); });
    }
    const current = document.createElement('small'); current.className = 'current-value'; const draft = document.createElement('span'); draft.className = 'draft-label';
    const save = document.createElement('button'); save.type = 'submit'; save.textContent = 'Tallenna kalibrointi'; save.disabled = true; form.append(current, draft, save); item.append(form);
    form.addEventListener('submit', event => { event.preventDefault(); const dry = Number(form.elements.dry.value), wet = Number(form.elements.wet.value);
      form.elements.dry.setCustomValidity(Math.abs(dry - wet) < 100 ? 'DRY- ja WET-arvojen pitää erota vähintään 100 RAW-yksikköä.' : '');
      if (form.reportValidity()) mutate('/api/calibration', { id: sensor.id, dry, wet }, form, 'Kalibrointi tallennettu.');
    });
  });
  data.sensors.forEach(sensor => {
    const item = $('sensor-list').querySelector(`[data-sensor="${sensor.id}"]`);
    item.querySelector('.sensor-moisture').textContent = sensor.moisture === null ? '—' : `${sensor.moisture} %`;
    item.querySelector('.sensor-raw').textContent = sensor.raw ?? '—';
    item.querySelector('.reading-age').textContent = sensor.age_ms === null ? 'Ei mittausta' : `Mittaus ${age(sensor.age_ms)} sitten`;
    const status = item.querySelector('.sensor-status'); status.textContent = sensorStatus(sensor); status.classList.toggle('invalid', sensor.enabled && sensor.has_attempt && !sensor.valid);
    item.querySelector('.calibration-tag').textContent = sensor.calibrated ? 'Oma kalibrointi' : 'Oletuskalibrointi';
  });
}
// Muokkaus pysyy lomakkeessa, kunnes palvelin on vahvistanut tallennuksen.
// Kadonnut vastaus tai NVS-virhe ei saa nayttaa tallennusta onnistuneena.
async function mutate(path, body, form, success, afterSuccess) {
  if (pendingCommands || !fresh()) return;
  const intent = epoch; pendingCommands++; updateControls();
  await enqueue(async () => {
    try {
      await ensureSession();
      if (intent !== epoch || !fresh()) throw new Error('Tila muuttui tai yhteys katkesi. Tarkista arvot ennen tallennusta.');
      await request(path, body);
      if (form) { form.dataset.dirty = 'false'; form.querySelector('.draft-label').textContent = ''; }
      if (afterSuccess) afterSuccess();
      notice(success, true);
    } catch (error) { notice(error.message); }
    finally { await poll(); pendingCommands--; updateControls(); }
  });
}
async function command(id, action) {
  const intent = epoch; pendingCommands++; updateControls();
  await enqueue(async () => {
    try {
      if (intent !== epoch) return;
      await ensureSession();
      if (action === 'on' && !fresh()) throw new Error('Tilatiedot ovat vanhentuneet. Odota yhteyden palautumista.');
      const ticket = await request('/api/pump-ticket', { id, action });
      if (intent !== epoch) return;
      await request('/api/pumps', { ticket: ticket.ticket });
      notice('Komento hyväksytty.', true);
    } catch (error) { notice(error.message); }
    finally { await poll(); pendingCommands--; updateControls(); }
  });
}
function confirmStart(id) {
  if (pendingCommands || !fresh()) return;
  const intent = epoch, dialog = $('start-dialog'); $('start-target').textContent = id === -1 ? 'Kaikki käytössä olevat pumput.' : `Pumppu ${id}.`;
  dialog.returnValue = 'cancel'; dialog.showModal();
  dialog.addEventListener('close', () => { if (dialog.returnValue === 'start' && intent === epoch) command(id, 'on'); }, { once: true });
}
$('stop-all').addEventListener('click', () => {
  epoch++; document.querySelectorAll('dialog[open]').forEach(dialog => dialog.close('cancel'));
  pendingCommands++; updateControls();
  enqueue(async () => { try { await ensureSession(); await request('/api/pumps/stop', {}); notice('Pysäytyskomento hyväksytty.', true); } catch (error) { notice(error.message); } finally { await poll(); pendingCommands--; updateControls(); } });
});
if ($('start-all')) $('start-all').addEventListener('click', () => confirmStart(-1));
const backupButton = $('config-backup');
if (backupButton) backupButton.addEventListener('click', async () => {
  backupButton.disabled = true;
  try {
    const { backup } = await enqueue(async () => {
      await ensureSession();
      return request('/api/config/backup', {});
    });
    if (backup?.format !== 'versovahti-config' || backup.version !== 2) throw new Error();
    const file = new Blob([JSON.stringify(backup, null, 2) + '\n'], { type: 'application/json' });
    const url = URL.createObjectURL(file);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'versovahti-asetukset.json';
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    notice('Varmuuskopion lataus käynnistyi.', true);
  } catch {
    notice('Varmuuskopiota ei voitu ladata. Tarkista laitteen yhteys ja yritä uudelleen.');
  } finally {
    backupButton.disabled = false;
  }
});
const restoreFile = $('config-restore-file');
async function confirmConfigRestore(settings, checkpoint = false) {
  const dialog = $('config-restore-dialog');
  if (dialog.open) return false;
  const preview = $('config-restore-preview');
  const { id, format, version, ...values } = settings;
  preview.textContent = JSON.stringify(checkpoint ? values : settings, null, 2);
  $('config-restore-summary').textContent = 'Vahvistus palauttaa alla olevat asetukset ja käynnistää laitteen uudelleen. ' +
    (checkpoint ? 'Yhdistä sen jälkeen nykyisillä verkko- ja kirjautumistunnuksilla. ' :
      'Yhdistä sen jälkeen palautetuilla verkko- ja kirjautumistunnuksilla. ') +
    'Palautetut pumppuluvat sallivat automaattisen kastelun.';
  dialog.returnValue = 'cancel';
  dialog.showModal();
  const decision = await new Promise(resolve => dialog.addEventListener('close', () => resolve(dialog.returnValue), { once: true }));
  preview.textContent = '';
  return decision === 'restore';
}
if (restoreFile) restoreFile.addEventListener('change', async () => {
  const file = restoreFile.files[0];
  restoreFile.value = '';
  if (!file) return;
  restoreFile.disabled = true;
  try {
    let source, backup;
    try {
      if (file.size > 12288) throw new Error();
      source = await file.text();
      backup = JSON.parse(source);
      if (backup?.format !== 'versovahti-config' || backup.version !== 2) throw new Error();
    } catch {
      throw new Error(errors.invalid_backup);
    }
    if (!await confirmConfigRestore(backup)) return;
    await enqueue(async () => {
      await ensureSession();
      await request('/api/config/restore', source, true);
    });
    notice('Palautuspyyntö hyväksyttiin. Odota uudelleenkäynnistystä ja yhdistä palautetuilla tunnuksilla.', true);
  } catch (error) {
    notice(error.message);
  } finally {
    restoreFile.disabled = false;
  }
});
for (const action of ['save', 'restore']) {
  const button = $(`checkpoint-${action}`);
  if (!button) continue;
  button.addEventListener('click', async () => {
    button.disabled = true;
    const send = (route, data = {}) => enqueue(async () => {
      await ensureSession();
      return request(`/api/config/checkpoint/${route}`, data);
    });
    try {
      if (action === 'save') {
        await send('save');
        notice('Palautuspiste tallennettiin laitteelle.', true);
      } else {
        const { checkpoint } = await send('preview');
        if (!await confirmConfigRestore(checkpoint, true)) return;
        await send('restore', { id: checkpoint.id });
        notice('Palautuspyyntö hyväksyttiin. Odota laitteen uudelleenkäynnistystä.', true);
      }
    } catch (error) {
      notice(error.message);
    } finally {
      button.disabled = false;
    }
  });
}
if ($('refresh-sensors')) $('refresh-sensors').addEventListener('click', () => mutate('/api/sensors/refresh', {}, null, 'Mittauspyyntö hyväksytty.'));
if (['settings', 'setup'].includes(document.body.dataset.page)) {
  settings.forEach(definition => {
    const parent = $(`${definition.group}-settings`);
    if (parent) addSettingForm(parent, definition);
  });
}
async function tick() { await enqueue(poll); setTimeout(tick, 2500); }
tick();
setInterval(() => { if (!fresh()) { connected(false); updateControls(); } }, 1000);
