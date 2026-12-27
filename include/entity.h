#ifndef __ENTITY_H__
#define __ENTITY_H__

#include <SDL.h>
#include "gfc_types.h"
#include "gfc_primitives.h"

#include "game_physics.h"

#include "model.h"

typedef struct Entity_S Entity; // for parent entity within Entity struct

typedef enum
{
    ENTITY_TYPE_PLAYER,
    ENTITY_TYPE_TEAMMATE,
    ENTITY_TYPE_OPPONENT,
    ENTITY_TYPE_BASKETBALL,
    ENTITY_TYPE_BACKBOARD,
    ENTITY_TYPE_POWERUP,
    ENTITY_TYPE_HAZARD,
    ENTITY_TYPE_MAX
} EntityType;

typedef struct Entity_S
{
    EntityType      type;
    Uint8           _refCount;
    Model*          model;
    Entity*         parent;         // note to self: be careful when freeing an entity cause a parent pointer might dangle
    GFC_Vector3D    localPosition;  // where the entity is relative to its parent entity
    GFC_Vector3D    localRotation;
    GFC_Vector3D    localScale;
    GFC_Vector3D    worldPosition;  // where the entity actually is in the game world
    GFC_Vector3D    worldRotation;
    GFC_Vector3D    worldScale;
    GFC_Vector3D    velocity;
    GFC_Color       color;
    Uint8			onGround; /* <if the entity is on the ground >*/
    Uint8           hidden; // show or hide entity

    void (*think)(struct Entity_S* self); /*<function to call to make decisions*/
    void (*update)(struct Entity_S* self, float deltaTime); /*function to call to execute those decisions*/
    void (*free) (struct Entity_S* self); /*clean upp any custom allocated data*/
    void *data;			/* for ad hoc addition data for the entity. Ex. basketball states our specific player data */
} Entity;


/**
 * @brief applies gravity to the entity
 * @param self the entity to apply gravity to
 * Credit to: https://peerdh.com/blogs/programming-insights/implementing-a-simple-physics-engine-in-c-with-sdl
 */
void apply_gravity(Entity* self, float deltaTime);

/**
 * @brief initialize entity management system and queues up cleanup on exit
 * @param max the maximum num. of entities that can exist at the same time
 */
void entity_system_init(Uint32 max);

/**
 * @brief clean up all active entities
 */
void entity_clear_all();

/**
 * @brief get a pointer to a free entity
 * @return NULL if out of entities, a pointer to a blank entity otherwise
 */
Entity* entity_new();

/**
 * @brief clean up an entity, and free it's spot for future use
 * @param self the entity to free
 * @note do not use the memory address again after calling this
 */
void entity_free(Entity* self);

/**
 * @brief draws the entity to the screen
 * @param self the entity to ddraw
 */
void entity_draw(Entity* self);

/**
 * @brief draws in all active entities into the game
 */
void entity_system_draw();

/**
 * @brief run the think functions for all active entities
 */
void entity_system_think();

void entity_destroy(Entity* self);

void entity_manager_remove(Entity* self);

/**
 * @brief run the update functions for all active entities
 */
void entity_system_update(float deltaTime);

/**
 * @brief loads in all active entities into the game
 */
void entity_system_load();

GFC_Box collision_entity_box(Entity* self);

void entity_check_collisions(Entity* player);

/**
 * @brief get the size of the entity list
 * @return 0 if no entities, a num of the entity count otherwise
 */
int entity_system_get_max();

/**
 * @brief get an entity at position i
 * @return NULL if no entity, a pointer to a blank entity otherwise
 */
Entity* entity_system_get_nth(int nth);

#endif
