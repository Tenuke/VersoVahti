#pragma once
#include <esp_http_server.h>
#include <esp_random.h>
#include <mbedtls/base64.h>
#include <cJSON.h>
#include <math.h>
#include <freertos/semphr.h>
#include <memory>
#include "web_security.h"
#include "web_assets.h"

// HTTP-palvelin lukee socketit omassa SDK-tehtavassaan. Se ei lue tai muuta
// kastelun globaaleja muuttujia: vain POD-kopiot siirretaan lyhyessa kriittisessa
// osassa. loop kasittelee yhden rajatun tyopaikan. Hidas HTTP-asiakas ei siis
// pysayta turva-ajastinta. JSONin lukemiseen/kirjoittamiseen kaytetaan cJSONia.
const size_t WEB_BODY_SIZE = 768;
const size_t WEB_RESPONSE_SIZE = 12288;
const char WEB_BACKUP_PATH[] = "/api/config/backup";
const char WEB_RESTORE_PATH[] = "/api/config/restore";
const size_t WEB_RESTORE_SIZE = 12288;
enum WebJobState { WEB_IDLE, WEB_WAITING, WEB_WORKING, WEB_DONE, WEB_CANCELLED };
struct WebSecuritySnapshot {
  bool ready;
  uint32_t revision;
  char user[33], password[64], csrf[33], boot[33], home[16], ap[16];
};
struct WebJob {
  WebJobState state;
  unsigned long received;
  uint32_t revision;
  bool post;
  char path[48], body[WEB_RESTORE_SIZE + 1], response[WEB_RESPONSE_SIZE];
  int status;
};
struct WebPumpTicket {
  char token[33];
  unsigned long issued;
  int id; // -1 = kaikki pumput; muuten validoitu id.
  bool running, used;
};
WebSecuritySnapshot webSecurity = {};
WebJob webJob = {};
WebPumpTicket webTickets[WEB_TICKET_COUNT] = {};
char zoneWebChangeToken[33] = {};
uint32_t zoneWebChangeRequest=0;
void invalidateZoneTickets();
char webConfirmation[33] = {};
char webConfirmationAction[16] = {};
portMUX_TYPE webMux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t webCompleted = nullptr;
httpd_handle_t webServer = nullptr;
unsigned long webStartAttemptTime = 0;
bool webStartAttempted = false;
bool restorePending = false;
bool restoreFailed = false;

void webRandomToken(char* token) {
  uint32_t random[4];
  esp_fill_random(random, sizeof(random));
  snprintf(token, 33, "%08lx%08lx%08lx%08lx", (unsigned long)random[0],
    (unsigned long)random[1], (unsigned long)random[2], (unsigned long)random[3]);
}

void cancelWebConfirmation() {
  zoneChanges.cancel();
  zoneWebChangeToken[0]='\0';
  webConfirmation[0] = '\0';
  webConfirmationAction[0] = '\0';
}

void invalidateWebPumpTickets() {
  invalidateZoneTickets();
  memset(webTickets, 0, sizeof(webTickets));
}

bool webApiRunning() { return webServer != nullptr; }

// loop paivittaa tunnukset ja osoitteet. Tunnusten vaihto mitatoi vanhan
// CSRF:n, kaikki pumppulipukkeet ja odottavan web-vahvistuksen.
void syncWebSecurity() {
  WebSecuritySnapshot next = webSecurity; // Vain loop kirjoittaa snapshotia.
  bool changed = strcmp(next.user, networkSettings.authUser) != 0 ||
    strcmp(next.password, networkSettings.authPassword) != 0 || next.ready != networkSettingsReady;
  next.ready = networkSettingsReady;
  strcpy(next.user, networkSettings.authUser);
  strcpy(next.password, networkSettings.authPassword);
  if (!next.boot[0]) webRandomToken(next.boot);
  if (changed || !next.csrf[0]) {
    webRandomToken(next.csrf);
    next.revision++;
    invalidateWebPumpTickets();
    cancelWebConfirmation();
  }
  String home = stationConnected ? WiFi.localIP().toString() : "";
  String ap = accessPointRunning ? WiFi.softAPIP().toString() : "";
  home.toCharArray(next.home, sizeof(next.home));
  ap.toCharArray(next.ap, sizeof(next.ap));
  portENTER_CRITICAL(&webMux);
  webSecurity = next;
  portEXIT_CRITICAL(&webMux);
}

// Yhtenaistetty JSON-virhe ilman pyynnon sisallon tai salasanan kaiutusta.
esp_err_t webHttpError(httpd_req_t* req, const char* status, const char* code) {
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_set_hdr(req, "Connection", "close");
  char response[128];
  snprintf(response, sizeof(response), "{\"ok\":false,\"error\":\"%s\"}", code);
  return httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
}

String webHeader(httpd_req_t* req, const char* name, size_t limit = 256) {
  size_t size = httpd_req_get_hdr_value_len(req, name);
  if (!size || size > limit)
    return "";
  char buffer[257];
  if (httpd_req_get_hdr_value_str(req, name, buffer, size + 1) != ESP_OK)
    return "";
  return String(buffer);
}

bool webBasicAuth(const String& authorization, const WebSecuritySnapshot& security) {
  if (!authorization.startsWith("Basic "))
    return false;
  unsigned char decoded[100];
  size_t length = 0;
  String encoded = authorization.substring(6);
  if (mbedtls_base64_decode(decoded, sizeof(decoded), &length,
      (const unsigned char*)encoded.c_str(), encoded.length()) != 0)
    return false;
  size_t userLength = strlen(security.user), passwordLength = strlen(security.password);
  if (length != userLength + 1 + passwordLength)
    return false;
  unsigned char difference = decoded[userLength] ^ ':';
  for (size_t i = 0; i < userLength; i++) difference |= decoded[i] ^ security.user[i];
  for (size_t i = 0; i < passwordLength; i++) difference |= decoded[userLength + 1 + i] ^ security.password[i];
  memset(decoded, 0, sizeof(decoded));
  return difference == 0;
}

