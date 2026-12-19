#include "simple_logger.h"

#include "player.h"

#include "collision.h"

#include "powerup.h"

static const Powerup _powerupManager[POWERUP_MAX] =
{
    [POWERUP_HOT_HAND] = { .name="hot_hand", .model="models/hothand.model", .duration=20.0f, .respawnTime=15.0f, .color={1.0f, 0.35f, 0.1f, 1.0f}}, // orange red color
    [POWERUP_SUPERJUMP] = { .name="super_jump", .model="models/hothand.model", .duration=15.0f, .respawnTime=15.0f, .color={0.2f, 1.0f, 0.3f, 1.0f}}, // green
    [POWERUP_BONUS_POINTS] = { .name="bonus_points", .model="models/hothand.model", .duration=30.0f, .respawnTime=15.0f, .color={1.0f, 0.85f, 0.1f, 1.0f}}, // gold
    [POWERUP_INVINCIBILITY] = { .name="invincibility", .model="models/hothand.model", .duration=10.0f, .respawnTime=20.0f, .color={0.9f, 0.9f, 1.0f, 1.0f} }, // silver
    [POWERUP_SLOW_MOTION] = { .name="slow_motion", .model="models/hothand.model", .duration=20.0f, .respawnTime=15.0f, .color={0.3f, 0.5f, 1.0f, 1.0f}}, // blue
    [POWERUP_DASH] = { .name="dash", .model="models/hothand.model", .duration=15.0f, .respawnTime=20.0f, .color={0.8f, 0.3f, 1.0f, 1.0f} }, // purple
};

PowerupEffectType powerup_type_from_name(const char* name)
{
    if (!name) return POWERUP_NONE;
    for (int i = 0; i < POWERUP_MAX; i++)
        if (_powerupManager[i].name && strcmp(_powerupManager[i].name, name) == 0)
            return (PowerupEffectType)i;
    return POWERUP_NONE;
}

Entity* powerup_new(PowerupEffectType type, GFC_Vector3D position)
{
    Entity* self;
    self = entity_new();

    if (!self)
    {
        slog("failed to create new powerup entity");
        return NULL;
    }

    PowerupData* powerupData;
    powerupData = gfc_allocate_array(sizeof(PowerupData), 1);
    if (!powerupData)
    {
        slog("failed to allocate space for powerupData!");
        return NULL;
    }
    powerupData->type = type;
    powerupData->active = 1;
    powerupData->respawnTimer = _powerupManager[powerupData->type].respawnTime;

    self->data = powerupData;

    self->type = ENTITY_TYPE_POWERUP;
    self->model = model_load(_powerupManager[powerupData->type].model);
    self->parent = NULL;

    self->localPosition = position;
    self->localRotation = gfc_vector3d(0,0,0);
    self->velocity = gfc_vector3d(0,0,0);
    self->localScale = gfc_vector3d(5,5,5);

    self->hidden = 0;

    self->color = _powerupManager[type].color;

    self->think = powerup_think;
    self->update = powerup_update;
    self->free = powerup_free;

    slog("powerup created!!");

    return self;
}

void powerup_think(Entity* self)
{
    PowerupData* powerupData;
    if (!self || !self->data) return;
    powerupData = (PowerupData*)self->data;
    if (!powerupData->active) return;

    for (int i = 0; i < player_get_count(); i++)
    {
        Entity* player = player_get_by_index(i);
        if (!player || !check_entity_collision(player, self)) continue;

        player_set_powerup(player, powerupData->type, _powerupManager[powerupData->type].duration);
        powerupData->active = 0;
        powerupData->respawnTimer = _powerupManager[powerupData->type].respawnTime;
        self->hidden = 1;
        slog("powerup touched by player");
        break;
    }
}

void powerup_update(Entity* self, float deltaTime)
{
    PowerupData *powerupData;
    if (!self || !self->data) return;
    powerupData = (PowerupData *)self->data;

    if (!powerupData->active)
    {
        powerupData->respawnTimer -= deltaTime;
        if (powerupData->respawnTimer <= 0)
        {
            slog("powerup %d respawned", powerupData->type);
            powerupData->active = 1;
            self->hidden = 0;
        }
        return;
    }
    self->localRotation.z += 2.0f * deltaTime; // slow spin motion
}

void powerup_free(Entity* self)
{
    if (!self) return;
}

