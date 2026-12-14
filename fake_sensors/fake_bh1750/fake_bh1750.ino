// Fake GY-302 / BH1750 (ambient light) for testing without hardware.
// Prints a simulated lux reading over Serial every second. The light level
// follows a sped-up day/night cycle (one "day" every 4 minutes) so the
// pet's sleep and front-light logic can be exercised.
//
// Output format (works in Serial Monitor and Serial Plotter):
//   lux:312.5

const unsigned long BAUD = 115200;
const unsigned long INTERVAL_MS = 1000;
const unsigned long DAY_LENGTH_MS = 240000;

const float MAX_DAY_LUX = 800.0;   // bright indoor room
const float NIGHT_LUX = 0.5;

void setup() {
  Serial.begin(BAUD);
  while (!Serial) {}
#if !defined(ESP32)  // ESP32 random() is already hardware-random, and some boards have no A0
  randomSeed(analogRead(A0));
#endif
}

void loop() {
  // 0.0 = midnight, 0.5 = noon
  float dayPhase = (millis() % DAY_LENGTH_MS) / (float)DAY_LENGTH_MS;
  float sun = -cos(dayPhase * 2.0 * PI);  // -1 at midnight, +1 at noon

  float lux = NIGHT_LUX;
  if (sun > 0) {
    lux += sun * MAX_DAY_LUX;
  }

  // Sensor noise, plus a lamp sometimes switched on at night.
  lux *= 1.0 + random(-5, 6) / 100.0;
  if (sun <= 0 && random(100) < 5) {
    lux = random(150, 300);
  }
  lux = constrain(lux, 0.0, 65535.0);  // BH1750 range

  Serial.print("lux:");
  Serial.println(lux, 1);

  delay(INTERVAL_MS);
}
