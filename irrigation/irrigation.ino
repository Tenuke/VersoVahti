/*
====================================================================================
OMAT MUISTIINPANOT / PERSONAL NOTES – EI OHJEITA TEKOÄLYLLE / NO INSTRUCTIONS FOR AI
====================================================================================
Tämä osio sisältää kehittäjän henkilökohtaisia muistiinpanoja.
Älä käsittele näitä vaatimuksina, tehtävinä tai muutosohjeina.
Älä muuta ohjelmaa näiden muistiinpanojen perusteella.
Saat lukea ja kysyä minulta ja puhua näistä minulle jos se voi olla hyödyllistä.
 Tomaattien kastelujärjestelmä - ESP32-S3 Devkit C1
  * Ohjaa 4 relettä (optoerotetut, Active Low -logiikka)
  * Lukee 8 analogista kosteusanturia (2x ADC1115)
  * Virransäästö antureille! VCC digitaalisen pinnin kautta? Tarvitseeko transistorin?
  * Konfigurointi ja testaus USB-sarjaportilla

- Osta ESP-S3 DevkitC. (siru s3, alusta devkitc N8 tai N8R2 (EI R8-16!))
R8=lisämuistia joka käyttää osan IO-pinneistä.
- Osta ADC1115 -moduuli, 2 kpl (4 ADC kanavaa per moduuli)
Säästää pinnejä, sisäinen häiriönsuodatus ym
- Osta 4-8 kpl kapasitiivisia kosteusantureita(mikä malli?)
- Muista AI:n ehdotus että antureille ei anneta jatkuvaa käyttöjännitettä! Tämän
tarkoitus on pidentää anturien käyttöikää huomattavasti!
!!Relekortilta JDVCC -jumpperi pois, erillinen syöttö releille ja ohjaukselle.
!!TÄRKEÄÄ: Älä kytke ESP32:n GND-pinniä relekortin GND-pinniin!
Jos kytket ne yhteen, optoerotus menettää merkityksensä.
- ESP32 virransyöttöön MP1584EN ? (minimized ripple)
- LM2596S voisi tehdä 5V ja perään kytkettynä MP1584EN-3.3 ESP32:lle 3.3V
- LOw-trigger relemoduuli, niin ettei esp32 joudu syöttää jännitettä!
- 
===============================================================================
*/


/*
VERSOVAHTI – OHJELMAN KOKONAISUUS JA LUKUOHJE

Arduino kutsuu setup()-funktiota kerran käynnistyksessä ja loop()-funktiota
sen jälkeen jatkuvasti. setup() sammuttaa pumppujen ohjauslähdöt, lataa
asetukset flash-muistista ja alustaa ulkoiset ADS1115-muuntimet. loop()
käsittelee ensin käyttäjän sarjakomennot ja päivittää sitten tilakoneen.

Mittausketju:
  readSensorSample -> readSmoothedAnalog -> readSensorMoisture -> rawToPercent
  -> calculateGlobalMoisture -> updateSystemin kastelupäätös.
Yksi anturi luetaan viisi kertaa, RAW-luvut keskiarvoistetaan ja tulos
muunnetaan kyseisen anturin DRY/WET-parilla suhteelliseksi kosteudeksi.
Käytössä olevien anturien prosenteista lasketaan valitun tilan yhteisarvo.

Ohjausketju:
  updateSystem / Serial-komento -> kastelun aloitus tai lopetus
  -> pumpsOn/pumpsOff/setPumpOutput -> GPIO -> ulkoinen releohjaus.
Preferences tallentaa asetukset NVS-alueelle, jotta ne säilyvät sähkökatkossa.
Historia kerää mittauksia ja tapahtumia RAM/PSRAM-puskuriin ja tallentaa ne
erissä LittleFS-alueelle. Ajastimet ja tämänhetkinen kastelutila ovat RAMissa.

Yllä oleva OMAT MUISTIINPANOT on säilytetty sellaisenaan. Se sisältää
suunnitelmia, ei tämän toteutuksen laitteistokuvausta: tässä anturit luetaan
ADS1115-moduuleilta, anturien käyttöjännite katkaistaan releellä ja pumpun
ohjaus on oletuksena LOW = päälle, HIGH = pois (PUMP_ACTIVE_LOW). Napaisuus ja
kytkentä on tarkistettava ennen pumppujen liittämistä.

C++-perusteita tässä tiedostossa:
  const = arvoa ei voi muuttaa; bool = true/false; void = ei paluuarvoa.
  int on tällä ESP32:lla 32-bittinen etumerkillinen kokonaisluku, joka sopii
  indekseille ja kosteuksille sekä virheen merkkinä käytettävälle -1:lle.
  Tämä koko ei päde kaikkiin Arduino-kortteihin. long on täällä myös
  32-bittinen; sitä käytetään summiin ja strtol/map-funktioiden arvoihin.
  Globaalit muuttujat ovat funktioiden yhteistä tilaa. Paikallinen muuttuja
  on käytössä vain oman lohkonsa sisällä. {} rajaa lohkon; ilman aaltosulkuja
  if/for koskee vain seuraavaa lausetta. return päättää funktion heti.
Arduino-työkalut muodostavat .ino-tiedoston funktioiden esittelyt, joten
funktio voi kutsua tässä alempana määriteltyä funktiota.
*/

// Preferences: pysyvät asetukset; errno: strtol-muunnoksen virhetieto;
// ctype: merkkien luokittelu (isspace); Wire: I²C; ADS1X15: ADC-ajuri.
#include <Preferences.h>
#include "config_reader.h"
#include "zone_nvs.h"
#include <nvs.h>  // NVS-virhekoodi erottaa puuttuvan nimiavaruuden avaamisvirheesta.
#include <errno.h>
#include <esp_timer.h>
#include <ctype.h>
#include <Wire.h>
#include <ADS1X15.h>  // Rob Tillaart ADS1X15, testattu versiolla 0.6.2
#include <Bounce2.h>  // Thomas Ouellet Fredericks: Bounce2 2.71.0, kytkimen varahtelematon tila.
#include "network_settings.h"
#include "network_runtime.h"

// Toteutukset web_api.h:ssa; Serial ja web jakavat vahvistusten/komentojen peruutuksen.
void cancelWebConfirmation();
void invalidateWebPumpTickets();
void handleZoneSensorFailure(int id);

// Yksi kirjasto-olio avaa ja sulkee asetusten "cfg"-nimiavaruuden.
Preferences prefs;

// ======================================================
// HARDWARE
// ======================================================

// Taulukoiden kiinteät kapasiteetit, eivät välttämättä asennettujen laitteiden määrät.
const int NUM_PUMPS = 4;
const int MAX_SENSORS = 8;

// Taulukon indeksi on pumpun tunnus 0..3; alkion arvo on sen GPIO-numero.
// Esimerkiksi pumpPins[0] on GPIO10. Indeksi alkaa C++:ssa aina nollasta.
const int pumpPins[NUM_PUMPS] = {
  10, 11, 12, 13
};
// Relekortin ohjausnapaisuus, ei moottorin käyttöjännite tai GPIO:n virtaraja.
// Active Low: LOW käynnistää, HIGH sammuttaa. Vaihda falseksi vain,
// jos käytetty relekortti/ajuri tarvitsee Active High -ohjauksen.
const bool PUMP_ACTIVE_LOW = true;
const int PUMP_ON_LEVEL = PUMP_ACTIVE_LOW ? LOW : HIGH;
const int PUMP_OFF_LEVEL = PUMP_ACTIVE_LOW ? HIGH : LOW;

// Fyysinen ON/OFF-katkaisija: GPIO4 yhdistyy GND:hen ON-asennossa.
// INPUT_PULLUP pitaa avoimen tulon HIGH-tilassa; ulkoinen 10 kohm vastus
// 3.3 V:iin on myos suositeltu. GPIO ei saa saada 5 V:n ohjausjannitetta.
// uint16_t riittaa 50 ms suodatusajalle ja vastaa Bounce2:n interval-parametria.
const int AP_SWITCH_PIN = 4;
const uint16_t AP_SWITCH_DEBOUNCE_MS = 50;
Bounce apSwitchDebouncer;

// AP-tilavalo seuraa toteutunutta verkon tilaa, ei kytkimen pyyntoa.
// 3.3 V -> etuvastus -> LEDin anodi; katodi -> GPIO14 (LOW = paalla).
const int AP_STATUS_LED_PIN = 14;
const int TANK_FLOAT_PIN = 15;

// Pysyva mykistyskytkin: suljettu GPIO7-GND = mykistetty. Ei kuittaa
// syita eika muuta tallennettua alarm-asetusta. Avoin = normaali toiminta.
// Sisainen ylosveto ja suositeltu ulkoinen 10 kohm vastus 3.3 V:iin.
const int ALARM_MUTE_SWITCH_PIN = 7;
const uint16_t ALARM_MUTE_DEBOUNCE_MS = 50;
Bounce alarmMuteDebouncer;

// Yhteinen varaus LEDille ja aktiiviselle summerille: LOW = paalle.
// Open-drain voi vetaa linjan alas (sink), mutta HIGH vapauttaa linjan:
// se ei syota aktiivisesti jannitetta. Sisainen heikko ylosveto otetaan
// kayttoon setupissa. Se ei takaa pois-tilaa ennen alustusta tai resetissa:
// tarkista moduulin oma kytkenta ja lisaa ulkoinen ylosveto tarvittaessa.
// LED/summerikuorman virralle valitaan sopiva ajuri.
// Halytyksen pulssit ja kuittaus: alarm_runtime.h. Fyysinen lahto oletuksena OFF.
const int ALARM_OUTPUT_PIN = 5;
const int ALARM_OFF_LEVEL = HIGH;

// Anturien yhteinen syottorele: GPIO6 ohjaa 3.3 V LOW-aktiivista moduulia.
// COM-NO katkaisee anturien pluslinjan. GND ja ADS1115:n VDD pysyvat kytkettyina.
// Open-drain HIGH vapauttaa ohjauksen; ulkoinen 3.3 V ylosveto varmistaa OFFin
// ennen setupia. GPIO ei syota relekelaa eika saa altistua 5 V ylosvedolle.
const int SENSOR_POWER_CONTROL_PIN = 6;
const unsigned long SENSOR_POWER_SETTLE_MS = 1000UL; // Varmistettava antureilla.
const unsigned long SENSOR_POWER_HOLD_MS = 15000UL;
const unsigned long SENSOR_MEASUREMENT_INTERVAL_MS = 1000UL;
const unsigned long SENSOR_REFRESH_INTERVAL_MS = 10000UL;
bool sensorPowerOn = false;
unsigned long sensorPowerStarted = 0;
unsigned long sensorPowerLastUse = 0;
unsigned long lastMoistureSampleTime = 0;
unsigned long lastSensorCycleTime = 0;
bool hasSensorCycle = false;
bool hasScheduledMeasurement = false;
bool sensorSerialReportPending = false;

// SDA kuljettaa I²C-dataa ja SCL kelloa. Moduuleilla on eri väyläosoitteet:
// anturit 0..3: 0x48/A0..A3, anturit 4..7: 0x49/A0..A3.
// 0x tarkoittaa heksadesimaalilukua; uint8_t on 8-bittinen etumerkitön luku.
// adcModules sisältää kaksi ajurioliota. Konstruktorit saavat osoitteet,
// mutta varsinainen laitteiston alustus tapahtuu vasta setupAdc():ssa.
const int I2C_SDA_PIN = 8;
const int I2C_SCL_PIN = 9;
const int NUM_ADC_MODULES = 2;
const uint8_t adcAddresses[NUM_ADC_MODULES] = { 0x48, 0x49 };
ADS1115 adcModules[NUM_ADC_MODULES] = { ADS1115(adcAddresses[0]), ADS1115(adcAddresses[1]) };
// Väylän alustuksen tulos ja moduulien viimeisin yhteystieto. Nämä eivät
// todista anturijohdon eheyttä tai anturin mittauksen fysikaalista oikeellisuutta.
bool i2cReady = false;
bool adcAvailable[NUM_ADC_MODULES] = { false, false };
// Muunnoksen odotuksen aikaraja millisekunteina; I²C-operaatioilla on lisäksi
// oma aikakatkaisu. Tämä ei siis ole koko mittausfunktion ehdoton 30 ms raja.
const unsigned long ADC_CONVERSION_TIMEOUT = 30;

// ======================================================
// DEFAULT SETTINGS
// ======================================================
// Tallennettavien asetusten oletukset määritellään vain tässä. Alkuasetukset,
// factoryReset ja loadConfig käyttävät samoja vakioita, joten oletuksen muutos
// ei vaadi kolmen erillisen toteutuksen muokkaamista.
const unsigned long SEC = 1000UL;
const int DEFAULT_WATER_THRESHOLD = 35;
const int DEFAULT_TARGET_MOISTURE = 55;
// Releversio: 3 h oletus, vahintaan 15 min levon tarkistusten valilla.
// Tuleva puolijohdekytkin voi sallia lyhyemman valin erillisella muutoksella.
const unsigned long MIN_CHECK_SECONDS = 900UL;
const unsigned long DEFAULT_CHECK_INTERVAL = 10800UL * SEC;
const unsigned long DEFAULT_MAX_PUMP_TIME = 80 * SEC;
const unsigned long DEFAULT_COOLDOWN_TIME = 600 * SEC;
// Ensikaytossa ja tehdasresetin jalkeen kayttaja sallii itse tarvitsemansa
// pumput ja anturit. NVS:aan jo tallennetut kayttoluvat sailyvat ennallaan.
const bool DEFAULT_PUMP_ENABLED = false;
const int DEFAULT_ENABLED_SENSORS = 0;
const bool DEFAULT_SENSOR_WARNINGS_ENABLED = false;
const int DEFAULT_SENSOR_WARNING_TOLERANCE = 10;
const bool DEFAULT_ALARM_OUTPUT_ENABLED = false;
const int DEFAULT_ALARM_REPEAT_SECONDS = 30;
bool alarmOutputEnabled = DEFAULT_ALARM_OUTPUT_ENABLED;
int alarmRepeatSeconds = DEFAULT_ALARM_REPEAT_SECONDS;
#include "alarm_quiet_hours.h"
#include "tank_monitor.h"
TankMonitor tankMonitor;
bool tankEnabled = false, tankStopAuto = false, tankAlarm = false;
const int MOISTURE_AVERAGE = 0;
const int MOISTURE_TRIMMED_AVERAGE = 1;
const int MOISTURE_MEDIAN = 2;
const int DEFAULT_MOISTURE_MODE = MOISTURE_AVERAGE;

// ======================================================
// ENABLE FLAGS
// ======================================================
// true tarkoittaa, että factory-komento odottaa erillistä confirm-vahvistusta.
bool factoryResetPending = false;
// Latausvirhe estaa kaiken kastelun. Tallennusvirhe on vain varoitus:
// RAM-asetukset pysyvat voimassa, mutta eivat valttamatta saily resetissa.
bool configLoadFailed = false;
bool configSaveFailed = false;

// Enabled on tallennettava käyttölupa; Running on tämänhetkinen GPIO-komento.
// Running ei ole pumpulta mitattu palaute: tukkeutunut pumppu voi silti olla true.
bool pumpEnabled[NUM_PUMPS] = {
  DEFAULT_PUMP_ENABLED, DEFAULT_PUMP_ENABLED, DEFAULT_PUMP_ENABLED, DEFAULT_PUMP_ENABLED
};
bool pumpRunning[NUM_PUMPS] = { false, false, false, false };

