// sensor pipeline: reads SCD41, PMS7003 and BH1750, filters the noise,
// and fills AirState
#pragma once
#include "0_types.h"

void sensorPipelineBegin();           // init Wire, Serial2 and the sensors (call in setup)
void sensorPipelineUpdate();          // call every loop(); never blocks
const AirState& sensorPipelineGet();  // latest filtered state
