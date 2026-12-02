// Paikallinen testilaite. Ei yhteytta oikeaan pumppuun tai ESP32:een.
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const { randomBytes } = require('node:crypto');
function createPreview() {
  const room = { valid: true, has_reading: true, last_attempt_valid: true, temperature_c: 22.4, humidity_percent: 46.5, age_ms: 1000 };
  const boot = 'preview-boot', tickets = new Map(); let csrf = 'a'.repeat(32), confirmation = null;
  const started = Date.now(); let pumpStarted = 0, sequence = 0;
  let lastStop = null;
  const recordStop = reason => { lastStop = { reason, at: Date.now() }; };
  // Valmiiksi kayttoon otettu testilaite; ei ensikaynnistyksen oletustila.
  const pumps = Array.from({ length: 4 }, (_, id) => ({ id, enabled: id !== 3, output_on: false }));
  const sensors = Array.from({ length: 8 }, (_, id) => ({ id, enabled: id < 4, valid: id < 4, has_reading: id < 4, has_attempt: id < 4, last_attempt_valid: id < 4, warning: false, raw: id < 4 ? 18000 + id * 800 : null, moisture: id < 4 ? 50 - id * 6 : null, age_ms: id < 4 ? 12000 : null, calibrated: false, dry: 24000, wet: 12000 }));
  const config = { threshold: 35, target: 55, check_seconds: 10800, maxpump_seconds: 80, cooldown_seconds: 600, mode: 0, sensor_warnings: false, warning_tolerance: 10, alarm_output_enabled: false, alarm_repeat_seconds: 30 };
  const tank = { enabled: false, stop_auto: false, alarm: false };
  const tankKeys = { tank: 'enabled', tankstop: 'stop_auto', tankalarm: 'alarm' };
  const quiet = { enabled: false, start: 1320, end: 420 };
  const quietKeys = { quiet: 'enabled', quietstart: 'start', quietend: 'end' };
  const localClock = new Intl.DateTimeFormat('fi-FI', { timeZone: 'Europe/Helsinki', hour: '2-digit', minute: '2-digit', hourCycle: 'h23' });
  function quietMuted() {
    if (!quiet.enabled) return false;
    if (flags.clockUnknown) return true;
    const parts = localClock.formatToParts(Date.now());
    const minute = Number(parts.find(part => part.type === 'hour').value) * 60 + Number(parts.find(part => part.type === 'minute').value);
    return quiet.start === quiet.end || (quiet.start < quiet.end
      ? minute >= quiet.start && minute < quiet.end : minute >= quiet.start || minute < quiet.end);
  }
  let alarmAcknowledged = new Set(), alarmTestUntil = 0;
  function alarms() {
    const items = [];
    for (const s of sensors.filter(s => s.enabled)) {
      if (s.has_attempt && !s.last_attempt_valid) items.push({ code: 'sensor_read_failed', sensor: s.id });
      if (config.sensor_warnings && s.warning) items.push({ code: 'sensor_out_of_range', sensor: s.id });
    }
    if (flags.saveFailed) items.push({ code: 'config_save_failed' });
    if (flags.networkSaveFailed) items.push({ code: 'network_save_failed' });
    const key = item => `${item.code}:${item.sensor ?? ''}`;
    alarmAcknowledged = new Set([...alarmAcknowledged].filter(id => items.some(item => key(item) === id)));
    return items.map(item => ({ ...item, acknowledged: alarmAcknowledged.has(key(item)) }));
  }
  const flags = { saveFailed: false, networkSaveFailed: false, apSwitchOn: false, alarmMutedBySwitch: false }; let refreshPending = false, wifiConnected = true, apOn = false, manualAp = false;
  const network = { ssid: 'Demo WiFi', draft_ssid: '', draft_ssid_set: false, draft_password_set: false, ap_ssid: 'Versovahti', ap_ip: '192.168.42.1', ap_mask: '255.255.255.0', auth_user: 'kastelu', fallback_seconds: 60, close_seconds: 60, manual_seconds: 3600, retry_seconds: 30 };
  const defaults = { ...network };
  const secrets = { draft: '', wifi: 'demo-password', ap: 'kastelu2', auth: 'kastelu2' };
  const historySettings = { hours: 12, raw: 7, summary: 365, events: 7, pumps: 365, errors: 7 };
  let checkpoint;
  const defaultZones = irrigation => ({ mode: 'shared', zones: Array.from({length:4}, (_,id) => ({
    id, enabled:true, name:'Laatikko '+(id+1), pump:id, sensors:[2*id,2*id+1], calculation:0,
    first_weight_percent:50, threshold:irrigation.threshold, target:irrigation.target,
    cooldown_seconds:irrigation.cooldown_seconds, sensor_failure:0 })) });
  let zoneControl=defaultZones(config);
  const zonePreview=require('./preview-zones.cjs')({getSettings:()=>zoneControl,setSettings:c=>zoneControl=c,pumps,sensors,config,flags,clearTickets:()=>tickets.clear(),boot});
  function backupSettings() {
    return {
      zone_control: structuredClone(zoneControl), irrigation: { ...config }, history: { ...historySettings }, tank: { ...tank }, quiet_hours: { ...quiet },
      pumps: pumps.map(({ id, enabled }) => ({ id, enabled })),
      sensors: sensors.map(({ id, enabled, calibrated, dry, wet }) => ({ id, enabled, calibrated, dry, wet }))
    };
  }
  function applyBackup(body) {
    zoneControl=structuredClone(body.zone_control);
    if (body.quiet_hours) for (const key of Object.keys(quiet)) quiet[key] = body.quiet_hours[key];
    if (body.tank) for (const key of Object.keys(tank)) tank[key] = body.tank[key];
    for (const key of Object.keys(config)) config[key] = body.irrigation[key];
    for (const key of Object.keys(historySettings)) historySettings[key] = body.history[key];
    body.pumps.forEach(({ enabled }, i) => { pumps[i].enabled = enabled; });
    body.sensors.forEach(({ enabled, calibrated, dry, wet }, i) => {
      Object.assign(sensors[i], { enabled, calibrated, dry, wet }); invalidate(sensors[i]);
    });
  }
  const validText = (value, min, max) => typeof value === 'string' && Buffer.byteLength(value) >= min && Buffer.byteLength(value) <= max && !/[\x00-\x1f\x7f]/.test(value);
  const properties = { th: 'threshold', target: 'target', check: 'check_seconds', maxpump: 'maxpump_seconds', cooldown: 'cooldown_seconds', mode: 'mode', sensorwarn: 'sensor_warnings', warntol: 'warning_tolerance', alarm: 'alarm_output_enabled', alarmrepeat: 'alarm_repeat_seconds' };
  function invalidate(sensor) { sensor.has_reading = sensor.has_attempt = sensor.valid = sensor.last_attempt_valid = false; sensor.raw = sensor.moisture = sensor.age_ms = null; }
  function state() {
    const quietActive = quietMuted();
    if (!config.alarm_output_enabled || flags.alarmMutedBySwitch || quietActive) alarmTestUntil = 0;
    if (pumpStarted && Date.now() - pumpStarted >= config.maxpump_seconds * 1000) { pumps.forEach(p => p.output_on = false); pumpStarted = 0; recordStop('max_time'); }
    if (refreshPending) { sensors.filter(s => s.enabled).forEach(s => { s.raw = 18000 + s.id * 800; s.moisture = Math.max(0, Math.min(100, Math.round((s.raw - s.dry) * 100 / (s.wet - s.dry)))); s.has_reading = s.has_attempt = s.valid = s.last_attempt_valid = true; s.age_ms = 0; }); refreshPending = false; }
    return { ...zonePreview.snapshot(), room, ok: true, boot_id: boot, state: pumps.some(p => p.output_on) ? 'MANUAL' : 'IDLE', uptime_ms: Date.now() - started,
      tank_enabled: tank.enabled, tank_stop_auto: tank.stop_auto, tank_alarm: tank.alarm, tank_level: tank.enabled ? 'enough' : 'off',
      irrigation: { reason: pumps.some(p => p.output_on) ? 'manual_watering' : !sensors.some(s => s.enabled) ? 'no_sensors' : !pumps.some(p => p.enabled) ? 'no_pumps' : 'waiting_check',
        wait_remaining_ms: pumps.some(p => p.output_on) ? 0 : config.check_seconds * 1000,
        dry_confirmed: 0, dry_required: 3, threshold: config.threshold, target: config.target,
        last_stop: lastStop ? { reason: lastStop.reason, age_ms: Date.now() - lastStop.at } : null },
      alarms: alarms(), alarm_output_enabled: config.alarm_output_enabled, alarm_repeat_seconds: config.alarm_repeat_seconds,
      alarm_muted_by_switch: flags.alarmMutedBySwitch,
      alarm_quiet_enabled: quiet.enabled, alarm_quiet_start: quiet.start, alarm_quiet_end: quiet.end,
      alarm_quiet_muted: quietActive, alarm_quiet_clock_known: !flags.clockUnknown,
      alarm_test_running: config.alarm_output_enabled && Date.now() < alarmTestUntil,
      pumps, sensors, cached_moisture: 41, mode_name: ['Average', 'Trimmed average', 'Median'][config.mode], refresh_pending: refreshPending, pump_remaining_ms: pumpStarted ? Math.max(0, config.maxpump_seconds * 1000 - (Date.now() - pumpStarted)) : 0,
      wifi_connected: wifiConnected, home_ip: wifiConnected ? '192.168.1.70' : '', ap_on: apOn || flags.apSwitchOn, manual_ap: manualAp, ap_switch_on: flags.apSwitchOn, ap_conflict: false, ap_ip: apOn || flags.apSwitchOn ? network.ap_ip : '', config_load_failed: false, config_save_failed: flags.saveFailed };
  }
  const server = http.createServer(async (req, res) => {
    const reply = (status, data) => { res.writeHead(status, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' }); res.end(JSON.stringify(data)); };
    if (req.url.startsWith('/api/')) {
      const maxBody = req.url === '/api/config/restore' ? 12288 : req.url === '/api/zones/prepare' ? 4096 : 768;
      let input = ''; for await (const chunk of req) { input += chunk; if (Buffer.byteLength(input) > maxBody) return reply(400, { ok: false, error: 'body_too_large' }); }
      let body; try { body = input ? JSON.parse(input) : {}; } catch { return reply(400, { ok: false }); }
      if (req.method === 'POST' && req.headers['x-csrf-token'] !== csrf) return reply(403, { ok: false, error: 'csrf' });
      if (zonePreview.route(req.url,req.method,body,reply))return;
      if (req.method === 'POST' && req.url.startsWith('/api/config/checkpoint/')) {
        if (req.url.endsWith('/save')) {
          if (pumps.some(pump => pump.output_on)) return reply(409, { ok: false, error: 'stop_watering_before_checkpoint' });
          checkpoint = { format: 'versovahti-checkpoint', version: 2, id: randomBytes(16).toString('hex'), ...backupSettings() };
          return reply(200, { ok: true, boot_id: boot });
        }
        if (!checkpoint) return reply(404, { ok: false, error: 'checkpoint_missing' });
        if (req.url.endsWith('/preview')) return reply(200, { ok: true, boot_id: boot, checkpoint });
        if (req.url.endsWith('/restore')) {
          if (body?.id !== checkpoint.id) return reply(409, { ok: false, error: 'checkpoint_changed' });
          if (pumps.some(pump => pump.output_on)) return reply(409, { ok: false, error: 'stop_watering_before_restore' });
          applyBackup(checkpoint);
          return reply(202, { ok: true, boot_id: boot });
        }
        return reply(404, { ok: false });
      }
      if (req.method === 'POST' && req.url === '/api/config/restore') {
        if (body?.format !== 'versovahti-config' || body.version !== 2 ||
            !body.irrigation || !body.network || !body.history ||
            body.zone_control?.mode!=='shared' || body.sensors?.length !== sensors.length || body.pumps?.length !== pumps.length)
          return reply(400, { ok: false, error: 'invalid_backup' });
        if (pumps.some(pump => pump.output_on))
          return reply(409, { ok: false, error: 'stop_watering_before_restore' });
        applyBackup(body);
        for (const key of Object.keys(network)) network[key] = body.network[key];
        for (const [key, field] of Object.entries({ draft: 'draft_password', wifi: 'password', ap: 'ap_password', auth: 'auth_password' }))
          secrets[key] = body.network[field];
        return reply(202, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/config/backup') {
        if (!body || Array.isArray(body) || typeof body !== 'object' || Object.keys(body).length)
          return reply(400, { ok: false, error: 'expected_empty_object' });
        return reply(200, { ok: true, boot_id: boot, backup: {
          format: 'versovahti-config', version: 2, ...backupSettings(),
          network: { ...network, password: secrets.wifi, draft_password: secrets.draft,
            ap_password: secrets.ap, auth_password: secrets.auth }
        } });
      }
      if (req.method === 'POST' && !['/api/confirmation', '/api/confirm', '/api/history/query'].includes(req.url)) confirmation = null;
      if(req.url === '/api/history/status')return reply(200,{ok:true,mounted:true,error:false,capacity:16384,pending:3,drops:0,next_save_s:43200,settings:historySettings});
      if(req.url === '/api/history/query'){
        const now=Math.floor(Date.now()/1000);
        return reply(200,{ok:true,more:false,cursor:3,boot:1,uptime:3600,utc:now,rows:body.after?[]:[
          [1,1,0,now-3600,1,0,0,0,2047,40,42,44,46,48,50,52,54,45,2200,4500,35,55,0],
          [2,1,300,now-3300,2,0,0,0,1536,0,0,0,0,0,0,0,0,0,2240,4650,35,55,0],
          [3,1,600,now-3000,3,1,2,1,2047,40,42,44,46,48,50,52,54,45,2240,4650,35,55,0]]});
      }
      if (req.method === 'POST' && req.url === '/api/history/time') {
        if (!Number.isInteger(body?.utc) || body.utc < 1700000000 || body.utc > 2147483647)
          return reply(400, { ok: false, error: 'invalid_time' });
        flags.clockUnknown = false;
        return reply(200, { ok: true, boot_id: boot });
      }
      if(req.url.startsWith('/api/history/'))return reply(200,{ok:true});
      if (req.method === 'GET' && req.url === '/api/session') return reply(200, { ok: true, csrf, boot_id: boot });
      if (req.method === 'GET' && req.url === '/api/state') return reply(200, state());
      if (req.method === 'GET' && req.url === '/api/config') return reply(200, { ...config, zone_control:structuredClone(zoneControl),
        network: { ...network, auth_default_password: secrets.auth === 'kastelu2', ap_default_password: secrets.ap === 'kastelu2' }, ...state() });
      if (req.method === 'POST' && ['/api/alarm/ack', '/api/alarm/test'].includes(req.url)) {
        if (Object.keys(body).length) return reply(400, { ok: false, error: 'expected_empty_object' });
        if (req.url.endsWith('/ack')) {
          alarmAcknowledged = new Set(alarms().map(item => `${item.code}:${item.sensor ?? ''}`)); alarmTestUntil = 0;
        } else {
          if (flags.alarmMutedBySwitch) return reply(409, { ok: false, error: 'alarm_output_muted' });
          if (!config.alarm_output_enabled) return reply(409, { ok: false, error: 'alarm_output_disabled' });
          if (quietMuted()) return reply(409, { ok: false, error: 'alarm_output_quiet' });
          if (Date.now() >= alarmTestUntil) alarmTestUntil = Date.now() + 1000;
        }
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/wifi/credentials') {
        if (!validText(body.ssid, 1, 32) || !(body.password === '' || validText(body.password, 8, 63))) return reply(400, { ok: false, error: 'invalid_wifi_credentials' });
        if (flags.networkSaveFailed) return reply(503, { ok: false, error: 'credentials_not_saved' });
        network.draft_ssid = body.ssid; network.draft_ssid_set = network.draft_password_set = true; secrets.draft = body.password;
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/wifi/connect') {
        if (flags.networkSaveFailed || network.draft_ssid_set !== network.draft_password_set || (!network.draft_ssid_set && !network.ssid)) return reply(409, { ok: false, error: 'request_rejected_or_save_failed' });
        if (network.draft_ssid_set) { network.ssid = network.draft_ssid; secrets.wifi = secrets.draft; network.draft_ssid = ''; network.draft_ssid_set = network.draft_password_set = false; secrets.draft = ''; }
        wifiConnected = true; tickets.clear(); return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/auth/credentials') {
        if (!validText(body.user, 1, 32) || body.user.includes(':') || !validText(body.password, 8, 63)) return reply(400, { ok: false, error: 'invalid_auth_credentials' });
        if (flags.networkSaveFailed) return reply(503, { ok: false, error: 'auth_credentials_not_saved' });
        network.auth_user = body.user; secrets.auth = body.password; csrf = 'b'.repeat(32); tickets.clear();
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/network/settings') {
        const fields = { 'wifi set retry': 'retry_seconds', 'ap set ssid': 'ap_ssid', 'ap set ip': 'ap_ip', 'ap set mask': 'ap_mask', 'ap set fallback': 'fallback_seconds', 'ap set close': 'close_seconds', 'ap set manual': 'manual_seconds' };
        const property = fields[body.key]; let value = body.value;
        let valid = typeof value === 'string';
        if (body.key === 'ap set password') valid = validText(value, 8, 63);
        else if (property?.endsWith('_seconds')) { valid = valid && /^\d{1,5}$/.test(value) && Number(value) >= (property === 'retry_seconds' ? 10 : 1) && Number(value) <= 86400; value = Number(value); }
        else if (property === 'ap_ssid') valid = validText(value, 1, 32);
        else if (property === 'ap_ip' || property === 'ap_mask') valid = valid && require('node:net').isIPv4(value);
        else valid = false;
        if (!valid || flags.networkSaveFailed) return reply(400, { ok: false, error: 'network_setting_rejected_or_not_saved' });
        if (body.key === 'ap set password') secrets.ap = value; else network[property] = value;
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/ap') {
        if (typeof body.on !== 'boolean') return reply(400, { ok: false });
        manualAp = body.on; apOn = manualAp || !wifiConnected; return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/save') return reply(flags.saveFailed ? 409 : 200, flags.saveFailed ? { ok: false, error: 'request_rejected_or_save_failed' } : { ok: true, boot_id: boot });
      if (req.method === 'POST' && req.url === '/api/confirmation') {
        if (!['factory', 'wifi_clear'].includes(body.action)) return reply(400, { ok: false });
        if (body.action === 'factory' && pumps.some(p => p.output_on)) return reply(409, { ok: false, error: 'stop_watering_before_factory' });
        confirmation = { action: body.action, token: String(++sequence) };
        return reply(200, { ok: true, action: body.action, confirmation: confirmation.token, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/confirm') {
        if (!confirmation || confirmation.action !== body.action || confirmation.token !== body.confirmation) return reply(409, { ok: false, error: 'confirmation_mismatch' });
        confirmation = null;
        if (body.action === 'factory' && pumps.some(p => p.output_on)) return reply(409, { ok: false, error: 'stop_watering_before_factory' });
        if (flags.networkSaveFailed) return reply(503, { ok: false, error: 'reset_or_clear_failed_check_state' });
        if (body.action === 'factory') {
          Object.assign(config, { threshold: 35, target: 55, check_seconds: 10800, maxpump_seconds: 80, cooldown_seconds: 600, mode: 0, sensor_warnings: false, warning_tolerance: 10, alarm_output_enabled: false, alarm_repeat_seconds: 30 });
          alarmAcknowledged.clear(); alarmTestUntil = 0;
          Object.assign(network, defaults); network.ssid = ''; secrets.ap = secrets.auth = 'kastelu2'; csrf = 'a'.repeat(32);
          sensors.forEach(s => { s.enabled = false; s.dry = 24000; s.wet = 12000; s.calibrated = false; invalidate(s); }); pumps.forEach(p => p.enabled = false);
        }
        network.ssid = network.draft_ssid = ''; network.draft_ssid_set = network.draft_password_set = false; secrets.wifi = secrets.draft = ''; wifiConnected = false; apOn = true; tickets.clear();
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/sensors/refresh') { refreshPending = true; return reply(202, { ok: true, boot_id: boot }); }
      if (req.method === 'POST' && req.url === '/api/settings') {
        const { key, value } = body;
        const fail = error => reply(400, { ok: false, error, boot_id: boot });
        if (!Number.isInteger(value) || Object.keys(body).length !== 2) return fail('invalid_setting_request');
        if (key === 'alarm' && ![0, 1].includes(value) || key === 'alarmrepeat' && (value < 1 || value > 3600)) return fail('invalid_alarm_setting');
        if (key === 'th' && (value < 0 || value >= config.target) || key === 'target' && (value > 100 || value <= config.threshold)) return fail('Error: target must be greater than threshold; settings unchanged');
        if (['check', 'maxpump', 'cooldown'].includes(key) && (value < (key === 'check' ? 900 : 1) || value > (key === 'maxpump' ? 3600 : 86400))) return fail('invalid_time');
        if (key === 'maxpump' && pumps.some(p => p.output_on) && value > config.maxpump_seconds) return fail('Error: stop watering before increasing maxpump');
        if (key === 'mode' && ![0, 1, 2].includes(value) || key === 'warntol' && (value < 0 || value > 100) || key === 'sensorwarn' && ![0, 1].includes(value)) return fail('invalid_setting');
        if (key === 'mode' && value === 1 && sensors.filter(s => s.enabled).length < 3) return fail('Error: trimmed average requires at least 3 enabled sensors');
        if (/^(sensor|pump)\d$/.test(key)) {
          const list = key.startsWith('sensor') ? sensors : pumps, item = list[Number(key.at(-1))];
          if (!item || ![0, 1].includes(value)) return fail('invalid_enabled_flag');
          if (list === sensors && item.enabled && !value) {
            const count = sensors.filter(s => s.enabled).length;
            if (count <= 1) return fail('Error: at least 1 sensor must remain enabled');
            if (zoneControl.mode === 'shared' && config.mode === 1 && count <= 3) return fail('Error: trimmed average requires at least 3 enabled sensors');
          }
          if (list === sensors && item.enabled !== !!value) invalidate(item);
          item.enabled = !!value;
          if (list === pumps && !value) { const wasRunning = item.output_on; item.output_on = false; tickets.clear(); if (!pumps.some(p => p.output_on)) { pumpStarted = 0; if (wasRunning) recordStop('pump_disabled'); } }
        } else if (Object.hasOwn(quietKeys, key)) {
          if (value < 0 || value > (key === 'quiet' ? 1 : 1439)) return fail('invalid_quiet_setting');
          quiet[quietKeys[key]] = key === 'quiet' ? value === 1 : value;
        } else if (Object.hasOwn(tankKeys, key)) {
          if (value !== 0 && value !== 1) return fail('invalid_setting');
          tank[tankKeys[key]] = value === 1;
        } else if (properties[key]) config[properties[key]] = ['sensorwarn', 'alarm'].includes(key) ? !!value : value;
        else return fail('unknown_setting');
        return reply(flags.saveFailed ? 503 : 200, flags.saveFailed ? { ok: false, error: 'save_failed_ram_applied', ram_applied: true, boot_id: boot } : { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/calibration') {
        const { id, dry, wet } = body;
        if (![id, dry, wet].every(Number.isInteger) || !sensors[id] || dry < 0 || dry > 32767 || wet < 0 || wet > 32767 || Math.abs(dry - wet) < 100) return reply(400, { ok: false, error: 'invalid_calibration_request' });
        if (pumps.some(p => p.output_on)) return reply(409, { ok: false, error: 'Error: stop watering before calibration' });
        Object.assign(sensors[id], { dry, wet, calibrated: true }); invalidate(sensors[id]);
        return reply(flags.saveFailed ? 503 : 200, flags.saveFailed ? { ok: false, error: 'save_failed_ram_applied', ram_applied: true, boot_id: boot } : { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/pump-ticket') { const token = String(++sequence); tickets.set(token, { ...body, issued: Date.now() }); return reply(200, { ok: true, ticket: token, boot_id: boot }); }
      if (req.method === 'POST' && req.url === '/api/pumps') {
        const ticket = tickets.get(body.ticket); tickets.delete(body.ticket);
        if (!ticket || Date.now() - ticket.issued >= 5000) return reply(409, { ok: false, error: 'expired_or_used_ticket' });
        if (ticket.action === 'on' && ticket.id !== -1 && !pumps[ticket.id]?.enabled) return reply(409, { ok: false, error: 'pump_disabled' });
        const wasRunning = pumps.some(p => p.output_on);
        pumps.forEach(p => { if (ticket.id === -1 || ticket.id === p.id) { if (ticket.action === 'off' || p.enabled) p.output_on = ticket.action === 'on'; } });
        if (wasRunning && !pumps.some(p => p.output_on)) recordStop('command');
        if (pumps.some(p => p.output_on)) { if (!pumpStarted) pumpStarted = Date.now(); } else { pumpStarted = 0; tickets.clear(); }
        return reply(200, { ok: true, boot_id: boot });
      }
      if (req.method === 'POST' && req.url === '/api/pumps/stop') { if (pumps.some(p => p.output_on)) recordStop('command'); pumps.forEach(p => p.output_on = false); pumpStarted = 0; tickets.clear(); zonePreview.invalidate(); return reply(200, { ok: true, boot_id: boot }); }
      return reply(404, { ok: false, error: 'not_found' });
    }
    const file = req.url === '/' ? 'index.html' : req.url.slice(1);
    if (!['index.html', 'pumps.html', 'style.css', 'app.js', 'sensors.html', 'settings.html', 'system.html', 'system.js', 'help.html', 'history.html', 'history.js', 'setup.html', 'setup.js', 'zones.js'].includes(file)) return reply(404, { ok: false });
    res.writeHead(200, { 'Content-Type': file.endsWith('.html') ? 'text/html; charset=utf-8' : file.endsWith('.css') ? 'text/css' : 'application/javascript', 'Cache-Control': 'no-store',
      'Content-Security-Policy': "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'" });
    res.end(fs.readFileSync(path.join(__dirname, '..', 'web', file)));
  });
  server.preview = { room, config, sensors, pumps, flags, network, zonePreview, cancelConfirmation: () => {confirmation = null;zonePreview.cancel();} };
  return server;
}
module.exports = { createPreview };
if (require.main === module) createPreview().listen(Number(process.env.PORT || 8091), '127.0.0.1', () => console.log(`Mock ESP32 preview: http://127.0.0.1:${process.env.PORT || 8091}`));