// Vain käytössä olevat anturit luetaan ja otetaan yhteiskosteuteen mukaan.
// Oletuksena kaikki anturipaikat ovat pois käytöstä.
bool sensorEnabled[MAX_SENSORS] = {
  0 < DEFAULT_ENABLED_SENSORS, 1 < DEFAULT_ENABLED_SENSORS,
  2 < DEFAULT_ENABLED_SENSORS, 3 < DEFAULT_ENABLED_SENSORS,
  4 < DEFAULT_ENABLED_SENSORS, 5 < DEFAULT_ENABLED_SENSORS,
  6 < DEFAULT_ENABLED_SENSORS, 7 < DEFAULT_ENABLED_SENSORS
};

// ======================================================
// CALIBRATION
// ======================================================

// Väliaikaiset oletukset, eivät fyysisen kalibroinnin tuloksia.
// ADS1115:n ±4,096 V asteikolla yksi askel on 0,125 mV:
// 24000 vastaa noin 3 V ja 12000 noin 1,5 V. Asteikko EI anna lupaa
// ylittää ADC:n käyttöjännitettä: 3,3 V syötöllä signaalin pitää pysyä
// sallitulla tuloalueella. 32767 on lukuarvon raja, ei 3,3 V kytkennän jänniteraja.
// Vähimmäisero 100 estää nollalla jakamisen ja erittäin jyrkän kalibroinnin.
const int DEFAULT_DRY_VALUE = 24000;
const int DEFAULT_WET_VALUE = 12000;
const int MAX_CALIBRATION_RAW = 32767;
const int MIN_CALIBRATION_SPAN = 100;

// struct kokoaa yhden anturin yhteen kuuluvat arvot yhdeksi tietorakenteeksi.
// Alkioiden oletusalustukset tulevat jokaiselle taulukon anturille.
struct SensorCalibration {
  int dry = DEFAULT_DRY_VALUE;
  int wet = DEFAULT_WET_VALUE;
};

// Esimerkiksi sensorCalibration[2].dry on anturin 2 oma kuiva vertailuarvo.
SensorCalibration sensorCalibration[MAX_SENSORS];
// {} nollaa kaikki alkiot: bool-taulukossa false, laskurissa 0.
// Calibrated kertoo käyttäjän asettamasta parista; false EI estä automatiikkaa,
// vaan silloin muunnos käyttää oletusarvoja. Varoitukset vaativat oman parin.
bool sensorCalibrated[MAX_SENSORS] = {};
// Toleranssi on prosentteja RAW-kalibrointivälin leveydestä, ei raakaluvusta.
// Active on vahvistettu varoitustila; Counter laskee vastakkaisia havaintoja.
// uint8_t riittää laskurille, koska muutos vahvistetaan jo kolmella havainnolla.
bool sensorWarningsEnabled = DEFAULT_SENSOR_WARNINGS_ENABLED;
int sensorWarningTolerance = DEFAULT_SENSOR_WARNING_TOLERANCE;
const int SENSOR_WARNING_READINGS = 3;
bool sensorWarningActive[MAX_SENSORS] = {};
uint8_t sensorWarningCounter[MAX_SENSORS] = {};

// Nollaa yhden anturin (id 0..7) varoituksen ja vahvistuslaskurin.
// Asetusten muutokset ja varoitusten poiskytkentä käyttävät tätä; ei paluuarvoa
// eikä pumpun ohjausta. Kutsujan vastuulla on kelvollinen taulukkoindeksi.
void resetSensorWarning(int id) {
  sensorWarningActive[id] = false;
  sensorWarningCounter[id] = 0;
}

// Nollaa kaikkien anturien varoitukset. for alustaa i:n, tarkistaa rajan ennen
// jokaista kierrosta ja kasvattaa i:tä (i++) kierroksen jälkeen.
void resetSensorWarnings() {
  for (int i = 0; i < MAX_SENSORS; i++)
    resetSensorWarning(i);
}

// Tarkistaa ehdotetun DRY/WET-parin; palauttaa true vain sallituille arvoille.
// Tätä käytetään CLI:ssä, muistista latauksessa ja mittauksen muunnoksessa.
// labs antaa erotuksen itseisarvon, joten myös DRY < WET on sallittu.
// && tarkoittaa JA: kaikki ehdot tarvitaan; loppuehtoja ei arvioida,
// jos aikaisempi ehto on jo false. Funktio ei muuta mitään asetuksia.
bool isValidCalibration(long dry, long wet) {
  return dry >= 0 && dry <= MAX_CALIBRATION_RAW &&
         wet >= 0 && wet <= MAX_CALIBRATION_RAW &&
         labs(dry - wet) >= MIN_CALIBRATION_SPAN;
}

// Saa anturin tunnuksen ja viiden näytteen tasoitetun RAW-arvon.
// readSensorMoisture kutsuu onnistuneen lukemisen jälkeen. Vain käytössä oleva,
// omalla parilla kalibroitu anturi voi varoittaa, ja vain kun varoitukset sallitaan.
// Kolme peräkkäistä havaintoa vahvistaa sekä varoituksen että palautumisen.
// Muuttaa vain varoitustilaa/laskuria ja tulostaa muutoksen; ei kastelupäätöstä.
// Havaintoja kertyy myös sensors-komennosta, ei vain automaattitarkistuksista.
void updateSensorWarning(int id, int raw) {
  if (!sensorWarningsEnabled || !sensorEnabled[id] || !sensorCalibrated[id] ||
      !isValidCalibration(sensorCalibration[id].dry, sensorCalibration[id].wet)) {
    resetSensorWarning(id);
    return;
  }

  long low = min(sensorCalibration[id].dry, sensorCalibration[id].wet);
  long high = max(sensorCalibration[id].dry, sensorCalibration[id].wet);
  // Ehdollinen operaattori "ehto ? kyllä : ei" valitsee yhden arvon.
  // Välin sisällä etäisyys on 0; ulkopuolella matka lähimpään reunaan.
  long distance = raw < low ? low - raw : (raw > high ? raw - high : 0);
  // Kertominen 100L:llä välttää kokonaislukuprosentin pyöristämisen.
  // Esim. 12000 askelen väli ja 10 % toleranssi sallii 1200 askelta yli reunan.
  // Täsmälleen rajalla ei varoiteta, koska vertailu on > eikä >=.
  bool outside = distance * 100L > (high - low) * sensorWarningTolerance;
  if (outside == sensorWarningActive[id]) {
    sensorWarningCounter[id] = 0;
    return;
  }
  // ++ ennen muuttujaa kasvattaa laskuria ennen vertailua. Nykyisen tilan
  // mukainen havainto yllä nollaa keskeneräisen muutoksen vahvistuksen.
  if (++sensorWarningCounter[id] < SENSOR_WARNING_READINGS)
    return;

  sensorWarningCounter[id] = 0;
  sensorWarningActive[id] = outside;
  Serial.print("[SENSOR WARNING] Sensor ");
  Serial.print(id);
  Serial.print(outside ? " outside calibrated range" : " returned to tolerated range");
  Serial.print("; raw=");
  Serial.println(raw);
}

// ======================================================
// SYSTEM SETTINGS
// ======================================================

// Käynnistysraja: yhteiskosteuden pitää olla ALLE tämän kolmesti peräkkäin.
// Lopetusraja: kasteltaessa yhteiskosteuden pitää saavuttaa targetMoisture.
// Eri rajat muodostavat hystereesin: sama pieni vaihtelu ei vuorotellen
// käynnistä ja sammuta pumppuja. Oletuksilla välialue on 35..55 %.
// CLI ja asetusten lataus vaativat targetMoisture > waterThreshold, jotta
// käynnistys- ja lopetusrajan väliin jää vähintään yksi prosenttiyksikkö.
int waterThreshold = DEFAULT_WATER_THRESHOLD;  //0-100%
int targetMoisture = DEFAULT_TARGET_MOISTURE;  //0-100%

// Nimetyt kokonaislukuvakiot korvaavat laskentatavan "taikaluvut" 0 ja 1.
// Trimmed average poistaa yhden pienimmän ja yhden suurimman anturiprosentin.
int moistureMode = DEFAULT_MOISTURE_MODE;

// millis() ja kaikki sisäiset ajat ovat millisekunteja; CLI käyttää sekunteja.
// UL tekee vakiosta unsigned long -tyyppisen. Etumerkitön 32-bittinen aika
// kiertyy nollaan noin 49,7 päivässä. Kulunut aika lasketaan vähentämällä
// nykyhetkestä aloitushetki: moduloaritmetiikka toimii myös kiertymisen yli
// näillä lyhyillä aikaväleillä. Pelkkä now > start + duration olisi hankalampi.
// Raja-arvot rajoittavat asetuksia ja pitävät sekunti->millisekunti-kertolaskut
// tämän tietotyypin alueella: tarkistus/jälkitauko enintään päivä, pumput tunti.
// SEC on määritelty yhteisten oletusvakioiden yhteydessä: 1 s = 1000 ms.
const unsigned long MAX_INTERVAL_SECONDS = 86400UL;
const unsigned long MAX_PUMP_SECONDS = 3600UL;

// Tarkistusväli koskee IDLE-tilaa; WATERING lukee antureita 1 s valein.
// MaxPumpTime on yhteinen turvaraja automaattiselle ja käsikäyttöiselle jaksolle.
// Cooldown antaa veden levitä ennen seuraavaa automaattista tarkistusta.
unsigned long checkInterval = DEFAULT_CHECK_INTERVAL;
unsigned long maxPumpTime = DEFAULT_MAX_PUMP_TIME;
unsigned long cooldownTime = DEFAULT_COOLDOWN_TIME;


// ======================================================
// DRY CONFIRMATION
// ======================================================

// Ajallinen vahvistus täydentää hystereesiä: yksittäinen kuiva lukema ei riitä.
// Märkä lukema tai mittausvirhe nollaa laskurin. Laskuri ei ole tallennettava asetus.
const int dryReadingsRequired = 3;
int dryReadingCounter = 0;

// ======================================================
// STATE MACHINE
// ======================================================

// enum luettelee sallitut tilat nimillä. State-muuttuja sisältää yhden tilan,
// ei useita samanaikaisesti. IDLE odottaa, CHECK tekee kastelupäätöksen,
// WATERING kastelee, COOLDOWN odottaa veden leviämistä, MANUAL on käsikäyttö.
enum State {
  IDLE,
  CHECK,
  WATERING,
  COOLDOWN,
  MANUAL
};

State state = IDLE;

// Display-only diagnostics, owned by loop; never persisted or used to control pumps.
const char* lastIrrigationStopReason = nullptr;
uint64_t lastIrrigationStopMs = 0;
bool lastAutomaticCheckFailed = false;

void recordIrrigationStop(const char* reason) {
  lastIrrigationStopReason = reason;
  lastIrrigationStopMs = esp_timer_get_time() / 1000;
}

// ======================================================
// TIMERS
// ======================================================

// Nämä ovat millis()-aikaleimoja, eivät jäljellä olevia aikoja.
// LastCheckTime: automaattitarkistus; PumpStartTime: yhteisen pumppujakson alku;
// CooldownStartTime: automaattikastelun jälkitauon alku. Käynnistyksessä nollia.
unsigned long lastCheckTime = 0;
unsigned long pumpStartTime = 0;
unsigned long cooldownStartTime = 0;

// ======================================================
// GLOBAL MOISTURE
// ======================================================

// Viimeisin automaattinen yhteiskosteus ja tieto sen kelvollisuudesta.
// Alkuarvo 0 ei ole mittaustulos. Virheessä globalMoisture voi olla -1,
// jolloin hasAutomaticMoisture estää sen tulkitsemisen kuivaksi maaksi.
int globalMoisture = 0;
bool hasAutomaticMoisture = false;

// RAM-valimuisti naytolle: ei tallenneta flashiin eika kayteta kuivuuspaatosiin.
// struct kokoaa yhden anturin tiedot; taulukossa indeksi on anturin tunnus.
// Virhe sailyttaa viimeisen onnistuneen arvon, mutta lastAttemptValid on false.
// hasReading erottaa aidon 0 % tuloksen kokonaan puuttuvasta mittauksesta.
struct SensorReadingCache {
  int raw;
  int percent;
  bool hasReading;
  bool hasAttempt;
  bool lastAttemptValid;
  unsigned long lastAttemptTime;
  unsigned long lastSuccessTime;
};
SensorReadingCache sensorReadings[MAX_SENSORS] = {};
bool sensorRefreshPending = false;
bool sensorRefreshInProgress = false;

bool tankBlocksAutomatic() {
  return tankEnabled && tankStopAuto && tankMonitor.level == TANK_LOW;
}
#include "zone_runtime.h"
#include "alarm_runtime.h"
#include "room_sensor.h"
#include "history_runtime.h"

void updateTankMonitor() {
  TankLevel before = tankMonitor.level;
  tankMonitor.update(tankEnabled, digitalRead(TANK_FLOAT_PIN) == HIGH, millis());
  if (before == tankMonitor.level || !tankEnabled) return;
  if (tankMonitor.level == TANK_LOW || before == TANK_LOW) {
    HistoryRecord event = historySnapshot(6);
    event.reason = tankMonitor.level == TANK_LOW ? 2 : 3;
    historyPush(event);
  }
}

// Ohjaa vain anturireletta. Tilan toistaminen ei kirjoita GPIO:ta uudelleen.
void setSensorPower(bool on) {
  if (sensorPowerOn == on)
    return;
  digitalWrite(SENSOR_POWER_CONTROL_PIN, on ? LOW : HIGH);
  sensorPowerOn = on;
  if (on) {
    sensorPowerStarted = millis();
    sensorPowerLastUse = sensorPowerStarted;
  }
}

// Kutsuja palaa loopiin tasaantumisen ajaksi: ei sekunnin delayta.
bool sensorPowerReady() {
  setSensorPower(true);
  sensorPowerLastUse = millis();
  return millis() - sensorPowerStarted >= SENSOR_POWER_SETTLE_MS;
}

// Mittausjakso ja molemmat kastelutilat pitavat syoton paalla. 15 s jalkipito
// yhdistaa lahekkain tulevat nayttopyynnot, myos mittausvirheen jalkeen.
void updateSensorPower() {
  if (countEnabledSensors() > 0 && (state == CHECK || state == WATERING || state == MANUAL)) {
    setSensorPower(true);
    sensorPowerLastUse = millis();
  } else if (sensorPowerOn && millis() - sensorPowerLastUse >= SENSOR_POWER_HOLD_MS) {
    setSensorPower(false);
  }
}

// Kalibrointi/kayttovalinta mitatoi vanhan tuloksen. Ei vaikuta ADC:hen.
void invalidateSensorReading(int id) {
  sensorReadings[id].hasReading = false;
  sensorReadings[id].hasAttempt = false;
  sensorReadings[id].lastAttemptValid = false;
}


// ======================================================
// SMOOTHED READING OF SENSORS
// ======================================================

// setup() kutsuu kerran: avaa I²C:n, asettaa 100 kHz kellon ja 20 ms
// väyläoperaation aikakatkaisun, etsii kaksi moduulia ja valitsee mittausasetukset.
// Ei parametreja/paluuarvoa; päivittää yhteysliput ja ADC-ajurien asetukset.
// 250 SPS on muuntimen näytetaajuus, ei koko kahdeksan anturin kierrostaajuus.
// SINGLE tarkoittaa erikseen käynnistettävää muunnosta, ei jatkuvaa mittausta.
void setupAdc() {
  i2cReady = Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(20);
  for (int i = 0; i < NUM_ADC_MODULES; i++) {
    adcAvailable[i] = i2cReady && adcModules[i].begin();
    adcModules[i].setGain(ADS1X15_GAIN_4096MV);
    adcModules[i].setDataRate(ADS1115_250_SPS);
    adcModules[i].setMode(ADS1X15_MODE_SINGLE);
    Serial.print("[ADC] 0x");
    Serial.print(adcAddresses[i], HEX);
    Serial.println(adcAvailable[i] ? " found" : " unavailable");
  }
}

