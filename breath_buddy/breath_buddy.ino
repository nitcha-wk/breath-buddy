// main file for the Breath Buddy project
#include "0_types.h"
#include "sensor_pipeline.h"
#include "pet_logic.h"

void setup() {
    Serial.begin(115200);
    sensorPipelineBegin();
}

void loop() {
    sensorPipelineUpdate();
    // const AirState& air = sensorPipelineGet();   // pet_logic will use this
}
