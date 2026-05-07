#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ── WiFi (Wokwi pakai WiFi simulasi) ──────────────────
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ── HiveMQ ────────────────────────────────────────────
const char* MQTT_HOST = "cac45499cb394a0e91bb2910ed8c1b8b.s1.eu.hivemq.cloud";
const int   MQTT_PORT = 8883;
const char* MQTT_USER = "Kiritomc091";
const char* MQTT_PASS = "VsAzura1";
const char* MQTT_TOPIC = "parking/status";

// ── Pin Sensor Slot A01 ───────────────────────────────
#define TRIG1 5
#define ECHO1 18
#define LED1  2

// ── Pin Sensor Slot A02 ───────────────────────────────
#define TRIG2 19
#define ECHO2 21
#define LED2  4

// ── Threshold jarak (cm) — jika < ini = ada mobil ─────
#define THRESHOLD 15

WiFiClientSecure espClient;
PubSubClient client(espClient);

bool slotOccupied[2] = {false, false};
const char* slotName[2] = {"A01", "A02"};

// ── Ukur jarak HC-SR04 ────────────────────────────────
long getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  return duration * 0.034 / 2;
}

// ── Publish ke HiveMQ ─────────────────────────────────
void publishStatus(int slot, bool occupied) {
  StaticJsonDocument<128> doc;
  doc["slot"]   = slotName[slot];
  doc["status"] = occupied ? "PARKIR" : "KELUAR";
  doc["occupied"] = occupied;

  char payload[128];
  serializeJson(doc, payload);
  client.publish(MQTT_TOPIC, payload);

  Serial.printf("[MQTT] Slot %s → %s\n", slotName[slot], occupied ? "PARKIR" : "KELUAR");
}

// ── Koneksi MQTT ──────────────────────────────────────
void connectMQTT() {
  espClient.setInsecure(); // Untuk simulasi Wokwi
  client.setServer(MQTT_HOST, MQTT_PORT);

  Serial.print("Connecting to HiveMQ");
  while (!client.connected()) {
    String clientId = "ESP32-Parking-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println(" ✓ Connected!");
    } else {
      Serial.print(".");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG1, OUTPUT); pinMode(ECHO1, INPUT); pinMode(LED1, OUTPUT);
  pinMode(TRIG2, OUTPUT); pinMode(ECHO2, INPUT); pinMode(LED2, OUTPUT);

  // Koneksi WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println(" ✓ WiFi Connected!");

  connectMQTT();
}

void loop() {
  if (!client.connected()) connectMQTT();
  client.loop();

  int trigPins[2] = {TRIG1, TRIG2};
  int echoPins[2] = {ECHO1, ECHO2};
  int ledPins[2]  = {LED1,  LED2};

  for (int i = 0; i < 2; i++) {
    long dist = getDistance(trigPins[i], echoPins[i]);
    bool nowOccupied = (dist > 0 && dist < THRESHOLD);

    // Hanya publish kalau statusnya BERUBAH
    if (nowOccupied != slotOccupied[i]) {
      slotOccupied[i] = nowOccupied;
      digitalWrite(ledPins[i], nowOccupied ? HIGH : LOW);
      publishStatus(i, nowOccupied);
    }
  }

  delay(500);
}