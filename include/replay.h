#ifndef __REPLAY_H__
#define __REPLAY_H__

#include "entity.h"

#define REPLAY_SECONDS 5
#define REPLAY_FRAMES (REPLAY_SECONDS * GAME_FPS) // 150 seconds at 30 FPS
#define REPLAY_MAX_ENTITY 64

void replay_enter();

void replay_exit();

void replay_update(float deltaTime);

void replay_draw();

/**
 * @brief clear when entities are freed or respawned
 */
void replay_clear();

/**
 * @brief once per frame during play
 */
void replay_record();

int replay_frame_count();

/**
 * @brief reverse replay where it looks up a frame, then copies each snapshot back onto its entity
 */
void replay_apply(int index);

#endif
