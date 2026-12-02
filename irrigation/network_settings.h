#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <IPAddress.h>
#include <nvs.h>
#include <stddef.h>

// Verkkoasetukset ovat erillaan Wi-Fi-tilakoneesta ja tulevasta HTTP-palvelimesta.
// Kiinteat merkkitaulukot mahtuvat yhteen NVS-blobiin. String-olioiden osoittimia
// ei voi tallentaa flashiin. Versionumero ja koko tarkistetaan ennen latausta;
// rakennetta muuttava tuleva versio tarvitsee migraation, ei hiljaista tulkintaa.
struct NetworkSettings {
  uint32_t version;
  char ssid[33];
  char password[64];
  char draftSsid[33];
  char draftPassword[64];
  uint8_t draftSsidSet;
  uint8_t draftPasswordSet;
  char apSsid[33];
  char apPassword[64];
  char authUser[33];
  char authPassword[64];
  char apIp[16];
  char apMask[16];
  uint32_t fallbackSeconds;
  uint32_t closeSeconds;
  uint32_t manualSeconds;
  uint32_t retrySeconds;
};
static_assert(sizeof(NetworkSettings) == offsetof(NetworkSettings, retrySeconds) + sizeof(uint32_t),
              "Network settings layout requires migration update");

const char DEFAULT_NETWORK_PASSWORD[] = "kastelu2";

NetworkSettings defaultNetworkSettings() {
  NetworkSettings result = {};
  result.version = 2;
  strcpy(result.apSsid, "Versovahti");
  strcpy(result.apPassword, DEFAULT_NETWORK_PASSWORD);
  strcpy(result.authUser, "kastelu");
  strcpy(result.authPassword, DEFAULT_NETWORK_PASSWORD);
  strcpy(result.apIp, "192.168.42.1");
  strcpy(result.apMask, "255.255.255.0");
  result.fallbackSeconds = 60;
  result.closeSeconds = 60;
  result.manualSeconds = 3600;
  result.retrySeconds = 30;
  return result;
}

NetworkSettings networkSettings = defaultNetworkSettings();
bool networkSettingsReady = true;
// Viimeisin oikea NVS-kirjoitusvirhe; virheellinen kayttajasyote ei ole halytys.
bool networkSaveFailed = false;
bool networkConnectRequested = false;
bool wifiClearPending = false;
bool networkDisconnectRequested = false;
bool networkApReconfigureRequested = false;

// Toteutukset network_runtime.h:ssa. Kaikki kutsutaan samasta loop-tehtavasta.
void printNetworkRuntimeStatus();
bool networkApAddressAllowed(const char* address, const char* mask);

// Palauttaa vain yleisen virheen: salaisuuden sisaltoa ei tulosteta.
// Viittaus valittaa merkkijonon ilman kopiota. Rajat ovat tavuja, eivat kirjaimia.
bool validNetworkText(const String& value, size_t minimum, size_t maximum) {
  if (value.length() < minimum || value.length() > maximum)
    return false;
  for (size_t i = 0; i < value.length(); i++) {
    if ((uint8_t)value[i] < 32 || (uint8_t)value[i] == 127)
      return false;
  }
  return true;
}

bool validWifiPassword(const String& value, bool allowOpen) {
  return (allowOpen && value.length() == 0) || validNetworkText(value, 8, 63);
}

// IP ja peite tarkistetaan parina. Ensimmaisessa versiossa sallitaan /8../30;
// laiteosoite ei saa olla verkko- tai broadcast-osoite. Kotiverkon paallekkaisyys
// voidaan tarkistaa vasta seuraavassa vaiheessa, kun DHCP-tiedot ovat saatavilla.
bool validApAddress(const char* address, const char* maskText) {
  IPAddress ip, mask;
  if (!ip.fromString(address) || !mask.fromString(maskText))
    return false;
  uint32_t a = 0, m = 0;
  for (int i = 0; i < 4; i++) {
    a = (a << 8) | ip[i];
    m = (m << 8) | mask[i];
  }
  uint32_t hostMask = ~m;
  if (m == 0 || (hostMask & (hostMask + 1)) != 0 ||
      hostMask < 3 || hostMask > 0x00FFFFFFUL)
    return false;
  return ip[0] != 0 && ip[0] != 127 && ip[0] < 224 &&
    (a & hostMask) != 0 && (a & hostMask) != hostMask;
}

