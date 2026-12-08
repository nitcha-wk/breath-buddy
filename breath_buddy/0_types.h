// shared types and constants for the Breath Buddy project
#pragma once
#include <Arduino.h>

struct AirState {
    // group of variables from sensor (filtered)
    float co2_ppm;                 // Filtered CO2 in ppm (SCD41)
    float pm25_ugm3;               // Filtered PM2.5 in ug/m3 (PMS7003)
    float temp_c;                  // Filtered temperature in Celsius (SCD41)
    float humidity_pct;            // Filtered relative humidity in % (SCD41)
    float lux;                     // Filtered ambient light in lux (GY-302 BH1750)

    uint8_t air_score;             // Overall room quality score (0 to 100)
};

// enum = list of name
// uint8_t = 8-bit unsigned integer (0-255)

enum AirSpike : uint8_t {
    NORMAL = 0;
};

struct Pet {
    // group of variables for the pet's state
    PetMood mood;                   // from PetMood enum
    bool is_sleeping;
    bool frontlight_on;
};

enum PetMood : uint8_t {
    MOOD_0 = 0,
    MOOD_1 = 1,
    MOOD_2 = 2,
    MOOD_3 = 3,
    MOOD_4 = 4,
};






