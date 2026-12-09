#include <WiFi.h>
#include <esp_now.h>
#include "TemperaturePacket.h"

/* ESP-NOW transmitter code */

static uint8_t receiverMac[] = {0x7C, 0x4F, 0xAD, 0x79, 0xA2, 0xD8};

static TemperaturePacket txData;
static uint32_t counter = 0;

static void onSent(const wifi_tx_info_t *info, const esp_now_send_status_t status) {
  Serial.print("TX status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  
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
  txData.sequence = ++counter;
  txData.temperatures[0] = 12.3;
  txData.temperatures[1] = 23.4;
  txData.temperatures[2] = 34.5;
  txData.nodeId = 1;

  const esp_err_t err = esp_now_send(
    receiverMac, 
    reinterpret_cast<uint8_t*>(&txData), 
    sizeof(txData)
  );

  if (err != ESP_OK) {
    Serial.print("esp_now_send error: ");
    Serial.println(err);
  }
  delay(1000);

}