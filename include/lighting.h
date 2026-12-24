#ifndef __LIGHTING_H__
#define __LIGHTING_H__

#include "gfc_vector.h"

/**
 * @brief initializing the lighting system
 */
void lighting_init();

void lighting_update(float deltaTime);

/**
 * @brief called on a score or dunk
 */
void lighting_flash(GFC_Vector3D color);

void lighting_get(GFC_Vector4D* pos, GFC_Vector4D* color, GFC_Vector4D* ambient);

/**
 * @brief called by model_get_ubo
 */
void lighting_fill_ubo(ModelUBO* ubo);

#endif
