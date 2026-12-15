//
// Created by Soren on 12/13/2026.
//
#include <Arduino.h>
#include <Wire.h>

/**
 * BEFORE FLASHING!!!!
 * SMbus does NOT utilize ARP. Therefore, you MUST NEVER EVER HAVE TWO DEVICES WITH THE SAME ADDRESS
 * ON THE SAME BUS. Otherwise, you may corrupt a device's firmware.
 *
 * Each node should have three devices, 0x00 is unicast and 0x5A is default, so every time you flash you will need to
 * MANUALLY set the NEW_ADDR variable to one of the following values.
 *
 * Inside: 0x5B
 * Middle: 0x5C
 * Outside: 0x5D
 *
 * At the beginning of every startup, the bus is scanned for devices. Once flashing is complete, comment out the flash
 * method call and reset the ESP32. Verify that the device is found at the new address.
 */

static constexpr uint8_t SDA_PIN = 0;
static constexpr uint8_t SCL_PIN = 1;

// DO NOT CHANGE THESE
static constexpr uint8_t EEPROM_CMD_BASE = 0x20; // access the EEPROM
static constexpr uint8_t EEPROM_ADDR_SMBUS = 0x0E; // From the datasheet, eeprom memory address of the smbus address

// Change this only if the sensor you're readdressing doesn't have the default assignment
static constexpr uint8_t CURRENT_ADDR = 0x5A;

// CHANGE THIS
static constexpr uint8_t NEW_ADDR = 0x5D;

// SMBus PEC: CRC-8 with polynomial x^8 + x^2 + x^1 + 1 (0x07), initial value 0x00
static uint8_t crc8Step(uint8_t crc, const uint8_t data) {
    crc ^= data;
    for (uint8_t bit = 0; bit < 8; bit++) {
        if (crc & 0x80) {
            crc = static_cast<uint8_t>((crc << 1) ^ 0x07);
        } else {
            crc = static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

static uint8_t computeWritePec(const uint8_t slaveAddr7, const uint8_t cmd, const uint16_t wordVal) {
    const auto lowByte = static_cast<uint8_t>(wordVal & 0xFF);
    const auto highByte = static_cast<uint8_t>((wordVal >> 8) & 0xFF);

    uint8_t pec = 0x00;
    pec = crc8Step(pec, static_cast<uint8_t>(slaveAddr7 << 1));
    pec = crc8Step(pec, cmd);
    pec = crc8Step(pec, lowByte);
    pec = crc8Step(pec, highByte);
    return pec;
}

static bool smbusWriteWord(const uint8_t slaveAddr7, const uint8_t cmd, const uint16_t wordVal) {
    const auto lowByte = static_cast<uint8_t>(wordVal & 0xFF);
    const auto highByte = static_cast<uint8_t>((wordVal >> 8) & 0xFF);
    const uint8_t pec = computeWritePec(slaveAddr7, cmd, wordVal);
    Wire.beginTransmission(slaveAddr7);
    Wire.write(cmd);
    Wire.write(lowByte);
    Wire.write(highByte);
    Wire.write(pec);

    if (const uint8_t err = Wire.endTransmission(true); err != 0) {
        Serial.printf("  SMBus write failed (endTransmission err=%u)\n", err);
        return false;
    }
    return true;
}

static bool smBusReadWord(const uint8_t slaveAddr7, const uint8_t cmd, uint16_t &outWord) {
    Wire.beginTransmission(slaveAddr7);
    Wire.write(cmd);

    if (const uint8_t err = Wire.endTransmission(false); err != 0) {
        Serial.printf("  SMBus read cmd failed (err=%u)\n", err);
        return false;
    }

    if(const uint8_t received = Wire.requestFrom(slaveAddr7, 3, true); received != 3) {
        Serial.printf("  SMBus read expected 3 bytes, got %u\n", received);
        return false;
    }

    const uint8_t lowByte = Wire.read();
    const uint8_t highByte = Wire.read();
    const uint8_t pecByte = Wire.read();
    (void)pecByte;

    outWord = static_cast<uint16_t>(lowByte) | (static_cast<uint16_t>(highByte) << 8);
    return true;
}

static bool programSmbusAddress(const uint8_t targetAddr, const uint8_t newAddr) {
    constexpr auto eepromCmd = static_cast<uint8_t>(EEPROM_CMD_BASE | (EEPROM_ADDR_SMBUS & 0x1F));
    uint16_t readVal = 0;

    Serial.printf("Programming MLX90614 at 0x%02X -> new address 0x%02X...\n", newAddr, targetAddr);

    // Step 1 & 2: Erase cell by writing 0x0000
    Serial.println("1. Erasing EEPROM 0x0E (writing 0x0000)...");
    if (!smbusWriteWord(targetAddr, eepromCmd, 0x0000)) return false;

    // Step 3: Wait at least 5ms (10ms recommended)
    delay(10);

    // Step 4: Read back and verify erase
    if (!smBusReadWord(targetAddr, eepromCmd, readVal)) return false;
    Serial.printf("  Readback after erase: 0x%04X\n", readVal);

    // Step 5: Write new address word (MSB is reserved/0 in standard usage; LSB holds address)
    const auto newWord = static_cast<uint16_t>(newAddr & 0x7F); // Make sure that the address is only 7 bits
    Serial.printf("2. Writing new address word 0x%04X to EEPROM 0x0E...", newWord);
    if (!smbusWriteWord(targetAddr, eepromCmd, newWord)) return false;

    // Step 6: Wait at least 5ms (10ms recommended)
    delay(10);

    // Step 7: Read back and verify new value
    if (!smBusReadWord(targetAddr, eepromCmd, readVal)) return false;
    Serial.printf("  Readback after write: 0x%04X\n", readVal);

    if ((readVal & 0x007F) != (newAddr & 0x7F)) {
        Serial.println("ERROR: Readback mismatch! Address was not updated.");
        return false;
    }

    Serial.println("  SUCCESS: EEPROM updated.");
    Serial.println("3. POWER OFF the sensor (remove VDD), then power back on for the new address to take effect");
    return true;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(50000);
    delay(250);

    if (CURRENT_ADDR == NEW_ADDR) {
        Serial.println("CURRENT_ADDR and NEW_ADDR are identical; nothing to change");
        return;
    }

    programSmbusAddress(CURRENT_ADDR, NEW_ADDR);
}

void loop() {
    delay(5000);
}