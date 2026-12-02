'use strict';
// Verkkoasetusten UI kayttaa app.js:n samaa sarjoitettua pyyntojonoa.
// Salasanoja ei haeta palvelimelta eika tallenneta selaimen localStorageen.
const networkFields = [
  { key: 'wifi set retry', property: 'retry_seconds', label: 'Yhteysyritysten väli', group: 'wifi', min: 10, max: 86400 },
  { key: 'ap set ssid', property: 'ap_ssid', label: 'Tukiaseman SSID', group: 'ap', text: true, min: 1, max: 32 },
  { key: 'ap set password', label: 'Uusi tukiaseman salasana', group: 'ap', secret: true, text: true, min: 8, max: 63 },
  { key: 'ap set ip', property: 'ap_ip', label: 'Tukiaseman IP-osoite', group: 'ap', text: true, min: 1, max: 15 },
  { key: 'ap set mask', property: 'ap_mask', label: 'Tukiaseman aliverkon peite', group: 'ap', text: true, min: 1, max: 15 },
  { key: 'ap set fallback', property: 'fallback_seconds', label: 'Palautumistukiaseman avausviive', group: 'ap', min: 1, max: 86400 },
  { key: 'ap set close', property: 'close_seconds', label: 'Tukiaseman sulkemisviive', group: 'ap', min: 1, max: 86400 },
  { key: 'ap set manual', property: 'manual_seconds', label: 'Tukiaseman käsipyynnön kesto', group: 'ap', min: 1, max: 86400 }
];
function validBytes(input, minimum, maximum, forbidColon = false) {
  const length = new TextEncoder().encode(input.value).length;
  input.setCustomValidity(length < minimum || length > maximum || /[\x00-\x1f\x7f]/.test(input.value) || (forbidColon && input.value.includes(':'))
    ? `Arvon pituuden pitää olla ${minimum}–${maximum} UTF-8-tavua ilman ohjausmerkkejä${forbidColon ? ' tai kaksoispistettä' : ''}.` : '');
}
function updateSystemControls() {
  const blocked = !fresh() || !!pendingCommands;
  document.querySelectorAll('.network-row,.credential-form').forEach(form => {
    form.querySelectorAll('input').forEach(input => input.disabled = blocked);
    form.querySelector('button[type="submit"]').disabled = blocked || form.dataset.dirty !== 'true';
  });
  const wifi = $('wifi-form'); wifi.elements.password.disabled = blocked || wifi.elements.open.checked;
  wifi.elements.password.required = !wifi.elements.open.checked;
  const n = lastState?.network;
  const readyPair = n && n.draft_ssid_set && n.draft_password_set;
  const noDraft = n && !n.draft_ssid_set && !n.draft_password_set;
  $('wifi-connect').disabled = blocked || !(readyPair || (noDraft && n.ssid));
  $('wifi-clear').disabled = blocked;
  $('factory-reset').disabled = blocked || watering();
  $('save-config').disabled = blocked;
  $('alarm-test').disabled = blocked || !lastState?.alarm_output_enabled || !!lastState?.alarm_test_running ||
    !!lastState?.alarm_muted_by_switch || !!lastState?.alarm_quiet_muted;
}
function renderSystem(data) {
  if (!data.network) return;
  const n = data.network;
  $('alarm-output-status').textContent = data.alarm_output_enabled ? `Käytössä · pulssiväli ${data.alarm_repeat_seconds} s${data.alarm_test_running ? ' · testi käynnissä' : ''}` : 'Pois käytöstä';
  if (data.alarm_muted_by_switch) $('alarm-output-status').textContent += ' · fyysinen kytkin MYKISTETTY';
  if (data.alarm_quiet_enabled) $('alarm-output-status').textContent += ' · ' + quietStatus(data);
  $('home-status').textContent = data.wifi_connected ? `Yhteydessä · ${data.home_ip}` : 'Ei yhteyttä';
  $('active-ssid').textContent = n.ssid || 'Ei asetettu';
  $('draft-ssid').textContent = n.draft_ssid_set ? `${n.draft_ssid} · salasana ${n.draft_password_set ? 'annettu' : 'puuttuu'}` : n.draft_password_set ? 'SSID puuttuu · salasana annettu' : 'Ei valmisteltavaa paria';
  $('ap-status').textContent = (data.ap_on ? `${data.ap_ip}${data.ap_conflict ? ' · aliverkkoristiriita' : ''}` : 'Pois päältä') + ` · fyysinen kytkin ${data.ap_switch_on ? 'ON' : 'OFF'}`;
  const wifi = $('wifi-form');
  if (wifi.dataset.dirty !== 'true') wifi.elements.ssid.value = n.draft_ssid_set ? n.draft_ssid : n.ssid;
  const auth = $('auth-form'); auth.querySelector('.current-value').textContent = `Laitteessa: ${n.auth_user}`;
  if (auth.dataset.dirty !== 'true') auth.elements.user.value = n.auth_user;
  const ap = $('ap-form'); ap.querySelector('.current-value').textContent = `Käsipyyntö: ${data.manual_ap ? 'päällä' : 'pois'}`;
  if (ap.dataset.dirty !== 'true') ap.elements.on.checked = !!data.manual_ap;
  document.querySelectorAll('[data-network-key]').forEach(form => {
    const definition = networkFields.find(field => field.key === form.dataset.networkKey);
    if (definition.secret) return;
    const value = n[definition.property];
    form.querySelector('.current-value').textContent = `Laitteessa: ${value}${definition.text ? '' : ' s'}`;
    if (form.dataset.dirty !== 'true') form.elements.value.value = value;
  });
  updateSystemControls();
}
networkFields.forEach((definition, index) => {
  const form = document.createElement('form'); form.className = 'setting-row network-row'; form.dataset.networkKey = definition.key; form.dataset.dirty = 'false';
  const metadata = document.createElement('div'); metadata.className = 'setting-label';
  const label = document.createElement('label'); label.htmlFor = `network-${index}`; label.textContent = definition.label;
  const current = document.createElement('small'); current.className = 'current-value'; current.textContent = definition.secret ? 'Salasanaa ei näytetä' : 'Laitteessa: —';
  const draft = document.createElement('span'); draft.className = 'draft-label'; metadata.append(label, current, draft);
  const control = document.createElement('div'); control.className = 'setting-control';
  const input = document.createElement('input'); input.id = label.htmlFor; input.name = 'value'; input.type = definition.secret ? 'password' : definition.text ? 'text' : 'number'; input.required = true; input.disabled = true; input.autocomplete = definition.secret ? 'new-password' : 'off';
  if (!definition.text) { input.min = definition.min; input.max = definition.max; input.step = '1'; input.inputMode = 'numeric'; }
  control.append(input);
  if (!definition.text) { const unit = document.createElement('span'); unit.textContent = 's'; control.append(unit); }
  const button = document.createElement('button'); button.type = 'submit'; button.textContent = 'Tallenna'; button.disabled = true;
  form.append(metadata, control, button); $(`${definition.group}-options`).append(form);
  input.addEventListener('input', () => { input.setCustomValidity(''); dirtyForm(form); });
  form.addEventListener('submit', event => {
    event.preventDefault(); if (definition.text) validBytes(input, definition.min, definition.max);
    if (!form.reportValidity()) return;
    mutate('/api/network/settings', { key: definition.key, value: input.value }, form, definition.secret ? 'Tukiaseman salasana tallennettu. AP-yhteys voi katketa.' : 'Verkkoasetus tallennettu.', () => { if (definition.secret) input.value = ''; });
  });
});
for (const id of ['wifi-form', 'auth-form', 'ap-form']) $(id).querySelectorAll('input').forEach(input => input.addEventListener('input', () => { input.setCustomValidity(''); dirtyForm($(id)); }));
$('wifi-form').addEventListener('submit', event => {
  event.preventDefault(); const form = $('wifi-form'); validBytes(form.elements.ssid, 1, 32);
  if (!form.elements.open.checked) validBytes(form.elements.password, 8, 63);
  if (!form.reportValidity()) return;
  mutate('/api/wifi/credentials', { ssid: form.elements.ssid.value, password: form.elements.open.checked ? '' : form.elements.password.value }, form,
    'Verkkotunnukset tallennettu valmisteltavaksi. Ota ne käyttöön Yhdistä-painikkeella.', () => { form.elements.password.value = ''; });
});
$('auth-form').addEventListener('submit', event => {
  event.preventDefault(); const form = $('auth-form'); validBytes(form.elements.user, 1, 32, true); validBytes(form.elements.password, 8, 63);
  if (!form.reportValidity()) return;
  mutate('/api/auth/credentials', { user: form.elements.user.value, password: form.elements.password.value }, form, 'Kirjautumistunnukset tallennettu.', () => {
    form.elements.password.value = ''; session = null;
    $('login-change').textContent = 'Tunnukset vaihtuivat. Selain saattaa pyytää uuden kirjautumisen. Käytä juuri tallentamiasi tunnuksia.';
    $('login-change').hidden = false;
    $('login-reload').hidden = false;
  });
});
$('ap-form').addEventListener('submit', event => { event.preventDefault(); mutate('/api/ap', { on: $('ap-form').elements.on.checked }, $('ap-form'), 'Tukiaseman käsipyyntö päivitetty.'); });
$('wifi-connect').addEventListener('click', () => mutate('/api/wifi/connect', {}, null, 'Yhteyspyyntö hyväksytty. Yhteys ja osoite voivat vaihtua.'));
$('save-config').addEventListener('click', () => mutate('/api/save', {}, null, 'Kasteluasetukset tallennettu.'));
$('alarm-test').addEventListener('click', () => mutate('/api/alarm/test', {}, null, 'Yhden sekunnin hälytystesti käynnistetty.'));

