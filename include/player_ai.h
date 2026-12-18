#ifndef __PLAYER_AI_H__
#define __PLAYER_AI_H__

#include "player.h"

/**
 * @brief how the ai will make decisions on where to be on the court
 * @param self the ai player entity
 */
void ai_brain(Entity* self, PlayerIntent* out);

#endif