// Rajattu tarkistus ennen Stringin muodostusta estaa lukemisen taulukon yli,
// jos flashista ladattu blob ei sisalla merkkijonon NUL-paatetta.
bool networkStringTerminated(const char* value, size_t capacity) {
  return memchr(value, '\0', capacity) != nullptr;
}

bool validNetworkSettings(const NetworkSettings& s) {
  if (s.version != 2 || s.draftSsidSet > 1 || s.draftPasswordSet > 1)
    return false;
  if (!networkStringTerminated(s.ssid, sizeof(s.ssid)) ||
      !networkStringTerminated(s.password, sizeof(s.password)) ||
      !networkStringTerminated(s.draftSsid, sizeof(s.draftSsid)) ||
      !networkStringTerminated(s.draftPassword, sizeof(s.draftPassword)) ||
      !networkStringTerminated(s.apSsid, sizeof(s.apSsid)) ||
      !networkStringTerminated(s.apPassword, sizeof(s.apPassword)) ||
      !networkStringTerminated(s.authUser, sizeof(s.authUser)) ||
      !networkStringTerminated(s.authPassword, sizeof(s.authPassword)) ||
      !networkStringTerminated(s.apIp, sizeof(s.apIp)) ||
      !networkStringTerminated(s.apMask, sizeof(s.apMask)))
    return false;
  if (!validNetworkText(s.ssid, 0, 32) || !validWifiPassword(s.password, true) ||
      (!s.ssid[0] && s.password[0]) ||
      !validNetworkText(s.draftSsid, s.draftSsidSet ? 1 : 0, 32) ||
      !validWifiPassword(s.draftPassword, true) ||
      !validNetworkText(s.apSsid, 1, 32) || !validWifiPassword(s.apPassword, false) ||
      !validNetworkText(s.authUser, 1, 32) || !validNetworkText(s.authPassword, 8, 63))
    return false;
  if (strchr(s.authUser, ':'))
    return false;
  return validApAddress(s.apIp, s.apMask) &&
    s.fallbackSeconds >= 1 && s.fallbackSeconds <= 86400 &&
    s.closeSeconds >= 1 && s.closeSeconds <= 86400 &&
    s.manualSeconds >= 1 && s.manualSeconds <= 86400 &&
    s.retrySeconds >= 10 && s.retrySeconds <= 86400;
}

// Kutsuja muokkaa kopiota. RAM vaihdetaan vasta onnistuneen tallennuksen jalkeen.
// Yksi putBytes tallentaa myos aktiivisen SSID/salasanan yhtena arvona:
// eri avaimiin tehtava osittainen kirjoitus ei voi yhdistaa vanhaa ja uutta paria.
bool storeNetworkSettings(const NetworkSettings& candidate) {
  if (!validNetworkSettings(candidate)) {
    Serial.println("[NETWORK] Invalid settings; no changes saved");
    return false;
  }
  Preferences storage;
  if (!storage.begin("network", false)) {
    networkSaveFailed = true;
    Serial.println("[NETWORK] Cannot open storage; settings unchanged");
    return false;
  }
  bool saved = storage.putBytes("settings", &candidate, sizeof(candidate)) == sizeof(candidate);
  storage.end();
  if (!saved) {
    networkSaveFailed = true;
    Serial.println("[NETWORK] Save failed; RAM settings unchanged");
    return false;
  }
  networkSaveFailed = false;
  networkApReconfigureRequested = networkApReconfigureRequested ||
    strcmp(networkSettings.apSsid, candidate.apSsid) != 0 ||
    strcmp(networkSettings.apPassword, candidate.apPassword) != 0 ||
    strcmp(networkSettings.apIp, candidate.apIp) != 0 ||
    strcmp(networkSettings.apMask, candidate.apMask) != 0;
  networkSettings = candidate;
  networkSettingsReady = true;
  return true;
}