// Nonce haetaan ennen ikkunaa, mutta jonoa ei pideta varattuna kayttajan
// miettiessa. GET-paivitykset sallitaan; backend mitatoi noncen muissa POSTeissa.
async function confirmSystemAction(action) {
  if (!fresh() || pendingCommands || (action === 'factory' && watering())) return;
  const intent = epoch; pendingCommands++; updateControls();
  await enqueue(async () => {
    try {
      await ensureSession(); if (intent !== epoch) return;
      const result = await request('/api/confirmation', { action });
      if (intent !== epoch) return;
      const dialog = $('system-dialog');
      $('confirm-title').textContent = action === 'factory' ? 'Palauta tehdasasetukset?' : 'Poista kotiverkon tunnukset?';
      $('confirm-detail').textContent = action === 'factory'
        ? 'Kasteluasetukset ja kalibroinnit palautuvat oletuksiin. Kotiverkon tunnukset poistuvat. AP: Versovahti / kastelu2. Kirjautuminen: kastelu / kastelu2. Historia ja sen asetukset säilyvät. Yhteys voi katketa.'
        : 'Aktiiviset ja valmisteltavat kotiverkon tunnukset poistuvat. Kotiverkkoyhteys katkeaa. Muut asetukset säilyvät.';
      dialog.returnValue = 'cancel'; dialog.showModal();
      dialog.addEventListener('close', () => {
        if (dialog.returnValue === 'confirm' && intent === epoch) mutate('/api/confirm', { action, confirmation: result.confirmation }, null,
          action === 'factory' ? 'Tehdasasetukset palautettu. Yhteys ja kirjautuminen voivat vaihtua.' : 'Kotiverkon tunnukset poistettu.', () => {
            const wifi = $('wifi-form'); wifi.dataset.dirty = 'false'; wifi.elements.password.value = ''; wifi.elements.open.checked = false; wifi.querySelector('.draft-label').textContent = '';
            if (action === 'factory') {
              session = null;
              $('login-change').textContent = 'Tehdasreset palautti kirjautumistunnukset: kastelu / kastelu2. Selain voi pyytää uuden kirjautumisen.';
              $('login-change').hidden = false;
              $('login-reload').hidden = false;
              document.querySelectorAll('.network-row,.credential-form').forEach(form => {
                form.dataset.dirty = 'false'; form.querySelector('.draft-label').textContent = '';
                form.querySelectorAll('input[type="password"]').forEach(input => input.value = '');
              });
            }
          });
      }, { once: true });
    } catch (error) { notice(error.message); }
    finally { pendingCommands--; updateControls(); }
  });
}
$('wifi-clear').addEventListener('click', () => confirmSystemAction('wifi_clear'));
$('factory-reset').addEventListener('click', () => confirmSystemAction('factory'));
$('dialog-stop').addEventListener('click', () => $('stop-all').click());
$('login-reload').addEventListener('click', () => location.reload());
window.irrigationSystem = { render: renderSystem, controls: updateSystemControls };
if (lastState?.network) renderSystem(lastState);
updateSystemControls();
