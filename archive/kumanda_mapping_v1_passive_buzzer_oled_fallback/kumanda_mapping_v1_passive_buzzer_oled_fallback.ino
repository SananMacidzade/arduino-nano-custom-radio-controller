/*
  DRONE KUMANDA - from scratch
  MCU: Arduino Nano
  Pins: project mapping only
  Libraries:
    RF24 by TMRh20
    Adafruit SSD1306
    Adafruit GFX
*/

#include <SPI.h>
#include <Wire.h>
#include <RF24.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_W 128
#define OLED_H 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);

static const uint8_t PIN_YAW      = A0;
static const uint8_t PIN_THROTTLE = A1;
static const uint8_t PIN_ROLL     = A2;
static const uint8_t PIN_PITCH    = A3;

static const uint8_t PIN_AUTOPILOT = A6;   // analog >512 ON
static const uint8_t PIN_SPORT     = A7;   // analog >512 ON
static const uint8_t PIN_STABILIZE = 7;    // INPUT_PULLUP, LOW=ON
static const uint8_t PIN_AUTOLAND  = 3;    // INPUT_PULLUP, LOW=ON

static const uint8_t PIN_BTN1 = 5;         // Menu / -
static const uint8_t PIN_BTN2 = 6;         // PID / +
static const uint8_t PIN_BUZZ = 4;

static const uint8_t NRF_CE  = 9;
static const uint8_t NRF_CSN = 10;

RF24 radio(NRF_CE, NRF_CSN);
const byte PIPE_ADDR[6] = "DRN01";

struct __attribute__((packed)) TxPacket {
  int16_t throttle;   // -500..+500
  int16_t yaw;        // -500..+500
  int16_t pitch;      // -500..+500
  int16_t roll;       // -500..+500
  uint8_t flags;      // bit0 armed, bit1 autopilot, bit2 sport, bit3 stabilize, bit4 autoland
  uint16_t pktCount;
  uint8_t checksum;
};

enum Page : uint8_t { PAGE_MAIN = 0, PAGE_TELEM = 1, PAGE_PID = 2 };
Page page = PAGE_MAIN;

bool armed = false;
uint16_t pktCounter = 0;
uint32_t lastSendMs = 0;
uint32_t lastOledMs = 0;
uint32_t lastRfStatMs = 0;

uint16_t sentCount = 0;
uint16_t okCount = 0;
int rfPercent = 0;
int rfDbmApprox = -100;

struct PIDSet { float p, i, d; };
PIDSet pid[3] = {
  {1.20, 0.040, 0.180}, // Roll
  {1.20, 0.040, 0.180}, // Pitch
  {2.00, 0.020, 0.100}  // Yaw
};
uint8_t pidAxis = 0;   // 0 roll, 1 pitch, 2 yaw
uint8_t pidParam = 0;  // 0 P, 1 I, 2 D

struct ButtonState {
  bool last;
  uint32_t downAt;
  bool longDone;
};
ButtonState b1{true, 0, false};
ButtonState b2{true, 0, false};

uint32_t armHoldStart = 0;
uint32_t disarmHoldStart = 0;

uint8_t xorChecksum(const TxPacket &p) {
  const uint8_t *b = (const uint8_t *)&p;
  uint8_t cs = 0;
  for (uint8_t i = 0; i < sizeof(TxPacket) - 1; i++) cs ^= b[i];
  return cs;
}

int16_t mapAxis(uint8_t pin, bool invert = false, int deadband = 18) {
  int raw = analogRead(pin);
  long v = map(raw, 0, 1023, -500, 500);
  if (invert) v = -v;
  if (abs(v) < deadband) v = 0;
  return constrain(v, -500, 500);
}

