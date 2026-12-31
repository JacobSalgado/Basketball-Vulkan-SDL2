#ifndef __EFFECTS_H__
#define __EFFECTS_H__

#include "gfc_vector.h"

void effect_made_burst(GFC_Vector3D rim);

void effect_green_release(GFC_Vector3D rim);

void effect_rim_fire(GFC_Vector3D rim, float duration);

void effects_update(float deltaTime);

#endif