// Sivut ovat vain muuttumattomia flash-resursseja: niiden tarjoilu ei lue
// kastelutilaa eika tarvitse ohjaustehtavan tyopaikkaa. Sama kirjautuminen
// ja Host-tarkistus suojaavat sivuja ja API:a. CSP sallii vain omat resurssit.
bool serveWebAsset(httpd_req_t* req, esp_err_t& sent) {
  const char* path = strcmp(req->uri, "/") == 0 ? "/index.html" : req->uri;
  for (const WebAsset& asset : webAssets) {
    if (strcmp(path, asset.path)) continue;
    httpd_resp_set_type(req, asset.type);
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(req, "Content-Security-Policy", "default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'self'");
    httpd_resp_set_hdr(req, "Connection", "close");
    sent = httpd_resp_send(req, (const char*)asset.data, asset.size);
    return true;
  }
  return false;
}

// Ainoa SDK-reittikasittelija kaikille URI:lle. 404 ja vaarat metoditkin
// vaativat kirjautumisen; ei avoimia sivuja tai mielivaltaista CORS-paasya.
bool webRestoreBody(const char* body) {
  bool quoted = false;
  int depth = 0;
  for (; *body; ++body) {
    if (quoted) {
      if (*body == '"') quoted = false;
      else if (*body == '\\') {
        if (!*++body || strncmp(body, "u0000", 5) == 0) return false;
      }
    } else if (*body == '"') quoted = true;
    else if (*body == '{' || *body == '[') {
      if (++depth > 5) return false;
    } else if (*body == '}' || *body == ']') {
      if (--depth < 0) return false;
    }
  }
  return depth == 0 && !quoted;
}

esp_err_t handleWebRequest(httpd_req_t* req) {
  WebSecuritySnapshot security;
  portENTER_CRITICAL(&webMux);
  security = webSecurity;
  portEXIT_CRITICAL(&webMux);
  if (!security.ready)
    return webHttpError(req, "503 Service Unavailable", "network_settings_unavailable");
  String host = webHeader(req, "Host", 64);
  if (!webHostAllowed(host, security.home, security.ap))
    return webHttpError(req, "403 Forbidden", "invalid_host");
  if (!webBasicAuth(webHeader(req, "Authorization"), security)) {
    httpd_resp_set_hdr(req, "WWW-Authenticate", "Basic realm=\"Versovahti\", charset=\"UTF-8\"");
    return webHttpError(req, "401 Unauthorized", "authentication_required");
  }
  bool post = req->method == HTTP_POST;
  if (req->method != HTTP_GET && !post)
    return webHttpError(req, "405 Method Not Allowed", "method_not_allowed");
  if (strlen(req->uri) >= sizeof(webJob.path) || strchr(req->uri, '?'))
    return webHttpError(req, "400 Bad Request", "invalid_uri");
  if (!post && req->content_len == 0) {
    esp_err_t sent;
    if (serveWebAsset(req, sent)) return sent;
  }
  if (post && (!webOriginAllowed(webHeader(req, "Origin", 80), host) ||
      !webTokenMatches(security.csrf, webHeader(req, "X-CSRF-Token", 32))))
    return webHttpError(req, "403 Forbidden", "csrf_or_origin_rejected");
  bool restore = post && strcmp(req->uri, WEB_RESTORE_PATH) == 0;
  bool zonePrepare=post && strcmp(req->uri,"/api/zones/prepare")==0;
  bool structured=restore || zonePrepare;
  String contentType = webHeader(req, "Content-Type", 80);
  if ((post && (req->content_len == 0 || req->content_len > (restore ? WEB_RESTORE_SIZE : zonePrepare ? 4096 : WEB_BODY_SIZE) ||
        (contentType != "application/json" && contentType != "application/json; charset=utf-8"))) ||
      (!post && req->content_len != 0))
    return webHttpError(req, "400 Bad Request", "invalid_body_or_content_type");
  char smallBody[WEB_BODY_SIZE + 1];
  std::unique_ptr<char[]> restoreBody(structured ? new (std::nothrow) char[req->content_len + 1] : nullptr);
  if (structured && !restoreBody) return webHttpError(req, "503 Service Unavailable", "out_of_memory");
  char* body = structured ? restoreBody.get() : smallBody;
  unsigned long started = millis();
  size_t received = 0;
  while (received < req->content_len) {
    if (millis() - started >= WEB_JOB_MS)
      return webHttpError(req, "408 Request Timeout", "body_timeout");
    int count = httpd_req_recv(req, body + received, req->content_len - received);
    if (count <= 0) return ESP_FAIL; // SDK sulkee socketin.
    received += count;
  }
  if (memchr(body, '\0', received))
    return webHttpError(req, "400 Bad Request", "nul_not_allowed");
  body[received] = '\0';
  if (post && !(structured ? webRestoreBody(body) : webFlatBody(body)))
    return webHttpError(req, "400 Bad Request", "flat_json_object_required");
  xSemaphoreTake(webCompleted, 0); // Poista mahdollinen vanha ilmoitus.
  portENTER_CRITICAL(&webMux);
  bool free = webJob.state == WEB_IDLE;
  if (free) {
    strcpy(webJob.path, req->uri);
    memcpy(webJob.body, body, received + 1);
    webJob.post = post;
    webJob.revision = security.revision;
    webJob.received = millis();
    webJob.state = WEB_WAITING;
  }
  portEXIT_CRITICAL(&webMux);
  if (restore) {
    memset(body, 0, received + 1);
    restoreBody.reset();
  }
  if (!free) return webHttpError(req, "503 Service Unavailable", "control_busy");
  unsigned long waitStarted = millis();
  bool completed = false;
  while (millis() - waitStarted < WEB_JOB_MS) {
    unsigned long elapsed = millis() - waitStarted;
    if (elapsed >= WEB_JOB_MS || xSemaphoreTake(webCompleted, pdMS_TO_TICKS(WEB_JOB_MS - elapsed)) != pdTRUE) break;
    portENTER_CRITICAL(&webMux);
    completed = webJob.state == WEB_DONE;
    portEXIT_CRITICAL(&webMux);
    if (completed) break; // Mahdollinen vanha semafori-ilmoitus ei riita vastaukseksi.
  }
  if (!completed) {
    portENTER_CRITICAL(&webMux);
    if (webJob.state == WEB_WAITING) {
      if (restore) memset(webJob.body, 0, sizeof(webJob.body));
      webJob.state = WEB_IDLE;
    }
    else if (webJob.state == WEB_WORKING) webJob.state = WEB_CANCELLED;
    else if (webJob.state == WEB_DONE) {
      if (strcmp(webJob.path, WEB_BACKUP_PATH) == 0) memset(webJob.response, 0, sizeof(webJob.response));
      webJob.state = WEB_IDLE;
    }
    portEXIT_CRITICAL(&webMux);
    return webHttpError(req, "504 Gateway Timeout", "result_unknown_refresh_state");
  }
  const char* status = webJob.status == 200 ? "200 OK" : webJob.status == 202 ? "202 Accepted" :
    webJob.status == 400 ? "400 Bad Request" : webJob.status == 403 ? "403 Forbidden" :
    webJob.status == 404 ? "404 Not Found" : webJob.status == 409 ? "409 Conflict" :
    webJob.status == 429 ? "429 Too Many Requests" : "503 Service Unavailable";
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  httpd_resp_set_hdr(req, "Connection", "close");
  esp_err_t sent = httpd_resp_send(req, webJob.response, HTTPD_RESP_USE_STRLEN);
  if (strcmp(webJob.path, WEB_BACKUP_PATH) == 0) memset(webJob.response, 0, sizeof(webJob.response));
  portENTER_CRITICAL(&webMux);
  webJob.state = WEB_IDLE;
  portEXIT_CRITICAL(&webMux);
  return sent;
}

