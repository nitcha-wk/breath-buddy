#include "pet_logic.h"

static bool co2_bad = false;
static bool pm25_bad = false;

static const float CO2_BAD_ENTER = 1200.0f; // ppm
static const float CO2_BAD_EXIT = 1050.0f; // ppm
static const float PM25_BAD_ENTER = 35.0f; // ug/m3
static const float PM25_BAD_EXIT = 25.0f; // ug/m3
static const float LUX_SLEEP_ENTER = 12.0f; // lux
static const float LUX_SLEEP_EXIT = 5.0f; // lux

static Pet pet = {
    MOOD_0, // mood
    false,  // is_sleeping
    false   // frontlight_on
}

void initPetLogic() {
    // Initialize pet state
    co2_bad = false;
    pm25_bad = false;
}

PetState updatePetLogic(const AirState& nowAir, uint32_t now_ms) {
    // Implementation for updating pet logic based on air state and time
    float co2 = nowAir.co2_ppm;
    float pm25 = nowAir.pm25_ugm3;
    float lux = nowAir.lux;

    if (!pet.is_sleeping && lux < LUX_SLEEP_ENTER) {
        pet.is_sleeping = true;
    } else if (pet.is_sleeping && lux > LUX_SLEEP_EXIT) {
        pet.is_sleeping = false;
    }

    pet.frontlight_on = !pet.is_sleeping;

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

    return PetState(); // Placeholder return
}

void touchingPet() {
    //WIP: Implement logic for when the pet is touched
}

