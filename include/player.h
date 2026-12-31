#ifndef __PLAYER_H__
#define __PLAYER_H__

#include "entity.h"

#include "powerup.h"

#define PS_STACK_MAX 4

typedef enum
{
    PS_IDLE,
    PS_MOVING,
    PS_JUMPING,
    PS_SHOOTING,
    PS_GUARDING,
    PS_CONTESTING, // jumping for a block
    PS_STEAL_RECOVERY,
    PS_STUNNED,
    PS_KNOCKED_DOWN,
    PS_DUNKING
} PlayerState;

typedef struct
{
    PlayerState state; // how long player is in the state
    float       timer; // seconds left in the state
} StateEntry;

typedef struct
{
    StateEntry entries[PS_STACK_MAX];
    int        top;
} StateStack;

typedef struct {
    GFC_Vector2D move;
    Uint8 jump, shoot, pass, steal, block, turbo, dash;
} PlayerIntent;

typedef enum
{
    AIM_NONE,
    AIM_LOOSE_BALL, // no one on the court has the ball
    AIM_OFFENSE_SUPPORT, // teammate has the ball
    AIM_OFFENSE_BALL, // I have the ball
    AIM_DEFENSE // player is on defense
} AIMode;

typedef struct
{
    AIMode          mode;
    Entity*         guarding;
    GFC_Vector3D    targetPos;
    float           decisionTimer;
} AIState;

typedef void (*PlayerBrain)(Entity* self, PlayerIntent* out);

typedef struct PlayerData_S
{
    int                     team;
    StateStack              states;
    PlayerBrain             brain;
    AIState                 aiState;            // regular inputs ignored by human players
    PowerupEffectType       activePowerupEffect;
    float                   powerupEffectTimer; // how long the powerup takes effect
    Uint8                   bonusPoints;        // bonusPoints for bonus points active powerup
    float                   dizzyTimer;
    GFC_Vector3D            launchPosition;
    GFC_Vector3D            launchVelocity;
    float                   airTime;
    float                   flightTime;
    GFC_Vector2D            facing;
    GFC_Vector2D            dashDirection;
    float                   dashTimer;
    float                   dashCooldown;
} PlayerData;

/**
 * @brief allocates space for a new player entity
 * @return pointer to player, NULL if error
 */
Entity* player_new(int team, PlayerBrain brain, GFC_Vector3D position);

/**
 * @brief actions the player should do
 * @param self the player
 */
void player_think(Entity* self);

/**
 * @brief the player to update
 * @param self the player
 */
void player_update(Entity* self, float deltaTime);

/**
 * @brief the player to free
 * @param self the player
 */
void player_free(Entity* self);

/**
 * @brief handles any player input actions
 * @param self the player you are controlling
 * @param out the act the player is about to perform
 */
void human_brain(Entity* self, PlayerIntent* out);

void human2_brain(Entity* self, PlayerIntent* out);

void player_states_update(Entity* self, const PlayerIntent* in);

PlayerState player_get_state(Entity* self);

/**
 * @brief function for player collision box
 */
GFC_Box player_collision_box(Entity* self);

Uint8 player_has_ball(Entity* self);

Entity* player_get();

void player_set_powerup(Entity* self, PowerupEffectType type, float duration);

Uint8 player_has_powerup(Entity* self, PowerupEffectType type);

void player_start_dunk(Entity* self, GFC_Vector3D rimPosition);

int player_give_points(Entity* player);

/**
 * @brief function for player movement
 * @param self the player to move
 * @param dir the direction player should move in
 */
void player_move(Entity* self, GFC_Vector2D dir, Uint8 turbo);

int player_jump(Entity* self);

void player_start_dunk(Entity* self, GFC_Vector3D rimPosition);

int player_shoot(Entity* self);

int player_pass(Entity* self, Entity* target);

int player_steal(Entity* self);

int player_contest(Entity* self);

void player_knockdown(Entity* player);

void player_on_ball_owner_changed(Entity* newOwner);

int player_get_count();

Entity* player_get_by_index(int i);

/**
* @brief iterates through the _playerCount and compares who is on *self's team
* @param self the player to compare the iterated player against
* @return the Entity that is your teammate, NULL otherwise
*/
Entity* player_get_teammate(Entity* self);

/**
* @brief iterates through the _playerCount and compares who is on *self's team
* @param self the player to compare the iterated player against
* @param which the team number, 0 for away, 1 for home
* @return the Entity that is the opponent, NULL otherwise
*/ 
Entity* player_get_opponent(Entity* self, int which);

Entity* player_get_controlled();

int player_get_team(Entity* self);

int player_is_human(Entity* self);

Uint8 player_slowmo_active();

#endif