// Lukee yhden anturikanavan yhden näytteen. SensorId on 0..7 (kutsuja tarkistaa).
// Palauttaa onnistumisesta bool-arvon; raw on tulosparametri, jota saa käyttää
// vain true-paluuarvolla. "int&" on viittaus: raw on kutsujan muuttujan toinen
// nimi, joten sijoitus muuttaa kutsujan arvoa eikä paikallista kopiota.
// Tarkistaa ADC-yhteyden, käynnistää muunnoksen ja odottaa valmistumista rajatusti.
// Yhteysvirhe/negatiivinen RAW hylätään, mutta uskottavalta näyttävää viallista
// anturisignaalia ei näin välttämättä tunnisteta. Lähellä nollaa myös kohina voi
// tuottaa negatiivisen arvon; tämä toteutus käsittelee sen lukuvirheenä.
bool readSensorSample(int sensorId, int& raw) {
  // Kokonaislukujako valitsee moduulin, jakojäännös (%) sen kanavan.
  int module = sensorId / 4;
  int channel = sensorId % 4;
  // Viittaus välttää ajuriolion kopioinnin; käsitellään taulukon samaa oliota.
  ADS1115& adc = adcModules[module];
  // getError() lukee ja nollaa ajurin virheen: vanha virhe poistetaan aluksi.
  adc.getError();
  if (!i2cReady || !adc.isConnected()) {
    adcAvailable[module] = false;
    return false;
  }
  adc.requestADC(channel);
  if (adc.getError() != ADS1X15_OK) {
    adcAvailable[module] = false;
    return false;
  }
  unsigned long started = millis();
  // while(true) toistuu, kunnes break poistuu silmukasta tai return funktiosta.
  // delay(1) odottaa millisekunnin; odotuksen ajan muu tämän loopin koodi ei etene.
  while (true) {
    bool ready = adc.isReady();
    if (adc.getError() != ADS1X15_OK || millis() - started >= ADC_CONVERSION_TIMEOUT) {
      adcAvailable[module] = false;
      return false;
    }
    if (ready)
      break;
    delay(1);
  }
  raw = adc.getValue();
  adcAvailable[module] = adc.getError() == ADS1X15_OK;
  return adcAvailable[module] && raw >= 0;
}

// Mittausketjun suodatin: viiden uuden RAW-näytteen aritmeettinen keskiarvo.
// Ei säilytä edellisten kutsujen historiaa. Tasoittaa lyhytaikaista kohinaa,
// jotta yksittäinen heilahdus ei suoraan muuta kosteutta tai varoitusta.
// SensorId/raw ja bool-paluuarvo kuten readSensorSample():ssa; raw on tasoitettu
// tulos. long-summaan mahtuu viiden suurimman näytteen summa. Jakolasku on
// kokonaislukujako, joten murto-osa jää pois. Nimi ei tarkoita analogRead()-kutsua.
// Ei käsittele varoituksia, kalibrointia tai kastelutilaa: kutsuja päättää,
// miten tulokseen/virheeseen reagoidaan. Näin suodatusta voi testata erikseen.
// void (*betweenSamples)() on funktio-osoitin: se viittaa parametrittomaan
// funktioon, joka ei palauta arvoa. Mittaussilmukka kutsuu sitä näytteiden
// ympärillä, jos osoitin ei ole nullptr ("ei osoitetta"). Järjestelmäkerros
// antaa checkPumpTime-funktion, mutta mittaus ei tiedä sen tehtävää.
bool readSmoothedAnalog(int sensorId, int& raw, void (*betweenSamples)()) {
  long sum = 0;
  const int samples = 5;

  for (int i = 0; i < samples; i++) {
    if (betweenSamples != nullptr)
      betweenSamples();
    int sample;
    if (!readSensorSample(sensorId, sample)) {
      return false;
    }
    if (betweenSamples != nullptr)
      betweenSamples();
    sum += sample;
    delay(2);
  }

  raw = sum / samples;
  return true;
}

// ======================================================
// SENSOR CONVERSION
// ======================================================

// Muuntaa tasoitetun RAW-luvun anturin sensorId omalla parilla prosentiksi.
// Palauttaa int-luvun 0..100; ei muuta kalibrointitaulukkoa tai pumppuja.
// Virheellinen pari korvataan vain tämän laskennan paikallisilla oletuksilla.
// map laskee lineaarisesti (raw-dry)*100/(wet-dry): DRY -> 0, WET -> 100.
// Oletuksilla RAW 18000 -> 50 %. Kyseessä on suhteellinen asteikko, ei
// laboratoriomittaus maan absoluuttisesta vesipitoisuudesta.
int rawToPercent(int raw, int sensorId) {
  int dry = sensorCalibration[sensorId].dry;
  int wet = sensorCalibration[sensorId].wet;

  if (!isValidCalibration(dry, wet)) {
    Serial.print("[CALIBRATION] Invalid DRY/WET values for sensor ");
    Serial.print(sensorId);
    Serial.println("; using defaults");
    dry = DEFAULT_DRY_VALUE;
    wet = DEFAULT_WET_VALUE;
  }

  // Rajaus tehdään muunnoksen jälkeen: kumpikin DRY/WET-suunta toimii.
  // constrain leikkaa myös kalibrointivälin ulkopuoliset tulokset 0..100:aan.
  // Siksi pelkkä prosentti ei paljasta ylitystä; varoitus tutkii RAW-arvoa.
  long percent = map(raw, dry, wet, 0, 100);
  return constrain(percent, 0L, 100L);
}

// Mittauksen ja järjestelmän yhdistävä kerros. Automaattimittaus ja sensors
// käyttävät tätä, jotta molemmat saavat saman turva-ajan, varoitukset ja
// virhekäytännön. SensorId on kelvollinen anturitunnus; raw/percent ovat
// viittauksina palautettavat tulokset, joita saa käyttää vain true-tuloksella.
// Suodatin palauttaa vain mittauksen onnistumisen. Tämä kerros päättää,
// että virhe nollaa kuivuusvahvistuksen ja pysäyttää vain WATERING-tilan.
// MANUALille jää yhteinen aikaraja. Virhe katkaisee varoituksen vahvistuksen,
// mutta ei kuittaa jo aktiivista varoitusta. Onnistunut RAW päivittää
// varoituksen ja muunnetaan lopuksi anturin omalla kalibroinnilla.
bool readSensorMoisture(int sensorId, int& raw, int& percent) {
  sensorReadings[sensorId].hasAttempt = true;
  if (!readSmoothedAnalog(sensorId, raw, checkPumpTime)) {
    sensorReadings[sensorId].lastAttemptTime = millis();
    sensorReadings[sensorId].lastAttemptValid = false;
    sensorWarningCounter[sensorId] = 0;
    hasAutomaticMoisture = false;
    dryReadingCounter = 0;
    if (zoneModeSelected()) handleZoneSensorFailure(sensorId);
    if (state == WATERING && !zoneModeSelected()) {
      stopWatering();
      recordIrrigationStop("sensor_error");
      Serial.println("[SYSTEM] ADC read failed; stopping watering");
    }
    return false;
  }
  updateSensorWarning(sensorId, raw);
  percent = rawToPercent(raw, sensorId);
  sensorReadings[sensorId].raw = raw;
  sensorReadings[sensorId].percent = percent;
  sensorReadings[sensorId].hasReading = true;
  sensorReadings[sensorId].lastAttemptValid = true;
  sensorReadings[sensorId].lastAttemptTime = millis();
  sensorReadings[sensorId].lastSuccessTime = sensorReadings[sensorId].lastAttemptTime;
  return true;
}

// Tuleva Web-painike ja Serial vain jonottavat yhden pyynnon. Kutsut taytyy
// sarjoittaa loop-tehtavaan; nama liput eivat ole eri tehtavien lukitus.
// Useat odottavat pyynnot yhdistyvat, kaynnissa olevaa paivitysta ei jonoteta uudelleen.
void requestSensorRefresh() {
  if (!sensorRefreshInProgress)
    sensorRefreshPending = true;
}

// Loop suorittaa pyydetyn nayttomittauksen automatiikan jalkeen. Ei muuta
// lastCheckTimea tai kerryta kuivuuslaskuria. ADC-virheen nykyinen nollaus ja
// WATERING-pysaytys seka naytteiden valinen turva-aika sailyvat voimassa.
void processSensorRefresh() {
  // Onnistunut automaattikierros voi jo palvella saman Serial-pyynnon.
  if (sensorSerialReportPending && !sensorRefreshPending) {
    printCachedSensors();
    sensorSerialReportPending = false;
  }
  if (!sensorRefreshPending || sensorRefreshInProgress)
    return;
  if (countEnabledSensors() > 0) {
    // Napin toisto ei tee enempaa kuin yhden kierroksen 10 sekunnissa.
    if (hasSensorCycle && millis() - lastSensorCycleTime < SENSOR_REFRESH_INTERVAL_MS)
      return;
    if (!sensorPowerReady())
      return;
  }
  sensorRefreshPending = false;
  sensorRefreshInProgress = true;
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (!sensorEnabled[i])
      continue;
    int raw;
    int percent;
    readSensorMoisture(i, raw, percent);
  }
  hasSensorCycle = true;
  lastSensorCycleTime = millis();
  sensorRefreshInProgress = false;
  if (sensorSerialReportPending) {
    printCachedSensors();
    sensorSerialReportPending = false;
  }
}

// ======================================================
// MOISTURE READ
// ======================================================

// Laskee sensorEnabled-lipuista käytössä olevat anturit (0..MAX_SENSORS).
// Ei mittaa antureita: käytössä oleva voi silti olla irti tai viallinen.
int countEnabledSensors() {
  int count = 0;

  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensorEnabled[i])
      count++;
  }

  return count;
}

// Palauttaa nykyisen laskentatavan nimen tulostuksille. const char* on osoitin
// muuttumattomaan, nollamerkillä päättyvään merkkijonoliteraaliin. Palautettu
// teksti elää koko ohjelman ajan; kutsuja ei vapauta tai muuta sitä.
const char* moistureModeName() {
  if (moistureMode == MOISTURE_MEDIAN)
    return "Median";
  if (moistureMode == MOISTURE_TRIMMED_AVERAGE)
    return "Trimmed average";

  return "Average";
}

// Saa anturiprosenttien taulukon ja käytettävien alkioiden määrän; palauttaa
// kokonaislukukeskiarvon muuttamatta taulukkoa. Parametri int values[] on
// käytännössä osoitin ensimmäiseen alkioon: sen mukana ei välity taulukon koko.
// EDELLYTYS: count > 0 ja enintään annettujen alkioiden määrä. Ylempi
// calculateGlobalMoisture tarkistaa tyhjän joukon, muuten jako nollalla olisi virhe.
int calculateAverage(int values[], int count) {
  long sum = 0;

  for (int i = 0; i < count; i++)
    sum += values[i];

  return sum / count;
}

// Sama syöte kuin tavallisessa keskiarvossa (count > 0). Laskee summan ja etsii
// pienimmän/suurimman. Poistaa yhden kummankin ja jakaa jäljelle jäävällä määrällä.
// Myös samansuuruisista ääriarvoista poistuu vain yksi kummaltakin puolelta.
// Kolmella anturilla tulos on keskimmäinen arvo. Alle kolmella käytetään
// tavallista keskiarvoa; asetusten käsittely pyrkii estämään tällaisen trimmed-tilan.
int calculateTrimmedAverage(int values[], int count) {
  if (count < 3)
    return calculateAverage(values, count);

  long sum = 0;
  int lowest = values[0];
  int highest = values[0];

  for (int i = 0; i < count; i++) {
    int value = values[i];

    sum += value;

    if (value < lowest)
      lowest = value;

    if (value > highest)
      highest = value;
  }

  return (sum - lowest - highest) / (count - 2);
}

// Saa 1..MAX_SENSORS kosteusprosenttia ja palauttaa mediaanin. Kopiointi
// paikalliseen taulukkoon estaa kutsujan mittausjarjestyksen muuttumisen.
// Lisayslajittelu siirtaa suurempia arvoja oikealle, kunnes uudelle arvolle
// loytyy paikka. Enintaan kahdeksan anturin joukossa tama on pieni tyo.
// Parillisella maaralla kahden keskina olevan arvon keskiarvo katkaistaan
// kokonaisluvuksi kuten muissakin laskentatavoissa. Yksi anturi antaa oman arvonsa.
int calculateMedian(int values[], int count) {
  int sorted[MAX_SENSORS];
  for (int i = 0; i < count; i++)
    sorted[i] = values[i];

  for (int i = 1; i < count; i++) {
    int value = sorted[i];
    int j = i - 1;
    while (j >= 0 && sorted[j] > value) {
      sorted[j + 1] = sorted[j];
      j--;
    }
    sorted[j + 1] = value;
  }

  int middle = count / 2;
  if (count % 2 == 0)
    return (sorted[middle - 1] + sorted[middle]) / 2;
  return sorted[middle];
}

// Mittausten ja sensors-tulostuksen yhteinen laskentatavan valitsin.
// Saa count kappaletta prosentteja ja palauttaa yhden kokonaisluvun.
// Tyhja joukko antaa 0, mutta se EI ole kelvollinen kosteusmittaus:
// automatiikka tarkistaa erikseen, etta antureita todella on kaytossa.
int calculateGlobalMoisture(int values[], int count) {
  if (count == 0)
    return 0;

  if (moistureMode == MOISTURE_TRIMMED_AVERAGE)
    return calculateTrimmedAverage(values, count);

  if (moistureMode == MOISTURE_MEDIAN)
    return calculateMedian(values, count);

  return calculateAverage(values, count);
}

// Automaattimittaus: lukee kaikki käytössä olevat anturit, muuntaa omilla pareilla
// ja palauttaa yhteiskosteuden. Yksikin lukuvirhe palauttaa -1 (ei kuivaa 0 %).
// Ei itse tallenna globalMoisture-muuttujaan, vaan updateSystem tekee sen.
// Alifunktiot voivat samalla muuttaa varoituksia ja pysäyttää kastelun.
int readGlobalMoisture() {
  historyAutoStarted=millis();
  hasSensorCycle = true;
  lastSensorCycleTime = millis();
  // Paikallisessa taulukossa luetaan vain täytetyt alkiot 0..count-1.
  int values[MAX_SENSORS];
  int count = 0;

  for (int i = 0; i < MAX_SENSORS; i++) {
    if (!sensorEnabled[i])
      continue;

    int raw;
    int percent;
    if (!readSensorMoisture(i, raw, percent)) {
      Serial.print("[SYSTEM] ADC read failed for sensor ");
      Serial.print(i);
      Serial.println("; global measurement aborted.");
      Serial.println("[SYSTEM] Remaining sensors were not checked. Use 'sensors' for diagnostics.");
      return -1;
    }
    // i on oikea anturitunnus kalibroinnille; count on tiiviin tulosjoukon indeksi.
    // continue yllä ohittaa pois käytöstä olevat anturit ilman mittausta.
    values[count] = percent;
    count++;
  }

  // Onnistunut automaattikierros paivitti kaikki kaytossa olevat anturit:
  // samaan loop-kierrokseen ei tarvita erillista pyydettya nayttomittausta.
  sensorRefreshPending = false;
  return calculateGlobalMoisture(values, count);
}

// ======================================================
// PUMPS
// ======================================================

// Yhteinen matalan tason ohjaus: id 0..3, running true = päälle, false = pois.
// Muuttaa GPIO:n ja ohjelman pumpRunning-lipun, mutta ei tilakonetta/ajastinta.
// Kutsujan pitää tarkistaa tunnus. GPIO ohjaa relettä/ajuria, ei pumppumoottoria
// suoraan. Fyysinen napaisuus valitaan PUMP_ACTIVE_LOW-vakiolla.
void setPumpOutput(int id, bool running) {
  bool changed=pumpRunning[id]!=running;
  digitalWrite(pumpPins[id], running ? PUMP_ON_LEVEL : PUMP_OFF_LEVEL);
  pumpRunning[id] = running;
  if(changed)historyZonePumpTransition(id,running);
}

