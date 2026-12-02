#pragma once
// SHT41-AD1B: I2C 0x44, high-repeatability 0xFD, CRC-8/0x31.
// Shared Wire bus, accessed only from loop; no heater, relay or watering effects.
const uint8_t ROOM_SENSOR_ADDRESS = 0x44;
const unsigned long ROOM_INTERVAL_MS = 30000UL;
const unsigned long ROOM_STALE_MS = 90000UL;
bool roomHasReading = false;
bool roomLastAttemptValid = false;
bool roomPending = false;
bool roomAttempted = false;
unsigned long roomAttemptTime = 0;
unsigned long roomSuccessTime = 0;
float roomTemperature = 0;
float roomHumidity = 0;

bool roomCrcValid(uint8_t first, uint8_t second, uint8_t expected) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; i++) {
    crc ^= i == 0 ? first : second;
    for (int bit = 0; bit < 8; bit++)
      crc = ((crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1) & 0xFF;
  }
  return crc == expected;
}

bool roomReadingValid(unsigned long now) {
  return roomHasReading && roomLastAttemptValid && now - roomSuccessTime < ROOM_STALE_MS;
}

void updateRoomSensor() {
  unsigned long now = millis();
  if (!i2cReady) return;
  if (!roomPending) {
    if (roomAttempted && now - roomAttemptTime < ROOM_INTERVAL_MS) return;
    roomAttempted = true;
    roomAttemptTime = now;
    Wire.beginTransmission(ROOM_SENSOR_ADDRESS);
    Wire.write(0xFD);
    if (Wire.endTransmission() != 0) {
      roomLastAttemptValid = false;
      return;
    }
    roomPending = true;
    return;
  }
  if (now - roomAttemptTime < 10) return;
  roomPending = false;
  // Do not accept a conversion left pending for an excessive loop delay.
  if (now - roomAttemptTime > 1000 || Wire.requestFrom(ROOM_SENSOR_ADDRESS, (uint8_t)6) != 6) {
    roomLastAttemptValid = false;
    return;
  }
  uint8_t bytes[6];
  for (int i = 0; i < 6; i++) bytes[i] = Wire.read();
  if (!roomCrcValid(bytes[0], bytes[1], bytes[2]) || !roomCrcValid(bytes[3], bytes[4], bytes[5])) {
    roomLastAttemptValid = false;
    return;
  }
  roomTemperature = -45.0f + 175.0f * ((bytes[0] << 8) | bytes[1]) / 65535.0f;
  float humidity = -6.0f + 125.0f * ((bytes[3] << 8) | bytes[4]) / 65535.0f;
  roomHumidity = constrain(humidity, 0.0f, 100.0f);
  roomSuccessTime = millis();
  roomHasReading = true;
  roomLastAttemptValid = true;
}
