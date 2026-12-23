// sensor pipeline: read -> validate -> filter -> AirState
//
//   SCD41   (I2C, every ~5 s)  CO2 / temp / humidity   -> EMA
//   PMS7003 (UART, every ~1 s) PM2.5                   -> checksum -> median of 5 -> EMA
//   BH1750  (I2C, every 1 s)   light                   -> EMA
//
// Nothing here calls delay() after setup, so loop() stays responsive.

#include "sensor_pipeline.h"
#include <Wire.h>
#include <SensirionI2cScd4x.h>

// ---------- settings ----------

#define PIPELINE_DEBUG 1           // 1 = print raw vs filtered values for Serial Plotter

const int PIN_I2C_SDA = 18;
const int PIN_I2C_SCL = 6;
const int PIN_PMS_RX = 16;         // ESP32 RX  <- PMS7003 TX
const int PIN_PMS_TX = 17;         // ESP32 TX  -> PMS7003 RX
const unsigned long PMS_BAUD = 9600;

const uint8_t BH1750_ADDR = 0x23;  // 0x5C if the ADDR pin is pulled high

// Smoothing strength: 0..1. Smaller = smoother but slower to react.
const float ALPHA_CO2 = 0.3f;      // SCD41 already averages internally
const float ALPHA_TEMP = 0.2f;
const float ALPHA_HUMIDITY = 0.2f;
const float ALPHA_PM25 = 0.2f;     // applied after the median filter
const float ALPHA_LUX = 0.3f;

// Readings outside these ranges are treated as sensor errors and ignored.
const float CO2_MIN = 400.0f,   CO2_MAX = 5000.0f;
const float TEMP_MIN = -10.0f,  TEMP_MAX = 60.0f;
const float HUM_MIN = 0.0f,     HUM_MAX = 100.0f;
const float PM25_MIN = 0.0f,    PM25_MAX = 1000.0f;
const float LUX_MIN = 0.0f,     LUX_MAX = 65535.0f;

// air_score: 100 at or below "good", 0 at or above "bad", linear in between.
const float CO2_GOOD = 800.0f,  CO2_BAD = 2000.0f;
const float PM25_GOOD = 12.0f,  PM25_BAD = 55.0f;

const unsigned long SCD41_POLL_MS = 1000;   // how often to ask "is data ready?"
const unsigned long BH1750_READ_MS = 1000;
const unsigned long DEBUG_PRINT_MS = 1000;

// ---------- filter helpers ----------

// Exponential moving average. The first sample is taken as-is,
// so the output does not ramp up slowly from 0 at power-on.
struct Ema {
    float alpha;
    float value;
    bool started;

    explicit Ema(float a) : alpha(a), value(0.0f), started(false) {}

    float update(float x) {
        if (!started) {
            value = x;
            started = true;
        } else {
            value += alpha * (x - value);
        }
        return value;
    }
};

// Median of the last 5 samples. Removes single-sample spikes
// that an average would only spread out.
struct Median5 {
    float buf[5];
    uint8_t count = 0;
    uint8_t next = 0;

    float update(float x) {
        buf[next] = x;
        next = (next + 1) % 5;
        if (count < 5) count++;

        float sorted[5];
        for (uint8_t i = 0; i < count; i++) sorted[i] = buf[i];
        for (uint8_t i = 1; i < count; i++) {          // insertion sort, max 5 items
            float v = sorted[i];
            int8_t j = i - 1;
            while (j >= 0 && sorted[j] > v) {
                sorted[j + 1] = sorted[j];
                j--;
            }
            sorted[j + 1] = v;
        }
        return sorted[count / 2];
    }
};

static bool inRange(float x, float lo, float hi) {
    return !isnan(x) && x >= lo && x <= hi;
}

// 100 when value <= good, 0 when value >= bad
static float subScore(float value, float good, float bad) {
    if (value <= good) return 100.0f;
    if (value >= bad) return 0.0f;
    return 100.0f * (bad - value) / (bad - good);
}

// ---------- state ----------

static AirState air = {};

static SensirionI2cScd4x scd4x;
static Ema emaCo2(ALPHA_CO2);
static Ema emaTemp(ALPHA_TEMP);
static Ema emaHumidity(ALPHA_HUMIDITY);
static Median5 medianPm25;
static Ema emaPm25(ALPHA_PM25);
static Ema emaLux(ALPHA_LUX);

static bool gotScd41 = false;
static bool gotPms = false;
static bool gotLux = false;
static bool scd41SkipFirst = true;   // first SCD41 reading after start-up is unreliable

static float rawCo2 = NAN, rawPm25 = NAN, rawLux = NAN;

static unsigned long lastScd41Poll = 0;
static unsigned long lastBh1750Read = 0;
static unsigned long lastDebugPrint = 0;

// PMS7003 frame parser
static uint8_t pmsFrame[32];
static uint8_t pmsIndex = 0;

// ---------- SCD41 ----------

static void scd41Begin() {
    scd4x.begin(Wire, SCD41_I2C_ADDR_62);
    scd4x.wakeUp();
    scd4x.stopPeriodicMeasurement();   // in case it was still running from before a reset
    scd4x.reinit();
    int16_t err = scd4x.startPeriodicMeasurement();
#if PIPELINE_DEBUG
    if (err) Serial.println("SCD41: start failed, check wiring");
#else
    (void)err;
#endif
}

