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
    bool is_valid;                 // true once every sensor has given one good reading
};

// enum = list of name
// uint8_t = 8-bit unsigned integer (0-255)

enum AirSpike : uint8_t {
    NORMAL = 0,
};

enum PetMood : uint8_t {
    MOOD_NORMAL = 0,
    MOOD_HAPPY = 1,
    MOOD_SNEEZE = 2,
    MOOD_COUGH = 3,
    MOOD_DEAD = 4,
};

struct Pet {
    // group of variables for the pet's state
    PetMood mood;                   // from PetMood enum
    bool is_sleeping;
};