// setup kutsuu kerran. Puuttuva nimiavaruus on normaali ensikaynnistys;
// muut latausvirheet eivat ota oletustunnuksia hiljaisesti kayttoon.
// Verkkovirhe ei muuta paikallista kastelua. Factory voi palauttaa asetukset.
void loadNetworkSettings() {
  nvs_handle_t handle;
  esp_err_t error = nvs_open("network", NVS_READONLY, &handle);
  if (error == ESP_OK)
    nvs_close(handle);
  if (error == ESP_ERR_NVS_NOT_FOUND) {
    networkSettings = defaultNetworkSettings();
    networkSettingsReady = true;
    return;
  }
  networkSettingsReady = false;
  Preferences storage;
  if (error != ESP_OK || !storage.begin("network", true)) {
    Serial.println("[NETWORK] Load failed; network disabled, use factory + confirm to reset");
    return;
  }
  NetworkSettings candidate = {};
  size_t storedSize = storage.getBytesLength("settings");
  bool loaded = storedSize == sizeof(candidate) &&
    storage.getBytes("settings", &candidate, sizeof(candidate)) == sizeof(candidate);
  // Versio 2 lisaa yhden kentan loppuun. Version 1 prefix on sama, joten
  // vanhat tunnukset sailytetaan; uusi retry saa oletuksen ilman flash-kirjoitusta.
  if (storedSize == offsetof(NetworkSettings, retrySeconds)) {
    loaded = storage.getBytes("settings", &candidate, sizeof(candidate)) == storedSize && candidate.version == 1;
    candidate.version = 2;
    candidate.retrySeconds = 30;
  }
  storage.end();
  if (!loaded || !validNetworkSettings(candidate)) {
    Serial.println("[NETWORK] Invalid stored settings; network disabled, use factory + confirm to reset");
    return;
  }
  networkSettings = candidate;
  networkSettingsReady = true;
}

bool clearNetworkCredentials() {
  if (!networkSettingsReady) {
    Serial.println("[NETWORK] Load error; use factory + confirm before editing");
    return false;
  }
  NetworkSettings candidate = networkSettings;
  memset(candidate.ssid, 0, sizeof(candidate.ssid));
  memset(candidate.password, 0, sizeof(candidate.password));
  memset(candidate.draftSsid, 0, sizeof(candidate.draftSsid));
  memset(candidate.draftPassword, 0, sizeof(candidate.draftPassword));
  candidate.draftSsidSet = candidate.draftPasswordSet = 0;
  if (!storeNetworkSettings(candidate))
    return false;
  networkConnectRequested = false;
  networkDisconnectRequested = true;
  Serial.println("[NETWORK] Home Wi-Fi credentials cleared; other settings preserved");
  return true;
}

void printNetworkHelp() {
  Serial.println("\nNETWORK SETTINGS (HTTP API and web UI available):");
  Serial.println("wifi status | wifi connect | wifi clear (then confirm)");
  Serial.println("wifi set ssid <1-32 bytes> | wifi set password <8-63 bytes>");
  Serial.println("wifi set password  (empty value after the space: open network)");
  Serial.println("  Set BOTH SSID and password before connect; spaces are preserved.");
  Serial.println("ap set ssid <1-32 bytes> | ap set password <8-63 bytes>");
  Serial.println("ap set fallback <1-86400 sec> | ap set close <1-86400 sec>");
  Serial.println("ap set manual <1-86400 sec> | ap set ip <IPv4> | ap set mask <IPv4>");
  Serial.println("wifi set retry <10-86400 sec> (default: 30)");
  Serial.println("ap on | ap off (manual request; recovery AP may remain active)");
  Serial.println("  AP SSID/password/IP/mask changes restart an active AP and disconnect its clients.");
  Serial.println("auth set user <1-32 bytes, no colon> | auth set password <8-63 bytes>");
  Serial.println("  Saved automatically. Passwords are never echoed; NVS is not encrypted.");
}

void printNetworkStatus() {
  Serial.println("\n=== NETWORK SETTINGS ===");
  Serial.println(networkSettingsReady ? "Storage: OK" : "Storage: FAILED; network disabled");
  printNetworkRuntimeStatus();
  if (!networkSettingsReady)
    return;
  Serial.print("Active SSID: "); Serial.println(networkSettings.ssid);
  Serial.print("Draft SSID: ");
  Serial.println(networkSettings.draftSsidSet ? networkSettings.draftSsid : "not set");
  Serial.print("Draft password provided: "); Serial.println(networkSettings.draftPasswordSet ? "yes" : "no");
  Serial.print("AP SSID (visible): "); Serial.println(networkSettings.apSsid);
  Serial.print("AP IP/mask: "); Serial.print(networkSettings.apIp);
  Serial.print("/"); Serial.println(networkSettings.apMask);
  Serial.print("AP fallback/close/manual seconds: "); Serial.print(networkSettings.fallbackSeconds);
  Serial.print("/"); Serial.print(networkSettings.closeSeconds);
  Serial.print("/"); Serial.println(networkSettings.manualSeconds);
  Serial.print("HTTP Auth user: "); Serial.println(networkSettings.authUser);
  Serial.print("Wi-Fi retry seconds: "); Serial.println(networkSettings.retrySeconds);
  Serial.println("Passwords: hidden");
}

