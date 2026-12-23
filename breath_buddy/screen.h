// screen: draws live air data and the pet's mood on the e-paper,
// redrawing only when something worth showing has changed
#pragma once
#include "0_types.h"

void screenBegin();   // allocate the framebuffer and show "Waiting for sensors..." (call in setup)
void screenUpdate(const AirState& air, const Pet& pet, uint32_t now_ms);   // call every loop()

// defined in breath_buddy.ino
void EPD_SetRAMValue_BaseMap_Fast(const unsigned char *datas);   // full refresh (flashes)
void EPD_Display_Part(const unsigned char *datas);               // partial refresh (only changed pixels)