static void scd41Update(unsigned long now) {
    if (now - lastScd41Poll < SCD41_POLL_MS) return;
    lastScd41Poll = now;

    bool ready = false;
    if (scd4x.getDataReadyStatus(ready) || !ready) return;

    uint16_t co2 = 0;
    float temp = NAN, humidity = NAN;
    if (scd4x.readMeasurement(co2, temp, humidity)) return;

    if (scd41SkipFirst) {
        scd41SkipFirst = false;
        return;
    }

    rawCo2 = co2;
    if (inRange(co2, CO2_MIN, CO2_MAX)) {
        air.co2_ppm = emaCo2.update(co2);
        gotScd41 = true;
    }
    if (inRange(temp, TEMP_MIN, TEMP_MAX)) air.temp_c = emaTemp.update(temp);
    if (inRange(humidity, HUM_MIN, HUM_MAX)) air.humidity_pct = emaHumidity.update(humidity);
}

// ---------- PMS7003 ----------
// Frame (32 bytes): 0x42 0x4D, length (2), 13 data words, checksum (2).
// PM2.5 "atmospheric environment" value is in bytes 12-13.

static void pmsHandleFrame() {
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 30; i++) sum += pmsFrame[i];
    uint16_t checksum = (pmsFrame[30] << 8) | pmsFrame[31];
    if (sum != checksum) return;                     // corrupted frame, drop it

    float pm25 = (pmsFrame[12] << 8) | pmsFrame[13];
    rawPm25 = pm25;
    if (!inRange(pm25, PM25_MIN, PM25_MAX)) return;

    air.pm25_ugm3 = emaPm25.update(medianPm25.update(pm25));
    gotPms = true;
}

static void pmsUpdate() {
    while (Serial2.available()) {
        uint8_t b = Serial2.read();

        // wait for the two start bytes before collecting the rest
        if (pmsIndex == 0 && b != 0x42) continue;
        if (pmsIndex == 1 && b != 0x4D) {
            pmsIndex = (b == 0x42) ? 1 : 0;
            continue;
        }

        pmsFrame[pmsIndex++] = b;
        if (pmsIndex == sizeof(pmsFrame)) {
            pmsHandleFrame();
            pmsIndex = 0;
        }
    }
}

// ---------- BH1750 ----------

static void bh1750Begin() {
    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x10);                    // continuous high-resolution mode (1 lx, ~120 ms)
    uint8_t err = Wire.endTransmission();
#if PIPELINE_DEBUG
    if (err) Serial.println("BH1750: not found, check wiring/address");
#else
    (void)err;
#endif
}

static void bh1750Update(unsigned long now) {
    if (now - lastBh1750Read < BH1750_READ_MS) return;
    lastBh1750Read = now;

    if (Wire.requestFrom(BH1750_ADDR, (uint8_t)2) != 2) return;
    uint16_t raw = (Wire.read() << 8) | Wire.read();
    float lux = raw / 1.2f;

    rawLux = lux;
    if (!inRange(lux, LUX_MIN, LUX_MAX)) return;
    air.lux = emaLux.update(lux);
    gotLux = true;
}

// ---------- air score ----------

static void updateAirScore() {
    float score = 100.0f;
    if (gotScd41) score = min(score, subScore(air.co2_ppm, CO2_GOOD, CO2_BAD));
    if (gotPms) score = min(score, subScore(air.pm25_ugm3, PM25_GOOD, PM25_BAD));
    air.air_score = (uint8_t)(score + 0.5f);
    air.has_co2 = gotScd41;
    air.has_pm25 = gotPms;
    air.has_lux = gotLux;
    // at least 2 of the 3 sensors must have reported (lets us run without the PMS7003)
    air.is_valid = (gotScd41 + gotPms + gotLux) >= 2;
}

// ---------- debug ----------

#if PIPELINE_DEBUG
static void debugPrint(unsigned long now) {
    if (now - lastDebugPrint < DEBUG_PRINT_MS) return;
    lastDebugPrint = now;

    // name:value pairs -> works in Serial Monitor and Serial Plotter
    Serial.print("raw_co2:");    Serial.print(rawCo2, 0);
    Serial.print(" co2:");       Serial.print(air.co2_ppm, 0);
    Serial.print(" raw_pm25:");  Serial.print(rawPm25, 0);
    Serial.print(" pm25:");      Serial.print(air.pm25_ugm3, 1);
    Serial.print(" raw_lux:");   Serial.print(rawLux, 0);
    Serial.print(" lux:");       Serial.print(air.lux, 0);
    Serial.print(" score:");     Serial.print(air.air_score);
    // which sensors have given an accepted reading (all three needed for is_valid)
    Serial.print(" got_scd41:"); Serial.print(gotScd41);
    Serial.print(" got_pms:");   Serial.print(gotPms);
    Serial.print(" got_lux:");   Serial.println(gotLux);
}
#endif

// ---------- public API ----------

void sensorPipelineBegin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Serial2.begin(PMS_BAUD, SERIAL_8N1, PIN_PMS_RX, PIN_PMS_TX);
    scd41Begin();
    bh1750Begin();
}

void sensorPipelineUpdate() {
    unsigned long now = millis();
    scd41Update(now);
    pmsUpdate();
    bh1750Update(now);
    updateAirScore();
#if PIPELINE_DEBUG
    debugPrint(now);
#endif
}

const AirState& sensorPipelineGet() {
    return air;
}