// cJSON* on osoitin JSON-puuhun. Puuhun liitetyt lapset vapautuvat samalla
// cJSON_Delete-kutsulla kuin juuri; niita ei vapauteta erikseen. Syotteen
// valuestring-osoittimet elavat vain input-puun ajan, joten pysyviin asetuksiin
// kopioidaan merkit, ei osoitinta. Resultin omistaa processWebJob.
void webError(cJSON* result, int status, const char* code) {
  webJob.status = status;
  cJSON_AddBoolToObject(result, "ok", false);
  cJSON_AddStringToObject(result, "error", code);
}

// Vaatimus on kokonaisluku, ei tekstin toInt-oletus tai liukuluvun katkaisu.
bool webInteger(cJSON* input, const char* key, long minimum, long maximum, long& value) {
  cJSON* item = cJSON_GetObjectItemCaseSensitive(input, key);
  if (!cJSON_IsNumber(item) || !isfinite(item->valuedouble) ||
      floor(item->valuedouble) != item->valuedouble || item->valuedouble < minimum || item->valuedouble > maximum)
    return false;
  value = (long)item->valuedouble;
  return true;
}

const char* webText(cJSON* input, const char* key) {
  cJSON* item = cJSON_GetObjectItemCaseSensitive(input, key);
  return cJSON_IsString(item) ? item->valuestring : nullptr;
}

// JSON-objektissa ei sallita kahta samaa avainta. cJSON ei itsessaan hylkaa niita.
bool webUniqueKeys(cJSON* input) {
  if (!cJSON_IsObject(input)) return false;
  for (cJSON* a = input->child; a; a = a->next)
    for (cJSON* b = a->next; b; b = b->next)
      if (strcmp(a->string, b->string) == 0) return false;
  return true;
}

#include "zone_json.h"
#include "zone_status.h"

void webSensorData(cJSON* result) {
  cJSON* sensors = cJSON_AddArrayToObject(result, "sensors");
  unsigned long now = millis();
  for (int i = 0; i < MAX_SENSORS; i++) {
    cJSON* item = cJSON_CreateObject(); cJSON_AddItemToArray(sensors, item);
    cJSON_AddNumberToObject(item, "id", i);
    cJSON_AddBoolToObject(item, "enabled", sensorEnabled[i]);
    cJSON_AddBoolToObject(item, "valid", sensorEnabled[i] && sensorReadings[i].hasReading && sensorReadings[i].lastAttemptValid);
    cJSON_AddBoolToObject(item, "has_reading", sensorReadings[i].hasReading);
    cJSON_AddBoolToObject(item, "has_attempt", sensorReadings[i].hasAttempt);
    cJSON_AddBoolToObject(item, "last_attempt_valid", sensorReadings[i].lastAttemptValid);
    cJSON_AddBoolToObject(item, "warning", sensorWarningActive[i]);
    if (sensorReadings[i].hasAttempt)
      cJSON_AddNumberToObject(item, "last_attempt_age_ms", (unsigned long)(now - sensorReadings[i].lastAttemptTime));
    else cJSON_AddNullToObject(item, "last_attempt_age_ms");
    if (sensorReadings[i].hasReading) {
      cJSON_AddNumberToObject(item, "raw", sensorReadings[i].raw);
      cJSON_AddNumberToObject(item, "moisture", sensorReadings[i].percent);
      cJSON_AddNumberToObject(item, "age_ms", (unsigned long)(now - sensorReadings[i].lastSuccessTime));
    } else {
      cJSON_AddNullToObject(item, "raw"); cJSON_AddNullToObject(item, "moisture"); cJSON_AddNullToObject(item, "age_ms");
    }
    cJSON_AddBoolToObject(item, "calibrated", sensorCalibrated[i]);
    cJSON_AddNumberToObject(item, "dry", sensorCalibration[i].dry);
    cJSON_AddNumberToObject(item, "wet", sensorCalibration[i].wet);
  }
  int moisture = zoneModeSelected() ? -1 : cachedGlobalMoisture();
  if (moisture < 0) cJSON_AddNullToObject(result, "cached_moisture");
  else cJSON_AddNumberToObject(result, "cached_moisture", moisture);
  cJSON_AddStringToObject(result, "mode_name", zoneModeSelected() ? "Per-zone" : moistureModeName());
  cJSON_AddBoolToObject(result, "refresh_pending", sensorRefreshPending);
}

