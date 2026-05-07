#include <Arduino.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT11

DHT sensorDHT(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  sensorDHT.begin();
  Serial.println("Memulai ESP32 dan DHT11");
}

void loop() {
  delay(2000);

  int c = sensorDHT.readTemperature();
  int h = sensorDHT.readHumidity();

  if (isnan(c) || isnan(h)){
    Serial.println("Gagal membaca nilai sensor DHT");
    return;
  }

  Serial.print("Suhu:  ");
  Serial.println(c);
  
  Serial.print("Kelembapan:  ");
  Serial.println(h);
}