#include "pet_logic.h"

static bool co2_bad = false;
static bool pm25_bad = false;
static bool humidity_bad = false;

static const float CO2_BAD_ENTER = 1200.0f; // ppm 1200
static const float CO2_BAD_EXIT = 1050.0f; // ppm 1050
static const float PM25_BAD_ENTER = 35.0f; // ug/m3
static const float PM25_BAD_EXIT = 25.0f; // ug/m3
static const float HUMIDITY_BAD_ENTER = 70.0f; // %70
static const float HUMIDITY_BAD_EXIT = 60.0f; // %60
static const float LUX_SLEEP_ENTER = 5.0f; // lux
static const float LUX_SLEEP_EXIT = 12.0f; // lux

static uint32_t touch_happy_until_ms = 0;
static const uint32_t HAPPY_AFTER_TOUCH_MS = 8000;

static uint32_t good_since_ms = 0;
static const uint32_t GOOD_TO_HAPPY_MS = 1200000; // 20 minutes

static Pet pet = {
    MOOD_NORMAL, // mood
    false,  // is_sleeping
};

void initPetLogic() {
    // Initialize pet state
    co2_bad = false;
    pm25_bad = false;
    humidity_bad = false;
    touch_happy_until_ms = 0;
    good_since_ms = 0;
    pet.mood = MOOD_NORMAL;
    pet.is_sleeping = false;
}

Pet updatePetLogic(const AirState& nowAir, uint32_t now_ms) {
    // Implementation for updating pet logic based on air state and time
    float co2 = nowAir.co2_ppm;
    float pm25 = nowAir.pm25_ugm3;
    float lux = nowAir.lux;
    float humidity = nowAir.humidity_pct;

    if (!nowAir.is_valid) {
    return pet;   // no complete sensor data yet: stay as we are
    }

    if (!pet.is_sleeping && lux < LUX_SLEEP_ENTER) {
        pet.is_sleeping = true;
    } else if (pet.is_sleeping && lux > LUX_SLEEP_EXIT) {
        pet.is_sleeping = false;
    }

    if (co2_bad == false && co2 > CO2_BAD_ENTER) {
        co2_bad = true;
    } else if (co2_bad == true && co2 < CO2_BAD_EXIT) {
        co2_bad = false;
    }

    if (pm25_bad == false && pm25 > PM25_BAD_ENTER) {
        pm25_bad = true;
    } else if (pm25_bad == true && pm25 < PM25_BAD_EXIT) {
        pm25_bad = false;
    }

    if (humidity_bad == false && humidity > HUMIDITY_BAD_ENTER) {
        humidity_bad = true;
    } else if (humidity_bad == true && humidity < HUMIDITY_BAD_EXIT) {
        humidity_bad = false;
    }

    int bad_count = 0;
    bad_count = co2_bad + pm25_bad + humidity_bad;

    if (bad_count >= 3) {
    pet.mood = MOOD_DEAD;
    }
    else if (bad_count == 2) {
        pet.mood = MOOD_COUGH;
    }
    else if (bad_count == 1) {
        pet.mood = MOOD_SNEEZE;
    }

    else {
    // air is clean: touch first, then long good streak

        if (now_ms < touch_happy_until_ms) {
            pet.mood = MOOD_HAPPY;
        }

        else if (good_since_ms == 0) {
            good_since_ms = now_ms;          // start the streak clock
            pet.mood = MOOD_NORMAL;
        }

        else if (now_ms - good_since_ms >= GOOD_TO_HAPPY_MS) {
            pet.mood = MOOD_HAPPY;
        }

        else {
            pet.mood = MOOD_NORMAL;
        }

    }

    if (bad_count > 0) {
        good_since_ms = 0;   // bad air resets the streak
    }

    return pet;
}

void touchingPet(uint32_t now_ms) {
    //WIP: Implement logic for when the pet is touched
    touch_happy_until_ms = now_ms + HAPPY_AFTER_TOUCH_MS;
}

