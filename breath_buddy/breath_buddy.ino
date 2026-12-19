// main file for the Breath Buddy project
#include "0_types.h"
#include "sensor_pipeline.h"
#include "pet_logic.h"

#ifndef PINS_S3_H
#define PINS_S3_H

// ESP32-S3 pins -> ESP32-FTS02 adapter header labels
// Display (bit-banged SPI)
#define PIN_EPD_SCK   12   // adapter "SCK"
#define PIN_EPD_MOSI  11   // adapter "MOSI"
#define PIN_EPD_CS    10   // adapter "T7"
#define PIN_EPD_DC    13   // adapter "T6"
#define PIN_EPD_RES   14   // adapter "T5"
#define PIN_EPD_BUSY  15   // adapter "T4"
// Touch (FT6336U, bit-banged I2C)
#define PIN_TP_SDA     8   // adapter "A4"
#define PIN_TP_SCL     9   // adapter "A5"
#define PIN_TP_INT     4   // adapter "A0"
#define PIN_TP_RST     5   // adapter "A3"

#endif

void setup() {
    Serial.begin(115200); // connect to use c
    delay(500); // wait for serial to initialize

    Serial.println("Breath Buddy initialized.");
    initSensorPipeline();
    initPetLogic();
    
}

void loop() {

    AirState nowAir;
    //read sensor data and update nowAir
    // wait for read sensor function in sensor_pipeline.h to be implemented
    uint32_t now_ms = millis();
    Pet nowPet = updatePetLogic(nowAir, now_ms);

    // Print pet state for debugging
    printPetState(nowPet);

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

    // Check for touch input
    #ifdef HAVE_DISPLAY
        if (Is_INT_IN == 0) {
            FT6336_Scan();
            if (touch_count >= 1 &&
                TPR_Structure.x[0] >= 160 && TPR_Structure.x[0] <= 312 &&
                TPR_Structure.y[0] >= 200 && TPR_Structure.y[0] <= 350) {
                touchingPet(now_ms);
            }
        }
    #endif

        delay(2000); // Delay for 2 seconds before the next loop iteration
}

void printPetState(const Pet& nowPet) {
    Serial.print("Pet Mood: ");

    switch (nowPet.mood) {
        case MOOD_HAPPY:
            Serial.println("Happy");
            Serial.println("Pet is soso happy. Air quality is good.");
            break;

        case MOOD_NORMAL:
            Serial.println("Normal");
            Serial.println("Pet is normal. Air quality is average.");
            break;

        case MOOD_SNEEZE:
            Serial.println("Sneeze");
            Serial.println("Pet is sneezing. Air quality is poor.");
            break;

        case MOOD_COUGH:
            Serial.println("Cough");
            Serial.println("Pet is coughing. Air quality is poor.");
            break;

        case MOOD_DEAD:
            Serial.println("Dead");
            Serial.println("Pet is dead. Please improve air quality.");
            break;

        default:
            Serial.println("Unknown");
            Serial.println("Pet mood is unknown.");
            break;
    }

    if (nowPet.is_sleeping) {
        Serial.println("Pet is sleeping.");
    } else {
        Serial.println("Pet is awake.");
    }
}