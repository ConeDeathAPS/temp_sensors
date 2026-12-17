#include <WiFi.h>
#include <esp_now.h>
#include "TemperaturePacket.h"

#include <Adafruit_MLX90614.h>
#include <Wire.h>


/* ESP-NOW transmitter code */

static constexpr uint8_t SDA_PIN = 0;
static constexpr uint8_t SCL_PIN = 1;
static constexpr uint8_t receiverMac[] = {0x7C, 0x4F, 0xAD, 0x79, 0xA2, 0xD8};

static constexpr uint8_t INSIDE_ADDRESS = 0x5B;
static constexpr uint8_t MIDDLE_ADDRESS = 0x5C;
static constexpr uint8_t OUTSIDE_ADDRESS = 0x5D;

static TemperaturePacket txData;
static uint32_t counter = 0;
static uint32_t lastReadMillis = 0;
constexpr uint8_t nodeId = 1;

static auto inside = Adafruit_MLX90614();
static auto middle = Adafruit_MLX90614();
static auto outside = Adafruit_MLX90614();

static void onSent(const wifi_tx_info_t *info, const esp_now_send_status_t status) {
  Serial.print("TX status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  delay(500);

  WiFiClass::mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_2dBm);

  Wire.begin(SDA_PIN, SCL_PIN);
  delay(500);
  Wire.setClock(50000);

  // scanI2CBus();

  if (!inside.begin(INSIDE_ADDRESS)) {
    Serial.println("Failed to initialize inside temperature sensor");
  }
  if (!middle.begin(MIDDLE_ADDRESS)) {
    Serial.println("Failed to initialize middle temperature sensor");
  }
  if (!outside.begin(OUTSIDE_ADDRESS)) {
    Serial.println("Failed to initialize outside temperature sensor");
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
    const auto insideTemp = static_cast<float>(inside.readObjectTempF());
    const auto middleTemp = static_cast<float>(middle.readObjectTempF());
    const auto outsideTemp = static_cast<float>(outside.readObjectTempF());

    txData.sequence = ++counter;
    txData.temperatures[0] = insideTemp;
    txData.temperatures[1] = middleTemp;
    txData.temperatures[2] = outsideTemp;
    txData.nodeId = nodeId;

    Serial.printf("Object Temperatures: inside=>%fF middle=%fF outside=>%fF\n", insideTemp, middleTemp, outsideTemp);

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

