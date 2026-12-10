// main file for the Breath Buddy project
#include "0_types.h"
#include "sensor_pipeline.h"
#include "pet_logic.h"

void setup() {
    Serial.begin(115200); // connect to use c
    delay(500); // wait for serial to initialize

    Serial.println("Breath Buddy initialized.");
    initSensorPipeline();
    initPetLogic();
    
}

void loop() {

    AirState nowAir;
    uint32_t now_ms = millis();
    Pet nowPet = updatePetLogic(nowAir, now_ms);

    // Print pet state for debugging
    Serial.print("Pet Mood: ");
    switch (nowPet.mood) {
        case MOOD_NORMAL:
            Serial.println("Normal");
            break;
        case MOOD_HAPPY:
            Serial.println("Happy");
            break;
        case MOOD_SNEEZE:
            Serial.println("Sneeze");
            break;
        case MOOD_COUGH:
            Serial.println("Cough");
            break;
        case MOOD_DEAD:
            Serial.println("Dead");
            break;
        default:
            Serial.println("Unknown");
            break;
    }

    // Print air state for debugging
    Serial.print("CO2 (ppm): ");
    Serial.println(nowAir.co2_ppm);
    Serial.print("PM2.5 (ug/m3): ");
    Serial.println(nowAir.pm25_ugm3);
    Serial.print("Temperature (C): ");
    Serial.println(nowAir.temp_c);
    Serial.print("Humidity (%): ");
    Serial.println(nowAir.humidity_pct);
    Serial.print("Lux: ");
    Serial.println(nowAir.lux);

    // Print messages based on pet mood
    if (nowPet.mood == MOOD_DEAD) {
        Serial.println("Pet is dead. Please improve air quality.");
    } else if (nowPet.mood == MOOD_SNEEZE) {
        Serial.println("Pet is sneezing. Air quality is poor.");
    } else if (nowPet.mood == MOOD_COUGH) {
        Serial.println("Pet is coughing. Air quality is poor.");
    } else if (nowPet.mood == MOOD_HAPPY) {
        Serial.println("Pet is happy. Air quality is good.");
    } else {
        Serial.println("Pet is normal. Air quality is average.");
    }

    if (nowPet.is_sleeping) {
        Serial.println("Pet is sleeping.");
    } else {
        Serial.println("Pet is awake.");
    }

    // Check for touch input
    if (Is_INT_IN == 0) {
        FT6336_Scan();
        if (touch_count >= 1 &&
            TPR_Structure.x[0] >= 160 && TPR_Structure.x[0] <= 312 &&
            TPR_Structure.y[0] >= 200 && TPR_Structure.y[0] <= 350) {
            touchingPet(now_ms);
        }
        }
}