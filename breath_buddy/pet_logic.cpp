#include "pet_logic.h"

static bool co2_bad = false;
static bool pm25_bad = false;
static bool humidity_bad = false;

static const float CO2_BAD_ENTER = 1200.0f; // ppm
static const float CO2_BAD_EXIT = 1050.0f; // ppm
static const float PM25_BAD_ENTER = 35.0f; // ug/m3
static const float PM25_BAD_EXIT = 25.0f; // ug/m3
static const float HUMIDITY_BAD_ENTER = 70.0f; // %
static const float HUMIDITY_BAD_EXIT = 60.0f; // %
static const float LUX_SLEEP_ENTER = 12.0f; // lux
static const float LUX_SLEEP_EXIT = 5.0f; // lux

static Pet pet = {
    MOOD_NORMAL, // mood
    false,  // is_sleeping
};

void initPetLogic() {
    // Initialize pet state
    co2_bad = false;
    pm25_bad = false;
    humidity_bad = false;
}

Pet updatePetLogic(const AirState& nowAir, uint32_t now_ms) {
    // Implementation for updating pet logic based on air state and time
    float co2 = nowAir.co2_ppm;
    float pm25 = nowAir.pm25_ugm3;
    float lux = nowAir.lux;
    float humidity = nowAir.humidity_pct;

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

    if (bad_count == 1) {
        pet.mood = MOOD_SNEEZE;
    }
    else if (bad_count == 2) {
        pet.mood = MOOD_COUGH;
    }
    else if (bad_count == 3) {
        pet.mood = MOOD_DEAD;
    }
    else {
        pet.mood = MOOD_NORMAL;
    }

    return pet; // Placeholder return
}

void touchingPet(millis_t now_ms) {
    //WIP: Implement logic for when the pet is touched
    pet.mood = MOOD_HAPPY;
}

