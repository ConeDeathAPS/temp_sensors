//
// Created by Soren on 12/13/2026.
//
#include <WiFi.h>
#include <Adafruit_MLX90614.h>
#include <Wire.h>

static constexpr uint8_t SDA_PIN = 0;
static constexpr uint8_t SCL_PIN = 1;
static auto mlx = Adafruit_MLX90614();

static void scanI2CBus() {
  uint8_t foundCount = 0;
  Serial.println("Scanning I2C/SMBus addresses...");

  for (uint8_t addr = 0x01; addr < 0x7F; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
      Serial.printf("  Found device at 0x%02X\n", addr);
      foundCount++;
    } else if (err == 4) {
      Serial.printf("  Bus error at 0x%02X\n", addr);
    }
  }

  if (foundCount == 0) {
    Serial.println("  No I2C devices responded.");
  } else {
    Serial.printf("Scan complete: %u device(s) found.\n", foundCount);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);
  Wire.setClock(50000);

  scanI2CBus();
}

void loop() {

}