void webRoomData(cJSON* result) {
  unsigned long now = millis();
  cJSON* room = cJSON_AddObjectToObject(result, "room");
  cJSON_AddBoolToObject(room, "valid", roomReadingValid(now));
  cJSON_AddBoolToObject(room, "has_reading", roomHasReading);
  cJSON_AddBoolToObject(room, "last_attempt_valid", roomLastAttemptValid);
  if (roomHasReading) {
    cJSON_AddNumberToObject(room, "temperature_c", roomTemperature);
    cJSON_AddNumberToObject(room, "humidity_percent", roomHumidity);
    cJSON_AddNumberToObject(room, "age_ms", (unsigned long)(now - roomSuccessTime));
  } else {
    cJSON_AddNullToObject(room, "temperature_c");
    cJSON_AddNullToObject(room, "humidity_percent");
    cJSON_AddNullToObject(room, "age_ms");
  }
}

// Read-only snapshot in loop, just like webState. No measurements or commands.
void webIrrigationStatus(cJSON* result) {
  unsigned long now = millis();
  unsigned long wait = 0;
  const char* reason = "waiting_check";
  if (configLoadFailed) reason = "config_error";
  else if (zoneModeSelected() && state != MANUAL) reason = "per_zone";
  else if (tankBlocksAutomatic() && state != MANUAL) reason = "tank_low";
  else if (state == WATERING) reason = "automatic_watering";
  else if (state == MANUAL) reason = "manual_watering";
  else if (countEnabledSensors() == 0) reason = "no_sensors";
  else if (!anyPumpEnabled()) reason = "no_pumps";
  else if (state == COOLDOWN) {
    reason = "cooldown";
    wait = sharedCooldownRemaining(now);
  } else if (historyFormat || historyClear) reason = "history_maintenance";
  else if (state == CHECK) {
    reason = !sensorPowerReady() ? "sensor_settling" :
             dryReadingCounter > 0 ? "confirming_dry" : "checking";
  } else {
    unsigned long elapsed = now - lastCheckTime;
    wait = hasScheduledMeasurement && elapsed < checkInterval ? checkInterval - elapsed : 0;
    reason = wait == 0 ? "check_due" :
             lastAutomaticCheckFailed ? "waiting_after_sensor_error" : "waiting_check";
  }
  cJSON* status = cJSON_AddObjectToObject(result, "irrigation");
  if (!status) return;
  cJSON_AddStringToObject(status, "reason", reason);
  cJSON_AddNumberToObject(status, "wait_remaining_ms", wait);
  cJSON_AddNumberToObject(status, "dry_confirmed", dryReadingCounter);
  cJSON_AddNumberToObject(status, "dry_required", dryReadingsRequired);
  cJSON_AddNumberToObject(status, "threshold", waterThreshold);
  cJSON_AddNumberToObject(status, "target", targetMoisture);
  if (lastIrrigationStopReason) {
    cJSON* stop = cJSON_AddObjectToObject(status, "last_stop");
    if (stop) {
      cJSON_AddStringToObject(stop, "reason", lastIrrigationStopReason);
      // 64-bit monotonic time avoids a false recent stop after millis() wraps.
      cJSON_AddNumberToObject(stop, "age_ms", esp_timer_get_time() / 1000 - lastIrrigationStopMs);
    }
  } else cJSON_AddNullToObject(status, "last_stop");
}

