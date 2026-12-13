#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define LED_G 25
#define LED_R 26
#define LED_B 32
#define BUZZER_PIN 27

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_SHT31 shtExterior = Adafruit_SHT31(&Wire);   // Pinii 21 (SDA), 22 (SCL)
Adafruit_SHT31 shtInterior = Adafruit_SHT31(&Wire1);  // Pinii 16 (SDA), 17 (SCL)

void seteazaAlarma(float tempInt) {
  digitalWrite(LED_R, LOW);
  digitalWrite(LED_G, LOW);
  digitalWrite(LED_B, LOW);

  if (tempInt <= 8.0) {
    digitalWrite(LED_G, HIGH); // Verde: lanț frigorific OK (2–8 °C)
    noTone(BUZZER_PIN);
  } else if (tempInt <= 15.0) {
    digitalWrite(LED_B, HIGH); // Albastru: atenție creștere temperatură
    noTone(BUZZER_PIN);
  } else {
    digitalWrite(LED_R, HIGH); // Roșu: alarmă depășire prag (> 15 °C)
    tone(BUZZER_PIN, 200, 50); // Bip scurt de 50 ms la fiecare citire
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
    Serial.println("Eroare: Ecranul OLED SSD1306 (0x3C) nu raspunde!");
    while (1) delay(100);
  }

  shtExterior.begin(0x44);
  shtInterior.begin(0x44);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("ColdChain IoT Ready");
  display.display();
  delay(1000);
}

void loop() {
  float tExt = shtExterior.readTemperature();
  float hExt = shtExterior.readHumidity();

  float tInt = shtInterior.readTemperature();
  float hInt = shtInterior.readHumidity();

  seteazaAlarma(tInt);

  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("COLD CHAIN MONITOR");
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
  if (tInt <= 8.0) display.print("STARE: OK (2-8C)");
  else if (tInt <= 15.0) display.print("STARE: ATENTIE");
  else display.print("STARE: ALARMA TEMP!");

  display.display();
  delay(2000);
}