void buzzOn(uint16_t ms) {
  // Passive buzzer: DC HIGH only makes a click. It needs a square wave.
  const uint16_t freq = 2500;
  unsigned long halfPeriod = 1000000UL / (freq * 2UL);
  unsigned long endTime = millis() + ms;
  while (millis() < endTime) {
    digitalWrite(PIN_BUZZ, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(PIN_BUZZ, LOW);
    delayMicroseconds(halfPeriod);
  }
  digitalWrite(PIN_BUZZ, LOW);
}

void buzzBoot() {
  buzzOn(70); delay(80); buzzOn(70); delay(100); buzzOn(220);
}
void buzzArm() { buzzOn(180); delay(120); buzzOn(180); }
void buzzDisarm() { buzzOn(70); delay(80); buzzOn(70); delay(80); buzzOn(70); }
void buzzMenu() { buzzOn(60); delay(80); buzzOn(180); }
void buzzPid() { buzzOn(35); }
void buzzSwitchOn() { buzzOn(60); }
void buzzSwitchOff() { buzzOn(25); delay(35); buzzOn(25); }

bool handleButton(ButtonState &b, uint8_t pin, bool &shortPress, bool &longPress) {
  shortPress = false;
  longPress = false;
  bool now = digitalRead(pin);
  uint32_t t = millis();

  if (b.last == HIGH && now == LOW) {
    b.downAt = t;
    b.longDone = false;
  }
  if (now == LOW && !b.longDone && (t - b.downAt > 650)) {
    longPress = true;
    b.longDone = true;
  }
  if (b.last == LOW && now == HIGH) {
    if (!b.longDone && (t - b.downAt > 25)) shortPress = true;
  }

  b.last = now;
  return shortPress || longPress;
}

void applyPidChange(int dir) {
  PIDSet &v = pid[pidAxis];
  if (pidParam == 0) v.p += dir * 0.05;
  if (pidParam == 1) v.i += dir * 0.005;
  if (pidParam == 2) v.d += dir * 0.005;

  v.p = constrain(v.p, 0.0, 10.0);
  v.i = constrain(v.i, 0.0, 1.0);
  v.d = constrain(v.d, 0.0, 2.0);
}

void handleArmDisarm(int16_t throttle, int16_t yaw) {
  uint32_t t = millis();

  bool armCombo = (throttle < -400 && yaw < -400);
  bool disarmCombo = (throttle < -400 && yaw > 400);

  if (armCombo && !armed) {
    if (armHoldStart == 0) armHoldStart = t;
    if (t - armHoldStart >= 2000) {
      armed = true;
      buzzArm();
      armHoldStart = 0;
    }
  } else {
    armHoldStart = 0;
  }

  if (disarmCombo && armed) {
    if (disarmHoldStart == 0) disarmHoldStart = t;
    if (t - disarmHoldStart >= 2000) {
      armed = false;
      buzzDisarm();
      disarmHoldStart = 0;
    }
  } else {
    disarmHoldStart = 0;
  }
}

void drawMain(const TxPacket &p) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(armed ? "ARMED " : "DISARM ");
  display.print("RF:");
  display.print(rfPercent);
  display.print("% ");
  display.print(rfDbmApprox);
  display.print("dBm");

  display.setCursor(0, 12);
  display.print("THR ");
  int bar = map(p.throttle, -500, 500, 0, 80);
  display.drawRect(35, 12, 82, 8, SSD1306_WHITE);
  display.fillRect(36, 13, constrain(bar, 0, 80), 6, SSD1306_WHITE);

  display.setCursor(0, 25);
  display.print("Y:");
  display.print(map(p.yaw, -500, 500, -100, 100));
  display.print("% P:");
  display.print(map(p.pitch, -500, 500, -100, 100));
  display.print("%");

  display.setCursor(0, 37);
  display.print("R:");
  display.print(map(p.roll, -500, 500, -100, 100));
  display.print("% Modes:");

  display.setCursor(0, 50);
  if (p.flags & (1 << 1)) display.print("AP ");
  if (p.flags & (1 << 2)) display.print("SP ");
  if (p.flags & (1 << 3)) display.print("ST ");
  if (p.flags & (1 << 4)) display.print("AL ");
  if (!armed && armHoldStart) display.print(" ARM...");
  if (armed && disarmHoldStart) display.print(" DIS...");
  display.display();
}

void drawTelem() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("TELEMETRY");
  display.setCursor(0, 14);
  display.print("IMU telemetry: later");
  display.setCursor(0, 28);
  display.print("Battery: later");
  display.setCursor(0, 42);
  display.print("RF ok/sent: ");
  display.print(okCount);
  display.print("/");
  display.print(sentCount);
  display.setCursor(0, 54);
  display.print("RF approx: ");
  display.print(rfDbmApprox);
  display.print("dBm");
  display.display();
}