void webState(cJSON* result) {
  webIrrigationStatus(result);
  webZoneRuntime(result);
  webRoomData(result);
  updateAlarms();
  cJSON_AddBoolToObject(result, "alarm_output_enabled", alarmOutputEnabled);
  cJSON_AddNumberToObject(result, "alarm_repeat_seconds", alarmRepeatSeconds);
  cJSON_AddBoolToObject(result, "alarm_output_on", alarmOutputOn);
  cJSON_AddBoolToObject(result, "alarm_test_running", alarmTestRunning);
  cJSON_AddBoolToObject(result, "alarm_muted_by_switch", alarmMutedBySwitch);
  cJSON_AddBoolToObject(result, "alarm_quiet_enabled", alarmQuietEnabled);
  cJSON_AddNumberToObject(result, "alarm_quiet_start", alarmQuietStart);
  cJSON_AddNumberToObject(result, "alarm_quiet_end", alarmQuietEnd);
  cJSON_AddBoolToObject(result, "alarm_quiet_muted", alarmQuietMuted());
  cJSON_AddBoolToObject(result, "alarm_quiet_clock_known", alarmLocalMinute(time(nullptr)) >= 0);
  cJSON* alarms = cJSON_AddArrayToObject(result, "alarms");
  for (int bit = 0; bit < 21; bit++) {
    if (!(alarmActive & (1UL << bit))) continue;
    cJSON* item = cJSON_CreateObject(); cJSON_AddItemToArray(alarms, item);
    cJSON_AddStringToObject(item, "code", alarmCode(bit));
    if (bit < 16) cJSON_AddNumberToObject(item, "sensor", bit % 8);
    cJSON_AddBoolToObject(item, "acknowledged", (alarmAcknowledged & (1UL << bit)) != 0);
  }
  cJSON_AddStringToObject(result, "state", stateName());
  cJSON_AddNumberToObject(result, "uptime_ms", millis());
  cJSON_AddBoolToObject(result, "config_load_failed", configLoadFailed);
  cJSON_AddBoolToObject(result, "config_save_failed", configSaveFailed);
  cJSON_AddBoolToObject(result, "tank_enabled", tankEnabled);
  cJSON_AddBoolToObject(result, "tank_stop_auto", tankStopAuto);
  cJSON_AddBoolToObject(result, "tank_alarm", tankAlarm);
  cJSON_AddStringToObject(result, "tank_level", !tankEnabled ? "off" :
    tankMonitor.level == TANK_LOW ? "low" : tankMonitor.level == TANK_ENOUGH ? "enough" : "checking");
  if (hasAutomaticMoisture) cJSON_AddNumberToObject(result, "automatic_moisture", globalMoisture);
  else cJSON_AddNullToObject(result, "automatic_moisture");
  bool watering = state == WATERING || state == MANUAL;
  unsigned long elapsed = watering ? millis() - pumpStartTime : 0;
  unsigned long remaining=watering && elapsed<maxPumpTime ? maxPumpTime-elapsed:0;
  if(zoneModeSelected() && state!=MANUAL) {
    remaining=anyPumpRunning()?maxPumpTime:0;
    for(int p=0;p<NUM_PUMPS;++p)if(pumpRunning[p]) {unsigned long own=zonePumpRemaining(p,millis());if(own<remaining)remaining=own;}
  }
  cJSON_AddNumberToObject(result, "pump_remaining_ms",remaining);
  cJSON* pumps = cJSON_AddArrayToObject(result, "pumps");
  for (int i = 0; i < NUM_PUMPS; i++) {
    cJSON* item = cJSON_CreateObject(); cJSON_AddItemToArray(pumps, item);
    cJSON_AddNumberToObject(item, "id", i);
    cJSON_AddBoolToObject(item, "enabled", pumpEnabled[i]);
    cJSON_AddBoolToObject(item, "output_on", pumpRunning[i]);
    cJSON_AddNumberToObject(item,"remaining_ms",zonePumpRemaining(i,millis()));
  }
  cJSON_AddBoolToObject(result, "wifi_connected", stationConnected);
  cJSON_AddBoolToObject(result, "ap_on", accessPointRunning);
  cJSON_AddBoolToObject(result, "ap_conflict", accessPointConflict);
  cJSON_AddBoolToObject(result, "manual_ap", manualAccessPoint);
  cJSON_AddBoolToObject(result, "ap_switch_on", accessPointSwitchOn);
  cJSON_AddStringToObject(result, "home_ip", webSecurity.home);
  cJSON_AddStringToObject(result, "ap_ip", webSecurity.ap);
  webSensorData(result);
}

bool webIrrigationSettings(cJSON* result) {
  return cJSON_AddNumberToObject(result, "threshold", waterThreshold) &&
    cJSON_AddNumberToObject(result, "target", targetMoisture) &&
    cJSON_AddNumberToObject(result, "check_seconds", checkInterval / SEC) &&
    cJSON_AddNumberToObject(result, "maxpump_seconds", maxPumpTime / SEC) &&
    cJSON_AddNumberToObject(result, "cooldown_seconds", cooldownTime / SEC) &&
    cJSON_AddNumberToObject(result, "mode", moistureMode) &&
    cJSON_AddBoolToObject(result, "sensor_warnings", sensorWarningsEnabled) &&
    cJSON_AddNumberToObject(result, "warning_tolerance", sensorWarningTolerance);
}

void webConfig(cJSON* result) {
  if(zoneSettingsReady)writeZoneJson(cJSON_AddObjectToObject(result,"zone_control"),zoneSettings);
  else cJSON_AddNullToObject(result,"zone_control");
  webIrrigationSettings(result);
  cJSON_AddBoolToObject(result, "restore_failed", restoreFailed);
  cJSON* network = cJSON_AddObjectToObject(result, "network");
  cJSON_AddStringToObject(network, "ssid", networkSettings.ssid);
  cJSON_AddStringToObject(network, "draft_ssid", networkSettings.draftSsid);
  cJSON_AddBoolToObject(network, "draft_ssid_set", networkSettings.draftSsidSet);
  cJSON_AddBoolToObject(network, "draft_password_set", networkSettings.draftPasswordSet);
  cJSON_AddStringToObject(network, "ap_ssid", networkSettings.apSsid);
  cJSON_AddStringToObject(network, "ap_ip", networkSettings.apIp);
  cJSON_AddStringToObject(network, "ap_mask", networkSettings.apMask);
  cJSON_AddStringToObject(network, "auth_user", networkSettings.authUser);
  cJSON_AddBoolToObject(network, "auth_default_password", strcmp(networkSettings.authPassword, DEFAULT_NETWORK_PASSWORD) == 0);
  cJSON_AddBoolToObject(network, "ap_default_password", strcmp(networkSettings.apPassword, DEFAULT_NETWORK_PASSWORD) == 0);
  cJSON_AddNumberToObject(network, "fallback_seconds", networkSettings.fallbackSeconds);
  cJSON_AddNumberToObject(network, "close_seconds", networkSettings.closeSeconds);
  cJSON_AddNumberToObject(network, "manual_seconds", networkSettings.manualSeconds);
  cJSON_AddNumberToObject(network, "retry_seconds", networkSettings.retrySeconds);
  webState(result);
}

// Lipuke sitoo kohteen JA toiminnon. /api/pumps vastaanottaa vain lipukkeen,
// joten pyynto ei voi vaihtaa sallittua off-lipuketta on-toiminnoksi.
void webIssuePumpTicket(cJSON* input, cJSON* result) {
  long id;
  const char* action = webText(input, "action");
  if (cJSON_GetArraySize(input) != 2 || !webInteger(input, "id", -1, NUM_PUMPS - 1, id) ||
      !action || (strcmp(action, "on") && strcmp(action, "off"))) {
    webError(result, 400, "invalid_pump_request"); return;
  }
  unsigned long now = millis();
  for (int i = 0; i < WEB_TICKET_COUNT; i++) {
    if (webTickets[i].token[0] && webTicketFresh(now, webTickets[i].issued)) continue;
    webRandomToken(webTickets[i].token);
    webTickets[i].id = id; webTickets[i].running = strcmp(action, "on") == 0;
    webTickets[i].issued = now; webTickets[i].used = false;
    cJSON_AddStringToObject(result, "ticket", webTickets[i].token);
    cJSON_AddNumberToObject(result, "valid_for_ms", WEB_TICKET_MS);
    return;
  }
  webError(result, 429, "too_many_pending_pump_commands");
}

