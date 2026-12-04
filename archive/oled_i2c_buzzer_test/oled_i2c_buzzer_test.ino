/*
  OLED + PASSIVE BUZZER TEST - Arduino Nano
  OLED: A4 SDA, A5 SCL
  Passive buzzer: D4 to GND
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define BUZZ 4
#define OLED_W 128
#define OLED_H 64
Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);

void beepPassive(uint16_t freq, uint16_t durationMs) {
  unsigned long halfPeriod = 1000000UL / (freq * 2UL);
  unsigned long endTime = millis() + durationMs;
  while (millis() < endTime) {
    digitalWrite(BUZZ, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(BUZZ, LOW);
    delayMicroseconds(halfPeriod);
  }
}

void setup() {
  pinMode(BUZZ, OUTPUT);
  digitalWrite(BUZZ, LOW);
  Serial.begin(115200);
  Wire.begin();
  delay(200);

  Serial.println("I2C scan start");
  byte found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found I2C: 0x");
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      found = addr;
    }
  }

  bool ok = false;
  if (found == 0x3C || found == 0x3D) {
    ok = display.begin(SSD1306_SWITCHCAPVCC, found);
  } else {
    ok = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    if (!ok) ok = display.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  }

  if (ok) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);
    display.println("OLED OK");
    display.println("Passive buzzer test");
    display.display();
  } else {
    Serial.println("OLED init FAIL");
  }

  beepPassive(2000, 120); delay(100);
  beepPassive(2500, 120); delay(100);
  beepPassive(3000, 250);
}

void loop() {
  beepPassive(2400, 60);
  delay(1000);
}
