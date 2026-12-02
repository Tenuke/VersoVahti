#pragma once

// Yksi bitti per syy: ADC-virheet 0..7, kalibrointivaroitukset 8..15,
// cfg-lataus/tallennus 16/17 ja verkkoasetusten lataus/tallennus 18/19.
// Kaikki kutsut tehdaan loop-tehtavassa. Tama osa EI muuta pumppuja tai mittauksia.
uint32_t alarmActive = 0;
uint32_t alarmAcknowledged = 0;
bool alarmOutputOn = false;
bool alarmWasEnabled = false;
// Fyysisen pysyvan kytkimen tila, ei kuittaus eika NVS-asetus.
bool alarmMutedBySwitch = false;
bool alarmWasMutedBySwitch = false;
bool alarmPulseSent = false;
bool alarmTestRunning = false;
unsigned long alarmPulseStarted = 0;
unsigned long alarmTestStarted = 0;
const unsigned long ALARM_PULSE_MS = 100;
const unsigned long ALARM_TEST_MS = 1000;

// Palauttaa pysyvan tunnisteen Serialille ja API:lle. Anturinumero
// valitetaan erikseen, jotta viesti ei vaadi dynaamista tekstivarastoa.
const char* alarmCode(int bit) {
  if (bit < 8) return "sensor_read_failed";
  if (bit < 16) return "sensor_out_of_range";
  if (bit == 16) return "config_load_failed";
  if (bit == 17) return "config_save_failed";
  if (bit == 18) return "network_load_failed";
  if (bit == 20) return "tank_low";
  return "network_save_failed";
}

// Paivittaa syyt, kuittaukset ja pulssiajastimen. Palautunut syy poistaa
// oman kuittauksensa: saman vian uusi esiintyminen on siten uusi halytys.
// Uusi syy aloittaa pulssin heti, vaikka jokin toinen syy olisi jo kuitattu.
void updateAlarmConditions(uint32_t current) {
  uint32_t changed = alarmActive ^ current;
  uint32_t raised = current & ~alarmActive;
  for (int bit = 0; bit < 21; bit++) {
    if (!(changed & (1UL << bit))) continue;
    Serial.print(current & (1UL << bit) ? "[ALARM] Active: " : "[ALARM] Recovered: ");
    Serial.print(alarmCode(bit));
    if (bit < 16) {
      Serial.print(" sensor=");
      Serial.print(bit % 8);
    }
    Serial.println();
  }
  alarmActive = current;
  alarmAcknowledged &= current;
  if (raised) alarmPulseSent = false;
}

// Muodostaa tilakuvan nykyisista virhelipuista, ei tee uutta ADC-mittausta.
// Pois kaytosta olevaa tai viela mittaamatonta anturia ei merkitse vialliseksi.
// Wi-Fi-yhteyden puuttuminen ja normaali maxpump-lopetus eivat ole halytyksia.
void collectAlarmConditions() {
  uint32_t current = 0;
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (!sensorEnabled[i]) continue;
    if (sensorReadings[i].hasAttempt && (!sensorReadings[i].lastAttemptValid ||
        (zoneModeSelected() && zoneController.awaitingRecovery(i))))
      current |= 1UL << i;
    if (sensorWarningsEnabled && sensorWarningActive[i])
      current |= 1UL << (8 + i);
  }
  if (configLoadFailed) current |= 1UL << 16;
  if (configSaveFailed) current |= 1UL << 17;
  if (!networkSettingsReady) current |= 1UL << 18;
  if (networkSaveFailed) current |= 1UL << 19;
  if (tankEnabled && tankAlarm && tankMonitor.level == TANK_LOW) current |= 1UL << 20;
  updateAlarmConditions(current);
}

// Ei delayta: millis-vahennykset toimivat myos laskurin kiertyessa.
// Pulssi voi kestaa pidempaan, jos muu loop-kutsu viivastyy. GPIO5 ohjaa
// LOW-aktiivisen relemoduulin IN-tuloa 3.3 V tasoilla ja erillista LEDia.
// Releen vaihtokosketin ohjaa 5 V HIGH-trigger-summerin SIG-tuloa.
void updateAlarmOutput(unsigned long now) {
  if (alarmOutputEnabled != alarmWasEnabled) alarmPulseSent = false;
  alarmWasEnabled = alarmOutputEnabled;
  if (alarmMutedBySwitch != alarmWasMutedBySwitch) alarmPulseSent = false;
  alarmWasMutedBySwitch = alarmMutedBySwitch;
  bool allowed = alarmOutputEnabled && !alarmMutedBySwitch && !alarmQuietMuted();
  if (!allowed) alarmTestRunning = false;
  if (alarmTestRunning && now - alarmTestStarted >= ALARM_TEST_MS)
    alarmTestRunning = false;
  bool pending = (alarmActive & ~alarmAcknowledged) != 0;
  bool on = false;
  if (allowed && alarmTestRunning) on = true;
  else if (allowed && pending) {
    if (!alarmPulseSent || now - alarmPulseStarted >= alarmRepeatSeconds * 1000UL) {
      alarmPulseStarted = now;
      alarmPulseSent = true;
    }
    on = now - alarmPulseStarted < ALARM_PULSE_MS;
  } else alarmPulseSent = false;
  if (on != alarmOutputOn) {
    alarmOutputOn = on;
    digitalWrite(ALARM_OUTPUT_PIN, on ? LOW : HIGH);
  }
}

void updateAlarms() {
  collectAlarmConditions();
  updateAlarmOutput(millis());
}

// Kuittaus hiljentaa vain nyt aktiiviset syyt, ei korjaa tai poista niita.
// Ei NVS-kirjoitusta: resetin jalkeen edelleen voimassa oleva vika halyttaa.
void acknowledgeAlarms() {
  collectAlarmConditions();
  alarmAcknowledged = alarmActive;
  alarmTestRunning = false;
  updateAlarmOutput(millis());
  Serial.println("[ALARM] Current alarms acknowledged; causes remain visible.");
}

// Kokeilee vain LED/summerilahtoa, ei muuta virheita tai pumppuja.
// Uusi testikomento ei pidenna jo kaynnissa olevaa yhden sekunnin testia.
bool testAlarmOutput() {
  if (!alarmOutputEnabled || alarmMutedBySwitch || alarmQuietMuted()) return false;
  if (!alarmTestRunning) {
    alarmTestRunning = true;
    alarmTestStarted = millis();
  }
  updateAlarms();
  return true;
}

void printAlarmStatus() {
  updateAlarms();
  Serial.print("Alarm output enabled: ");
  Serial.println(alarmOutputEnabled ? "ON" : "OFF");
  Serial.print("Physical alarm mute switch: ");
  Serial.println(alarmMutedBySwitch ? "MUTED (LED and buzzer, including test)" : "NORMAL");
  Serial.print("Quiet hours: ");
  Serial.println(!alarmQuietEnabled ? "OFF" : alarmQuietMuted() ? "MUTED" : "OUTSIDE SCHEDULE");
  Serial.print("Alarm repeat seconds: ");
  Serial.println(alarmRepeatSeconds);
  Serial.print("Alarm active mask: ");
  Serial.println(alarmActive);
  for (int bit = 0; bit < 21; bit++) {
    if (!(alarmActive & (1UL << bit))) continue;
    Serial.print(alarmCode(bit));
    if (bit < 16) { Serial.print(" sensor="); Serial.print(bit % 8); }
    Serial.println(alarmAcknowledged & (1UL << bit) ? " ACKNOWLEDGED" : " UNACKNOWLEDGED");
  }
}
