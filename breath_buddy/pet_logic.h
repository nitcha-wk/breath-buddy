#pragma once
#include "0_types.h"

void initPetLogic();

Pet updatePetLogic(const AirState& nowAir, uint32_t now_ms);

void touchingPet(millis_t now_ms);