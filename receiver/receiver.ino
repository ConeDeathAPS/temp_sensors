#include <WiFi.h>
#include <esp_now.h>

/* ESP-NOW receiver code */
constexpr uint8_t LED_PIN = 8;
typedef struct __attribute__((packed)) Packet {
  uint32_t seq;
  float value;
  bool flag;
};

Packet rxData;
volatile bool newPacket = false;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == sizeof(Packet)) {
    memcpy(&rxData, data, sizeof(Packet));
    newPacket = true;
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failed");
    return;
  }

  esp_now_register_recv_cb(onRecv);
  Serial.print(WiFi.macAddress());
  Serial.println(" Listening for ESP-Now packets...");
}

void loop() {
  if (newPacket) {
    newPacket = false;
    Serial.printf("seq=%lu val=%.2f flag=%d\n",
      (unsigned long)rxData.seq,
      rxData.value,
      rxData.flag
    );
  }
}