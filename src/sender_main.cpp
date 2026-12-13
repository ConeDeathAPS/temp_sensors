#include <WiFi.h>
#include <esp_now.h>
#include "TemperaturePacket.h"

#include <Adafruit_MLX90614.h>
#include <Wire.h>


/* ESP-NOW transmitter code */

static constexpr uint8_t SDA_PIN = 0;
static constexpr uint8_t SCL_PIN = 1;
static constexpr uint8_t receiverMac[] = {0x7C, 0x4F, 0xAD, 0x79, 0xA2, 0xD8};

static TemperaturePacket txData;
static uint32_t counter = 0;
static uint32_t lastReadMillis = 0;
constexpr uint8_t nodeId = 1;

static auto mlx = Adafruit_MLX90614();

static void onSent(const wifi_tx_info_t *info, const esp_now_send_status_t status) {
  Serial.print("TX status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

// static void scanI2CBus() {
//   uint8_t foundCount = 0;
//   Serial.println("Scanning I2C/SMBus addresses...");
//
//   for (uint8_t addr = 0x01; addr < 0x7F; addr++) {
//     Wire.beginTransmission(addr);
//     uint8_t err = Wire.endTransmission();
//
//     if (err == 0) {
//       Serial.printf("  Found device at 0x%02X\n", addr);
//       foundCount++;
//     } else if (err == 4) {
//       Serial.printf("  Bus error at 0x%02X\n", addr);
//     }
//   }
//
//   if (foundCount == 0) {
//     Serial.println("  No I2C devices responded.");
//   } else {
//     Serial.printf("Scan complete: %u device(s) found.\n", foundCount);
//   }
// }

void setup() {
  Serial.begin(115200);
  delay(500);

  WiFiClass::mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_2dBm);

  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);
  Wire.setClock(50000);

  // scanI2CBus();

  if (!mlx.begin(0x5A)) {
    Serial.println("Failed to initialize temperature sensor");
  }

  delay(500);

  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failed");
    return;
  }

  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMac, 6);
  peer.channel = 0;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("esp_now_add_peer failed");
  }
}

void loop() {
  if (const uint32_t now = millis(); now - lastReadMillis > 1000) {
    lastReadMillis = now;
    const auto objectTemp = static_cast<float>(mlx.readObjectTempF());
    const auto ambientTemp = static_cast<float>(mlx.readAmbientTempF());

    if (!mlx.begin(0x5A)) {
      Serial.println("Failed to initialize temperature sensor again");
    }

    txData.sequence = ++counter;
    txData.temperatures[0] = objectTemp;
    txData.temperatures[1] = 23.4;
    txData.temperatures[2] = 34.5;
    txData.nodeId = nodeId;

    Serial.print("Object Temperature: ");
    Serial.println(objectTemp);

    Serial.print("Ambient Temperature: ");
    Serial.println(ambientTemp);

    const esp_err_t err = esp_now_send(
      receiverMac,
      reinterpret_cast<uint8_t*>(&txData),
      sizeof(txData)
    );

    if (err != ESP_OK) {
      Serial.print("esp_now_send error: ");
      Serial.println(err);
    }
  }

}

