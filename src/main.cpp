#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Adafruit_SHT31.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define LED_G 25
#define LED_R 26
#define LED_B 32
#define BUZZER_PIN 27

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_SHT31 shtExterior = Adafruit_SHT31(&Wire);   // Pins 21 (SDA), 22 (SCL)
Adafruit_SHT31 shtInterior = Adafruit_SHT31(&Wire1);  // Pins 16 (SDA), 17 (SCL)

unsigned long lastBeep = 0;

void updateAlarm(float tempInt) {
  digitalWrite(LED_R, LOW);
  digitalWrite(LED_G, LOW);
  digitalWrite(LED_B, LOW);

  if (tempInt <= 8.0) {
    digitalWrite(LED_G, HIGH);
    noTone(BUZZER_PIN);
  } else if (tempInt <= 15.0) {
    digitalWrite(LED_B, HIGH);
    noTone(BUZZER_PIN);
  } else {
    digitalWrite(LED_R, HIGH);
    if (millis() - lastBeep >= 10000) {
      tone(BUZZER_PIN, 2000, 35);
      lastBeep = millis();
    }
  }
}

void sendTelemetry(float tExt, float hExt, float tInt, float hInt) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");

    String jsonPayload = "{\"t_ext\":" + String(tExt, 2) +
                         ",\"h_ext\":" + String(hExt, 2) +
                         ",\"t_int\":" + String(tInt, 2) +
                         ",\"h_int\":" + String(hInt, 2) + "}";

    int httpResponseCode = http.POST(jsonPayload);
    if (httpResponseCode > 0) {
      Serial.print("Sent OK (HTTP ");
      Serial.print(httpResponseCode);
      Serial.println(")");
    } else {
      Serial.print("HTTP POST error: ");
      Serial.println(http.errorToString(httpResponseCode));
    }
    http.end();
  } else {
    Serial.println("WiFi offline - waiting for auto-reconnect...");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(21, 22);
  Wire1.begin(16, 17);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Error: SSD1306 OLED (0x3C) not responding!");
    while (1) delay(100);
  }

  shtExterior.begin(0x44);
  shtInterior.begin(0x44);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 25) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected! ESP32 IP: " + WiFi.localIP().toString());
    display.println("WiFi Connected!");
    display.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi offline - running locally");
    display.println("Offline Mode (Local)");
  }
  display.display();
  delay(1500);
}

void loop() {
  float tExt = shtExterior.readTemperature();
  float hExt = shtExterior.readHumidity();

  float tInt = shtInterior.readTemperature();
  float hInt = shtInterior.readHumidity();

  updateAlarm(tInt);

  if (!isnan(tExt) && !isnan(tInt)) {
    sendTelemetry(tExt, hExt, tInt, hInt);
  }

  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("COLD CHAIN ");
  display.println(WiFi.status() == WL_CONNECTED ? "[WiFi]" : "[OFF]");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("EXT: ");
  display.print(tExt, 1); display.print("C  ");
  display.print(hExt, 0); display.println("%");

  display.setCursor(0, 32);
  display.print("INT: ");
  display.print(tInt, 1); display.print("C  ");
  display.print(hInt, 0); display.println("%");

  display.setCursor(0, 50);
  if (tInt <= 8.0) display.print("STATUS: OK (2-8C)");
  else if (tInt <= 15.0) display.print("STATUS: WARNING");
  else display.print("STATUS: TEMP ALARM!");

  display.display();
  delay(2000);
}