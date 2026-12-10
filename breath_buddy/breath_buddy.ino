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

    
}