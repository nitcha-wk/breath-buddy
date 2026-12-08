#pragma once
#include "0_types.h"

void initPetLogic();

PetState updatePetLogic(const AirState& nowAir, uint32_t now_ms);

void touchingPet();