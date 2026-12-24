#include "simple_logger.h"

#include "audio.h"
#include "entity.h"
#include "player.h"
#include "player_ai.h"
#include "basketball.h"
#include "mascot.h"
#include "backboard.h"
#include "level.h"
#include "collision.h"
#include "hazard.h"
#include "lighting.h"

static Level* _currentLevel =NULL;

static PlayerBrain brain_from_name(const char* name)
{
    if (name && strcmp(name, "human") == 0)
        return human_brain;
    if (name && strcmp(name, "human2") == 0)
        return human2_brain;
    return ai_brain;
}

Level* level_load(const char* filename)
{
    Level* level = NULL;

    SJson* json = NULL;
    SJson* level_json = NULL;

    const char* str;

    if (!filename)
    {
        slog("no filename provided for level_load");
        return NULL;
    }

    json = sj_load(filename);
    if (!json)
    {
        slog("failed to load file %s", filename);
        return NULL;
    }

    level_json = sj_object_get_value(json, "level");
    if (!level_json)
    {
        slog("%s missing 'level' object", filename);
        sj_free(json);
        return NULL;
    }

    level = gfc_allocate_array(sizeof(Level), 1);
    if (!level)
    {
        slog("failed to allocate space for level");
        sj_free(json);
        return NULL;
    }

    str = sj_object_get_value_as_string(level_json, "name");
    if (str)
        gfc_line_cpy(level->name, str);

    str = sj_object_get_value_as_string(level_json, "model");
    if (str) level->courtModel = model_load(str);
    if (!level->courtModel)
        slog("level %s: no court model loaded", filename);

    if (level->courtModel && level->courtModel->mesh)
    {
        level->bounds = level->courtModel->mesh->bounds;
        slog("court bounds: pos(%f, %f, %f) size(%f, %f, %f)",
             level->bounds.x, level->bounds.y, level->bounds.z,
             level->bounds.w, level->bounds.h, level->bounds.d);
    }
    else
    {
        slog("court failed to load, using fallback bounds");
        level->bounds = gfc_box(-100, -60, 0, 200, 120, 2);
    }
    collision_set_court(level->bounds);

    level->music = -1;
    str = sj_object_get_value_as_string(level_json, "audio");
    if (str)
        level->music = audio_load_music(str);

    level->entitiesJson = sj_object_get_value(level_json, "entities");
    level->_json = json;

    _currentLevel = level;

    lighting_init();

    slog("loaded level: %s", level->name);
    return level;
}

Level* level_new()
{
    Level* level;

}

void level_free(Level* level)
{
    if (!level) return;

    model_free(level->courtModel);
    sj_free(level->_json);
    if (level == _currentLevel)
        _currentLevel =NULL;

    free(level);
}

void level_draw(Level* level)
{
    if (!level || !level->courtModel) return;
    GFC_Matrix4 mat;
    gfc_matrix4_identity(mat);
    model_draw(level->courtModel, mat, gfc_color(1,1,1,1));
}

void level_spawn_entities(Level* level)
{
    if (!level) return;

    SJson* entity_json;
    const char* type;
    float x, y, z;
    int team;
    int count;
    int i;

    if (!level->entitiesJson) return;
    count = sj_array_get_count(level->entitiesJson);

    for (i = 0; i < count; i++)
    {
        entity_json = sj_array_get_nth(level->entitiesJson, i);
        if (!entity_json) continue;

        type = sj_object_get_value_as_string(entity_json, "type");
        if (!type) continue;

        x = 0;
        y = 0;
        z = 0;
        team = 0;
        sj_object_get_value_as_float(entity_json, "x", &x);
        sj_object_get_value_as_float(entity_json, "y", &y);
        sj_object_get_value_as_float(entity_json, "z", &z);
        sj_object_get_value_as_int(entity_json, "team", &team);

        GFC_Vector3D position = gfc_vector3d(x,y,z);

        if (strcmp(type, "player") == 0)
        {
            PlayerBrain brain = brain_from_name(sj_object_get_value_as_string(entity_json, "brain"));
            player_new(team, brain, position);
        }
        else if (strcmp(type, "powerup") == 0)
        {
            const char* powerupName = sj_object_get_value_as_string(entity_json, "powerup");
            PowerupEffectType powerupType = powerup_type_from_name(powerupName);
            if (powerupType == POWERUP_NONE)
                slog("UNKNOWN POWERUP");
            else
                powerup_new(powerupType, position);
        }
        else if (strcmp(type, "hazard") == 0)
        {
            const char* hazardName = sj_object_get_value_as_string(entity_json, "hazard");
            HazardType hazardType = hazard_type_from_name(hazardName);
            if (hazardType == HAZARD_MAX)
                slog("UNKNOWN HAZARD");
            else
                hazard_new(hazardType, position);
        }
        else if (strcmp(type, "mascot") == 0)
        {
            float sX = 0, sY = 0, eX = 0, eY = 0, z = 30, wait = 0, speed = 0;
            sj_object_get_value_as_float(entity_json, "startX", &sX);
            sj_object_get_value_as_float(entity_json, "startY", &sY);
            sj_object_get_value_as_float(entity_json, "endX", &eX);
            sj_object_get_value_as_float(entity_json, "endY", &eY);
            sj_object_get_value_as_float(entity_json, "z", &z);
            sj_object_get_value_as_float(entity_json, "wait", &wait);
            sj_object_get_value_as_float(entity_json, "speed", &speed);
            mascot_new(gfc_vector3d(sX, sY, z), gfc_vector3d(eX, eY, z), wait, speed);
        }
        else if (strcmp(type, "basketball") == 0)
            basketball_new();
        else if (strcmp(type, "backboard") == 0)
            backboard_new();
    }
}

Level* level_get_current()
{
    return _currentLevel;
}