void webUsePumpTicket(cJSON* input, cJSON* result) {
  const char* token = webText(input, "ticket");
  if (!token || cJSON_GetArraySize(input) != 1) { webError(result, 400, "invalid_ticket"); return; }
  for (int i = 0; i < WEB_TICKET_COUNT; i++) {
    if (!webTokenMatches(webTickets[i].token, token)) continue;
    if (!webTicketFresh(millis(), webTickets[i].issued) || webTickets[i].used) {
      webError(result, 409, "expired_or_used_ticket"); return;
    }
    webTickets[i].used = true; // Kulutetaan ennen ohjausta, myos hylatylle komennolle.
    String error = webTickets[i].id == -1 ? controlAllPumps(webTickets[i].running) :
      controlPump(webTickets[i].id, webTickets[i].running);
    if (error.length()) webError(result, 409, error.c_str());
    return;
  }
  webError(result, 409, "unknown_ticket_refresh_session");
}

#include "history_web.h"
#include "zone_json.h"
#include "config_backup.h"
#include "config_restore.h"
#include "zone_web.h"

void executeWebJob(cJSON* input, cJSON* result) {
  String path = webJob.path;
  if (!webJob.post) {
    if (path == "/api/session") {
      cJSON_AddStringToObject(result, "csrf", webSecurity.csrf);
    } else if (path == "/api/state" || path == "/") webState(result);
    else if (path == "/api/history/status") webHistoryStatus(result);
    else if (path == "/api/config") webConfig(result);
    else if (path == "/api/zones") {webZoneState(result);webZoneRuntime(result);}
    else if (path == "/api/sensors") webSensorData(result);
    else if (path == "/api/help") {
      cJSON* commands = cJSON_AddArrayToObject(result, "serial_commands");
      for (const char* command : { "help", "status", "config", "sensors", "sensors cached", "sensors refresh",
          "on", "off", "on <id>", "off <id>", "set <key> <integer>", "cal <id> <dry> <wet>", "save",
          "alarm status", "alarm ack", "alarm test",
          "zones", "zone mode shared|per_zone", "zone on <id>", "zone off <id>",
          "zone set <id> <key> <value>", "zone confirm <request>", "zone cancel",
          "history save", "history set hours <6|8|12|24|48|96|168>",
          "history set <raw|summary|events|pumps|errors> <1-3650>",
          "factory", "confirm", "wifi status", "wifi set ssid <value>", "wifi set password <value>",
          "wifi set retry <seconds>", "wifi connect", "wifi clear", "ap on", "ap off",
          "ap set <ssid|password|ip|mask|fallback|close|manual> <value>", "auth set <user|password> <value>" })
        cJSON_AddItemToArray(commands, cJSON_CreateString(command));
      cJSON_AddNumberToObject(result, "sensor_count", MAX_SENSORS);
      cJSON_AddNumberToObject(result, "pump_count", NUM_PUMPS);
      cJSON_AddNumberToObject(result, "pump_ticket_ms", WEB_TICKET_MS);
      cJSON_AddNumberToObject(result, "max_body_bytes", WEB_BODY_SIZE);
      cJSON* keys = cJSON_AddArrayToObject(result, "setting_keys");
      for (const char* key : { "th", "target", "check", "maxpump", "cooldown", "mode", "sensorwarn", "warntol", "alarm", "alarmrepeat", "quiet", "quietstart", "quietend", "tank", "tankstop", "tankalarm",
          "pump0", "pump1", "pump2", "pump3", "sensor0", "sensor1", "sensor2", "sensor3", "sensor4", "sensor5", "sensor6", "sensor7" })
        cJSON_AddItemToArray(keys, cJSON_CreateString(key));
    }
    else webError(result, 404, "not_found");
    return;
  }
  if (path == WEB_BACKUP_PATH) {
    if (cJSON_GetArraySize(input)) webError(result, 400, "expected_empty_object");
    else if (configLoadFailed) webError(result, 503, "backup_settings_unavailable");
    else if (!webConfigBackup(result)) {
      cJSON_DeleteItemFromObjectCaseSensitive(result, "backup");
      webError(result, 503, "out_of_memory");
    }
    return;
  }
  if (path == WEB_RESTORE_PATH) {
    ConfigRestore settings{};
    if (!readConfigRestore(input, settings)) webError(result, 400, "invalid_backup");
    else queueConfigRestore(settings, webJob.body, result);
    return;
  }
  if (restoreFailed && path != "/api/pumps/stop") {
    webError(result, 503, "restore_retry_required");
    return;
  }
  if (path == "/api/config/checkpoint/save") { webSaveCheckpoint(input, result); return; }
  if (path == "/api/config/checkpoint/preview" || path == "/api/config/checkpoint/restore") {
    webReadCheckpoint(input, result, path.endsWith("/restore"));
    return;
  }
  if(webZonePost(path.c_str(),input,result))return;
  // Tilan lukeminen ei peruuta vahvistusikkunaa. Muut POST-komennot
  // peruuttavat odotuksen, kuten Serialin muut komennot.
  if (path != "/api/confirmation" && path != "/api/confirm" && path != "/api/history/query") {
    factoryResetPending = wifiClearPending = false;
    cancelWebConfirmation();
  }
  if(path == "/api/history/query") webHistoryQuery(input,result);
  else if(path == "/api/history/time") {long stamp;
    if(cJSON_GetArraySize(input)!=1||!webInteger(input,"utc",1700000000,INT32_MAX,stamp)){webError(result,400,"invalid_time");return;}
    historySetTime(stamp);
  }
  else if(path == "/api/history/save") {if(cJSON_GetArraySize(input))webError(result,400,"expected_empty_object");else if(!historyMounted||!historyTaskHandle)webError(result,503,"history_storage_unavailable");else historyForce=true;}
  else if(path == "/api/history/settings") {
    const char* key=webText(input,"key");long value;
    if(!key||cJSON_GetArraySize(input)!=2||!webInteger(input,"value",1,3650,value)){webError(result,400,"invalid_history_setting");return;}
    String error=historySet(key,value);if(error.length())webError(result,400,error.c_str());
  }
  else if(path == "/api/history/clear" || path == "/api/history/initialize") {
    if(cJSON_GetArraySize(input)!=1||!webText(input,"confirm")||strcmp(webText(input,"confirm"),"YES")){webError(result,400,"confirmation_required");return;}
    if(anyPumpRunning()){webError(result,409,"stop_watering_before_history_maintenance");return;}
    if(!historyTaskHandle){webError(result,503,"history_storage_unavailable");return;}
    if(historyClear || historyFormat){webError(result,409,"history_maintenance_pending");return;}
    if(path.endsWith("clear"))historyClear=true;else historyFormat=true;
  }
  else if (path == "/api/pump-ticket") webIssuePumpTicket(input, result);
  else if (path == "/api/pumps") webUsePumpTicket(input, result);
  else if (path == "/api/pumps/stop") {
    if (cJSON_GetArraySize(input)) { webError(result, 400, "expected_empty_object"); return; }
    factoryResetPending = wifiClearPending = false; cancelWebConfirmation();
    controlAllPumps(false);
    invalidateWebPumpTickets(); // Vanha on ei saa saapua stopin jalkeen.
  } else if (path == "/api/alarm/ack" || path == "/api/alarm/test") {
    if (cJSON_GetArraySize(input)) { webError(result, 400, "expected_empty_object"); return; }
    if (path == "/api/alarm/ack") acknowledgeAlarms();
    else if (!testAlarmOutput()) webError(result, 409, alarmMutedBySwitch ? "alarm_output_muted" :
      !alarmOutputEnabled ? "alarm_output_disabled" : "alarm_output_quiet");
  } else if (path == "/api/sensors/refresh") {
    if (cJSON_GetArraySize(input)) { webError(result, 400, "expected_empty_object"); return; }
    requestSensorRefresh(); webJob.status = 202;
  } else if (path == "/api/settings") {
    const char* key = webText(input, "key"); long value;
    if (!key || cJSON_GetArraySize(input) != 2 || !webInteger(input, "value", INT32_MIN, INT32_MAX, value)) {
      webError(result, 400, "invalid_setting_request"); return;
    }
    String error = applySetting(key, value);
    if (error.length()) { webError(result, 400, error.c_str()); return; }
    if (!saveConfig()) { webError(result, 503, "save_failed_ram_applied"); cJSON_AddBoolToObject(result, "ram_applied", true); }
  } else if (path == "/api/calibration") {
    long id, dry, wet;
    if (cJSON_GetArraySize(input) != 3 || !webInteger(input, "id", 0, MAX_SENSORS - 1, id) ||
        !webInteger(input, "dry", 0, MAX_CALIBRATION_RAW, dry) || !webInteger(input, "wet", 0, MAX_CALIBRATION_RAW, wet)) {
      webError(result, 400, "invalid_calibration_request"); return;
    }
    String error = applySensorCalibration(id, dry, wet);
    if (error.length()) { webError(result, 409, error.c_str()); return; }
    if (!saveConfig()) { webError(result, 503, "save_failed_ram_applied"); cJSON_AddBoolToObject(result, "ram_applied", true); }
  } else if (path == "/api/wifi/credentials") {
    const char* ssid = webText(input, "ssid"); const char* password = webText(input, "password");
    if (!networkSettingsReady || !ssid || !password || cJSON_GetArraySize(input) != 2 ||
        !validNetworkText(ssid, 1, 32) || !validWifiPassword(password, true)) {
      webError(result, 400, "invalid_wifi_credentials"); return;
    }
    NetworkSettings candidate = networkSettings;
    strcpy(candidate.draftSsid, ssid); strcpy(candidate.draftPassword, password);
    candidate.draftSsidSet = candidate.draftPasswordSet = 1;
    if (!storeNetworkSettings(candidate)) webError(result, 503, "credentials_not_saved");
  } else if (path == "/api/auth/credentials") {
    const char* user = webText(input, "user"); const char* password = webText(input, "password");
    if (!networkSettingsReady || !user || !password || cJSON_GetArraySize(input) != 2 ||
        !validNetworkText(user, 1, 32) || strchr(user, ':') || !validNetworkText(password, 8, 63)) {
      webError(result, 400, "invalid_auth_credentials"); return;
    }
    NetworkSettings candidate = networkSettings;
    strcpy(candidate.authUser, user); strcpy(candidate.authPassword, password);
    if (!storeNetworkSettings(candidate)) webError(result, 503, "auth_credentials_not_saved");
  } else if (path == "/api/network/settings") {
    const char* key = webText(input, "key"); const char* value = webText(input, "value");
    if (!key || !value || cJSON_GetArraySize(input) != 2) { webError(result, 400, "invalid_network_request"); return; }
    if (!applyNetworkSetting(key, value)) webError(result, 400, "network_setting_rejected_or_not_saved");
  } else if (path == "/api/wifi/connect" || path == "/api/save" || path == "/api/ap") {
    bool success;
    if (path == "/api/ap") {
      cJSON* on = cJSON_GetObjectItemCaseSensitive(input, "on");
      if (!cJSON_IsBool(on) || cJSON_GetArraySize(input) != 1) { webError(result, 400, "invalid_ap_request"); return; }
      success = requestManualAccessPoint(cJSON_IsTrue(on));
    } else {
      if (cJSON_GetArraySize(input)) { webError(result, 400, "expected_empty_object"); return; }
      success = path == "/api/save" ? saveConfig() : activateNetworkCredentials();
    }
    if (!success) webError(result, 409, "request_rejected_or_save_failed");
  } else if (path == "/api/confirmation" || path == "/api/confirm") {
    const char* action = webText(input, "action");
    if (!action || (strcmp(action, "factory") && strcmp(action, "wifi_clear"))) {
      webError(result, 400, "invalid_confirmation_action"); return;
    }
    if (path == "/api/confirmation") {
      if (cJSON_GetArraySize(input) != 1) { webError(result, 400, "invalid_confirmation_request"); return; }
      if (!strcmp(action, "factory") && (state == WATERING || state == MANUAL)) {
        webError(result, 409, "stop_watering_before_factory"); return;
      }
      factoryResetPending = wifiClearPending = false;
      cancelWebConfirmation();
      strcpy(webConfirmationAction, action); webRandomToken(webConfirmation);
      cJSON_AddStringToObject(result, "confirmation", webConfirmation);
      cJSON_AddStringToObject(result, "action", action);
    } else {
      const char* token = webText(input, "confirmation");
      if (cJSON_GetArraySize(input) != 2 || !token || strcmp(action, webConfirmationAction) ||
          !webTokenMatches(webConfirmation, token)) { webError(result, 409, "confirmation_mismatch"); return; }
      cancelWebConfirmation();
      if (!strcmp(action, "factory") && (state == WATERING || state == MANUAL)) {
        webError(result, 409, "stop_watering_before_factory"); return;
      }
      bool success = !strcmp(action, "factory") ? factoryReset() : clearNetworkCredentials();
      if (!success) webError(result, 503, "reset_or_clear_failed_check_state");
    }
  } else webError(result, 404, "not_found");
}

