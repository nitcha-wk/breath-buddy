// screen: draws the whole Breath Buddy screen with live values and the pet's mood.
//
// Layout: pet picture + mood name on the left half; title, sensor table
// and air score on the right half.
//
// The panel RAM is 800 px wide x 480 rows, 100 bytes per row, 1 = white,
// which is exactly the buffer layout of GFXcanvas1(800, 480). The panel shows
// RAM upside-down (top row at the bottom), so we draw the right way up and
// flip the rows just before sending.
// Each refresh takes ~1-3 s and blocks, so we only redraw when needed.

#include "screen.h"
#include "pet_images.h"
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSans12pt7b.h>

// ---------- settings ----------

static const int16_t SCREEN_W = 800;
static const int16_t SCREEN_H = 480;
static const int16_t ROW_BYTES = SCREEN_W / 8;

static const uint16_t WHITE = 1;
static const uint16_t BLACK = 0;

// left half: pet picture and mood name
static const int16_t LEFT_CENTER_X = 205;
static const int16_t PET_Y = 70;                          // top of the pet picture
static const int16_t MOOD_BASELINE_Y = 380;
static const int16_t DIVIDER_X = 410;

// right half: title, sensor table, air score
static const int16_t RIGHT_CENTER_X = 600;
static const int16_t TITLE_BASELINE_Y = 75;
static const int16_t TABLE_LEFT = 430;    // left end of row lines, labels start here
static const int16_t TABLE_RIGHT = 772;   // right end of row lines, values end here
static const int16_t LABEL_X = 436;
static const int16_t VALUE_RIGHT_X = 766;
static const int16_t FIRST_ROW_Y = 150;   // baseline of the first row
static const int16_t ROW_H = 54;
static const int16_t SCORE_BASELINE_Y = 440;

static const uint32_t MIN_REDRAW_MS = 30000;   // numbers-only redraws at most this often

// a value must move at least this much from the last drawn value to count as a change
static const float CO2_STEP = 50.0f;     // ppm
static const float PM25_STEP = 5.0f;     // ug/m3
static const float TEMP_STEP = 0.5f;     // C
static const float HUM_STEP = 3.0f;      // %
static const float LUX_STEP = 20.0f;     // lux
static const int SCORE_STEP = 5;

// ---------- state ----------

static GFXcanvas1 *canvas = nullptr;

static const uint8_t FULL_REFRESH_EVERY = 20;   // partial refreshes between full (ghost-clearing) ones
static bool drewOnce = false;          // anything on the panel yet?
static uint8_t partialsSinceFull = 0;

static bool drewValid = false;   // has a screen with real data been drawn yet?
static uint32_t lastDrawMs = 0;
static AirState drawnAir = {};
static Pet drawnPet = {MOOD_NORMAL, false};

// ---------- drawing helpers ----------

static const char *moodName(PetMood mood) {
    switch (mood) {
        case MOOD_HAPPY:  return "Happy";
        case MOOD_NORMAL: return "Normal";
        case MOOD_SNEEZE: return "Sneeze";
        case MOOD_COUGH:  return "Cough";
        case MOOD_DEAD:   return "Dead";
        default:          return "?";
    }
}

// picture for the pet: dead > sleeping > mood
static const uint8_t *petImage(const Pet &pet) {
    if (pet.mood == MOOD_DEAD) return PET_IMG_DEAD;
    if (pet.is_sleeping)       return PET_IMG_SLEEP;
    switch (pet.mood) {
        case MOOD_HAPPY:  return PET_IMG_HAPPY;
        case MOOD_SNEEZE: return PET_IMG_SNEEZE;
        case MOOD_COUGH:  return PET_IMG_COUGH;
        default:          return PET_IMG_NORMAL;
    }
}

static const char *petLabel(const Pet &pet) {
    if (pet.mood != MOOD_DEAD && pet.is_sleeping) return "Sleeping";
    return moodName(pet.mood);
}

static void printCentered(const char *text, int16_t centerX, int16_t baselineY) {
    int16_t x1, y1;
    uint16_t w, h;
    canvas->getTextBounds(text, 0, baselineY, &x1, &y1, &w, &h);
    canvas->setCursor(centerX - (int16_t)w / 2 - x1, baselineY);
    canvas->print(text);
}

static void printRightAligned(const char *text, int16_t rightX, int16_t baselineY) {
    int16_t x1, y1;
    uint16_t w, h;
    canvas->getTextBounds(text, 0, baselineY, &x1, &y1, &w, &h);
    canvas->setCursor(rightX - (int16_t)w - x1, baselineY);
    canvas->print(text);
}

// one table row: bold label on the left, value on the right, line underneath
static void drawRow(int index, const char *label, const char *value) {
    int16_t baseline = FIRST_ROW_Y + index * ROW_H;

    canvas->setFont(&FreeSansBold12pt7b);
    canvas->setCursor(LABEL_X, baseline);
    canvas->print(label);

    canvas->setFont(&FreeSans18pt7b);
    printRightAligned(value, VALUE_RIGHT_X, baseline);

    canvas->drawFastHLine(TABLE_LEFT, baseline + 12, TABLE_RIGHT - TABLE_LEFT, BLACK);
    canvas->drawFastHLine(TABLE_LEFT, baseline + 13, TABLE_RIGHT - TABLE_LEFT, BLACK);
}

// the panel shows RAM upside-down, so swap row y with row (H-1-y)
static void flipRows() {
    uint8_t *buf = canvas->getBuffer();
    uint8_t tmp[ROW_BYTES];
    for (int16_t y = 0; y < SCREEN_H / 2; y++) {
        uint8_t *top = buf + y * ROW_BYTES;
        uint8_t *bottom = buf + (SCREEN_H - 1 - y) * ROW_BYTES;
        memcpy(tmp, top, ROW_BYTES);
        memcpy(top, bottom, ROW_BYTES);
        memcpy(bottom, tmp, ROW_BYTES);
    }
}

