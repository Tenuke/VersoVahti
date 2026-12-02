#pragma once
#include <WiFi.h>
#include <esp_netif.h>
#include <dhcpserver/dhcpserver.h>
#include "network_settings.h"
bool webApiRunning();
void invalidateWebPumpTickets();

// Wi-Fi-ohjain tekee radioyhteyden omissa tehtavissaan. Tama tilakone vain
// aloittaa yrityksen ja tarkistaa tuloksen loopissa: ei while-odotuksia tai
// delayta. Ei tapahtumakutsuja, jotka muuttaisivat kastelutilaa toisesta tehtavasta.
bool networkRuntimeStarted = false;
bool stationConnected = false;
bool stationStartPending = false;
bool accessPointRunning = false;
bool manualAccessPoint = false;
bool accessPointSwitchOn = false;  // GPIO4:n suodatettu tila; paivitys vain loop-tehtavassa.
bool accessPointAttempted = false;
bool accessPointConflict = false;
unsigned long stationLostTime = 0;
unsigned long stationConnectedTime = 0;
unsigned long stationAttemptTime = 0;
unsigned long accessPointAttemptTime = 0;
unsigned long manualAccessPointTime = 0;

uint32_t networkIpNumber(IPAddress address) {
  uint32_t result = 0;
  for (int i = 0; i < 4; i++)
    result = (result << 8) | address[i];
  return result;
}

// Tarkistaa myos eri kokoisten aliverkkojen leikkauksen. Kun kotiverkon
// DHCP-osoite ei ole tiedossa, tarkistus tehdaan myohemmin updateNetworkissa.
bool networkApAddressAllowed(const char* address, const char* maskText) {
  if (!networkRuntimeStarted || WiFi.status() != WL_CONNECTED || !WiFi.localIP()[0])
    return true;
  IPAddress apIp, apMask;
  if (!apIp.fromString(address) || !apMask.fromString(maskText))
    return false;
  uint32_t commonMask = networkIpNumber(apMask) & networkIpNumber(WiFi.subnetMask());
  return (networkIpNumber(apIp) & commonMask) != (networkIpNumber(WiFi.localIP()) & commonMask);
}

// Fyysisen katkaisijan rajapinta. Kutsuja suodattaa GPIO:n ohjaustehtavassa.
// OFF poistaa vain katkaisijan vaatimuksen, ei kasitilaa tai palautumisvaatimusta.
void setAccessPointSwitch(bool on) {
  accessPointSwitchOn = on;
}

bool requestManualAccessPoint(bool on) {
  if (!networkSettingsReady) {
    Serial.println("[NETWORK] Settings unavailable; AP request rejected");
    return false;
  }
  manualAccessPoint = on;
  manualAccessPointTime = millis();
  Serial.println(on ? "[NETWORK] Manual AP requested" : "[NETWORK] Manual AP request removed");
  return true;
}

// Pelkka ajastinpaatos, jotta rajat ja millis-kiertyma ovat erikseen testattavia.
// Vahintaan 32-bittinen unsigned long on ESP32:n millis-aikaleiman tyyppi.
bool accessPointRequired(unsigned long now, bool connected, bool hasCredentials) {
  if (manualAccessPoint && now - manualAccessPointTime >= networkSettings.manualSeconds * 1000UL)
    manualAccessPoint = false;
  if (manualAccessPoint || accessPointSwitchOn)
    return true;
  if (!hasCredentials)
    return true;
  if (!connected)
    // Jo avoinna oleva palautusreitti sailyy, jos kotiverkko katkeaa
    // sulkemisviiveen aikana. Viive koskee vain viela suljetun AP:n avaamista.
    return accessPointRunning || now - stationLostTime >= networkSettings.fallbackSeconds * 1000UL;
  // Onnistunut kotiverkkoyhteys sallii palautumis-AP:n sulkemisen viiveen jalkeen.
  return accessPointRunning && now - stationConnectedTime < networkSettings.closeSeconds * 1000UL;
}

void stopNetworkAccessPoint() {
  if (!accessPointRunning)
    return;
  // false ei katkaise STA-radioyhteytta. AP-liitanta poistetaan erikseen.
  if (!WiFi.softAPdisconnect(false) || !WiFi.enableAP(false)) {
    Serial.println("[NETWORK] AP stop failed; will retry");
    return;
  }
  accessPointRunning = false;
  invalidateWebPumpTickets();
  Serial.println("[NETWORK] Access point stopped");
}

