'use strict';
// Optional navigation and a read-only summary. Settings use app.js forms/API.
(() => {
  let step = 1, boot = null;
  const passwordState = value => value === true ? 'Oletussalasana on käytössä · vaihda salasana.'
    : value === false ? 'Oletussalasana on vaihdettu.' : 'Tilatietoa ei saatu.';
  function showStep(focus = false) {
    const match = /^#vaihe-([1-5])$/.exec(location.hash);
    step = match ? Number(match[1]) : 1;
    document.querySelectorAll('.setup-step').forEach(panel => panel.hidden = Number(panel.dataset.step) !== step);
    document.querySelectorAll('[data-setup-step]').forEach(button => {
      if (Number(button.dataset.setupStep) === step) button.setAttribute('aria-current', 'step');
      else button.removeAttribute('aria-current');
    });
    $('setup-previous').disabled = step === 1;
    $('setup-next').hidden = step === 5;
    $('setup-position').textContent = `Vaihe ${step} / 5`;
    if (focus) $(`setup-title-${step}`).focus();
  }
  function go(value) { location.hash = `vaihe-${value}`; }
  document.querySelectorAll('[data-setup-step]').forEach(button => button.addEventListener('click', () => go(Number(button.dataset.setupStep))));
  $('setup-previous').addEventListener('click', () => go(step - 1));
  $('setup-next').addEventListener('click', () => go(step + 1));
  window.addEventListener('hashchange', () => showStep(true));
  function controls() {
    const text = fresh() ? 'Laitetiedot ovat ajan tasalla.' : 'Yhteys puuttuu tai tiedot ovat vanhoja. Yhteenveto ei vahvista nykyistä laitetilaa.';
    if ($('setup-live').textContent !== text) $('setup-live').textContent = text;
  }
  function render(data) {
    if (boot && data.boot_id !== boot) $('setup-wiring').checked = false;
    boot = data.boot_id;
    $('setup-auth-password').textContent = passwordState(data.network?.auth_default_password);
    $('setup-ap-password').textContent = passwordState(data.network?.ap_default_password);
    const enabled = data.sensors.filter(sensor => sensor.enabled);
    const defaults = enabled.filter(sensor => !sensor.calibrated).length;
    const dirty = document.querySelectorAll('.setting-row[data-dirty="true"],.calibration-form[data-dirty="true"],#zone-settings[data-dirty="true"]').length;
    const rows = [
      `Antureita sallittu ${enabled.length} / ${data.sensors.length}. Kelvollinen viimeisin mittaus ${enabled.filter(sensor => sensor.valid).length} anturilla; tarkista myös mittausten iät Anturit-vaiheessa.`,
      defaults ? `Oletuskalibrointi käytössä ${defaults} sallitulla anturilla. Tarkista soveltuvuus itse.` : enabled.length ? 'Kaikilla sallituilla antureilla on oma kalibrointi.' : 'Anturivalintoja ei ole tehty.',
      ...(data.irrigation_mode === 'per_zone' ? (data.zone_control?.zones || []).filter(z => z.enabled).map(z => `${z.name}: pumppu ${z.pump} · anturit ${z.sensors.join(', ')} · rajat ${z.threshold}/${z.target} % · tauko ${z.cooldown_seconds} s.`) : []),
      `Kastelutapa ${data.irrigation_mode === 'per_zone' ? 'laatikkokohtainen' : 'yhteiskastelu'}. Yhteistilan käynnistysraja ${data.threshold} % · tavoitekosteus ${data.target} % · pumpun turva-aika ${data.maxpump_seconds} s.`,
      `Pumppuja sallittu ${data.pumps.filter(pump => pump.enabled).length} / ${data.pumps.length}; päälle ohjattu ${data.pumps.filter(pump => pump.output_on).length}. Tämä ei ole pumppupalaute.`,
      `Selainkirjautuminen: ${passwordState(data.network?.auth_default_password)}`,
      `Tukiasema: ${passwordState(data.network?.ap_default_password)}`,
      $('setup-wiring').checked ? 'Oma merkintä: kytkennät ja fyysinen pysäytys tarkistettu. Laite ei varmista merkintää.' : 'Kytkentöjen ja fyysisen pysäytyksen tarkistusta ei ole merkitty tässä näkymässä.',
      dirty ? `Tallentamattomia lomakkeita: ${dirty}. Vaiheen vaihtaminen ei tallenna niitä.` : 'Lomakkeissa ei ole tallentamattomia muokkauksia.',
      data.config_load_failed ? 'Asetusten latausvirhe estää kastelun.' : data.config_save_failed ? 'Asetusten tallennus on epäonnistunut. Kaikkien muutosten säilymistä ei ole vahvistettu.' : 'Laitteen kasteluasetuksissa ei ole ilmoitettua lataus- tai tallennusvirhettä.'
    ];
    $('setup-summary').replaceChildren(...rows.map(text => { const item = document.createElement('li'); item.textContent = text; return item; }));
    controls();
  }
  $('setup-wiring').addEventListener('change', () => { if (lastState) render(lastState); });
  window.irrigationSetup = { render, controls };
  showStep();
  if (lastState) render(lastState);
})();
