// Fake SCD41 (CO2 / temperature / humidity) for testing without hardware.
// Prints simulated readings over Serial every 5 s, the same rate as the real
// SCD41's periodic measurement mode.
//
// Output format (works in Serial Monitor and Serial Plotter):
//   co2_ppm:812.0 temp_c:24.31 humidity_pct:55.20

const unsigned long BAUD = 115200;
const unsigned long INTERVAL_MS = 5000;

float co2 = 600.0;
float temp = 24.0;
float humidity = 50.0;

// Stuffy-room event: CO2 climbs for a while, like a closed window.
int stuffyStepsLeft = 0;

float drift(float value, float step, float lo, float hi) {
  value += random(-100, 101) / 100.0 * step;
  return constrain(value, lo, hi);
}

void setup() {
  Serial.begin(BAUD);
  while (!Serial) {}
#if !defined(ESP32)  // ESP32 random() is already hardware-random, and some boards have no A0
  randomSeed(analogRead(A0));
#endif
}

void loop() {
  if (stuffyStepsLeft == 0 && random(100) < 3) {
    stuffyStepsLeft = random(10, 30);
  }

  if (stuffyStepsLeft > 0) {
    co2 += random(20, 60);
    stuffyStepsLeft--;
  } else {
    co2 += (550.0 - co2) * 0.05;  // ease back toward a ventilated room
  }
  co2 = drift(co2, 15.0, 400.0, 5000.0);
  temp = drift(temp, 0.1, 15.0, 35.0);
  humidity = drift(humidity, 0.5, 20.0, 90.0);

  Serial.print("co2_ppm:");
  Serial.print(co2, 1);
  Serial.print(" temp_c:");
  Serial.print(temp, 2);
  Serial.print(" humidity_pct:");
  Serial.println(humidity, 2);

  delay(INTERVAL_MS);
}