void startNetworkStation(unsigned long now) {
  stationAttemptTime = now;
  // Persistent(false) estaa Wi-Fi-ajurin oman flash-tallennuksen. Tunnukset
  // tallennetaan vain omassa versioidussa blobissa, ei toisena vanhana kopiona.
  WiFi.persistent(false);
  if (!WiFi.enableSTA(true)) {
    Serial.println("[NETWORK] Cannot enable station interface");
    return;
  }
  WiFi.setAutoReconnect(false); // Uusintayritysten ajoitus on tassa tilakoneessa.
  // begin voi odottaa sisaisesti vanhan yhteyden sulkemista. Pyydetaan
  // katkaisu ilman odotusta ja jatketaan vasta myohemmalla loop-kierroksella.
  if (WiFi.STA.connected()) {
    stationStartPending = true;
    WiFi.disconnect(false, false, 0);
    return;
  }
  stationStartPending = false;
  // configin nollaosoitteet valitsevat DHCP:n, eivat kiinteaa osoitetta.
  if (!WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE)) {
    Serial.println("[NETWORK] Cannot enable DHCP");
    return;
  }
  WiFi.begin(networkSettings.ssid, networkSettings.password);
  Serial.println("[NETWORK] Home Wi-Fi connection attempt started (DHCP)");
}

// Valitsee suuremmalta puolelta 1-2 osoitetta ilman AP:n omaa osoitetta.
// start/end ovat viittauksina palautettavia verkkojarjestyksen kokonaislukuja.
bool accessPointLeaseRange(uint32_t a, uint32_t m, uint32_t& start, uint32_t& end) {
  uint32_t first = (a & m) + 1;
  uint32_t last = (a | ~m) - 1;
  if (a < first || a > last)
    return false;
  bool useLeft = a - first > last - a;
  start = useLeft ? first : a + 1;
  end = useLeft ? a - 1 : last;
  if (start > end)
    return false;
  if (end - start > 1)
    end = start + 1;
  return true;
}

// Arduino coren softAPConfig varaa kiinteasti 11 DHCP-osoitetta. Se ei sovellu
// kaikkiin sallittuihin aliverkkoihin (esim. /30). SDK:n DHCP-asetuksilla valitaan
// 1-2 oikeaa isantaosoitetta ilman AP:n omaa osoitetta tai broadcast-osoitetta.
bool configureAccessPointDhcp(IPAddress ip, IPAddress mask) {
  esp_netif_t* interface = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!interface)
    return false;
  esp_err_t error = esp_netif_dhcps_stop(interface);
  if (error != ESP_OK && error != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED)
    return false;
  esp_netif_ip_info_t info = {};
  info.ip.addr = (uint32_t)ip;
  info.gw.addr = (uint32_t)ip;
  info.netmask.addr = (uint32_t)mask;
  if (esp_netif_set_ip_info(interface, &info) != ESP_OK)
    return false;
  uint32_t start, end;
  if (!accessPointLeaseRange(networkIpNumber(ip), networkIpNumber(mask), start, end))
    return false;
  IPAddress leaseStart(start >> 24, start >> 16, start >> 8, start);
  IPAddress leaseEnd(end >> 24, end >> 16, end >> 8, end);
  dhcps_lease_t lease = {};
  lease.enable = true;
  lease.start_ip.addr = (uint32_t)leaseStart;
  lease.end_ip.addr = (uint32_t)leaseEnd;
  if (esp_netif_dhcps_option(interface, ESP_NETIF_OP_SET, ESP_NETIF_REQUESTED_IP_ADDRESS,
      &lease, sizeof(lease)) != ESP_OK)
    return false;
  return esp_netif_dhcps_start(interface) == ESP_OK;
}

