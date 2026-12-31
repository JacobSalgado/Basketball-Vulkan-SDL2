#include "simple_logger.h"

#include "gfc_types.h"

#include "game_physics.h"

#include "particle.h"
#include "effects.h"

#define RIM_RADIUS 9.0f
#define FIRE_RATE 60.0f // particles per second

static GFC_Vector3D _fireRim;
static float _fireTimer = 0; // seconds the rim will be on fire
static float _fireAccumulated = 0; // small bits of particles to carry over between frames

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
                                  40.0f + gfc_random() * 20.0f); // between 40 - 60

        p.colorStart = GFC_COLOR_LIGHTGREEN; // bright green
        p.colorEnd = GFC_COLOR_DARKGREEN; // fades toward dark green
        p.sizeStart = 3.0f;
        p.sizeEnd = 0.5f;
        p.lifeMax = 0.4f + gfc_random() * 0.3f;
        p.gravity = GRAVITY;
        p.drag = 0.96f; // sparks fall

        // places 24 particles and creates a glowing green rim
        for (int i = 0; i < 24; i++)
        {
            angle = i / 24.0f * 6.283f;
            p.gravity = 0;
            p.velocity = gfc_vector3d(cosf(angle) * (speed / 3),
                                      sinf(angle) * (speed / 3),
                                      40.0f);
        }

        particle_emit(p);
    }
}

void effect_rim_fire(GFC_Vector3D rim, float duration)
{
    _fireRim = rim;
    _fireTimer = duration;
}

void effects_update(float deltaTime)
{
    if (_fireTimer <= 0) return;
    _fireTimer -= deltaTime;

    _fireAccumulated += FIRE_RATE * deltaTime;
    while (_fireAccumulated >= 1.0f)
    {
        Particle p = { 0 };
        float angle = gfc_random() * 6.283f; // random direction around the rim
        float speed = 40.0f + gfc_random() * 30.0f; // 40 - 70 units per second

        // start on the rim circle
        p.position = gfc_vector3d(_fireRim.x + cosf(angle) * RIM_RADIUS,
                                  _fireRim.y + sinf(angle) * RIM_RADIUS,
                                  _fireRim.z);

        // fly outward from the rim, plus a little upward pop
        p.velocity = gfc_vector3d(cosf(angle) * speed,
            sinf(angle) * speed,
            40.0f + gfc_random() * 20.0f); // between 40 - 60

        p.colorStart = GFC_COLOR_YELLOW; // yellow
        p.colorEnd = GFC_COLOR_DARKRED; // fades toward dark red
        p.sizeStart = 4.0f;
        p.sizeEnd = 1.0f;
        p.lifeMax = 0.4f + gfc_random() * 0.4;
        p.gravity = -40;
        p.drag = 0.98f; // sparks fall
    }
}