// Palauttaa true heti ensimmäisestä päälle komennetusta pumpusta, muuten false.
// Käytetään yksittäisen pumpun pysäytyksessä yhteisen kastelutilan päättämiseen.
bool anyPumpRunning() {
  for (int i = 0; i < NUM_PUMPS; i++) {
    if (pumpRunning[i])
      return true;
  }
  return false;
}

// Tutkii käyttölupia (ei käyntitilaa); estää kastelujakson ilman sallittuja pumppuja.
bool anyPumpEnabled() {
  for (int i = 0; i < NUM_PUMPS; i++) {
    if (pumpEnabled[i])
      return true;
  }
  return false;
}

// Asettaa jokaisen pumpun lähdön käyttölupansa mukaiseksi: vain enabled käynnistyy.
// Ei aloita turva-ajastinta eikä vaihda tilaa; aloitusfunktiot tekevät nämä.
void pumpsOn() {
  for (int i = 0; i < NUM_PUMPS; i++) {
    setPumpOutput(i, pumpEnabled[i]);
  }

  Serial.println("[PUMPS] ON");
}

// Sammuttaa kaikki lähdöt myös käyttölupien ulkopuolelta. Kutsutaan jokaisen
// koko kastelun lopetuksessa; ei itse päätä, tuleeko IDLE vai COOLDOWN.
void pumpsOff() {
  for (int i = 0; i < NUM_PUMPS; i++) {
    setPumpOutput(i, false);
  }

  Serial.println("[PUMPS] OFF");
}

// ======================================================
// WATER CONTROL
// ======================================================

#include "zone_control_runtime.h"

// updateSystem kutsuu, kun kuivuus on vahvistettu. Jos pumppuja sallitaan,
// käynnistää ne, aloittaa yhteisen turva-ajastimen ja vaihtaa WATERING-tilaan.
// Ei parametreja/paluuarvoa; ilman sallittuja pumppuja palaa IDLE-tilaan.
void startWatering() {
  if (zoneModeSelected()) return;
  if(historyFormat || historyClear){state=IDLE;return;}
  if (tankBlocksAutomatic()) { state = IDLE; return; }
  if (configLoadFailed) {
    Serial.println("Error: config load failed; watering blocked. Use factory + confirm or restart to retry loading.");
    return;
  }
  if (!anyPumpEnabled()) {
    Serial.println("[SYSTEM] No pumps enabled; watering skipped");
    state = IDLE;
    return;
  }
  pumpsOn();
  pumpStartTime = millis();
  state = WATERING;
}

// Automaattikastelun lopetus tavoitteen, aikarajan tai mittausvirheen vuoksi.
// Sammuttaa kaikki pumput ja aloittaa COOLDOWN-jälkitauon nykyhetkestä.
void stopWatering() {
  if (zoneModeSelected()) suspendZoneAutomatic();
  invalidateWebPumpTickets();
  bool wasRunning = anyPumpRunning();
  pumpsOff();
  if (wasRunning) recordIrrigationStop("command");
  cooldownStartTime = millis();
  state = COOLDOWN;
}

void enforceTankLevel() {
  if (!tankBlocksAutomatic()) return;
  if (state == WATERING) {
    stopWatering();
    recordIrrigationStop("tank_low");
  }
  if (state == CHECK) state = IDLE;
  dryReadingCounter = 0;
}

// Serial-komento on: käynnistää kaikki sallitut pumput ja siirtyy MANUAL-tilaan.
// Nollaa kuivuuslaskurin. Kesken jo käynnissä olevan jakson ajastinta EI uusita,
// jotta toistuva on ei kiertäisi maxPumpTime-turvarajaa. Muuten aloittaa ajastimen.
// MANUAL ei lopu tavoitekosteuteen, mutta yhteinen aikaraja pysyy voimassa.
void startManualWatering() {
  if (configLoadFailed) {
    Serial.println("Error: config load failed; watering blocked. Use factory + confirm or restart to retry loading.");
    return;
  }
  if (!anyPumpEnabled()) {
    Serial.println("Error: no pumps enabled");
    return;
  }
  if (zoneModeSelected()) suspendZoneAutomatic();
  // Sama turva-aika jatkuu myös siirryttäessä automatiikasta käsiohjaukseen.
  if (state != WATERING && state != MANUAL)
    pumpStartTime = millis();
  pumpsOn();
  dryReadingCounter = 0;
  state = MANUAL;
}

// off-komento ja käsijakson aikaraja: kaikki pumput pois ja IDLE, ilman jälkitaukoa.
// Tätä käyttää myös yleinen off automaattitilasta. LastCheckTime ei päivity,
// joten automaattinen tarkistus voi olla heti ajankohtainen; tämä on nykyinen toiminta.
void stopManualWatering() {
  if (zoneModeSelected()) suspendZoneAutomatic();
  invalidateWebPumpTickets();
  bool wasRunning = anyPumpRunning();
  pumpsOff();
  if (wasRunning) recordIrrigationStop("command");
  state = IDLE;
}

// on <id>, tunnus 0..3: vain sallittu pumppu voidaan käynnistää.
// MANUAL-tilassa lisää pumpun muiden rinnalle; WATERING-tilasta otettaessa
// sammuttaa ensin muut ja valitsee tämän ainoaksi. Kaikki jakson pumput jakavat
// pumpStartTime-ajastimen, joten myöhemmin lisätty pumppu saa vain jäljellä olevan ajan.
void startManualPump(int id) {
  if (configLoadFailed) {
    Serial.println("Error: config load failed; watering blocked. Use factory + confirm or restart to retry loading.");
    return;
  }
  if (!pumpEnabled[id]) {
    Serial.println("Error: pump is disabled; enable it with set pump<id> 1");
    return;
  }

  if (zoneModeSelected()) suspendZoneAutomatic();
  // Automaattijakson haltuunotto ei pidennä sen sallittua kokonaiskäyntiaikaa.
  if (state == WATERING)
    pumpsOff();
  else if (state != MANUAL)
    pumpStartTime = millis();

  setPumpOutput(id, true);
  dryReadingCounter = 0;
  state = MANUAL;
  Serial.print("[MANUAL] Pump ");
  Serial.print(id);
  Serial.println(" ON");
}

// off <id> ja pumpun käyttölupien poisto sammuttavat kyseisen lähdön heti.
// Jos muita pumppuja käy, tila jatkuu; viimeisen loputtua automatiikka menee
// jälkitauolle ja käsikäyttö IDLE-tilaan. Nimestä huolimatta toimii myös WATERINGissa.
void stopManualPump(int id) {
  if (zoneModeSelected() && state != MANUAL) stopZonePump(id);
  invalidateWebPumpTickets();
  bool wasRunning = anyPumpRunning();
  setPumpOutput(id, false);
  Serial.print("[PUMPS] Pump ");
  Serial.print(id);
  Serial.println(" OFF");

  if (!anyPumpRunning()) {
    if (state == WATERING)
      stopWatering();
    else if (state == MANUAL)
      stopManualWatering();
    if (wasRunning) recordIrrigationStop("command");
  }
}

// Serialin ja tulevan webin yhteinen kaikkien pumppujen kasiohjausrajapinta.
// running=true kaynnistaa sallitut pumput, false pysayttaa kaikki.
// Tyhja String tarkoittaa onnistumista, muu teksti hylkayssyyta. Virhe ei
// muuta tilaa tai ajastinta. Pysaytys on sallittu myos latausvirheen aikana.
// Kutsutaan vain ohjaustehtavasta: tama ei ole rinnakkaisuutta suojaava lukko.
String controlAllPumps(bool running) {
  if(running && (historyFormat || historyClear)) return "Error: history maintenance pending";
  if (running) {
    if (configLoadFailed)
      return "Error: config load failed; watering blocked. Use factory + confirm or restart to retry loading.";
    if (!anyPumpEnabled())
      return "Error: no pumps enabled";
    startManualWatering();
  } else {
    stopManualWatering();
  }
  return "";
}

// Yksittaisen pumpun rajapinta. Tarkistaa id:n ENNEN taulukoiden indeksointia;
// webin tulee antaa jo kokonaisluvuksi validoitu tunnus (ei toInt-oletusnollaa).
// running=true noudattaa kayttolupaa ja yhteista turva-ajastinta kuten Serial on.
// running=false sallitaan myos disabled-pumpulle ja latausvirheen aikana.
// Onnistuminen kuvaa annettua GPIO-ohjausta, ei fyysista pumppupalautetta.
String controlPump(int id, bool running) {
  if(running && (historyFormat || historyClear)) return "Error: history maintenance pending";
  if (id < 0 || id >= NUM_PUMPS)
    return "Error: pump id must be 0-3";
  if (running) {
    if (configLoadFailed)
      return "Error: config load failed; watering blocked. Use factory + confirm or restart to retry loading.";
    if (!pumpEnabled[id])
      return "Error: pump is disabled; enable it with set pump<id> 1";
    startManualPump(id);
  } else {
    stopManualPump(id);
  }
  return "";
}

// Serial tulostaa rajapinnan virheen. Web kasittelee saman paluuarvon omassa
// vastauksessaan; itse validointi ei riipu tulostuskanavasta.
void reportPumpCommand(const String& error) {
  if (error.length())
    Serial.println(error);
}

// Yhteinen turva-ajan tarkistus updateSystemistä ja mittausnäytteiden väleistä.
// Etumerkitön millis()-erotus antaa kuluneen ajan myös laskurin kiertyessä.
// Rajalla >= lopettaa jakson tilan mukaisella lopetusfunktiolla.
// Tämä on yhteistyöhön perustuva ohjelmistoturva, ei riippumaton laitteistoraja:
// jos ohjelma jumittuu tai muu kutsu kestää pitkään, tarkistuskin viivästyy.
void checkPumpTime() {
  if (zoneModeSelected() && state != MANUAL) { checkZonePumpTime(); return; }
  if ((state == WATERING || state == MANUAL) && millis() - pumpStartTime >= maxPumpTime) {
    bool manual = state == MANUAL;
    if (state == WATERING)
      stopWatering();
    else
      stopManualWatering();
    recordIrrigationStop("max_time");
    Serial.println(manual ? "[SYSTEM] Manual max pump time reached" : "[SYSTEM] Max pump time reached");
  }
}

// ======================================================
// SYSTEM LOGIC
// ======================================================
#include "zone_commands_runtime.h"

/*
Tilakoneen yksi päivitys jokaisella loop-kierroksella. now-parametri on millis()-
aikaleima; funktio käyttää yhteisiä asetuksia, mittauksia, laskureita ja pumppuja.
Ei paluuarvoa, vaan vaikutus näkyy state-muuttujassa ja laitteiston ohjauksessa.

IDLE -> CHECK ensimmaisella kierroksella tai tarkistusvalin jalkeen.
CHECK vahvistaa kolme kuivaa kierrosta 1 s valein samalla syotolla; muuten IDLE.
WATERING -> COOLDOWN tavoitteen, turva-ajan tai mittausvirheen vuoksi.
COOLDOWN -> IDLE jälkitauon päättyessä. MANUAL poistuu komennolla tai aikarajalla.

if / else if suorittaa vain yhden tilahaaran tässä kutsussa: IDLE-haarassa
tehty vaihto CHECKiin ei vielä tee mittausta saman kutsun aikana. COOLDOWN
ei ole delay-odotus: komentoja käsitellään yhä ja käsikäyttö voi ohittaa tauon.
MANUALille ei tarvita kosteushaaraa; alun checkPumpTime hoitaa turvapysäytyksen.
*/
void updateSystem(unsigned long now) {
  if (zoneModeSelected()) { updateZoneSystem(now); return; }
  if (configLoadFailed) {
    if (anyPumpRunning()) {
      pumpsOff();
      recordIrrigationStop("config_error");
    }
    state = IDLE;
    dryReadingCounter = 0;
    hasAutomaticMoisture = false;
    return;
  }
  checkPumpTime();
  enforceTankLevel();
  if (tankBlocksAutomatic() && state == IDLE) return;
  if (zoneSharedHoldGate(now)) return;
  // Turvapysäytys saattoi juuri asettaa uuden cooldownStartTime-leiman.
  // Päivitetty now estää vanhemman leiman vähennyksestä syntyvän suuren unsigned-luvun.
  now = millis();
  if (state == IDLE) {
    if (!hasScheduledMeasurement || now - lastCheckTime >= checkInterval) {
      dryReadingCounter = 0;
      state = CHECK;
    }
  }

  else if (state == CHECK) {
    if (countEnabledSensors() == 0) {
      Serial.println("[SYSTEM] Error: no sensors enabled. Automatic watering disabled.");
      dryReadingCounter = 0;
      lastCheckTime = now;
      hasScheduledMeasurement = true;
      state = IDLE;
      return;
    }

    if (!sensorPowerReady())
      return;
    if (dryReadingCounter > 0 && now - lastMoistureSampleTime < SENSOR_MEASUREMENT_INTERVAL_MS)
      return;
    globalMoisture = readGlobalMoisture();
    lastMoistureSampleTime = millis();
    lastCheckTime = lastMoistureSampleTime;
    hasScheduledMeasurement = true;
    hasAutomaticMoisture = globalMoisture >= 0;
    lastAutomaticCheckFailed = !hasAutomaticMoisture;
    if (!hasAutomaticMoisture) {
      dryReadingCounter = 0;
      state = IDLE;
      return;
    }

    // Alle käynnistysrajan lisää vahvistusta; rajalla tai sen yli sarja katkeaa.
    if (globalMoisture < waterThreshold) {
      dryReadingCounter++;

      Serial.print("[SYSTEM] Dry reading ");
      Serial.print(dryReadingCounter);
      Serial.print("/");
      Serial.println(dryReadingsRequired);

      if (dryReadingCounter >= dryReadingsRequired) {
        dryReadingCounter = 0;
        startWatering();
      }
      // Muuten CHECK jatkuu samalla virrankytkennalla seuraavaan vahvistukseen.
    } else {
      dryReadingCounter = 0;
      state = IDLE;
    }
  }

  else if (state == WATERING) {
    if (countEnabledSensors() == 0) {
      stopWatering();
      recordIrrigationStop("no_sensors");
      Serial.println("[SYSTEM] Error: no sensors enabled. Stopping watering.");
      return;
    }

    if (!sensorPowerReady() || now - lastMoistureSampleTime < SENSOR_MEASUREMENT_INTERVAL_MS)
      return;
    globalMoisture = readGlobalMoisture();
    lastMoistureSampleTime = millis();
    hasAutomaticMoisture = globalMoisture >= 0;
    // Mittausfunktio voi jo pysäyttää pumpun virheeseen/aikarajaan. Älä sen
    // jälkeen käsittele tämän haaran vanhaa tilaa tai lopeta kastelua toistamiseen.
    if (state != WATERING)
      return;
    if (!hasAutomaticMoisture) {
      stopWatering();
      recordIrrigationStop("sensor_error");
      Serial.println("[SYSTEM] Invalid sensor reading; stopping watering");
      return;
    }

    if (globalMoisture >= targetMoisture) {
      stopWatering();
      recordIrrigationStop("target_reached");
      Serial.println("[SYSTEM] Target reached");
    }

    else
      checkPumpTime();
  }

  else if (state == COOLDOWN) {
    if (now - cooldownStartTime > cooldownTime) {
      Serial.println("[SYSTEM] Cooldown done");
      state = IDLE;
    }
  }

}

