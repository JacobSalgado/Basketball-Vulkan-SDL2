#include "simple_logger.h"

#include "collision.h"
#include "basketball.h"
#include "lighting.h"

#define DEG2RAD(d) ((d) * 3.14159265f / 180.0f )
#define STADIUM_COUNT 4
#define STADIUM_HEIGHT 160.0f
#define STADIUM_RANGE 450.0f
#define SWEEP_RADIUS 60.0f // how far each light's aim wanders
#define SWEEP_SPEED 0.6f // radians per second
#define FLASH_TIME 0.6f
#define STROBE_RATE 18.0f // flickers per second during a flash

typedef struct
{
    GFC_Vector3D pos;
    GFC_Vector3D target; // point on the floor the light aims at
    GFC_Vector3D color;
    float intensity;
    float innerDeg, outerDeg;
    float range;
    float phase; // offsets each light's sweep so they don't move in sync
} StadiumLight;

static StadiumLight _lights[MAX_LIGHTS];
static int _count = 0;
static int _time = 0;
static float _flashTimer = 0;
static GFC_Vector3D _flashColor = {1,1,1};
static GFC_Vector3D _center = {0,0,0};

void lighting_init()
{
    GFC_Box c = collision_get_court();
    float x0 = c.x;
    float x1 = c.x + c.w;
    float y0 = c.y;
    float y1 = c.y + c.h;

    GFC_Vector3D corners[STADIUM_COUNT] = {
        {x0, y0, STADIUM_HEIGHT}, {x1, y1, STADIUM_HEIGHT},
        {x0, y1, STADIUM_HEIGHT}, {x1, y1, STADIUM_HEIGHT}
    };

    _center = gfc_vector3d(c.x + c.w * 0.5f, c.y + c.h * 0.5f, collision_get_floor_z());

    for (int i = 0; i < STADIUM_COUNT; i++)
    {
        _lights[i].pos = corners[i];
        _lights[i].target = _center;
        _lights[i].color = gfc_vector3d(1.0f, 0.96f, 0.85f); // warm white
        _lights[i].intensity = 1.4f;
        _lights[i].innerDeg = 12.0f;
        _lights[i].outerDeg = 20.0f;
        _lights[i].range = STADIUM_RANGE;
        _lights[i].phase = i * 1.57f; // 90 degrees apart
    }

    // light 4 which is above the ball, aimed straight down, wide cone
    _lights[4].pos = _center;
    _lights[4].target = _center;
    _lights[4].color = gfc_vector3d(1,1,1);
    _lights[4].intensity = 0.8f;
    _lights[4].innerDeg = 25.0f;
    _lights[4].outerDeg = 40.0f;
    _lights[4].range = 120.0f;
    _lights[4].phase = 0;

    _count = STADIUM_COUNT + 1;
}

void lighting_update(float deltaTime)
{
    Entity* ball = get_game_ball();
    _time += deltaTime;

    // stadium lights. Aim point circles around center court
    for (int i = 0; i < STADIUM_COUNT; i++)
    {
        //if (i == 0) continue;
        float a = _time * SWEEP_SPEED + _lights[i].phase;
        _lights[i].target = gfc_vector3d(
          _center.x + cosf(a) * SWEEP_RADIUS,
          _center.y + sinf(a) * SWEEP_RADIUS * 1.6f, // court is longer in y
          _center.z
        );
    }

    if (ball)
    {
        GFC_Vector3D bp = ball->parent ? ball->worldPosition : ball->localPosition;
        _lights[4].pos = gfc_vector3d(bp.x, bp.y, bp.z + 60.0f); // light follows the ball
        _lights[4].target = bp;
    }

    if (_flashTimer > 0)
        _flashTimer -= deltaTime;
}

void lighting_flash(GFC_Vector3D color)
{
    _flashColor = color;
    _flashTimer = FLASH_TIME;
}

void lighting_fill_ubo(ModelUBO* ubo)
{
    float flash;
    float strobe;

    if (_flashTimer > 0)
        flash = (_flashTimer / FLASH_TIME);
    else
        flash = 0;

    if (flash > 0 && sinf(_time * STROBE_RATE * 6.283f) < 0)
        strobe = 0.4f;
    else
        strobe = 1.0f;

    ubo->ambient = gfc_vector4d(0.25f, 0.25f, 0.30f, 1.0f);
    ubo->lightInfo = gfc_vector4d((float)_count, 0,0,0);

    // ubo->lightInfo.x = 0; // LIGHTS COMPLETELY OFF

    for (int i = 0; i < _count; i++)
    {
        StadiumLight *L = &_lights[i];
        GFC_Vector3D dir;
        GFC_Vector3D col;
        float intensity = L->intensity;

        gfc_vector3d_sub(dir, L->target, L->pos);
        gfc_vector3d_normalize(&dir);

        // during a flash - blend toward the flash color, boost brightness, strobe
        col = gfc_vector3d(
            L->color.x + (_flashColor.x - L->color.x) * flash,
            L->color.y + (_flashColor.y - L->color.y) * flash,
            L->color.z + (_flashColor.z - L->color.z) * flash
        );

        if (i < STADIUM_COUNT)
            intensity = (intensity + flash * 2.0f) * strobe;

        ubo->lights[i].position = gfc_vector4d(L->pos.x, L->pos.y, L->pos.z, L->range);
        ubo->lights[i].direction = gfc_vector4d(dir.x, dir.y, dir.z, cosf(DEG2RAD(L->innerDeg)));
        ubo->lights[i].color = gfc_vector4d(col.x, col.y, col.z, intensity);
        ubo->lights[i].params = gfc_vector4d(cosf(DEG2RAD(L->outerDeg)), 0,0,0);
    }
}
