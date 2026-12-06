#include <WiFi.h>

// ESP32 C3 Super Mini on-board LED (works with inverted logic)
const int ledPin = 8; 

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  Serial.print("STA MAC: ");
  Serial.println(WiFi.macAddress());
  pinMode(ledPin, OUTPUT);
}

void loop() {
  digitalWrite(ledPin, HIGH); 
  Serial.println("LED OFF");
  delay(500);                     
  digitalWrite(ledPin, LOW); 
  Serial.println("LED ON");  
  delay(500);                     
}