// Press-On v2, step 1: pulse, skin temperature and squeeze on an ESP32, over USB.
// No libraries: both sensors are read straight over I2C. Wiring is in ../README.md.
// Open Tools > Serial Plotter at 115200. Not a medical device.
#include <Wire.h>
#include "pulse.h"

#if CONFIG_IDF_TARGET_ESP32S3
const int FLEX_PIN = 4;
#elif CONFIG_IDF_TARGET_ESP32C3
const int FLEX_PIN = 3;
#else
const int FLEX_PIN = 34;
#endif

const uint8_t PPG = 0x57;   // MAX30102 or MAX30101
const uint8_t TEMP = 0x48;  // TMP117
const uint32_t FINGER = 50000;  // infrared level that means "something is on the sensor"

PulseDetector pulse;
bool hasPpg = false, hasTemp = false;
float celsius = 0;
uint32_t lastTemp = 0;

bool writeReg(uint8_t dev, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(dev);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readRegs(uint8_t dev, uint8_t reg, uint8_t *out, uint8_t len) {
  Wire.beginTransmission(dev);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(dev, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) out[i] = Wire.read();
  return true;
}

bool startPpg() {
  uint8_t id = 0;
  if (!readRegs(PPG, 0xFF, &id, 1) || id != 0x15) return false;
  writeReg(PPG, 0x09, 0x40);  // reset
  delay(10);
  writeReg(PPG, 0x08, 0x10);  // FIFO: no averaging, overwrite when full
  writeReg(PPG, 0x0A, 0x27);  // 4096 nA range, 100 samples/s, 18 bit
  writeReg(PPG, 0x0C, 0x24);  // red LED, about 7 mA
  writeReg(PPG, 0x0D, 0x24);  // infrared LED, about 7 mA
  writeReg(PPG, 0x04, 0);     // empty the FIFO
  writeReg(PPG, 0x05, 0);
  writeReg(PPG, 0x06, 0);
  return writeReg(PPG, 0x09, 0x03);  // run with both LEDs
}

void readTemp() {
  uint8_t b[2];
  if (readRegs(TEMP, 0x00, b, 2)) celsius = (int16_t)((b[0] << 8) | b[1]) * 0.0078125f;
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  analogReadResolution(12);

  delay(500);
  hasPpg = startPpg();
  uint8_t id[2] = {0};
  hasTemp = readRegs(TEMP, 0x0F, id, 2) && (((id[0] << 8) | id[1]) & 0x0FFF) == 0x117;
  if (!hasPpg) Serial.println("# No heart rate sensor at 0x57, check wiring");
  if (!hasTemp) Serial.println("# No temperature sensor at 0x48, check wiring");
}

void loop() {
  if (hasTemp && millis() - lastTemp >= 1000) {
    lastTemp = millis();
    readTemp();
  }

  uint8_t wr = 0, rd = 0;
  int waiting = 0;
  if (hasPpg && readRegs(PPG, 0x04, &wr, 1) && readRegs(PPG, 0x06, &rd, 1)) waiting = (wr - rd) & 31;

  for (int i = 0; i < waiting; i++) {
    uint8_t b[6];  // 3 bytes red, then 3 bytes infrared
    if (!readRegs(PPG, 0x07, b, 6)) break;
    uint32_t ir = (((uint32_t)b[3] << 16) | ((uint32_t)b[4] << 8) | b[5]) & 0x3FFFF;
    if (ir < FINGER) pulse.reset();
    else pulse.add(ir);

    static uint8_t tick = 0;
    if (++tick >= 4) {  // print 25 times a second
      tick = 0;
      Serial.printf("pulse:%.0f,bpm:%d,temp:%.2f,squeeze:%d\n", pulse.wave, pulse.bpm, celsius, analogRead(FLEX_PIN));
    }
  }

  // Without the heart sensor, still show the other two.
  if (!hasPpg) {
    Serial.printf("temp:%.2f,squeeze:%d\n", celsius, analogRead(FLEX_PIN));
    delay(40);
  }
  delay(5);
}