// ======================================================
// DEBUG OUTPUT
// ======================================================

// Tulostusten apufunktio: switch valitsee state-arvoa vastaavan case-haaran.
// Jokainen return päättää funktion; default kattaa odottamattomat arvot.
// Paluuarvo on pysyvän merkkijonon osoitin, kuten moistureModeName():ssa.
const char* stateName() {
  switch (state) {
    case IDLE: return "IDLE";
    case CHECK: return "CHECK";
    case WATERING: return "WATERING";
    case COOLDOWN: return "COOLDOWN";
    case MANUAL: return "MANUAL";
    default: return "UNKNOWN";
  }
}

// Käynnistyksen ja help-komennon komentoluettelo. Ei muuta asetuksia tai mittaa.
// Serial.print jatkaa samaa riviä, println päättää rivin; "\n" aloittaa uuden rivin.
void printHelp() {
  printNetworkHelp();
  Serial.println("\n=== COMMANDS ===");

  Serial.println("status");
  Serial.println("config");
  Serial.println("sensors");
  Serial.println("sensors cached (last readings and ages; no measurements)");
  Serial.println("sensors refresh (request one display measurement cycle)");
  Serial.println("alarm status / alarm ack / alarm test (1 s; requires set alarm 1)");
  Serial.println("GPIO7-GND switch mutes LED/buzzer and test; does not acknowledge alarms.");
  Serial.println("set alarm 0|1 (GPIO5 output only; software alarms remain visible)");
  Serial.println("set alarmrepeat <1-3600> (seconds; default 30, 100 ms pulse)");
  Serial.println("set quiet 0|1; set quietstart / quietend <0-1439> (Finnish local minutes from midnight)");

  Serial.println("\nMANUALs:");
  Serial.println("on / off (all enabled pumps / stop all)");
  Serial.println("on <id> / off <id> (id: 0-3)");
  Serial.println("  on <id> adds a pump in MANUAL; from WATERING it selects only that pump.");
  Serial.println("  All running pumps share maxpump; on commands do not restart the timer.");

  Serial.println("\nZONES:");
  if(!ZONE_CONTROL_IMPLEMENTED)Serial.println("Per-zone activation currently locked.");
  Serial.println("zones; zone mode shared|per_zone; zone on|off <id>");
  Serial.println("zone set <id> <key> <value> (saved automatically)");
  Serial.println("  keys: name, enabled, pump, sensor0, sensor1 (-1 = single sensor),");
  Serial.println("        calculation (0 average/1 driest/2 wettest/3 weighted), weight (0-100),");
  Serial.println("        threshold, target, cooldown (seconds), failure (0 block/1 healthy sensor)");
  Serial.println("zone confirm <request> / zone cancel (30 s; offers stop when required)");

  Serial.println("\nSET COMMANDS:");
  Serial.println("set th <0-100>");
  Serial.println("set target <0-100>");
  Serial.println("  target must be greater than th; change the other limit first if needed.");
  Serial.print("set check <sec>: 900-");
  Serial.println(MAX_INTERVAL_SECONDS);
  Serial.print("set maxpump <sec>: 1-");
  Serial.println(MAX_PUMP_SECONDS);
  Serial.print("set cooldown <sec>: 1-");
  Serial.println(MAX_INTERVAL_SECONDS);
  Serial.println("set mode 0|1|2");
  Serial.println("  0 = Average");
  Serial.println("  1 = Trimmed average (requires at least 3 enabled sensors)");
  Serial.println("  2 = Median (even count: average of the two middle values)");
  Serial.println("set pump<id> 1|0 (id: 0-3)");
  Serial.println("set sensor<id> 1|0 (id: 0-7)");
  Serial.print("set sensorwarn 0|1 (default: ");
  Serial.print(DEFAULT_SENSOR_WARNINGS_ENABLED ? 1 : 0);
  Serial.println("; warnings only, no watering changes)");
  Serial.print("set warntol <0-100> (percent of DRY/WET span; default: ");
  Serial.print(DEFAULT_SENSOR_WARNING_TOLERANCE);
  Serial.println(")");
  Serial.println("  Only calibrated sensors; 3 readings confirm warning and recovery.");
  Serial.println("  Pump disable takes effect immediately; enable applies on next start/on.");
  Serial.println("  Stop watering before increasing maxpump or resetting defaults.");
  Serial.println("\nCALIBRATION:");
  Serial.println("cal <id> <DRY> <WET> (id: 0-7, saved automatically)");
  Serial.print("  RAW range: 0-");
  Serial.print(MAX_CALIBRATION_RAW);
  Serial.print(", minimum DRY/WET difference: ");
  Serial.println(MIN_CALIBRATION_SPAN);
  Serial.println("  Stop watering before calibration; config shows current values.");
  Serial.println("  Sensors without saved calibration use defaults for automatic watering.");

  Serial.println("\nOTHER:");
  Serial.println("history save (queue buffered history to flash; not irrigation settings)");
  Serial.println("history set hours <6|8|12|24|48|96|168> (save interval in hours)");
  Serial.println("history set <raw|summary|events|pumps|errors> <1-3650> (retention days)");
  Serial.println("save");
  Serial.println("factory");
}

// Tulostaa varoitusten käyttölipun, toleranssin ja aktiiviset anturit.
// status ja config käyttävät samaa tulostusta; tämä ei tee uutta mittausta.
void printSensorWarningSettings() {
  Serial.print("Sensor warnings: ");
  Serial.println(sensorWarningsEnabled ? "ON" : "OFF");
  Serial.print("Warning tolerance: ");
  Serial.print(sensorWarningTolerance);
  Serial.println(" % of DRY/WET span");
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensorWarningActive[i]) {
      Serial.print("Active sensor warning: ");
      Serial.println(i);
    }
  }
}

// status: tämänhetkinen tila, viimeinen kelvollinen automaattikosteus ja
// pumpun/anturin ohjelmalliset liput. Ei lue ADC:tä; kosteus voi olla vanha.
// Laskentatavan nimi on nykyinen asetus, ei tallenne viime mittauksen asetuksista.
void printStatus() {
  printAlarmStatus();
  Serial.println("\n=== STATUS ===");

  Serial.print("State: ");
  Serial.println(stateName());

  Serial.print("Config load: ");
  Serial.println(configLoadFailed ? "FAILED - automatic and manual watering blocked" : "OK");
  Serial.print("Config save: ");
  Serial.println(configSaveFailed ? "FAILED - RAM settings remain active; retry with save" : "no pending save error");

  Serial.print("Last automatic moisture: ");
  if (hasAutomaticMoisture) {
    Serial.print(globalMoisture);
    Serial.println("%");
  } else {
    Serial.println("unavailable (no valid automatic reading)");
  }

  Serial.print("Threshold: ");
  Serial.println(waterThreshold);

  Serial.print("Target: ");
  Serial.println(targetMoisture);

  Serial.print("Moisture mode: ");
  Serial.println(moistureModeName());
  printSensorWarningSettings();

  Serial.println("\nPumps:");
  for (int i = 0; i < NUM_PUMPS; i++) {
    Serial.print("Pump ");
    Serial.print(i);
    Serial.print(": ");
    Serial.print(pumpEnabled[i] ? "ENABLED" : "DISABLED");
    Serial.print(" / output: ");
    Serial.println(pumpRunning[i] ? "ON" : "OFF");
  }

  Serial.println("\nSensors:");
  for (int i = 0; i < MAX_SENSORS; i++) {
    Serial.print("Sensor ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(sensorEnabled[i] ? "ENABLED" : "DISABLED");
  }
}

// Nayton yhteiskosteus lasketaan vain kelvollisista valimuistitiedoista.
// Ei ADC-kutsuja, ajastinten paivityksia tai kuivuusvahvistuksia. -1 = ei tulosta.
// Eri anturien tulokset voivat olla eri-ikaisia; nayton tulee nayttaa myos iat.
int cachedGlobalMoisture() {
  int values[MAX_SENSORS];
  int count = 0;
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (!sensorEnabled[i])
      continue;
    if (!sensorReadings[i].hasReading || !sensorReadings[i].lastAttemptValid)
      return -1;
    values[count++] = sensorReadings[i].percent;
  }
  if (count == 0)
    return -1;
  return calculateGlobalMoisture(values, count);
}

// sensors cached: nayttaa viimeisen mittaustilanteen ilman uusia mittauksia.
// Virheen jalkeen viimeinen onnistunut arvo merkitty STALE, ei uutena 0 %:na.
void printCachedSensors() {
  Serial.println("\n=== CACHED SENSOR READINGS (no new measurements) ===");
  for (int i = 0; i < MAX_SENSORS; i++) {
    Serial.print("Sensor ");
    Serial.print(i);
    Serial.print(": ");
    if (!sensorEnabled[i]) {
      Serial.println("OFF");
      continue;
    }
    if (!sensorReadings[i].hasAttempt) {
      Serial.println("unavailable (no measurement with current settings)");
      continue;
    }
    if (!sensorReadings[i].lastAttemptValid)
      Serial.print("ADC ERROR; ");
    if (!sensorReadings[i].hasReading) {
      Serial.println("no successful reading");
      continue;
    }
    Serial.print(sensorReadings[i].lastAttemptValid ? "raw=" : "STALE last good raw=");
    Serial.print(sensorReadings[i].raw);
    Serial.print(", moisture=");
    Serial.print(sensorReadings[i].percent);
    Serial.print(" %, age=");
    Serial.print((unsigned long)(millis() - sensorReadings[i].lastSuccessTime));
    Serial.println(" ms");
  }
  int moisture = cachedGlobalMoisture();
  Serial.print("Cached global moisture: ");
  if (moisture < 0)
    Serial.println("unavailable");
  else {
    Serial.print(moisture);
    Serial.print(" % (");
    Serial.print(moistureModeName());
    Serial.println("; check individual reading ages)");
  }
  Serial.println(sensorRefreshPending ? "Refresh pending" : "No refresh pending");
}

// sensors: tekee uudet tasoitetut mittaukset ja nayttaa RAW:n ja prosentin.
// Pois kaytosta olevia ei lueta. Virheessa jatkaa muiden tulostamista, mutta
// Serial-pyynto jonotetaan samaan mittauspolkuun Webin kanssa.
// Tulos tulostetaan myohemmin; sensors cached nayttaa vain valimuistin.
void printSensors() {
  sensorSerialReportPending = true;
  requestSensorRefresh();
  Serial.println("Sensor measurement queued; results follow after power settling (max one display cycle / 10 s).");
}

// config näyttää RAMissa käytössä olevat asetukset, kalibroinnit ja kanavakartan.
// Ei lue uusia mittauksia eikä takaa, että viime tallennus onnistui.
// Ajat jaetaan 1000:lla käyttäjälle sekunneiksi; tallennus käyttää millisekunteja.
void printConfig() {
  printAlarmStatus();
  Serial.println("\n=== CONFIG ===");
  printSensorWarningSettings();
  Serial.print("ADS1115 I2C SDA/SCL: ");
  Serial.print(I2C_SDA_PIN);
  Serial.print("/");
  Serial.println(I2C_SCL_PIN);
  Serial.println("ADS1115 gain: +/-4.096 V; rate: 250 SPS");

  Serial.print("waterThreshold : ");
  Serial.print(waterThreshold);
  Serial.println(" %");

  Serial.print("targetMoisture : ");
  Serial.print(targetMoisture);
  Serial.println(" %");

  Serial.print("checkInterval  : ");
  Serial.print(checkInterval / 1000);  //params saved in millis, convert to seconds
  Serial.println(" sec");

  Serial.print("maxPumpTime    : ");
  Serial.print(maxPumpTime / 1000);
  Serial.println(" sec");

  Serial.print("cooldownTime   : ");
  Serial.print(cooldownTime / 1000);
  Serial.println(" sec");

  Serial.print("moistureMode   : ");
  Serial.print(moistureMode);
  Serial.print(" (");
  Serial.print(moistureModeName());
  Serial.println(")");

  Serial.println("\nPUMPS");

  for (int i = 0; i < NUM_PUMPS; i++) {
    Serial.print("Pump ");
    Serial.print(i);
    Serial.print(" : ");

    Serial.println(
      pumpEnabled[i] ? "ENABLED" : "DISABLED");
  }

  Serial.println("\nSENSORS");

  for (int i = 0; i < MAX_SENSORS; i++) {
    Serial.print("Sensor ");
    Serial.print(i);
    Serial.print(" : ");

    Serial.print(sensorEnabled[i] ? "ENABLED" : "DISABLED");
    Serial.print(" / DRY=");
    Serial.print(sensorCalibration[i].dry);
    Serial.print(" / WET=");
    Serial.print(sensorCalibration[i].wet);
    Serial.print(sensorCalibrated[i] ? " / CALIBRATED" : " / DEFAULT CALIBRATION");
    Serial.print(" / ADC=0x");
    Serial.print(adcAddresses[i / 4], HEX);
    Serial.print(" / channel=");
    Serial.println(i % 4);
  }

  Serial.println();
}

// ======================================================
// SERIAL CLI (NEW)
// ======================================================

// Arduino String on muokattava merkkijono, joka käyttää dynaamista muistia.
// cmd kokoaa yhden rivin; size_t on merkkijonon pituuksiin sopiva etumerkitön tyyppi.
// Raja koskee 128 sisaltotavua, ei muistivarauksen tarkkaa kokoa.
// UTF-8-merkki voi vieda useita tavuja. Raja riittaa myos Wi-Fi-komentoon,
// jossa on 63 tavun salasana. Verkkokomennot sailyttavat alkuperaisen tekstin.
// DiscardLine estää liian pitkän komennon loppuosaa muuttumasta uudeksi komennoksi.
String cmd = "";
const size_t MAX_COMMAND_LENGTH = 128;
bool discardLine = false;

// loop kutsuu ensin: lukee kaikki sillä hetkellä saatavilla olevat merkit.
// Rivinvaihto '\n' lähettää koko rivin parseCommandille. '\r' ohitetaan,
// joten sarjamonitorissa tarvitaan LF tai CR+LF, ei pelkkä CR.
// Yli 128 tavun rivi hylataan kokonaan seuraavaan LF:aan asti; ei osittaista kaskya.
// Enintään 64 tavua ja yksi kokonainen komento kierroksessa.
// Keskeneräinen rivi säilyy; jatkuva syöte ei estä muun loopin etenemistä.
void handleSerial() {
  int budget = 64;
  while (budget-- > 0 && Serial.available()) {
    char c = Serial.read();

    if (c == '\r')
      continue;

    if (c == '\n') {
      if (!discardLine)
        parseCommand(cmd);
      cmd = "";
      discardLine = false;
      break;
    } else if (!discardLine) {
      if (cmd.length() < MAX_COMMAND_LENGTH) {
        cmd += c;
      } else {
        cmd = "";
        discardLine = true;
        Serial.println("Error: command too long");
      }
    }
  }
}

// Parsii on/off-komennon yhden numeromerkin pumpun tunnukseksi tai palauttaa -1.
// String annetaan arvona: trim muuttaa vain paikallista kopiota.
// Merkkien '0'..'9' koodit ovat peräkkäisiä: value[0]-'0' tuottaa numeron.
// Tämä parseri tukee yksinumeroisia tunnuksia, mikä riittää nykyiselle neljälle pumpulle.
int parseManualPumpId(String value) {
  value.trim();
  if (value.length() != 1 || value[0] < '0' || value[0] >= '0' + NUM_PUMPS) {
    Serial.println("Error: expected on/off <id>, id must be 0-3");
    return -1;
  }
  return value[0] - '0';
}

