#ifndef __LEVEL_H__
#define __LEVEL_H__

#include "gfc_primitives.h"
#include "gfc_text.h"
#include "simple_json.h"
#include "model.h"

typedef struct
{
    GFC_TextLine name;      // name of the level/court spawned
    Model*      courtModel;
    GFC_Box     bounds;
    int         music;
    SJson*      entitiesJson;
    SJson*      _json;
} Level;

/**
 * @brief load a level from config file
 * @param filename the name of level file to load
 */
Level* level_load(const char* filename);

Level* level_new();

void level_free(Level* level);

void level_draw(Level* level);

void level_spawn_entities(Level* level);

Level* level_get_current();

#endif