// Vain loop saa kutsua tata: vastauksen JSON muodostetaan yhtenaisesta tilasta,
// ei HTTP-tehtavassa tapahtuvilla rinnakkaisilla taulukkoluvuilla.
void processWebJob() {
  portENTER_CRITICAL(&webMux);
  bool waiting = webJob.state == WEB_WAITING;
  if (waiting) webJob.state = WEB_WORKING;
  portEXIT_CRITICAL(&webMux);
  if (!waiting) return;
  cJSON* result = cJSON_CreateObject();
  cJSON* input = nullptr;
  webJob.status = 200;
  if (!result) { strcpy(webJob.response, "{\"ok\":false,\"error\":\"out_of_memory\"}"); webJob.status = 503; }
  else {
    if (webJob.post) input = cJSON_ParseWithLengthOpts(webJob.body, strlen(webJob.body) + 1, nullptr, true);
    portENTER_CRITICAL(&webMux);
    bool cancelledBeforeExecution = webJob.state == WEB_CANCELLED;
    portEXIT_CRITICAL(&webMux);
    if (cancelledBeforeExecution || !webJobFresh(millis(), webJob.received) || webJob.revision != webSecurity.revision || !webSecurity.ready)
      webError(result, 409, "expired_request_or_session");
    else if (webJob.post && !webUniqueKeys(input)) webError(result, 400, "invalid_json_object");
    else executeWebJob(input, result);
    if (webJob.status < 400) cJSON_AddBoolToObject(result, "ok", true);
    cJSON_AddStringToObject(result, "boot_id", webSecurity.boot);
    if (!cJSON_PrintPreallocated(result, webJob.response, sizeof(webJob.response), false)) {
      strcpy(webJob.response, "{\"ok\":false,\"error\":\"response_too_large\"}"); webJob.status = 503;
    }
  }
  cJSON_Delete(input); cJSON_Delete(result);
  if (strcmp(webJob.path, WEB_RESTORE_PATH) == 0) memset(webJob.body, 0, sizeof(webJob.body));
  portENTER_CRITICAL(&webMux);
  bool cancelled = webJob.state == WEB_CANCELLED;
  if (cancelled && strcmp(webJob.path, WEB_BACKUP_PATH) == 0) memset(webJob.response, 0, sizeof(webJob.response));
  webJob.state = cancelled ? WEB_IDLE : WEB_DONE;
  portEXIT_CRITICAL(&webMux);
  if (!cancelled) xSemaphoreGive(webCompleted);
}