// Tekstiasetusten parseri: prefix sisaltaa yhden viimeisen erotinvalin,
// esim. "wifi set password ". Kaikki sen jalkeiset tavut kuuluvat arvoon,
// myos alku-/loppuvalilyonnit. Syotteessa ei saa olla rivinvaihtoa tai NUL-tavua.
// minBytes/maxBytes ovat asetuksen omat pituusrajat; String.length laskee tavut.
// Tyhja paluuarvo tarkoittaa onnistumista, muuten palautetaan virhe ilman
// salaisuuden tulostusta. value on viittaus kutsujan muuttujaan: sita muutetaan
// vain onnistumisessa. Funktio ei muuta asetuksia eika tallenna niita NVS:aan.
// Wi-Fi-komentojen kasittelija kutsuu tata rawCommandille, ei trimmatulle c:lle.
String parseTextCommandValue(const String& line, const String& prefix,
                             size_t minBytes, size_t maxBytes, String& value) {
  if (prefix.length() == 0 || prefix[prefix.length() - 1] != ' ' || minBytes > maxBytes)
    return "Error: invalid text parser limits or prefix";
  if (!line.startsWith(prefix))
    return "Error: text command prefix mismatch";
  if (line.length() > MAX_COMMAND_LENGTH)
    return "Error: command too long";
  // Tarkista vain sisaltotavut, ei Stringin loppuun kuuluvaa NUL-paatemerkkia.
  for (size_t i = 0; i < line.length(); i++) {
    if (line[i] == '\r' || line[i] == '\n' || line[i] == '\0')
      return "Error: invalid control byte in text command";
  }

  size_t valueBytes = line.length() - prefix.length();
  if (valueBytes < minBytes || valueBytes > maxBytes)
    return "Error: text value length out of range";
  value = line.substring(prefix.length());
  return "";
}

// Saa kokonaisen komentorivin muuttumattomana viittauksena. Nykyiset komennot
// kayttavat erillista kopiota c, jonka trim poistaa reunoilta tyhjemerkit.
// Alkuperainen rawCommand sailyy verkon tekstiasetuksia varten.
// Tunnistus on kirjainkokoriippuvaista ja else if valitsee yhden käsittelijän.
#include "zone_serial.h"

// Off-käskyt käsitellään ensin, jotta factory-vahvistuksen odotus ei estä pysäytystä.
// Factory-odotuksessa confirm tekee palautuksen; muu rivi peruuttaa sen eikä
// samalla suorita muuta komentoa (poikkeuksena yllä käsitellyt off-käskyt).
// Muut haarat delegoivat tulostuksen, ohjauksen, asetukset tai tallennuksen.
void parseCommand(const String& rawCommand) {
  String c = rawCommand;
  c.trim();
  if(c=="zones" || c.startsWith("zone ")) {
    factoryResetPending=wifiClearPending=false;
    handleZoneSerial(c);return;
  }
  cancelWebConfirmation();

  if (c == "off") {
    wifiClearPending = false;
    factoryResetPending = false;
    reportPumpCommand(controlAllPumps(false));
    return;
  }

  if (c.startsWith("off ")) {
    int id = parseManualPumpId(c.substring(4));
    if (id >= 0) {
      wifiClearPending = false;
      factoryResetPending = false;
      reportPumpCommand(controlPump(id, false));
    }
    return;
  }

  // Vain viimeksi pyydetty toiminto voi odottaa confirmia. Uusi clear/factory
  // korvaa vanhan pyynnon; off kasiteltiin jo ennen vahvistuksia.
  if (c == "wifi clear") {
    factoryResetPending = false;
    wifiClearPending = true;
    Serial.println("WARNING: home Wi-Fi credentials will be removed and connection lost.");
    Serial.println("Other settings remain unchanged. Type 'confirm' to continue.");
    return;
  }
  if (c == "factory") {
    factoryResetPending = false;
    wifiClearPending = false;
    if (state == WATERING || state == MANUAL) {
      Serial.println("Error: stop watering before resetting defaults");
      return;
    }
    Serial.println("WARNING: irrigation/network settings and calibrations reset, home Wi-Fi removed.");
    Serial.println("History and history settings remain unchanged.");
    Serial.println("AP and HTTP Auth credentials revert to defaults; connection/login will change.");
    Serial.println("Defaults will be saved to flash. Type 'confirm' to continue.");
    factoryResetPending = true;
    return;
  }
  if (wifiClearPending) {
    wifiClearPending = false;
    if (c == "confirm")
      clearNetworkCredentials();
    else
      Serial.println("Wi-Fi clear cancelled.");
    return;
  }

  if (factoryResetPending) {
    if (c == "confirm") {
      factoryReset();
    } else {
      Serial.println("Factory reset cancelled.");
    }

    factoryResetPending = false;
    return;
  }

  else if (historyCommand(c)) return;

  else if (c == "confirm") Serial.println("No action awaiting confirmation.");

  else if (c == "wifi status") printNetworkStatus();

  else if (c == "alarm status") printAlarmStatus();
  else if (c == "alarm ack") acknowledgeAlarms();
  else if (c == "alarm test") {
    if (!testAlarmOutput()) Serial.println(alarmMutedBySwitch
      ? "Error: physical alarm mute switch is active; test blocked"
      : !alarmOutputEnabled ? "Error: enable alarm output with set alarm 1 before testing"
      : "Error: alarm output is muted by quiet hours");
  }

  else if (c == "wifi connect") activateNetworkCredentials();

  else if (c == "ap on") requestManualAccessPoint(true);

  else if (c == "ap off") requestManualAccessPoint(false);

  else if (rawCommand.startsWith("wifi set ") || rawCommand.startsWith("ap set ") || rawCommand.startsWith("auth set ")) {
    // Kayta alkuperaista rivia: salasanojen ja SSID:n reunoja ei trimmata.
    int separator = rawCommand.indexOf(' ', rawCommand.indexOf("set ") + 4);
    if (separator < 0) {
      Serial.println("[NETWORK] Missing value separator; see help");
      return;
    }
    String key = rawCommand.substring(0, separator);
    String value;
    String error = parseTextCommandValue(rawCommand, key + " ", 0, 63, value);
    if (error.length()) Serial.println(error);
    else applyNetworkSetting(key, value);
  }

  else if (c == "help") printHelp();

  else if (c == "status") printStatus();

  else if (c == "config") printConfig();

  else if (c == "sensors") printSensors();

  else if (c == "sensors cached") printCachedSensors();

  else if (c == "sensors refresh") {
    requestSensorRefresh();
    Serial.println("Sensor refresh requested; use sensors cached to view results.");
  }

  else if (c == "on") reportPumpCommand(controlAllPumps(true));

  else if (c.startsWith("on ")) {
    int id = parseManualPumpId(c.substring(3));
    if (id >= 0)
      reportPumpCommand(controlPump(id, true));
  }

  else if (c.startsWith("set ")) {
    handleSetCommand(c);
  }

  else if (c.startsWith("cal ")) {
    handleCalibrationCommand(c.substring(4));
  }

  else if (c == "save") {
    saveConfig();
  }

  else {
    Serial.println("Unknown command / Syntax error");
  }
}

// ======================================================
// SET COMMAND HANDLER
// ======================================================

/*
cal-komennon argumentit ovat "id DRY WET" ilman alkuosan cal-sanaa.
Tarkistaa kolme kokonaislukua, tunnuksen ja kalibrointivälin ennen muutoksia.
Kastelun aikana kalibrointi hylätään. Muuten pari ja calibrated-lippu muuttuvat,
varoitus/kuivuusvahvistus nollataan, vanha automaattimittaus merkitään vanhentuneeksi
ja asetukset tallennetaan. Ei paluuarvoa; virhe päättää käsittelyn returnilla.

c_str() antaa Stringin sisäisen tekstin osoittimen. const char* cursor lukee
tekstiä muuttamatta sitä; *cursor on kohdalla oleva merkki, cursor++ siirtyy seuraavaan.
strtol lukee 10-kantaisen kokonaisluvun ja &endPtr antaa osoittimen osoitinmuuttujaan,
jotta kirjasto voi kertoa ensimmäisen lukematta jääneen merkin. Tämä & on
osoitteenotto, eri käyttö kuin parametrin int&-viittaus. '\0' on tekstin loppumerkki.
errno = 0 tyhjentää vanhan virheen, ERANGE kertoo liian suuresta/pienestä luvusta.
isspace tunnistaa tyhjemerkin; unsigned char -muunnos antaa sille kelvollisen arvon.
Osoittimet ovat voimassa arguments-Stringin elinajan, kun tekstiä ei muuteta.
*/
void handleCalibrationCommand(String arguments) {
  const char* cursor = arguments.c_str();
  // Indeksit: 0 = anturitunnus, 1 = DRY, 2 = WET. Käytetään vasta kun kaikki
  // alkiot on luettu; long vastaa strtol-paluuarvon tyyppiä ennen rajatarkistuksia.
  long values[3];
  for (int i = 0; i < 3; i++) {
    char* endPtr;
    errno = 0;
    values[i] = strtol(cursor, &endPtr, 10);
    if (endPtr == cursor || errno == ERANGE ||
        (*endPtr != '\0' && !isspace((unsigned char)*endPtr))) {
      Serial.println("Error: expected cal <id> <DRY> <WET> with integers");
      return;
    }
    cursor = endPtr;
    while (isspace((unsigned char)*cursor))
      cursor++;
  }
  if (*cursor != '\0') {
    Serial.println("Error: expected cal <id> <DRY> <WET>, id must be 0-7");
    return;
  }
  String error = applySensorCalibration(values[0], values[1], values[2]);
  if (error.length() > 0) {
    Serial.println(error);
    return;
  }
  Serial.print("[CALIBRATION] Updated sensor ");
  Serial.println(values[0]);
  saveConfig();
}

// Kalibroinnin yhteinen muutosfunktio, jota myös tuleva käyttöliittymä voi käyttää.
// Saa jo tulkitut tunnuksen ja RAW-vertailuarvot long-tyyppisinä, jotta niiden
// rajat tarkistetaan ennen taulukon käyttöä tai int-muunnosta. Palauttaa tyhjän
// Stringin onnistuessa, muuten virheen ilman tilamuutoksia. Ei tallenna/tulosta:
// kutsuja hoitaa vastauksen ja saveConfigin. Nollaukset ovat samat kuin aiemmin.
// Kuten applySetting, tätä kutsutaan sarjoitetusti samassa ohjaustehtävässä.
String applySensorCalibration(long sensorId, long dry, long wet) {
  if (sensorId < 0 || sensorId >= MAX_SENSORS)
    return "Error: expected cal <id> <DRY> <WET>, id must be 0-7";
  if (!isValidCalibration(dry, wet))
    return "Error: DRY/WET must be 0-" + String(MAX_CALIBRATION_RAW) +
           " and differ by at least " + String(MIN_CALIBRATION_SPAN);
  if (state == WATERING || state == MANUAL)
    return "Error: stop watering before calibration";

  int id = sensorId;
  sensorCalibration[id].dry = dry;
  sensorCalibration[id].wet = wet;
  sensorCalibrated[id] = true;
  invalidateSensorReading(id);
  resetSensorWarning(id);
  dryReadingCounter = 0;
  hasAutomaticMoisture = false;
  return "";
}

// set-komennon Serial-kerros tulkitsee tekstin avaimeksi ja kokonaisluvuksi.
// Asetusten yhteiset tarkistukset ja muutokset ovat applySetting-funktiossa.
// Onnistuminen tallentaa asetukset kuten aiemmin; virhe vain tulostetaan.
void handleSetCommand(String c) {
  c.remove(0, 4);
  c.trim();

  int spaceIndex = c.indexOf(' ');
  if (spaceIndex == -1) {
    Serial.println("Error: expected set <key> <integer>");
    return;
  }
  String key = c.substring(0, spaceIndex);
  String valueStr = c.substring(spaceIndex + 1);
  valueStr.trim();

  // strtol ja loppuosoitin varmistavat, että koko arvoteksti on kokonaisluku.
  char* endPtr;
  errno = 0;
  long value = strtol(valueStr.c_str(), &endPtr, 10);
  if (endPtr == valueStr.c_str() || *endPtr != '\0' || errno == ERANGE) {
    Serial.println("Error: value is not an integer");
    return;
  }

  String error = applySetting(key, value);
  if (error.length() > 0)
    Serial.println(error);
  else
    saveConfig();
}

// Käyttöliittymästä riippumaton asetusten muutos: key on sama avain kuin
// set-komennossa ja value on jo tulkittu kokonaisluku (ajat sekunteina).
// const String& välittää avaimen ilman kopiota eikä salli sen muuttamista.
// Palauttaa tyhjän Stringin onnistuessa tai virhetekstin hylkäyksessä.
// Ei lue Serialia, tulosta validointivirheitä tai tallenna NVS:ään: kutsuja
// näyttää virheen ja kutsuu saveConfigia hyväksytyn muutoksen jälkeen.
// Myös tuleva Web-kerros voi käyttää tätä ilman tekstikomennon rakentamista.
// Tämä ei tee globaaleista muuttujista säieturvallisia: tulevan Web-palvelimen
// eri tehtävästä tulevat muutokset pitää välittää ohjaustehtävälle, ei suorittaa
// rinnakkain loopin kanssa. Nykyinen Serial-käsittely tapahtuu samassa loopissa.
// Pumpun käyttölupa pois vaikuttaa heti ja ohjausfunktio voi tulostaa lokin.
// Todellinen th/mode/anturivalinnan muutos nollaa kuivuusvahvistuksen;
// sama arvo, hylätty käsky ja muut asetukset säilyttävät sen.
String applySetting(const String& key, long value) {
  bool resetDryConfirmation = false;

  if (key == "quiet" || key == "quietstart" || key == "quietend") {
    if (value < 0 || value > (key == "quiet" ? 1 : 1439)) return "Error: invalid quiet hours setting";
    if (key == "quiet") alarmQuietEnabled = value == 1;
    else if (key == "quietstart") alarmQuietStart = value;
    else alarmQuietEnd = value;
    updateAlarms();
    return "";
  }

  if (key == "tank" || key == "tankstop" || key == "tankalarm") {
    if (value != 0 && value != 1) return "Error: enabled flag must be 0 or 1";
    if (key == "tank") {
      tankEnabled = value == 1;
      if (!tankEnabled) tankMonitor.update(false, false, millis());
    }
    else if (key == "tankstop") tankStopAuto = value == 1;
    else tankAlarm = value == 1;
    enforceTankLevel();
    updateAlarms();
    return "";
  }

  if (key == "alarm" || key == "alarmrepeat") {
    if (key == "alarm") {
      if (value < 0 || value > 1) return "Error: alarm must be 0-1";
      alarmOutputEnabled = value == 1;
    } else {
      if (value < 1 || value > 3600) return "Error: alarmrepeat must be 1-3600 seconds";
      alarmRepeatSeconds = value;
    }
    updateAlarms();
    return "";
  }

  // Varoitusavain käsitellään ennen yleistä sensor-alkuista käyttölupaa.
  if (key == "sensorwarn" || key == "warntol") {
    long maximum = key == "sensorwarn" ? 1 : 100;
    if (value < 0 || value > maximum)
      return "Error: " + key + " must be 0-" + String(maximum);
    if (key == "sensorwarn")
      sensorWarningsEnabled = value == 1;
    else
      sensorWarningTolerance = value;
    resetSensorWarnings();
    return "";
  }

  if ((key == "th" || key == "target") && (value < 0 || value > 100))
    return "Error: moisture must be 0-100 percent";

  // Hylätään ristiriitainen pari ennen muutoksia. Tarvittaessa käyttäjä
  // muuttaa ensin toista rajaa; toista asetusta ei muuteta hiljaisesti.
  if ((key == "th" && value >= targetMoisture) ||
      (key == "target" && value <= waterThreshold))
    return "Error: target must be greater than threshold; settings unchanged";

  if (key == "check" || key == "maxpump" || key == "cooldown") {
    unsigned long limit = key == "maxpump" ? MAX_PUMP_SECONDS : MAX_INTERVAL_SECONDS;
    // Negatiivinen arvo hylätään ennen unsigned-muunnosta (|| oikosulkee).
    unsigned long minimum = key == "check" ? MIN_CHECK_SECONDS : 1UL;
    if (value < 0 || (unsigned long)value < minimum || (unsigned long)value > limit)
      return "Error: seconds must be " + String(minimum) + "-" + String(limit);
  }

  if ((key.startsWith("pump") || key.startsWith("sensor")) && value != 0 && value != 1)
    return "Error: enabled flag must be 0 or 1";

  // Käynnissä olevan jakson turvarajaa saa lyhentää mutta ei pidentää.
  if (key == "maxpump" && (state == WATERING || state == MANUAL) && (unsigned long)value * SEC > maxPumpTime)
    return "Error: stop watering before increasing maxpump";

  if (key == "th") {
    resetDryConfirmation = waterThreshold != value;
    waterThreshold = value;
  } else if (key == "target") {
    targetMoisture = value;
  } else if (key == "check") {
    checkInterval = value * SEC;
  } else if (key == "maxpump") {
    maxPumpTime = value * SEC;
  } else if (key == "cooldown") {
    if(!zoneModeSelected())zoneChanges.extendSharedCooldown(cooldownTime,value*SEC,millis());
    cooldownTime = value * SEC;
  } else if (key == "mode") {
    if (value != MOISTURE_AVERAGE && value != MOISTURE_TRIMMED_AVERAGE && value != MOISTURE_MEDIAN)
      return "Error: mode must be 0 (Average), 1 (Trimmed average) or 2 (Median)";
    if (value == MOISTURE_TRIMMED_AVERAGE && countEnabledSensors() < 3)
      return "Error: trimmed average requires at least 3 enabled sensors";
    resetDryConfirmation = moistureMode != value;
    moistureMode = value;
  } else if (key.startsWith("pump")) {
    if (key.length() != 5 || key[4] < '0' || key[4] >= '0' + NUM_PUMPS)
      return "Error: pump id must be 0-3";
    int id = key[4] - '0';
    pumpEnabled[id] = value == 1;
    if (!pumpEnabled[id]) {
      bool wasRunning = anyPumpRunning();
      stopManualPump(id);
      if (wasRunning && !anyPumpRunning()) recordIrrigationStop("pump_disabled");
    }
  } else if (key.startsWith("sensor")) {
    if (key.length() != 7 || key[6] < '0' || key[6] >= '0' + MAX_SENSORS)
      return "Error: sensor id must be 0-7";
    int id = key[6] - '0';
    bool enableSensor = value == 1;
    if (!enableSensor && sensorEnabled[id] && countEnabledSensors() <= 1)
      return "Error: at least 1 sensor must remain enabled";
    if (!zoneModeSelected() && !enableSensor && sensorEnabled[id] && moistureMode == MOISTURE_TRIMMED_AVERAGE && countEnabledSensors() <= 3)
      return "Error: trimmed average requires at least 3 enabled sensors";
    resetDryConfirmation = sensorEnabled[id] != enableSensor;
    if (resetDryConfirmation)
      invalidateSensorReading(id);
    sensorEnabled[id] = enableSensor;
    resetSensorWarning(id);
  } else {
    return "Error: unknown setting";
  }

  // Vain hyväksytty todellinen muutos tyhjentää aiemman vahvistuksen.
  if (resetDryConfirmation)
    dryReadingCounter = 0;
  return "";
}

