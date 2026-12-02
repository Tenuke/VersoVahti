#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "zone_settings.h"

// Explicit wire format, not sizeof(ZoneSettings). No legacy keys/history changes.
constexpr size_t ZONE_RECORD_SIZE = 200;
enum class ZoneLoadResult { Loaded, Missing, StorageError, Invalid, UnsupportedVersion };
inline uint32_t zoneCrc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
inline void zoneWrite32(uint8_t* p, uint32_t value) {
  for (int i = 0; i < 4; ++i) p[i] = uint8_t(value >> (8 * i));
}
inline uint32_t zoneRead32(const uint8_t* p) {
  uint32_t value = 0;
  for (int i = 0; i < 4; ++i) value |= uint32_t(p[i]) << (8 * i);
  return value;
}
inline bool validZoneUtf8(const char* text) {
  // Call only after bounded NUL validation by validZoneSettings.
  const uint8_t* p = reinterpret_cast<const uint8_t*>(text);
  while (*p) {
    uint32_t cp = *p++;
    if (cp < 0x80) continue;
    int extra;
    uint32_t minimum;
    if (cp >= 0xc2 && cp <= 0xdf) { extra = 1; minimum = 0x80; cp &= 0x1f; }
    else if (cp >= 0xe0 && cp <= 0xef) { extra = 2; minimum = 0x800; cp &= 0x0f; }
    else if (cp >= 0xf0 && cp <= 0xf4) { extra = 3; minimum = 0x10000; cp &= 7; }
    else return false;
    for (int i = 0; i < extra; ++i) {
      if ((*p & 0xc0) != 0x80) return false;
      cp = (cp << 6) | (*p++ & 0x3f);
    }
    if (cp < minimum || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) return false;
  }
  return true;
}
inline bool encodeZoneRecord(const ZoneSettings& settings, uint8_t* output, size_t capacity) {
  if (!output || capacity < ZONE_RECORD_SIZE || !validZoneSettings(settings)) return false;
  for (int i = 0; i < 4; ++i) if (!validZoneUtf8(settings.zones[i].name)) return false;
  uint8_t data[ZONE_RECORD_SIZE] = {};
  memcpy(data, "VHZC", 4);
  data[4] = 1; // Wire version, independent of legacy JSON version.
  data[5] = settings.mode == IrrigationMode::Shared ? 0 : 1;
  data[6] = 4; // Number of stored slots, including inactive drafts.
  for (int i = 0; i < 4; ++i) {
    const ZoneConfig& z = settings.zones[i];
    uint8_t* p = data + 8 + i * 47;
    memcpy(p, z.name, strlen(z.name)); // Remaining bytes are canonical zeros.
    p[33] = z.enabled ? 1 : 0;
    p[34] = uint8_t(z.pumpId);
    p[35] = uint8_t(z.sensorCount);
    p[36] = uint8_t(z.sensorIds[0]);
    p[37] = z.sensorCount == 1 ? 255 : uint8_t(z.sensorIds[1]);
    switch (z.moistureMode) {
      case ZoneMoistureMode::Average: p[38] = 0; break;
      case ZoneMoistureMode::Driest: p[38] = 1; break;
      case ZoneMoistureMode::Wettest: p[38] = 2; break;
      case ZoneMoistureMode::WeightedAverage: p[38] = 3; break;
    }
    p[39] = uint8_t(z.firstWeightPercent);
    p[40] = uint8_t(z.threshold);
    p[41] = uint8_t(z.target);
    zoneWrite32(p + 42, z.cooldownSeconds);
    p[46] = z.sensorFailure == ZoneSensorFailure::Block ? 0 : 1;
  }
  zoneWrite32(data + 196, zoneCrc32(data, 196));
  memcpy(output, data, sizeof(data));
  return true;
}
inline ZoneLoadResult decodeZoneRecord(const uint8_t* data, size_t size, ZoneSettings& output) {
  if (!data || size != ZONE_RECORD_SIZE || memcmp(data, "VHZC", 4) != 0)
    return ZoneLoadResult::Invalid;
  if (data[4] != 1) return ZoneLoadResult::UnsupportedVersion;
  if (zoneRead32(data + 196) != zoneCrc32(data, 196) || data[5] > 1 || data[6] != 4 || data[7])
    return ZoneLoadResult::Invalid;
  ZoneSettings candidate = {};
  candidate.mode = data[5] ? IrrigationMode::PerZone : IrrigationMode::Shared;
  for (int i = 0; i < 4; ++i) {
    const uint8_t* p = data + 8 + i * 47;
    ZoneConfig& z = candidate.zones[i];
    memcpy(z.name, p, 33);
    if (p[33] > 1 || p[38] > 3 || p[46] > 1) return ZoneLoadResult::Invalid;
    z.enabled = p[33] == 1;
    z.pumpId = p[34]; z.sensorCount = p[35];
    z.sensorIds[0] = p[36]; z.sensorIds[1] = p[37] == 255 ? -1 : p[37];
    const ZoneMoistureMode modes[] = {ZoneMoistureMode::Average, ZoneMoistureMode::Driest,
      ZoneMoistureMode::Wettest, ZoneMoistureMode::WeightedAverage};
    z.moistureMode = modes[p[38]];
    z.firstWeightPercent = p[39]; z.threshold = p[40]; z.target = p[41];
    z.cooldownSeconds = zoneRead32(p + 42);
    z.sensorFailure = p[46] ? ZoneSensorFailure::UseHealthySensor : ZoneSensorFailure::Block;
  }
  // Re-encode to validate every field, UTF-8 and canonical zero padding.
  uint8_t canonical[ZONE_RECORD_SIZE];
  if (!encodeZoneRecord(candidate, canonical, sizeof(canonical)) || memcmp(data, canonical, size))
    return ZoneLoadResult::Invalid;
  output = candidate;
  return ZoneLoadResult::Loaded;
}

// Adapter read returns Loaded/Missing/StorageError and never overruns capacity.
// A failure never modifies output. Missing is NOT converted to defaults here.
template <typename IO>
ZoneLoadResult loadZoneSettings(IO& io, ZoneSettings& output) {
  uint8_t data[ZONE_RECORD_SIZE]; size_t size = sizeof(data);
  ZoneLoadResult result = io.read(data, size);
  if (result != ZoneLoadResult::Loaded) return result;
  return decodeZoneRecord(data, size, output);
}
// Adapter replace must write the entire record and commit before success.
// False can mean the new record reached flash: do NOT assume rollback or retry
// with defaults. Caller must fail closed/reload before allowing irrigation.
template <typename IO>
bool saveZoneSettings(IO& io, const ZoneSettings& settings) {
  uint8_t expected[ZONE_RECORD_SIZE];
  if (!encodeZoneRecord(settings, expected, sizeof(expected))) return false;
  // Never overwrite an unreadable, corrupt or newer record with this firmware.
  ZoneSettings existing;
  ZoneLoadResult prior = loadZoneSettings(io, existing);
  if (prior != ZoneLoadResult::Loaded && prior != ZoneLoadResult::Missing) return false;
  if (!io.replace(expected, sizeof(expected))) return false;
  uint8_t actual[ZONE_RECORD_SIZE]; size_t size = sizeof(actual);
  return io.read(actual, size) == ZoneLoadResult::Loaded && size == sizeof(actual) &&
    memcmp(expected, actual, sizeof(actual)) == 0;
}
