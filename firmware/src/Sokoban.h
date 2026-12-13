#ifndef SOKOBAN_H
#define SOKOBAN_H

#include "typedef.h"

#define SOKOBAN_LEVELS		10
#define SOKOBAN_LEVEL_SIZE	49

extern uint8 __code sokoban_levels[SOKOBAN_LEVELS][SOKOBAN_LEVEL_SIZE];

void Sokoban_Game(void);

#endif