void startNetworkAccessPoint(unsigned long now) {
  accessPointAttempted = true;
  accessPointAttemptTime = now;
  IPAddress ip, mask;
  ip.fromString(networkSettings.apIp);
  mask.fromString(networkSettings.apMask);
  // Sama osoite toimii AP:n yhdyskaytavana. DHCP-valit valitaan omalla apufunktiolla.
  // Peite ja isantaosoite on tarkistettu ennen asetuksen tallennusta.
  if (!WiFi.enableAP(true) || !configureAccessPointDhcp(ip, mask) ||
      !WiFi.softAP(networkSettings.apSsid, networkSettings.apPassword, 1, 0, 2)) {
    WiFi.softAPdisconnect(false);
    WiFi.enableAP(false);
    Serial.println("[NETWORK] Access point start failed; will retry");
    return;
  }
  accessPointRunning = true;
  Serial.print("[NETWORK] Visible WPA2 access point started; IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("[NETWORK] HTTP API starts from the main loop");
}

// Loop kutsuu kastelun turvatarkistuksen jalkeen. Yhteysvaihto ei nollaa
// pumppujen ajastimia. DHCP:n osoitteen/peitteen muutokset tarkistetaan myos
// jo yhdistettyna; ristiriidasta varoitetaan, aliverkkoa ei vaihdeta hiljaisesti.
void updateNetwork(unsigned long now) {
  if (!networkSettingsReady)
    return;
  bool hasCredentials = networkSettings.ssid[0] != '\0';
  if (!networkRuntimeStarted || networkConnectRequested || networkDisconnectRequested) {
    invalidateWebPumpTickets();
    bool resetManual = networkDisconnectRequested;
    networkRuntimeStarted = true;
    networkConnectRequested = networkDisconnectRequested = false;
    stationConnected = false;
    stationLostTime = now;
    stationConnectedTime = now;
    accessPointAttempted = false;
    if (resetManual)
      manualAccessPoint = false;
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, true, 0);
    if (hasCredentials)
      startNetworkStation(now);
    else {
      stationStartPending = false;
      WiFi.enableSTA(false);
    }
  }
  if (stationStartPending && !WiFi.STA.connected())
    startNetworkStation(now);
  bool connected = hasCredentials && !stationStartPending && WiFi.status() == WL_CONNECTED && WiFi.localIP()[0] != 0;
  if (connected != stationConnected) {
    invalidateWebPumpTickets();
    stationConnected = connected;
    if (connected) {
      stationConnectedTime = now;
      Serial.print("[NETWORK] Home Wi-Fi connected; IP: "); Serial.println(WiFi.localIP());
    } else {
      stationLostTime = now;
      stationAttemptTime = now;
      Serial.println("[NETWORK] Home Wi-Fi lost; retry and recovery timers started");
    }
  }
  bool conflict = !networkApAddressAllowed(networkSettings.apIp, networkSettings.apMask);
  if (conflict != accessPointConflict) {
    accessPointConflict = conflict;
    if (conflict)
      Serial.println("[NETWORK] AP/home subnet overlap: change AP IP/mask with Serial or home-network web");
    else
      Serial.println("[NETWORK] AP subnet conflict resolved");
  }
  bool required = accessPointRequired(now, connected, hasCredentials);
  if (networkApReconfigureRequested) {
    stopNetworkAccessPoint();
    if (accessPointRunning)
      return;
    networkApReconfigureRequested = false;
    accessPointAttempted = false;
  }
  if (required && !accessPointRunning && !conflict &&
      (!accessPointAttempted || now - accessPointAttemptTime >= networkSettings.retrySeconds * 1000UL))
    startNetworkAccessPoint(now);
  else if (!required && accessPointRunning)
    stopNetworkAccessPoint();

  // Uusintayrityksella on oma saadettava jakso. stationLostTimea ei
  // nollata yrityksesta, joten toistuvat yritykset eivat siirra AP:n avaamista.
  if (hasCredentials && !connected && now - stationAttemptTime >= networkSettings.retrySeconds * 1000UL)
    startNetworkStation(now);
}

void printNetworkRuntimeStatus() {
  Serial.println(webApiRunning() ? "HTTP API: running on port 80" : "HTTP API: not started");
  Serial.print("Home Wi-Fi: "); Serial.println(stationConnected ? "connected (DHCP)" : "not connected");
  if (stationConnected) {
    Serial.print("Home IP: "); Serial.println(WiFi.localIP());
  }
  Serial.print("Access point: "); Serial.println(accessPointRunning ? "ON" : "OFF");
  if (accessPointRunning) {
    Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
  }
  Serial.print("Manual AP request: "); Serial.println(manualAccessPoint ? "ON" : "OFF");
  Serial.print("Physical AP switch: "); Serial.println(accessPointSwitchOn ? "ON" : "OFF");
  Serial.print("AP subnet conflict: "); Serial.println(accessPointConflict ? "YES" : "no");
}
