#include <WiFi.h>
#include <esp_now.h>

#include "TemperaturePacket.h"

/* ESP-NOW receiver code */
constexpr uint8_t LED_PIN = 8;

struct NodeSlot {
  TemperaturePacket packet = TemperaturePacket();
  uint32_t lastRxMs = 0;
  bool dirty = false;
};

static constexpr size_t NUMBER_OF_NODES = 4;
static uint32_t lastPollMillis = 0;

static NodeSlot SLOTS[NUMBER_OF_NODES] = {};
static portMUX_TYPE slotMux = portMUX_INITIALIZER_UNLOCKED;

static void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, const int len) {
  if (len == sizeof(TemperaturePacket)) {
    TemperaturePacket incomingPacket;
    memcpy(&incomingPacket, data, sizeof(TemperaturePacket));

    if (incomingPacket.nodeId == 0 || incomingPacket.nodeId > NUMBER_OF_NODES) return;
    const size_t slot_idx = incomingPacket.nodeId - 1;

    portENTER_CRITICAL(&slotMux);
    SLOTS[slot_idx].packet = incomingPacket;
    SLOTS[slot_idx].lastRxMs = millis();
    SLOTS[slot_idx].dirty = true;
    portEXIT_CRITICAL(&slotMux);
  }
}



void setup() {
  Serial.begin(115200);
  WiFiClass::mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failed");
    return;
  }

  esp_now_register_recv_cb(onRecv);
  Serial.print(WiFi.macAddress());
  Serial.println(" Listening for ESP-Now packets...");
}

void loop() {
  if (const uint32_t now = millis(); now - lastPollMillis >= 1000) {
    lastPollMillis = now;
    for (auto & i : SLOTS) {
      NodeSlot snapshot;
      bool hasNew = false;

      portENTER_CRITICAL(&slotMux);
      if (i.dirty) {
        snapshot = i;
        i.dirty = false;
        hasNew = true;
      }
      portEXIT_CRITICAL(&slotMux);

      if (hasNew) {
        Serial.printf("nodeId=%d seq=%lu val1=%.2f val2=%.2f val3=%.2f dirty=%d lastRx=%lu\n",
          snapshot.packet.nodeId,
          snapshot.packet.sequence,
          snapshot.packet.temperatures[0],
          snapshot.packet.temperatures[1],
          snapshot.packet.temperatures[2],
          snapshot.dirty,
          snapshot.lastRxMs
        );
      }
    }
  }
}