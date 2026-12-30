#include "simple_logger.h"

#include "gfc_types.h"

#include "game_physics.h"

#include "particle.h"
#include "effects.h"

#define RIM_RADIUS 9.0f

void effect_made_burst(GFC_Vector3D rim)
{
    for (int i = 0; i < 30; i++)
    {
        Particle p = {0};
        float angle = gfc_random() * 6.283f; // random direction around the rim
        float speed = 40.0f + gfc_random() * 30.0f; // 40 - 70 units per second

        // start on the rim circle
        p.position = gfc_vector3d(rim.x + cosf(angle) * RIM_RADIUS,
                                  rim.y + sinf(angle) * RIM_RADIUS,
                                  rim.z);

        // fly outward from the rim, plus a little upward pop
        p.velocity = gfc_vector3d(cosf(angle) * speed,
                                  sinf(angle) * speed,
                                  20.0f + gfc_random() * 20.0f); // between 20 - 40

        p.colorStart = gfc_color(1.0f, 0.95f, 0.7f, 1.0f); // white-gold
        p.colorEnd = gfc_color(1.0f, 0.5, 0.1f, 1.0f); // fades toward orange
        p.sizeStart = 3.0f;
        p.sizeEnd = 0.5f;
        p.lifeMax = 0.4f + gfc_random() * 0.3f;
        p.gravity = GRAVITY;
        p.drag = 0.96f; // sparks fall

        particle_emit(p);
    }
}

void effect_green_release(GFC_Vector3D rim)
{
    for (int i = 0; i < 60; i++)
    {
        Particle p = {0};
        float angle = gfc_random() * 6.283f; // random direction around the rim
        float speed = 40.0f + gfc_random() * 30.0f; // 40 - 70 units per second

        // start on the rim circle
        p.position = gfc_vector3d(rim.x + cosf(angle) * RIM_RADIUS,
                                  rim.y + sinf(angle) * RIM_RADIUS,
                                  rim.z);

        // fly outward from the rim, plus a little upward pop
        p.velocity = gfc_vector3d(cosf(angle) * speed,
                                  sinf(angle) * speed,
                                  40.0f + gfc_random() * 20.0f); // between 20 - 40

        p.colorStart = GFC_COLOR_LIGHTGREEN; // bright green
        p.colorEnd = GFC_COLOR_DARKGREEN; // fades toward orange
        p.sizeStart = 3.0f;
        p.sizeEnd = 0.5f;
        p.lifeMax = 0.4f + gfc_random() * 0.3f;
        p.gravity = GRAVITY;
        p.drag = 0.96f; // sparks fall

        particle_emit(p);
    }
}
