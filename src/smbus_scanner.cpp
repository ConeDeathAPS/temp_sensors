
#include <Arduino.h>
#include <Wire.h>

//
// Created by Soren on 12/15/2026.
//

constexpr uint8_t SDA_PIN = 0; // Adjust to your ESP32-C3 SDA pin
constexpr uint8_t SCL_PIN = 1; // Adjust to your ESP32-C3 SCL pin

static void scanBus() {
    Serial.println("\nScanning SMBus/I2C (0x01..0x7F)...");
    int foundCount = 0;

    // Ignore unicast 0x00
    for (uint8_t addr = 0x01; addr <= 0x7F; ++addr) {
        Wire.beginTransmission(addr);

        if (const uint8_t err = Wire.endTransmission(true); err == 0) {
            Serial.printf("  Found device at 0x%02X\n", addr);
            ++foundCount;
        } else if (err == 4) {
            Serial.printf("  Unknown error at 0x%02X\n", addr);
        }
        delay(2);
    }

    if (foundCount == 0) {
        Serial.println("  No devices responded.");
    }
    Serial.println("Scan complete.\n");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // MLX90614 SMBus clock is 10 kHz to 100 kHz
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(10000);

    scanBus();
}

void loop() {
    delay(5000);
    scanBus();
}