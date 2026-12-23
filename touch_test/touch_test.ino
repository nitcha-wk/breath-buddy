// Breath Buddy touch test v3 (separate sketch, main sketch untouched)
// FT6336 touch controller on hardware I2C: SDA GPIO8, SCL GPIO9
// INT GPIO4, RST GPIO5. Open Serial Monitor at 115200 baud.
// v3 changes: Serial starts FIRST and Wire.begin() result is printed.
// In ESP32 core 4.0.0, if begin() fails the driver frees its buffers and
// every transfer then returns error 4, which is exactly what v2 showed.
// Reads now use repeated start (endTransmission(false)) like the vendor demo.
#include <Wire.h>
#include <Arduino.h>

#define TP_SDA 8    // adapter A4
#define TP_SCL 9    // adapter A5
#define TP_INT 4    // adapter A0
#define TP_RST 5    // adapter A3
#define FT_ADDR 0x38

#define REG_DEVICE_MODE 0x00
#define REG_TD_STATUS   0x02
#define REG_TOUCH1      0x03  // 4 bytes: event+X high, X low, event+Y high, Y low
#define REG_THGROUP     0x80
#define REG_PERIOD      0x88
#define REG_CHIP_ID     0xA3  // expect 0x36 (FT6236) or 0x64 (FT6336U)
#define REG_FW_ID       0xA6

int ftLastError = 0;  // core 4.0.0: 0 ok, 2 addr NACK, 3 data NACK, 4 other, 5 timeout

int ftWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(FT_ADDR);
  Wire.write(reg);
  Wire.write(val);
  ftLastError = Wire.endTransmission();
  return ftLastError;
}

bool ftReadBytes(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(FT_ADDR);
  Wire.write(reg);
  ftLastError = Wire.endTransmission(false);  // repeated start, no STOP first
  if (ftLastError != 0) return false;
  uint8_t n = Wire.requestFrom(FT_ADDR, len);
  if (n != len) { ftLastError = 6; return false; }  // 6 = our short-read marker
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  ftLastError = 0;
  return true;
}

uint8_t ftReadReg(uint8_t reg, bool &ok) {
  uint8_t v = 0;
  ok = ftReadBytes(reg, &v, 1);
  return v;
}

void scanBus() {
  Serial.println(F("Scanning I2C bus for devices..."));
  int found = 0;
  int err38 = -1;
  for (uint8_t addr = 1; addr < 128; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();
    if (addr == FT_ADDR) err38 = err;
    if (err == 0) {
      Serial.print(F("  Found device at 0x"));
      Serial.println(addr, HEX);
      found++;
    }
  }
  Serial.print(F("  Scan err code at 0x38: "));
  Serial.println(err38);
  if (found == 0) Serial.println(F("  No I2C devices found at any address"));
}

void setup() {
  Serial.begin(115200);  // FIRST, so core log messages from Wire init are visible

  // Hold the touch chip in reset while everything settles.
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);
  pinMode(TP_INT, INPUT_PULLUP);

  bool began = Wire.begin(TP_SDA, TP_SCL, 10000);  // 10 kHz test clock
  Serial.print(F("Wire.begin(8,9) ok: "));
  Serial.println(began ? 1 : 0);
  if (!began) {
    Wire.end();
    began = Wire.begin(TP_SDA, TP_SCL, 10000);
    Serial.print(F("Wire.begin retry ok: "));
    Serial.println(began ? 1 : 0);
  }
  Wire.setTimeout(200);  // ms; a real bus timeout reports err 5 in this core

  delay(600);  // RST stays low during this wait (datasheet power-on advice)
  Serial.println(F("=== Breath Buddy touch test v3 ==="));
  Serial.println(F("SDA=GPIO8 SCL=GPIO9 INT=GPIO4 RST=GPIO5 addr=0x38 clock=10kHz"));
  Serial.print(F("Idle pins before transactions: SDA="));
  Serial.print(digitalRead(TP_SDA));
  Serial.print(F(" SCL="));
  Serial.println(digitalRead(TP_SCL));

  digitalWrite(TP_RST, HIGH);
  delay(400);  // datasheet: at least 300ms from reset release to reporting

  Serial.print(F("Init write err codes (0=ok): "));
  Serial.print(ftWriteReg(REG_DEVICE_MODE, 0));
  Serial.print(F(" "));
  Serial.print(ftWriteReg(REG_THGROUP, 22));
  Serial.print(F(" "));
  Serial.println(ftWriteReg(REG_PERIOD, 14));

  scanBus();

  bool ok = false;
  uint8_t chipId = ftReadReg(REG_CHIP_ID, ok);
  Serial.print(F("Chip ID at 0x38: "));
  if (ok) Serial.println(chipId, HEX);
  else {
    Serial.print(F("READ FAILED err="));
    Serial.println(ftLastError);
  }

  uint8_t fwId = ftReadReg(REG_FW_ID, ok);
  if (ok) {
    Serial.print(F("Firmware ID: "));
    Serial.println(fwId, HEX);
  }

  Serial.println(F("Ready. Tap the touch screen now."));
}

void loop() {
  static bool wasTouched = false;
  static uint32_t lastStatusPrint = 0;

  uint8_t status = 0;
  bool ok = ftReadBytes(REG_TD_STATUS, &status, 1);
  uint8_t count = ok ? (status & 0x0F) : 0;

  if (ok && count > 0 && !wasTouched) {
    uint8_t buf[4] = {0};
    if (ftReadBytes(REG_TOUCH1, buf, 4)) {
      uint8_t event = buf[0] >> 6;
      unsigned int x = ((buf[0] & 0x0F) << 8) | buf[1];
      unsigned int y = ((buf[2] & 0x0F) << 8) | buf[3];
      Serial.print(F("TOUCH! event="));
      Serial.print(event);
      Serial.print(F(" x="));
      Serial.print(x);
      Serial.print(F(" y="));
      Serial.println(y);
    }
  }
  wasTouched = (count > 0);

  if (millis() - lastStatusPrint >= 1000) {
    lastStatusPrint = millis();
    Serial.print(F("waiting... INT="));
    Serial.print(digitalRead(TP_INT) == LOW ? "LOW(tapped)" : "HIGH");
    Serial.print(F(" count="));
    Serial.print(ok ? count : -1);
    Serial.print(F(" err="));
    Serial.println(ftLastError);
  }

  delay(50);
}