// Yhteinen Serial/web-asetusrajapinta: avain + muuttamaton tekstiarvo.
// Numeric-arvot validoidaan kokonaan strtoulilla, ei String.toIntilla.
bool applyNetworkSetting(const String& key, const String& value) {
  if (!networkSettingsReady) {
    Serial.println("[NETWORK] Load error; use factory + confirm before editing");
    return false;
  }
  NetworkSettings candidate = networkSettings;
  char* destination = nullptr;
  size_t minimum = 1, maximum = 32;
  if (key == "wifi set ssid") {
    destination = candidate.draftSsid;
    candidate.draftSsidSet = 1;
  } else if (key == "wifi set password") {
    destination = candidate.draftPassword;
    minimum = 0; maximum = 63;
    candidate.draftPasswordSet = 1;
  } else if (key == "ap set ssid") destination = candidate.apSsid;
  else if (key == "ap set password") {
    destination = candidate.apPassword; minimum = 8; maximum = 63;
  } else if (key == "auth set user") destination = candidate.authUser;
  else if (key == "auth set password") {
    destination = candidate.authPassword; minimum = 8; maximum = 63;
  } else if (key == "ap set ip" || key == "ap set mask") {
    destination = key == "ap set ip" ? candidate.apIp : candidate.apMask;
    maximum = 15;
  } else if (key == "ap set fallback" || key == "ap set close" || key == "ap set manual" || key == "wifi set retry") {
    if (!validNetworkText(value, 1, 5)) {
      Serial.println("[NETWORK] Seconds must be 1-86400"); return false;
    }
    for (size_t i = 0; i < value.length(); i++) {
      if (value[i] < '0' || value[i] > '9') {
        Serial.println("[NETWORK] Seconds must be 1-86400"); return false;
      }
    }
    unsigned long seconds = strtoul(value.c_str(), nullptr, 10);
    if (seconds < (key == "wifi set retry" ? 10UL : 1UL) || seconds > 86400) {
      Serial.println("[NETWORK] Invalid seconds; AP: 1-86400, Wi-Fi retry: 10-86400"); return false;
    }
    if (key == "ap set fallback") candidate.fallbackSeconds = seconds;
    else if (key == "ap set close") candidate.closeSeconds = seconds;
    else if (key == "ap set manual") candidate.manualSeconds = seconds;
    else candidate.retrySeconds = seconds;
  } else {
    Serial.println("[NETWORK] Unknown setting"); return false;
  }
  if (destination) {
    if (!validNetworkText(value, minimum, maximum)) {
      Serial.println("[NETWORK] Invalid text length or control character"); return false;
    }
    // Kohdetaulukon koko ja rajat vastaavat toisiaan; strcpy kopioi NULin myos.
    strcpy(destination, value.c_str());
  }
  if ((key == "ap set ip" || key == "ap set mask") &&
      !networkApAddressAllowed(candidate.apIp, candidate.apMask)) {
    Serial.println("[NETWORK] AP subnet overlaps home network; settings unchanged");
    return false;
  }
  if (key == "ap set ssid" || key == "ap set password" || key == "ap set ip" || key == "ap set mask")
    Serial.println("[NETWORK] Warning: accepted AP changes restart the AP; clients may disconnect");
  if (!storeNetworkSettings(candidate))
    return false;
  Serial.println("[NETWORK] Setting saved");
  return true;
}

bool activateNetworkCredentials() {
  if (!networkSettingsReady) {
    Serial.println("[NETWORK] Load error; cannot activate credentials"); return false;
  }
  NetworkSettings candidate = networkSettings;
  if (candidate.draftSsidSet || candidate.draftPasswordSet) {
    if (!candidate.draftSsidSet || !candidate.draftPasswordSet) {
      Serial.println("[NETWORK] Set BOTH draft SSID and password before connect"); return false;
    }
    strcpy(candidate.ssid, candidate.draftSsid);
    strcpy(candidate.password, candidate.draftPassword);
    memset(candidate.draftSsid, 0, sizeof(candidate.draftSsid));
    memset(candidate.draftPassword, 0, sizeof(candidate.draftPassword));
    candidate.draftSsidSet = candidate.draftPasswordSet = 0;
  }
  if (!candidate.ssid[0]) {
    Serial.println("[NETWORK] No home SSID configured"); return false;
  }
  if (!storeNetworkSettings(candidate))
    return false;
  networkConnectRequested = true;
  Serial.println("[NETWORK] Active credentials saved; connection requested");
  return true;
}
