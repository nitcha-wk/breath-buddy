// Fake PMS7003 (PM1.0 / PM2.5 / PM10) for testing without hardware.
// The real PMS7003 talks UART at 9600 baud and sends a 32-byte binary frame
// about once per second. This sketch can emit either:
//   - readable text (default), for Serial Monitor / Serial Plotter:
//       pm1_0:8 pm2_5:12 pm10:15
//   - the real binary frame, so a board running the main sketch can be wired
//     to this one's TX pin and parse it exactly like the real sensor.

#define OUTPUT_BINARY_FRAME 0   // set to 1 to send real PMS7003 frames

const unsigned long BAUD = 9600;
const unsigned long INTERVAL_MS = 1000;

float pm25 = 10.0;

// Cooking/smoke event: PM2.5 jumps, then decays.
float spike = 0.0;

void writeWord(uint8_t *buf, int &i, uint16_t value) {
  buf[i++] = value >> 8;
  buf[i++] = value & 0xFF;
}

void sendFrame(uint16_t pm1, uint16_t pm2_5, uint16_t pm10) {
  uint8_t frame[32];
  int i = 0;
  frame[i++] = 0x42;              // start byte 1 ('B')
  frame[i++] = 0x4D;              // start byte 2 ('M')
  writeWord(frame, i, 28);        // frame length = 13 data words + checksum
  writeWord(frame, i, pm1);       // PM1.0  (CF=1, standard particle)
  writeWord(frame, i, pm2_5);     // PM2.5  (CF=1)
  writeWord(frame, i, pm10);      // PM10   (CF=1)
  writeWord(frame, i, pm1);       // PM1.0  (atmospheric)
  writeWord(frame, i, pm2_5);     // PM2.5  (atmospheric)
  writeWord(frame, i, pm10);      // PM10   (atmospheric)
  writeWord(frame, i, pm2_5 * 60); // particles > 0.3 um per 0.1 L (rough)
  writeWord(frame, i, pm2_5 * 18); // > 0.5 um
  writeWord(frame, i, pm2_5 * 4);  // > 1.0 um
  writeWord(frame, i, pm2_5 / 2);  // > 2.5 um
  writeWord(frame, i, pm2_5 / 8);  // > 5.0 um
  writeWord(frame, i, pm2_5 / 20); // > 10 um
  writeWord(frame, i, 0);          // reserved

  uint16_t checksum = 0;
  for (int j = 0; j < 30; j++) {
    checksum += frame[j];
  }
  writeWord(frame, i, checksum);

  Serial.write(frame, sizeof(frame));
}

void setup() {
  Serial.begin(BAUD);
  while (!Serial) {}
#if !defined(ESP32)  // ESP32 random() is already hardware-random, and some boards have no A0
  randomSeed(analogRead(A0));
#endif
}

void loop() {
  if (spike < 1.0 && random(100) < 2) {
    spike = random(50, 150);
  }
  spike *= 0.93;

  pm25 += random(-10, 11) / 10.0;
  pm25 = constrain(pm25, 2.0, 40.0);

  uint16_t pm2_5 = (uint16_t)(pm25 + spike);
  uint16_t pm1 = pm2_5 * 7 / 10;
  uint16_t pm10 = pm2_5 * 13 / 10;

#if OUTPUT_BINARY_FRAME
  sendFrame(pm1, pm2_5, pm10);
#else
  Serial.print("pm1_0:");
  Serial.print(pm1);
  Serial.print(" pm2_5:");
  Serial.print(pm2_5);
  Serial.print(" pm10:");
  Serial.println(pm10);
#endif

  delay(INTERVAL_MS);
}