// ======================================================

// FACTORY RESET
// ======================================================

// factory + confirm palauttaa tunnetut asetukset oletuksiin RAMissa ja tallentaa
// ne flashiin. Ei sallittu kastelun aikana. Myös omat kalibroinnit poistuvat käytöstä.
// Ei tyhjennä koko NVS-aluetta tai käynnistä laitetta uudelleen; muut ohjelmat ja
// mahdolliset vanhat käyttämättömät avaimet eivät kuulu tähän palautukseen.
// Tallennusvirheessä RAM-oletukset jäävät silti voimaan ja siitä tulostetaan tieto.
bool factoryReset() {
  if (state == WATERING || state == MANUAL) {
    Serial.println("Error: stop watering before resetting defaults");
    return false;
  }

  invalidateWebPumpTickets();

  waterThreshold = DEFAULT_WATER_THRESHOLD;
  targetMoisture = DEFAULT_TARGET_MOISTURE;

  checkInterval = DEFAULT_CHECK_INTERVAL;
  hasScheduledMeasurement = false;
  maxPumpTime = DEFAULT_MAX_PUMP_TIME;
  cooldownTime = DEFAULT_COOLDOWN_TIME;
  moistureMode = DEFAULT_MOISTURE_MODE;
  sensorWarningsEnabled = DEFAULT_SENSOR_WARNINGS_ENABLED;
  sensorWarningTolerance = DEFAULT_SENSOR_WARNING_TOLERANCE;
  alarmOutputEnabled = DEFAULT_ALARM_OUTPUT_ENABLED;
  alarmRepeatSeconds = DEFAULT_ALARM_REPEAT_SECONDS;
  alarmQuietEnabled = false;
  alarmQuietStart = DEFAULT_QUIET_START;
  alarmQuietEnd = DEFAULT_QUIET_END;
  tankEnabled = tankStopAuto = tankAlarm = false;
  alarmAcknowledged = 0;
  alarmTestRunning = false;
  updateAlarms();
  resetSensorWarnings();

  for (int i = 0; i < NUM_PUMPS; i++)
    pumpEnabled[i] = DEFAULT_PUMP_ENABLED;

  for (int i = 0; i < MAX_SENSORS; i++) {
    sensorEnabled[i] = (i < DEFAULT_ENABLED_SENSORS);
    sensorCalibration[i].dry = DEFAULT_DRY_VALUE;
    sensorCalibration[i].wet = DEFAULT_WET_VALUE;
    sensorCalibrated[i] = false;
    invalidateSensorReading(i);
  }
  dryReadingCounter = 0;
  hasAutomaticMoisture = false;

  // Vahvistettu palautus on kayttajan lupa kayttaa tunnettuja RAM-oletuksia.
  // Se purkaa latauslukituksen myos silloin, jos oletusten tallennus epaonnistuu.
  configLoadFailed = false;
  bool networkSaved = storeNetworkSettings(defaultNetworkSettings());
  networkConnectRequested = false;
  if (networkSaved)
    networkDisconnectRequested = true;
  resetZoneCommandState();
  bool zonesSaved = resetZoneConfiguration();
  bool irrigationSaved = saveConfig();
  if (!networkSaved || !irrigationSaved || !zonesSaved) {
    Serial.println("Irrigation defaults applied in RAM; one or more saves failed.");
    if (!networkSaved)
      Serial.println("Network settings remain unchanged; retry factory + confirm.");
    return false;
  }

  Serial.println("FACTORY RESET DONE");
  Serial.println("IRRIGATION AND NETWORK DEFAULTS RESTORED; HISTORY UNCHANGED");
  return true;
}

// ======================================================
// PERSISTENCE (Config save / load)
// ======================================================

/*
Tallentaa yhteiset asetukset Preferencesin kautta ESP32:n NVS-flashalueeseen.
Kutsutaan hyväksytyistä set/cal-komennoista, save-komennosta ja factoryResetistä.
RAM-muuttujat ovat syöte; palauttaa true vain, jos kaikki tarkistetut kirjoitukset
onnistuivat. Sähkökatkossa RAM katoaa, mutta NVS:n asetukset voidaan ladata uudelleen.

begin("cfg", false) avaa kirjoitettavan nimiavaruuden. Lyhyet merkkijonoavaimet
("th", "p0", "ac0" jne.) nimeävät arvot; putInt/putULong/putBool valitsevat tyypin.
Kirjoitus palauttaa tavumäärän, joten sizeof(int32_t)/sizeof(uint32_t) tarkistaa
32-bittisen arvon neljä tavua ja boolille odotetaan yhtä. sizeof on tyypin koko,
ei tallennettavan luvun arvo. saved &= yhdistää tulokset mutta suorittaa kaikki
kirjoitukset myös aiemman virheen jälkeen, toisin kuin oikosulkeva &&-ketju.
end() sulkee käsittelyn; se ei tee koko asetuskokonaisuudesta yhtä transaktiota.

HUOMIO: koko asetusten tallennus voi onnistua vain osittain. RAM pysyy ennallaan,
mutta uudelleenkäynnistyksessä voidaan saada vanhojen/uusien asetusten yhdistelmä.
Yksi anturin DRY/WET-pari tallennetaan kuitenkin yhtenä arvona, ei kahtena avaimena.
*/
// Tulostaa epaonnistuneen avaimen, mutta ei sen arvoa (myohemmin myos salasanat).
// Paluuarvo yhdistetaan saved-lippuun; kaikki kirjoitukset yritetaan edelleen.
bool checkConfigWrite(bool success, const char* key) {
  if (!success) {
    Serial.print("[CONFIG] Error: write/remove failed for key '");
    Serial.print(key);
    Serial.println("'");
  }
  return success;
}

// Yhteinen ilmoitus: tallennusvirhe ei kumoa RAM-asetuksia tai muuta lukitusta.
void reportConfigSaveFailure() {
  Serial.println("[CONFIG] Settings may not survive restart; retry with save.");
  Serial.println(configLoadFailed
    ? "[CONFIG] RAM settings remain active; watering remains blocked by config load error."
    : "[CONFIG] Automatic control continues with current RAM settings.");
}

bool saveConfig() {
  if (!prefs.begin("cfg", false)) {
    configSaveFailed = true;
    Serial.println("[CONFIG] Error: cannot open NVS namespace 'cfg' for saving; RAM settings not saved");
    reportConfigSaveFailure();
    return false;
  }
  bool saved = true;

  saved &= checkConfigWrite(prefs.putInt("th", waterThreshold) == sizeof(int32_t), "th (threshold)");
  saved &= checkConfigWrite(prefs.putInt("tg", targetMoisture) == sizeof(int32_t), "tg (target)");

  saved &= checkConfigWrite(prefs.putULong("chk", checkInterval) == sizeof(uint32_t), "chk (check interval)");
  saved &= checkConfigWrite(prefs.putULong("maxp", maxPumpTime) == sizeof(uint32_t), "maxp (pump time limit)");
  saved &= checkConfigWrite(prefs.putULong("cool", cooldownTime) == sizeof(uint32_t), "cool (cooldown)");
  saved &= checkConfigWrite(prefs.putInt("mode", moistureMode) == sizeof(int32_t), "mode");
  saved &= checkConfigWrite(prefs.putBool("swarn", sensorWarningsEnabled) == 1, "swarn (sensor warnings)");
  saved &= checkConfigWrite(prefs.putInt("wtol", sensorWarningTolerance) == sizeof(int32_t), "wtol (warning tolerance)");
  saved &= checkConfigWrite(prefs.putBool("alarm", alarmOutputEnabled) == 1, "alarm");
  saved &= checkConfigWrite(prefs.putInt("arep", alarmRepeatSeconds) == sizeof(int32_t), "arep (alarm repeat)");
  saved &= checkConfigWrite(prefs.putBool("quiet", alarmQuietEnabled) == 1, "quiet");
  saved &= checkConfigWrite(prefs.putInt("quietstart", alarmQuietStart) == sizeof(int32_t), "quietstart");
  saved &= checkConfigWrite(prefs.putInt("quietend", alarmQuietEnd) == sizeof(int32_t), "quietend");
  saved &= checkConfigWrite(prefs.putBool("tank", tankEnabled) == 1, "tank");
  saved &= checkConfigWrite(prefs.putBool("tankstop", tankStopAuto) == 1, "tankstop");
  saved &= checkConfigWrite(prefs.putBool("tankalarm", tankAlarm) == 1, "tankalarm");

  // String(i) muuttaa indeksin tekstiksi: "p" + String(2) -> "p2".
  // c_str()-osoitinta tarvitaan vain tämän putBool-kutsun ajan, ei myöhemmin.
  for (int i = 0; i < NUM_PUMPS; i++)
    saved &= checkConfigWrite(prefs.putBool(("p" + String(i)).c_str(), pumpEnabled[i]) == 1, ("p" + String(i)).c_str());

  for (int i = 0; i < MAX_SENSORS; i++) {
    saved &= checkConfigWrite(prefs.putBool(("s" + String(i)).c_str(), sensorEnabled[i]) == 1, ("s" + String(i)).c_str());
    // Pakataan kaksi 16-bittiseen osaan mahtuvaa arvoa yhteen uint32_t-lukuun.
    // << 16 siirtää DRY:n ylempään puoliskoon, bittikohtainen | liittää WET:n
    // alempaan. Muunnos unsigned-tyyppiin tehdään ennen bittisiirtoa.
    uint32_t calibration = ((uint32_t)sensorCalibration[i].dry << 16) |
                           (uint32_t)sensorCalibration[i].wet;
    String key = "ac" + String(i);
    if (sensorCalibrated[i])
      saved &= checkConfigWrite(prefs.putUInt(key.c_str(), calibration) == sizeof(uint32_t), key.c_str());
    // Oma kalibrointi puuttuu -> poistetaan mahdollinen vanha ac-avain.
    // Näin seuraava käynnistys erottaa oletusparin käyttäjän asettamasta parista.
    else if (prefs.isKey(key.c_str()))
      saved &= checkConfigWrite(prefs.remove(key.c_str()), key.c_str());
  }

  prefs.end();
  configSaveFailed = !saved;
  if (saved)
    Serial.println("CONFIG SAVED");
  else {
    Serial.println("[CONFIG] Error: config save incomplete (some keys may have been saved)");
    reportConfigSaveFailure();
  }
  return saved;
}

