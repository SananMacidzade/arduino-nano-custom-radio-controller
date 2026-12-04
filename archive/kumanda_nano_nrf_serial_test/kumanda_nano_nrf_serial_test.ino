/*
  Arduino Nano NRF24 TX TEST
  Serial Monitor only
*/

#include <SPI.h>
#include <RF24.h>

#define NRF_CE   9
#define NRF_CSN  10

RF24 radio(NRF_CE, NRF_CSN);
const byte ADDRESS[6] = "DRN01";

struct __attribute__((packed)) TestPacket {
  uint32_t counter;
  uint32_t sentMs;
};

uint32_t counter = 0;
uint32_t okCount = 0;
uint32_t failCount = 0;

void setup() {
  Serial.begin(115200);
  delay(700);

  Serial.println();
  Serial.println("=== KUMANDA NRF24 TX TEST ===");

  if (!radio.begin()) {
    Serial.println("ERROR: radio.begin() failed");
    while (1) delay(1000);
  }

  Serial.print("Chip connected: ");
  Serial.println(radio.isChipConnected() ? "YES" : "NO");

  radio.setChannel(108);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MAX);
  radio.setAutoAck(true);
  radio.setCRCLength(RF24_CRC_16);
  radio.setRetries(3, 5);

  radio.openWritingPipe(ADDRESS);
  radio.stopListening();

  Serial.println("TX ready...");
}

void loop() {
  static uint32_t lastSend = 0;

  if (millis() - lastSend >= 100) {
    lastSend = millis();

    TestPacket p;
    p.counter = ++counter;
    p.sentMs = millis();

    bool ok = radio.write(&p, sizeof(p));

    if (ok) okCount++;
    else failCount++;

    uint32_t total = okCount + failCount;
    uint8_t successPercent = total ? (uint8_t)((okCount * 100UL) / total) : 0;

    Serial.print("TX #");
    Serial.print(counter);
    Serial.print("  ");
    Serial.print(ok ? "ACK OK" : "ACK FAIL");
    Serial.print("  OK=");
    Serial.print(okCount);
    Serial.print(" FAIL=");
    Serial.print(failCount);
    Serial.print(" LINK=");
    Serial.print(successPercent);
    Serial.println("%");
  }
}