// Odotetaan muutoksen vastauksen lahetysta ennen AP:n sulkemista/yhteysvaihtoa.
// HTTP-tehtavan send-timeout rajaa odotuksen; kastelu jatkuu koko ajan.
bool webResponsePending() {
  portENTER_CRITICAL(&webMux);
  bool pending = webJob.state == WEB_DONE;
  portEXIT_CRITICAL(&webMux);
  return pending;
}

void updateWebApi() {
  if (!webServer && networkSettingsReady && (stationConnected || accessPointRunning) &&
      (!webStartAttempted || millis() - webStartAttemptTime >= 30000UL)) {
    webStartAttempted = true; webStartAttemptTime = millis();
    syncWebSecurity();
    if (!webCompleted) webCompleted = xSemaphoreCreateBinary();
    if (!webCompleted) { Serial.println("[WEB] Cannot allocate response semaphore"); return; }
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 6144;
    config.max_open_sockets = 3;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = config.send_wait_timeout = 1;
    config.uri_match_fn = httpd_uri_match_wildcard;
    if (httpd_start(&webServer, &config) != ESP_OK) {
      webServer = nullptr; Serial.println("[WEB] Server start failed; will retry"); return;
    }
    for (httpd_method_t method : { HTTP_GET, HTTP_POST, HTTP_PUT, HTTP_DELETE, HTTP_OPTIONS, HTTP_HEAD, HTTP_PATCH }) {
      httpd_uri_t route = {};
      route.uri = "/*"; route.method = method; route.handler = handleWebRequest;
      if (httpd_register_uri_handler(webServer, &route) != ESP_OK) {
        httpd_stop(webServer); webServer = nullptr; Serial.println("[WEB] Route registration failed"); return;
      }
    }
    Serial.println("[WEB] Authenticated HTTP API and UI ready on port 80");
  }
  if (webServer) { syncWebSecurity(); processWebJob(); }
}
