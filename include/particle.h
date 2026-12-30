#ifndef __PARTICLE_H__
#define __PARTICLE_H__

#include "gfc_vector.h"
#include "gfc_color.h"
#include "gfc_matrix.h"

typedef struct
{
    Uint8               active;
    GFC_Vector3D        position; // position placement of particle
    GFC_Vector3D        velocity;
    GFC_Color           colorStart;
    GFC_Color           colorEnd;
    float               sizeStart;
    float               sizeEnd;
    float               lifeTime; // seconds remaining active
    float               lifeMax; // maximum time the particle is active
    float               gravity;
    float               drag;
} Particle;

typedef struct
{
    GFC_Matrix4     view;
    GFC_Matrix4     proj;
    GFC_Vector4D    centerSize; // xyz worldPosition, w = size
    GFC_Vector4D    color; // rgb color, alpha is brightness
}ParticleUBO;

void particle_system_init(int particleMax);

void particle_emit(Particle p);

void particle_update(float deltaTime);

void particle_draw(Particle* p);

void particle_clear();

ParticleUBO particle_get_ubo(GFC_Matrix4 particleMat, GFC_Color colorMod);

#endif