// setup() kutsuu kerran ennen ADC-alustusta. Avaa "cfg":n vain lukuun
// lukee asetukset RAM-muuttujiin ja tarkistaa sallitut rajat.
// CheckedConfigReader erottaa puuttuvan avaimen todellisesta lukuvirheestä.
// Varsinainen lukuvirhe lukitsee kastelun myös muiden avainten onnistuessa.
// Virheellinen asetus korvataan RAMissa oletuksella; tämä ei itsessään tallenna.
// Käyntitiloja ja ajastimia ei palauteta: laite aloittaa pumput sammutettuina.
// Puuttuva cfg-nimiavaruus tarkoittaa tallentamattomia oletuksia. Muut
// avaus- ja avainkohtaiset lukuvirheet lukitsevat kastelun.
void loadConfig() {
  deferredLegacyMoistureMode=-1;
  CheckedConfigReader reader;

  // Preferences palauttaa vain boolin. Suora NVS-lukuavaus antaa syykoodin
  // muuttamatta flashia tai luomatta puuttuvaa nimiavaruutta.
  nvs_handle_t handle;
  esp_err_t error = nvs_open("cfg", NVS_READONLY, &handle);
  if (error == ESP_OK)
    nvs_close(handle);
  if (error == ESP_ERR_NVS_NOT_FOUND) {
    configLoadFailed = false;
    Serial.println("[CONFIG] No saved config namespace; using startup defaults");
    return;
  }
  if (error != ESP_OK || !reader.begin("cfg", true)) {
    configLoadFailed = true;
    pumpsOff();
    state = IDLE;
    dryReadingCounter = 0;
    hasAutomaticMoisture = false;
    Serial.print("[CONFIG] Error: cannot open NVS namespace 'cfg' for loading: ");
    Serial.println(error == ESP_OK ? "Preferences begin failed" : esp_err_to_name(error));
    Serial.println("[CONFIG] Automatic and manual watering blocked. Serial remains available.");
    Serial.println("[CONFIG] Use factory + confirm to accept defaults, or restart to retry loading.");
    return;
  }
  configLoadFailed = false;

  waterThreshold = reader.getInt("th", DEFAULT_WATER_THRESHOLD);
  targetMoisture = reader.getInt("tg", DEFAULT_TARGET_MOISTURE);

  checkInterval = reader.getULong("chk", DEFAULT_CHECK_INTERVAL);
  maxPumpTime = reader.getULong("maxp", DEFAULT_MAX_PUMP_TIME);
  cooldownTime = reader.getULong("cool", DEFAULT_COOLDOWN_TIME);
  moistureMode = reader.getInt("mode", DEFAULT_MOISTURE_MODE);
  sensorWarningsEnabled = reader.getBool("swarn", DEFAULT_SENSOR_WARNINGS_ENABLED);
  sensorWarningTolerance = reader.getInt("wtol", DEFAULT_SENSOR_WARNING_TOLERANCE);
  alarmOutputEnabled = reader.getBool("alarm", DEFAULT_ALARM_OUTPUT_ENABLED);
  alarmRepeatSeconds = reader.getInt("arep", DEFAULT_ALARM_REPEAT_SECONDS);
  alarmQuietEnabled = reader.getBool("quiet", false);
  alarmQuietStart = reader.getInt("quietstart", DEFAULT_QUIET_START);
  alarmQuietEnd = reader.getInt("quietend", DEFAULT_QUIET_END);
  if (alarmQuietStart < 0 || alarmQuietStart > 1439) alarmQuietStart = DEFAULT_QUIET_START;
  if (alarmQuietEnd < 0 || alarmQuietEnd > 1439) alarmQuietEnd = DEFAULT_QUIET_END;
  tankEnabled = reader.getBool("tank", false);
  tankStopAuto = reader.getBool("tankstop", false);
  tankAlarm = reader.getBool("tankalarm", false);
  if (alarmRepeatSeconds < 1 || alarmRepeatSeconds > 3600)
    alarmRepeatSeconds = DEFAULT_ALARM_REPEAT_SECONDS;
  if (sensorWarningTolerance < 0 || sensorWarningTolerance > 100) {
    sensorWarningTolerance = DEFAULT_SENSOR_WARNING_TOLERANCE;
    Serial.print("[CONFIG] Invalid warning tolerance; using default ");
    Serial.print(DEFAULT_SENSOR_WARNING_TOLERANCE);
    Serial.println(" percent");
  }
  resetSensorWarnings();

  // Muisti voi sisältää aiemman ohjelmaversion tai muuten kelvottomia arvoja.
  // Siksi myös tallennetut asetukset tarkistetaan, ei vain uudet CLI-komennot.
  if (waterThreshold < 0 || waterThreshold > 100) {
    waterThreshold = DEFAULT_WATER_THRESHOLD;
    Serial.print("[CONFIG] Invalid threshold; using default ");
    Serial.print(DEFAULT_WATER_THRESHOLD);
    Serial.println(" percent");
  }
  if (targetMoisture < 0 || targetMoisture > 100) {
    targetMoisture = DEFAULT_TARGET_MOISTURE;
    Serial.print("[CONFIG] Invalid target; using default ");
    Serial.print(DEFAULT_TARGET_MOISTURE);
    Serial.println(" percent");
  }
  // Myös vanha/osittain tallennettu pari voi rikkoa hystereesin. Palautetaan
  // molemmat rajat tunnetuksi pariksi RAMissa; seuraava tallennus kirjoittaa ne NVS:ään.
  if (targetMoisture <= waterThreshold) {
    waterThreshold = DEFAULT_WATER_THRESHOLD;
    targetMoisture = DEFAULT_TARGET_MOISTURE;
    Serial.print("[CONFIG] Target must exceed threshold; using defaults ");
    Serial.print(DEFAULT_WATER_THRESHOLD);
    Serial.print("/");
    Serial.print(DEFAULT_TARGET_MOISTURE);
    Serial.println(" percent");
  }
  if (checkInterval < MIN_CHECK_SECONDS * SEC || checkInterval > MAX_INTERVAL_SECONDS * SEC) {
    checkInterval = DEFAULT_CHECK_INTERVAL;
    Serial.print("[CONFIG] Invalid check interval; using default ");
    Serial.print(DEFAULT_CHECK_INTERVAL / SEC);
    Serial.println(" seconds");
  }
  if (maxPumpTime < SEC || maxPumpTime > MAX_PUMP_SECONDS * SEC) {
    maxPumpTime = DEFAULT_MAX_PUMP_TIME;
    Serial.print("[CONFIG] Invalid max pump time; using default ");
    Serial.print(DEFAULT_MAX_PUMP_TIME / SEC);
    Serial.println(" seconds");
  }
  if (cooldownTime < SEC || cooldownTime > MAX_INTERVAL_SECONDS * SEC) {
    cooldownTime = DEFAULT_COOLDOWN_TIME;
    Serial.print("[CONFIG] Invalid cooldown; using default ");
    Serial.print(DEFAULT_COOLDOWN_TIME / SEC);
    Serial.println(" seconds");
  }

  if (moistureMode != MOISTURE_AVERAGE && moistureMode != MOISTURE_TRIMMED_AVERAGE && moistureMode != MOISTURE_MEDIAN)
    moistureMode = DEFAULT_MOISTURE_MODE;

  for (int i = 0; i < NUM_PUMPS; i++)
    pumpEnabled[i] = reader.getBool(("p" + String(i)).c_str(), DEFAULT_PUMP_ENABLED);

  for (int i = 0; i < MAX_SENSORS; i++) {
    sensorEnabled[i] = reader.getBool(("s" + String(i)).c_str(), i < DEFAULT_ENABLED_SENSORS);
    uint32_t defaults = ((uint32_t)DEFAULT_DRY_VALUE << 16) | DEFAULT_WET_VALUE;
    String key = "ac" + String(i);
    bool stored = reader.isKey(key.c_str());
    // Puuttuva ac-avain tarkoittaa oletusparia, ei omaa kalibrointia. Olemassa
    // olevan avaimen epäonnistunut luku palauttaa 0:n, joka hylätään paritarkistuksessa.
    uint32_t calibration = reader.getUInt(key.c_str(), stored ? 0 : defaults);
    // Pakkaamisen vastakohta: >> siirtää DRY:n alas ja & 0xFFFF peittää
    // ylemmät bitit pois WETistä. Tässä & on bittikohtainen JA, ei osoite/viittaus.
    int dry = calibration >> 16;
    int wet = calibration & 0xFFFF;
    if (isValidCalibration(dry, wet)) {
      sensorCalibration[i].dry = dry;
      sensorCalibration[i].wet = wet;
      sensorCalibrated[i] = stored;
    } else {
      sensorCalibration[i].dry = DEFAULT_DRY_VALUE;
      sensorCalibration[i].wet = DEFAULT_WET_VALUE;
      sensorCalibrated[i] = false;
      Serial.print("[CONFIG] Invalid calibration; using defaults for sensor ");
      Serial.println(i);
    }
  }

  if (moistureMode == MOISTURE_TRIMMED_AVERAGE && countEnabledSensors() < 3) {
    deferredLegacyMoistureMode=moistureMode;
    moistureMode = MOISTURE_AVERAGE; // Shared legacy repair; PerZone restores its dormant value after loading zones.
  }

  if (countEnabledSensors() == 0)
    Serial.println("[CONFIG] Warning: no sensors enabled. Automatic watering disabled.");

  configLoadFailed=reader.failed();
  reader.end();
  if(configLoadFailed) {
    pumpsOff();
    state=IDLE; dryReadingCounter=0; hasAutomaticMoisture=false;
    Serial.println("[CONFIG] Key read failed; watering blocked. Retry loading or use factory + confirm.");
  }
}

#include "web_api.h"

// setup kutsuu kerran: halytyslahto vapautetaan ennen open-drain-tilaa ja
// kytkin liitetaan Bounce2:een. attach lukee myos kaynnistysasennon heti,
// joten jo valmiiksi ON oleva katkaisija ei tarvitse erillista kaantamista.
// Myos mykistyksen kaynnistysasento luetaan ennen verkkoa/ADC:ta.
// Ei paluuarvoa; muuttaa GPIO-alustuksen, AP-vaatimuksen ja mykistystilan.
void setupHardwareControls() {
  pinMode(TANK_FLOAT_PIN, INPUT_PULLUP);
  digitalWrite(ALARM_OUTPUT_PIN, ALARM_OFF_LEVEL);
  // ESP32-core sallii open-drainin ja sisaisen ylosvedon yhdistamisen.
  pinMode(ALARM_OUTPUT_PIN, OUTPUT_OPEN_DRAIN | PULLUP);
  apSwitchDebouncer.attach(AP_SWITCH_PIN, INPUT_PULLUP);
  apSwitchDebouncer.interval(AP_SWITCH_DEBOUNCE_MS);
  setAccessPointSwitch(apSwitchDebouncer.read() == LOW);
  alarmMuteDebouncer.attach(ALARM_MUTE_SWITCH_PIN, INPUT_PULLUP);
  alarmMuteDebouncer.interval(ALARM_MUTE_DEBOUNCE_MS);
  alarmMutedBySwitch = alarmMuteDebouncer.read() == LOW;
  digitalWrite(AP_STATUS_LED_PIN, HIGH);
  pinMode(AP_STATUS_LED_PIN, OUTPUT_OPEN_DRAIN | PULLUP);
}

// Kutsutaan loopissa verkon paivityksen jalkeen. Ei muuta verkkotilaa:
// accessPointRunning kertoo AP:n onnistuneesta ohjelmallisesta kaynnistyksesta.
// Valo ei tarkoita internetyhteytta tai yhdistettya asiakaslaitetta.
void updateAccessPointStatusLed() {
  digitalWrite(AP_STATUS_LED_PIN, accessPointRunning ? LOW : HIGH);
}

// loop kutsuu kerran kierroksessa. update ei odota 50 ms vaan vertaa
// millis-aikoja; read antaa suodatetun tilan, ei pelkkaa muutosreunaa.
// Nain ON tarkoittaa jatkuvaa AP-vaatimusta, ei painikkeen tapaan vaihtoa.
// Verkkotilakone tekee radion muutokset myohemmin samassa ohjaustehtavassa.
void updateHardwareControls() {
  alarmMuteDebouncer.update();
  bool muted = alarmMuteDebouncer.read() == LOW;
  if (muted != alarmMutedBySwitch) {
    alarmMutedBySwitch = muted;
    // Vapauttaa lahdon heti suodatetun muutoksen jalkeen, ennen Serialia.
    // Poistuva mykistys aloittaa kuittaamattomalle vialle uuden pulssin.
    updateAlarmOutput(millis());
    Serial.println(muted ? "[ALARM] Physical output muted" : "[ALARM] Physical output mute released");
  }
  apSwitchDebouncer.update();
  bool on = apSwitchDebouncer.read() == LOW;
  if (on != accessPointSwitchOn) {
    setAccessPointSwitch(on);
    Serial.println(on ? "[NETWORK] AP switch ON" : "[NETWORK] AP switch OFF");
  }
}

// ======================================================
// SETUP
// ======================================================

// Arduino kutsuu kerran virrankytkennän tai resetin jälkeen. Globaalit
// oletusalustukset ovat jo tehty. Järjestys on tärkeä: sarjaportti ilmoituksille,
// pumppupinnit OUTPUTiksi ja pois, asetukset NVS:stä, sitten I²C/ADC ja help.
// 115200 on sarjaliikenteen baudinopeus; sarjamonitorin pitää käyttää samaa.
// OUTPUT tarkoittaa ohjattavaa lähtöä; LOW/HIGH ovat logiikkatasoja, eivät
// ESP32:sta saatavaa pumpun käyttöjännitettä. Ei paluuarvoa tai parametreja.
void setup() {
  Serial.begin(115200);

  for (int i = 0; i < NUM_PUMPS; i++) {
    // Esiasetetaan pois-taso ennen OUTPUT-tilaa, jotta ohjelman alustuksessa
    // ei ensin tarkoituksella anneta Active Low -releelle LOW-käynnistystasoa.
    // Resetin/bootin aikainen kelluva GPIO vaatii silti laitteistossa turvallisen
    // oletustason; ohjelma ei pysty ohjaamaan pinniä ennen käynnistymistään.
    digitalWrite(pumpPins[i], PUMP_OFF_LEVEL);
    pinMode(pumpPins[i], OUTPUT);
    setPumpOutput(i, false);
  }

  // OFF-taso ennen tilan vaihtoa; ulkoinen ylosveto tarvitaan myos resetissa.
  digitalWrite(SENSOR_POWER_CONTROL_PIN, HIGH);
  pinMode(SENSOR_POWER_CONTROL_PIN, OUTPUT_OPEN_DRAIN | PULLUP);
  setupHardwareControls();
  setenv("TZ", DEVICE_TIME_ZONE, 1);
  tzset();
  loadConfig();
  loadNetworkSettings();
  restoreFailed = !replayConfigRestore();
  if (restoreFailed) {
    configLoadFailed = true;
    alarmOutputEnabled = false;
    Serial.println("[RESTORE] Incomplete restore; watering blocked. Restart to retry or upload a valid backup.");
  }
  loadZoneConfiguration();
  setupAdc();
  setupHistory();

  Serial.println("VERSOVAHTI READY");
  printHelp();

  // Liitetään Arduino-ohjelman loop-tehtävä Task Watchdogin valvontaan.
  // Nykyisessä Arduino-ESP32 3.3.12 / ESP32-S3 -kokoonpanossa aikaraja
  // on 5 s ja laukeaminen johtaa resettiin. Arduino kuittaa watchdogin
  // automaattisesti loop-kierrosten välissä, joten loopin jumittuminen
  // (myös delay/odotus, joka kestää yli rajan) voi laukaista valvonnan.
  // CheckInterval ja cooldown eivät estä loopin etenemistä, joten niiden
  // pitkä kesto ei itsessään laukaise watchdogia. Alustus tehdään ensin loppuun.
  // Reset ei yksin takaa releiden pois-tilaa: rautatason varmistus on vielä avoin.
  enableLoopWDT();
}

// ======================================================
// LOOP
// ======================================================

// Arduino kutsuu uudelleen heti edellisen kutsun valmistuttua, ilman kiinteää
// kierrosaikaa. Ensin luetaan AP-kytkin ja käyttäjän komennot, sitten automatiikka ja
// turva-aika, jotta uusi asetus/ohjaus on mukana samassa päivityksessä.
// millis() antaa käynnistyksestä kuluneen ajan. Tilakone odottaa vertaamalla
// aikaleimoja, ei pitkillä delay-kutsuilla; ADC-lukeminen sisältää silti lyhyitä
// estäviä odotuksia. Myös Serial-tulostus ja NVS-kirjoitus voivat viedä aikaa.
// Koko kierroksen on valmistuttava watchdogin aikarajan sisällä. Watchdogia
// ei kuitata mittaussilmukoista erikseen, jotta niiden jumittuminen havaitaan.
void loop() {
  if (restorePending) {
    // No normal command or automatic check may start a pump before reboot.
    if (!webResponsePending()) ESP.restart();
    return;
  }
  if (restoreFailed) {
    updateHardwareControls();
    if (!webResponsePending()) updateNetwork(millis());
    updateAccessPointStatusLed();
    updateWebApi();
    return;
  }
  checkPumpTime();
  updateHardwareControls();
  updateTankMonitor();
  handleSerial();
  updateSystem(millis());
  processSensorRefresh();
  updateSensorPower();
  updateRoomSensor();
  updateHistory();
  if (!webResponsePending()) updateNetwork(millis());
  updateAccessPointStatusLed();
  updateWebApi();
  updateAlarms();
}
