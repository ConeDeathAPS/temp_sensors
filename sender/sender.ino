#include <WiFi.h>
#include <esp_now.h>

/* ESP-NOW transmitter code */

uint8_t receiverMac[] = {0x7C, 0x4F, 0xAD, 0x79, 0xA2, 0xD8};

typedef struct __attribute__((packed)) Packet {
  uint32_t seq;
  float value;
  bool flag;
};

Packet txData;
uint32_t counter = 0;

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("TX status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  
  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failes");
    return;
  }

  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMac, 6);
  peer.channel = 0;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("esp_now_add_peer failed");
    return;
  }
}

void loop() {
  txData.seq = ++counter;
  txData.value = 12.5f;
  txData.flag = (counter %2 == 0);

  esp_err_t err = esp_now_send(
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