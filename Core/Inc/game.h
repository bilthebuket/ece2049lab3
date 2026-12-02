#ifndef GAME_H
#define GAME_H

#include "stm32h5xx_hal_rng.h"
#include "buzzer.h"

void game_init(void);
void game_execute(RNG_HandleTypeDef* hrng, Buzzer* buzzer);

#endif