void drawPid() {
  const char *axisName[3] = {"ROLL", "PITCH", "YAW"};
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("PID ");
  display.print(axisName[pidAxis]);

  display.setCursor(0, 16);
  display.print(pidParam == 0 ? ">> " : "   ");
  display.print("P=");
  display.print(pid[pidAxis].p, 3);

  display.setCursor(0, 30);
  display.print(pidParam == 1 ? ">> " : "   ");
  display.print("I=");
  display.print(pid[pidAxis].i, 3);

  display.setCursor(0, 44);
  display.print(pidParam == 2 ? ">> " : "   ");
  display.print("D=");
  display.print(pid[pidAxis].d, 3);

  display.setCursor(78, 54);
  display.print("B1-/B2+");
  display.display();
}

void setup() {
  pinMode(PIN_STABILIZE, INPUT_PULLUP);
  pinMode(PIN_AUTOLAND, INPUT_PULLUP);
  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);
  pinMode(PIN_BUZZ, OUTPUT);
  digitalWrite(PIN_BUZZ, LOW);

  Serial.begin(115200);
  Wire.begin();

  bool oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) oledOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  if (oledOk) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("Kumanda boot...");
    display.display();
  }

  if (!radio.begin()) {
    if (oledOk) {
      display.setCursor(0, 14);
      display.print("NRF FAIL");
      display.display();
    }
  }

  radio.setChannel(108);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MAX);
  radio.setAutoAck(true);
  radio.setCRCLength(RF24_CRC_16);
  radio.openWritingPipe(PIPE_ADDR);
  radio.stopListening();

  buzzBoot();
}

void loop() {
  int16_t throttle = mapAxis(PIN_THROTTLE, false);
  int16_t yaw      = mapAxis(PIN_YAW, false);
  int16_t roll     = mapAxis(PIN_ROLL, false);
  int16_t pitch    = mapAxis(PIN_PITCH, false);

  handleArmDisarm(throttle, yaw);

  bool autopilot = analogRead(PIN_AUTOPILOT) > 512;
  bool sport     = analogRead(PIN_SPORT) > 512;
  bool stabilize = digitalRead(PIN_STABILIZE) == LOW;
  bool autoland  = digitalRead(PIN_AUTOLAND) == LOW;

  bool s1, l1, s2, l2;
  handleButton(b1, PIN_BTN1, s1, l1);
  handleButton(b2, PIN_BTN2, s2, l2);

  if (l1) {
    page = (Page)((page + 1) % 3);
    buzzMenu();
  }
  if (l2) {
    if (page == PAGE_PID) pidParam = (pidParam + 1) % 3;
    else pidAxis = (pidAxis + 1) % 3;
    buzzMenu();
  }
  if (page == PAGE_PID && s1) { applyPidChange(-1); buzzPid(); }
  if (page == PAGE_PID && s2) { applyPidChange(+1); buzzPid(); }

  TxPacket p{};
  p.throttle = throttle;
  p.yaw = yaw;
  p.pitch = pitch;
  p.roll = roll;
  p.flags = 0;
  if (armed)     p.flags |= (1 << 0);
  if (autopilot) p.flags |= (1 << 1);
  if (sport)     p.flags |= (1 << 2);
  if (stabilize) p.flags |= (1 << 3);
  if (autoland)  p.flags |= (1 << 4);
  p.pktCount = pktCounter++;
  p.checksum = xorChecksum(p);

  uint32_t now = millis();
  if (now - lastSendMs >= 10) {
    lastSendMs = now;
    sentCount++;
    bool ok = radio.write(&p, sizeof(p));
    if (ok) okCount++;
  }

  if (now - lastRfStatMs >= 500) {
    lastRfStatMs = now;
    rfPercent = sentCount ? (int)((100UL * okCount) / sentCount) : 0;
    rfDbmApprox = map(constrain(rfPercent, 0, 100), 0, 100, -95, -45);
    sentCount = 0;
    okCount = 0;
  }

  if (now - lastOledMs >= 100) {
    lastOledMs = now;
    if (page == PAGE_MAIN) drawMain(p);
    else if (page == PAGE_TELEM) drawTelem();
    else drawPid();
  }
}