// First draw and every FULL_REFRESH_EVERY-th draw use a full refresh to clear ghosting;
// the rest use a partial refresh, so only the changed text (numbers, mood) updates.
static void pushToPanel() {
    flipRows();
    bool full = (partialsSinceFull >= FULL_REFRESH_EVERY) || !drewOnce;
    Serial.printf("screen: %s refresh\n", full ? "full" : "partial");
    uint32_t t0 = millis();
    if (full) {
        EPD_SetRAMValue_BaseMap_Fast(canvas->getBuffer());
        partialsSinceFull = 0;
    } else {
        EPD_Display_Part(canvas->getBuffer());
        partialsSinceFull++;
    }
    drewOnce = true;
    Serial.printf("screen: refresh done in %lu ms\n", (unsigned long)(millis() - t0));
}

// ---------- the screen ----------

// air == nullptr draws the "waiting for sensors" version with empty values
static void drawScreen(const AirState *air, const Pet *pet) {
    char buf[32];

    canvas->fillScreen(WHITE);
    canvas->setTextColor(BLACK);
    canvas->setTextWrap(false);

    // border
    for (int i = 0; i < 3; i++) {
        canvas->drawRect(8 + i, 8 + i, SCREEN_W - 16 - 2 * i, SCREEN_H - 16 - 2 * i, BLACK);
    }

    canvas->drawFastVLine(DIVIDER_X, 30, SCREEN_H - 60, BLACK);
    canvas->drawFastVLine(DIVIDER_X + 1, 30, SCREEN_H - 60, BLACK);

    // left: pet picture and mood name (normal pet while waiting)
    const uint8_t *img = pet ? petImage(*pet) : PET_IMG_NORMAL;
    canvas->drawBitmap(LEFT_CENTER_X - PET_IMG_W / 2, PET_Y, img, PET_IMG_W, PET_IMG_H, BLACK);
    canvas->setFont(&FreeSansBold24pt7b);
    printCentered(pet ? petLabel(*pet) : "waiting...", LEFT_CENTER_X, MOOD_BASELINE_Y);

    // right: title
    canvas->setFont(&FreeSansBold18pt7b);
    printCentered("BREATH BUDDY", RIGHT_CENTER_X, TITLE_BASELINE_Y);

    // sensor rows ("--" when that sensor has not reported yet)
    if (air && air->has_co2) snprintf(buf, sizeof(buf), "%.0f ppm", air->co2_ppm);
    else strcpy(buf, "--");
    drawRow(0, "CO2", buf);

    if (air && air->has_co2) snprintf(buf, sizeof(buf), "%.1f C", air->temp_c);
    else strcpy(buf, "--");
    drawRow(1, "TEMP", buf);

    if (air && air->has_co2) snprintf(buf, sizeof(buf), "%.0f %%", air->humidity_pct);
    else strcpy(buf, "--");
    drawRow(2, "HUMIDITY", buf);

    if (air && air->has_pm25) snprintf(buf, sizeof(buf), "%.1f ug/m3", air->pm25_ugm3);
    else strcpy(buf, "--");
    drawRow(3, "PM2.5", buf);

    if (air && air->has_lux) snprintf(buf, sizeof(buf), "%.0f lux", air->lux);
    else strcpy(buf, "--");
    drawRow(4, "LIGHT", buf);

    // footer: air score
    canvas->setFont(&FreeSans12pt7b);
    if (air) snprintf(buf, sizeof(buf), "air score %u / 100", (unsigned)air->air_score);
    else strcpy(buf, "air score --");
    printCentered(buf, RIGHT_CENTER_X, SCORE_BASELINE_Y);

    pushToPanel();
}

// ---------- redraw decision ----------

static bool valuesChanged(const AirState &air) {
    return air.has_co2 != drawnAir.has_co2
        || air.has_pm25 != drawnAir.has_pm25
        || air.has_lux != drawnAir.has_lux
        || fabsf(air.co2_ppm - drawnAir.co2_ppm) >= CO2_STEP
        || fabsf(air.pm25_ugm3 - drawnAir.pm25_ugm3) >= PM25_STEP
        || fabsf(air.temp_c - drawnAir.temp_c) >= TEMP_STEP
        || fabsf(air.humidity_pct - drawnAir.humidity_pct) >= HUM_STEP
        || fabsf(air.lux - drawnAir.lux) >= LUX_STEP
        || abs((int)air.air_score - (int)drawnAir.air_score) >= SCORE_STEP;
}

// ---------- public API ----------

void screenBegin() {
    canvas = new GFXcanvas1(SCREEN_W, SCREEN_H);
    if (canvas == nullptr || canvas->getBuffer() == nullptr) {
        Serial.println("screen: not enough memory for framebuffer");
        delete canvas;
        canvas = nullptr;
        return;
    }
    drawScreen(nullptr, nullptr);
}

void screenUpdate(const AirState &air, const Pet &pet, uint32_t now_ms) {
    if (canvas == nullptr || !air.is_valid) return;

    bool petChanged = pet.mood != drawnPet.mood || pet.is_sleeping != drawnPet.is_sleeping;
    bool due = (now_ms - lastDrawMs >= MIN_REDRAW_MS) && valuesChanged(air);

    if (drewValid && !petChanged && !due) return;

    drawScreen(&air, &pet);
    drewValid = true;
    lastDrawMs = millis();   // after the refresh, which itself takes a few seconds
    drawnAir = air;
    drawnPet = pet;
}
