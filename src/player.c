#include <SDL.h>

#include "simple_logger.h"

#include "gfc_input.h"

#include "player.h"
#include "player_ai.h"
#include "basketball.h"
#include "backboard.h"
#include "collision.h"
#include "hazard.h"

#define TURBO_MULT 1.5f
#define STEAL_LOCKOUT 0.6f // seconds after a missed steal
#define STEAL_RANGE 3.0f
#define STEAL_CHANCE 35
#define RECOVERY_MOVE 0.4f // move speed scale during steal recovery
#define KNOCKDOWN_TIME 2.0f // when player is pushed down

#define DUNK_RANGE 120.0f
#define DUNK_TIME_BASE 0.45f
#define DUNK_TIME_PER_UNIT 0.004f
#define DUNK_REACH 10.0f
#define SUPERJUMP_MULT 1.5f

#define DASH_SPEED 250.0f
#define DASH_TIME 0.25f
#define DASH_COOLDOWN 1.0f

#define SLOWMO_SCALE 0.5f

#define MAX_PLAYERS 4

typedef struct
{
    const char* forward;
    const char* backward;
    const char* leftward;
    const char* rightward;
    const char* jump;
    const char* shoot;
    const char* pass;
    const char* dash;
} HumanControls;

static const HumanControls P1_CONTROLS = {
    "forward", "backward", "leftward", "rightward", "jump", "shoot", "pass", "dash"
};

static const HumanControls P2_CONTROLS = {
    "p2_forward", "p2_backward", "p2_leftward", "p2_rightward", "p2_jump", "p2_shoot", "p2_pass", "p2_dash"
};

void player_think(Entity* self);
void player_update(Entity* self, float deltaTime);
void player_free(Entity* self);
static float player_dist(Entity* a, Entity* b);

static Entity* _players[MAX_PLAYERS] = {0};
static int _playerCount = 0;
static int _possessionTeam = -1;

static float moveSpeed = 5; //

static GFC_Color player_team_color(int team)
{
    if (team == 0)
        return gfc_color(0.6f, 1.0f, 1.0f, 1.0f);
    return gfc_color(1.0f, 0.6f, 0.6f, 1.0f);
}

static float player_dist_to_rim(Entity* self)
{
    GFC_Vector3D rim = backboard_get_rim_position();
    float dx = rim.x - self->localPosition.x;
    float dy = rim.y - self->localPosition.y;
    return sqrtf(dx * dx + dy * dy);
}

// obtains the current state
static StateEntry* ps_current(StateStack* s)
{
    return &s->entries[s->top];
}

// resets the player stack. used for spawning, and new possessions
static void ps_reset(StateStack* s, PlayerState st)
{
    s->top = 0;
    s->entries[0].state = st;
    s->entries[0].timer = 0;
}

// change the current state
static void ps_change(StateStack* s, PlayerState st, float time)
{
    s->entries[s->top].state = st;
    s->entries[s->top].timer = time;
}

// interrupts the current state but will resume when this state pops
static void ps_push(StateStack* s, PlayerState st, float time)
{
    if (s->top >= PS_STACK_MAX - 1)
    {
        slog("player state stack full, ignoring push of %d", st);
        return;
    }
    s->top++;
    ps_change(s, st, time);
}

// end the interruption, back to the state underneath
static void ps_pop(StateStack* s)
{
    if (s->top > 0)
        s->top--;
}

static int player_team(Entity* e)
{
    if (!e) return 0;
    return ((PlayerData*)e->data)->team;
}

// 1 means the other team has the ball
static int player_on_defense(Entity* self)
{
    Entity* owner = ball_get_owner(get_game_ball());
    if (!self || !self->data || !owner || !owner->data) return 0;
    return player_team(owner) != player_team(self);
}

static void player_swap_control(Entity* fromPlayer, Entity* toPlayer)
{
    if (!fromPlayer || !toPlayer) return;

    PlayerData* fromPlayerData;
    PlayerData* toPlayerData = (PlayerData* ) toPlayer->data;
    PlayerBrain temporary;

    if (fromPlayer == toPlayer) return;
    if (player_is_human(fromPlayer) && player_is_human(toPlayer)) return; // don't switch two human players

    fromPlayerData = (PlayerData* ) fromPlayer->data;
    toPlayerData = (PlayerData* ) toPlayer->data;
    temporary = fromPlayerData->brain;
    fromPlayerData->brain = toPlayerData->brain;
    toPlayerData->brain = temporary;
    fromPlayerData->aiState.mode = AIM_NONE;
    toPlayerData->aiState.mode = AIM_NONE;
}

static Uint8 slowmo_against_team(int team)
{
    for (int i = 0; i < _playerCount; i++)
        if (player_team(_players[i]) != team && player_has_powerup(_players[i], POWERUP_SLOW_MOTION))
            return 1;
    return 0;
}

Uint8 player_slowmo_active()
{
    for (int i = 0; i < _playerCount; i++)
        if (player_has_powerup(_players[i], POWERUP_SLOW_MOTION)) return 1;
    return 0;
}

void player_on_ball_owner_changed(Entity* newOwner)
{
    Entity* human = player_get_controlled();
    Entity* teammate;
    int newTeam;

    if (!human || !newOwner || !newOwner->data) return;
    newTeam = player_team(newOwner);

    if (newTeam == player_team(human))
        player_swap_control(human, newOwner);
    else if (newTeam != _possessionTeam)
    {
        teammate = player_get_teammate(human);
        if (teammate && player_dist(teammate, newOwner) < player_dist(human, newOwner))
            player_swap_control(human, teammate);
    }
    _possessionTeam = newTeam;
}

static void player_apply_modifier(Entity* self, PlayerIntent* intent)
{
    if (!self || !self->data || !intent) return;
    PlayerData* playerData = (PlayerData*)self->data;

    if (playerData->dizzyTimer > 0)
    {
        intent->move.x = -intent->move.x;
        intent->move.y = -intent->move.y;
    }
    // TODO: Other types of power up effects go here
}

static PlayerState player_ground_state(Entity* self, const PlayerIntent* in)
{
    if (player_on_defense(self))
        return PS_GUARDING;

    if (fabsf(in->move.x) > 0.01f || fabsf(in->move.y) > 0.01f)
        return PS_MOVING;

    return PS_IDLE;
}

static float player_dist(Entity* a, Entity* b)
{
    float dx = a->localPosition.x - b->localPosition.x;
    float dy = a->localPosition.y - b->localPosition.y;
    return sqrtf(dx * dx + dy * dy);
}

PlayerState player_get_state(Entity* self)
{
    PlayerData* playerData;
    if (!self || !self->data) return PS_IDLE;
    playerData = (PlayerData* )self->data;
    return ps_current(&playerData->states)->state;
}

Entity* player_new(int team, PlayerBrain brain, GFC_Vector3D position)
{
    Entity* self;
    self = entity_new();

    if (!self)
    {
        slog("failed to create a new entity");
        return NULL;
    }
    PlayerData* playerData;

    playerData = gfc_allocate_array(sizeof(PlayerData), 1);
    if (!playerData)
    {
        slog("failed to allocate space for playerData!");
        return NULL;
    }

    playerData->activePowerupEffect = POWERUP_NONE;

    self->type = ENTITY_TYPE_PLAYER;
    self->model = model_load("models/player.model");
    self->parent = NULL;


    // has no parent entity so world and local positions are the same thing for the player
    self->localPosition = gfc_vector3d(0,0,15);
    self->localRotation = gfc_vector3d(0,0,0); // the y needs to be set to 90 in ubuntu, 0 on windows
    self->velocity = gfc_vector3d(0,0,0);
    self->localScale = gfc_vector3d(2.5,2.5,2.5);

    self->color = player_team_color(team);

    self->hidden = 0;

    self->data = playerData;

    self->think = player_think;
    self->update = player_update;
    self->free = player_free;

    playerData->team = team;
    playerData->brain = brain ? brain: ai_brain;
    ps_reset(&playerData->states, PS_IDLE);

    // has no parent entity so world and local positions are the same thing for the player
    //self->localPosition = gfc_vector3d(0,0,15);
    self->localPosition = position;
    self->localRotation = gfc_vector3d(0,90,0);
    self->velocity = gfc_vector3d(0,0,0);
    self->localScale = gfc_vector3d(2.5,2.5,2.5);

    if (_playerCount < MAX_PLAYERS)
        _players[_playerCount++] = self;
    else
        slog("CANNOT CREATE MORE PLAYERS, FULL");

    slog("player created: team %d, brain %s", team,
         playerData->brain == human_brain  ? "human"  :
         playerData->brain == human2_brain ? "human2" : "ai");

    slog("player created!!");
    return self;
}

void player_think(Entity* self)
{
    PlayerIntent intent = {0};
    PlayerData* playerData;
    if (!self || !self->data) return;
    playerData = (PlayerData*) self->data;
    if (!playerData->brain) return;

    playerData->brain(self, &intent);
    player_apply_modifier(self, &intent);
    player_states_update(self, &intent);
}

void player_update(Entity* self, float deltaTime)
{
    PlayerData* playerData;
    if (!self || !self->data) return;
    playerData = (PlayerData*) self->data;
    //slog("position x:%f y:%f", self->localPosition.x, self->localPosition.y);

    if (slowmo_against_team(playerData->team))
    {
        deltaTime *= SLOWMO_SCALE;
        self->color = gfc_color(0.6f, 0.7, 1.0f, 1.0f);
    }
    else
        self->color = GFC_COLOR_WHITE;

    // powerup timers
    if (playerData->powerupEffectTimer > 0)
    {
        playerData->powerupEffectTimer -= deltaTime;
        if (playerData->powerupEffectTimer <= 0)
        {
            slog("powerup expired");
            playerData->activePowerupEffect = POWERUP_NONE;
            playerData->powerupEffectTimer  = 0;
        }
    }

    if (playerData->dizzyTimer <= 0 && !player_has_powerup(self, POWERUP_INVINCIBILITY) && hazard_at(self->localPosition, HAZARD_DIZZY))
    {
        slog("DIZZY! controls inverted for %.1f seconds", hazard_get_duration(HAZARD_DIZZY));
        playerData->dizzyTimer = hazard_get_duration(HAZARD_DIZZY);
    }

    // dizzy hazard timer timer
    if (playerData->dizzyTimer > 0)
    {
        playerData->dizzyTimer -= deltaTime;
        if (playerData->dizzyTimer <= 0)
            slog("DIZZINESS wore off ...");
    }

    // current state info
    StateEntry* currentState = ps_current(&playerData->states);
    if (currentState->timer > 0)
        currentState->timer -= deltaTime;

    if (playerData->dashCooldown > 0)
        playerData->dashCooldown -= deltaTime;

    if (playerData->dashTimer > 0)
    {
        playerData->dashTimer -= deltaTime;
        self->velocity.x = playerData->dashDirection.x * DASH_SPEED;
        self->velocity.y = playerData->dashDirection.y * DASH_SPEED;

        // knock over any opponent we run into
        for (int i = 0; i < _playerCount; i++)
        {
            Entity *other = _players[i];
            if (other == self || player_team(other) == playerData->team) continue;
            if (player_get_state(other) == PS_KNOCKED_DOWN) continue;
            if (!check_entity_collision(self, other)) continue;

            if (player_has_ball(other)) ball_detach(get_game_ball());
            player_knockdown(other);              // already skips invincible players
            slog("DASH HIT!");
        }
    }

    // dunking
    if (currentState->state == PS_DUNKING)
    {
        float time;
        playerData->airTime += deltaTime;
        time = playerData->airTime;

        self->localPosition.x = playerData->launchPosition.x + playerData->launchVelocity.x * time;
        self->localPosition.y = playerData->launchPosition.y + playerData->launchVelocity.y * time;
        self->localPosition.z = playerData->launchPosition.z + playerData->launchVelocity.z * time
        - 0.5f * GRAVITY * time * time;
        self->velocity.x = playerData->launchVelocity.x;
        self->velocity.y = playerData->launchVelocity.y;
        self->velocity.z = playerData->launchVelocity.z - GRAVITY * time;

        if (time >= playerData->flightTime)
        {
            if (player_has_ball(self))
                ball_dunk(get_game_ball(), backboard_get_rim_position());
            self->velocity = gfc_vector3d(0,0,0);
            ps_change(&playerData->states, PS_JUMPING, 0);
        }
    }
    else
    {
        self->localPosition.x += self->velocity.x * deltaTime;
        self->localPosition.y += self->velocity.y * deltaTime;
        self->localPosition.z += self->velocity.z * deltaTime;
        self->velocity.x *= FRICTION;
        self->velocity.y *= FRICTION;
    }

    // countdonw for ai player to make decisions
    if (playerData->aiState.decisionTimer > 0)
        playerData->aiState.decisionTimer -= deltaTime;

    //slog("player worldPosition: %f %f %f", self->worldPosition.x, self->worldPosition.y, self->worldPosition.z);
    //slog("player localPosition: %f %f %f", self->localPosition.x, self->localPosition.y, self->localPosition.z);
}

void player_states_update(Entity* self, const PlayerIntent* in)
{
    PlayerData* playerData;
    StateEntry* currentState;
    Uint8 hasBall;

    if (!self || !self->data || !in) return;
    playerData = (PlayerData*)self->data;
    currentState = ps_current(&playerData->states);
    hasBall = player_has_ball(self);

    switch (currentState->state)
    {
        case PS_IDLE:
        case PS_MOVING:
        case PS_GUARDING:
        if (fabsf(in->move.x) > 0.01f || fabsf(in->move.y) > 0.01f)
            playerData->facing = in->move; // to remember direction player is facing
        if (in->dash && player_has_powerup(self, POWERUP_DASH) && playerData->dashCooldown <= 0 && (playerData->facing.x != 0 || playerData->facing.y != 0))
        {
            float length = sqrtf(playerData->facing.x * playerData->facing.x + playerData->facing.y * playerData->facing.y);
            playerData->dashDirection = gfc_vector2d(playerData->facing.x / length, playerData->facing.y / length);
            playerData->dashTimer = DASH_TIME;
            playerData->dashCooldown = DASH_COOLDOWN;
            slog("DASH!!");
        }
            player_move(self, in->move, in->turbo);

            if (in->jump && player_jump(self))
            {
                if (player_get_state(self) != PS_DUNKING)
                    ps_change(&playerData->states, PS_JUMPING, 0);
                break;
            }
            if (in->block && player_contest(self))
            {
                ps_change(&playerData->states, PS_CONTESTING, 0);
                break;
            }
            if (in->steal && !hasBall && !player_steal(self))
            {
                ps_change(&playerData->states, PS_STEAL_RECOVERY, STEAL_LOCKOUT); // missed steal to punish spamming
                break;
            }
            if (in->pass && hasBall)
            {
                player_pass(self, NULL); // ground pass, no state change
            }
            ps_change(&playerData->states, player_ground_state(self, in), 0);
            break;
        case PS_JUMPING:
            if (in->shoot && player_shoot(self))
            {
                ps_change(&playerData->states, PS_SHOOTING, 0);
                break;
            }
            if (in->pass && hasBall)
                player_pass(self, NULL); // jump pass
            if (self->onGround)
                ps_change(&playerData->states, PS_IDLE, 0);
            break;
        case PS_SHOOTING:
        case PS_CONTESTING:
            if (self->onGround)
                ps_change(&playerData->states, PS_IDLE, 0);
            break;
        case PS_STEAL_RECOVERY:
        {
            GFC_Vector2D slow = gfc_vector2d(in->move.x * RECOVERY_MOVE, in->move.y * RECOVERY_MOVE);
            player_move(self, slow, 0);
            if (currentState->timer <= 0)
                ps_change(&playerData->states, player_ground_state(self, in), 0);
            break;
        }
        case PS_STUNNED:
        case PS_KNOCKED_DOWN:
            // intent ignored entirely
            if (currentState->timer <= 0)
            {
                if (currentState->state == PS_KNOCKED_DOWN)
                    self->localRotation.x = 0; // revert back to standing position
                ps_pop(&playerData->states);
            }
            break;
        case PS_DUNKING:
            break;
        default:
            break;
    }
}

void player_free(Entity* self)
{
    if (!self) return;
    int i;

    for (i = 0; i < _playerCount; i++)
    {
        if (_players[i] != self) continue;
        _players[i] = _players[--_playerCount]; // -- decrements first
        _players[_playerCount] = NULL;
        break;
    }
    /*if (self->data)
    {
        free(self->data);
        self->data = NULL;
    }*/
}

static void read_human_input(Entity* self, PlayerIntent* out, const HumanControls* controls)
{
    int onDefense = player_on_defense(self);

    out->move.x = (float)gfc_input_command_down(controls->leftward) - (float)gfc_input_command_down(controls->rightward);
    out->move.y = (float)gfc_input_command_down(controls->backward) - (float)gfc_input_command_down(controls->forward);

    out->dash = gfc_input_command_pressed(controls->dash);

    if (onDefense)
    {
        out->block = gfc_input_command_pressed(controls->jump);
        out->steal = gfc_input_command_pressed(controls->pass);
    }
    else
    {
        out->jump = gfc_input_command_pressed(controls->jump);
        out->shoot = gfc_input_command_pressed(controls->shoot);
        out->pass = gfc_input_command_pressed(controls->pass);
    }
}

void human_brain(Entity* self, PlayerIntent* out)
{
    if (!self || !out) return;
    read_human_input(self, out, &P1_CONTROLS);
}

void human2_brain(Entity* self, PlayerIntent* out)
{
    if (!self || !out) return;
    {
        read_human_input(self, out, &P2_CONTROLS);
    }
}

Uint8 player_has_ball(Entity* self)
{
    return ball_get_owner(get_game_ball()) == self;
}

Entity* player_get()
{
    return player_get_controlled();
}

void player_set_powerup(Entity* self, PowerupEffectType type, float duration)
{
    slog("player set powerup called!");
    PlayerData* playerData;
    if (!self || !self->data) return;
    playerData = (PlayerData*) self->data;

    playerData->activePowerupEffect = type;
    playerData->powerupEffectTimer = duration;
    slog("powerup %d active for %.1f seconds", type, duration);

    if (type == POWERUP_BONUS_POINTS)
    {
        playerData->bonusPoints = 3 + rand() % 3; // 3, 4, or 5
        slog("bonus points! next made shot is worth %d", playerData->bonusPoints);
    }
}

Uint8 player_has_powerup(Entity* self, PowerupEffectType type)
{
    PlayerData* playerData;
    if (!self || !self->data) return 0;
    playerData = (PlayerData*)self->data;
    return (playerData->activePowerupEffect == type && playerData->powerupEffectTimer > 0);
}

int player_give_points(Entity* player)
{
    PlayerData* playerData;
    int points = 2;
    if (!player || !player->data) return points;
    playerData = (PlayerData*)player->data;

    if (player_has_powerup(player, POWERUP_BONUS_POINTS))
    {
        points = playerData->bonusPoints;
        playerData->activePowerupEffect = POWERUP_NONE;
        playerData->powerupEffectTimer = 0;
        playerData->bonusPoints = 0;
    }
    return points;
}

void player_move(Entity* self, GFC_Vector2D dir, Uint8 turbo)
{
    float speed = turbo ? moveSpeed * TURBO_MULT : moveSpeed;
    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);

    if (len > 1.0f) // this makes it so diagonal movement isn't faster
    {
        dir.x /= len;
        dir.y /= len;
    }

   self->velocity.x += speed * dir.x;
   self->velocity.y += speed * dir.y;
}

int player_jump(Entity* self)
{
    if (!self || !self->onGround) return 0;
    float jump_vel = JUMP_VELOCITY;

    if (player_has_powerup(self, POWERUP_SUPERJUMP))
    {
        if (player_has_ball(self) && player_dist_to_rim(self) <= DUNK_RANGE)
        {
            player_start_dunk(self, backboard_get_rim_position());
            return 1;
        }
        jump_vel *= SUPERJUMP_MULT;
    }
    self->velocity.z = jump_vel;
    self->onGround = 0;
    if (player_has_ball(self))
        ball_gather(get_game_ball());
    return 1;
}

int player_shoot(Entity* self)
{
    if (!self || !player_has_ball(self)) return 0;
    if (self->onGround) return 0;

    ball_jumpshot(get_game_ball(), backboard_get_rim_position());
    return 1;
}

void player_start_dunk(Entity* self, GFC_Vector3D rimPosition)
{
    if (!self) return;
    PlayerData* playerData;
    if (!self->data) return;
    playerData = (PlayerData*)self->data;

    GFC_Vector3D target, delta, vel;
    float horizontal, T;

    target = rimPosition;
    target.z -= DUNK_REACH;

    gfc_vector3d_sub(delta, target, self->localPosition);
    horizontal = sqrtf(delta.x * delta.x + delta.y * delta.y);
    T = DUNK_TIME_BASE + DUNK_TIME_PER_UNIT * horizontal;

    vel.x = delta.x / T;
    vel.y = delta.y / T;
    vel.z = (delta.z + 0.5f * GRAVITY * T * T) / T;

    playerData->launchPosition = self->localPosition;
    playerData->launchVelocity = vel;
    playerData->airTime = 0.0f;
    playerData->flightTime = T;

    self->velocity = vel;
    self->onGround = 0;
    ball_gather(get_game_ball());
    ps_change(&playerData->states, PS_DUNKING, 0);
    slog("SUPER JUMP DUNK! flight %.2fs over %.1f units", T, horizontal);
}

void ball_give_to(Entity* ball, Entity* player)
{
    BallData* bd;
    if (!ball || !ball->data || !player) return;
    bd = (BallData*)ball->data;
    ball_detach(ball);
    bd->pickupCooldown = 0;           // detach sets a cooldown, bypass it
    ball_attach(ball, player);
    player_on_ball_owner_changed(player);   // skip if ball_attach already calls this
}

int player_pass(Entity* self, Entity* target)
{
    PlayerState targetState;
    if (!self || !player_has_ball(self))
        return 0;
    if (!target)
        target = player_get_teammate(self);
    if (!target) return 0;

    targetState = player_get_state(target);
    if (targetState == PS_KNOCKED_DOWN || targetState == PS_STUNNED)
        return 0; // don't pass to someone who can't catch

    ball_give_to(get_game_ball(), target); // release + send toward the receiver
    return 1;
}

int player_steal(Entity* self)
{
    Entity* owner = ball_get_owner(get_game_ball());
    if (!self || !owner || !player_on_defense(self)) return 0;
    if (player_dist(self, owner) > STEAL_RANGE) return 0;
    if (player_has_powerup(owner, POWERUP_INVINCIBILITY)) return 0;

    // if (rand() % 100 >= STEAL_CHANCE) return 0;

    ball_give_to(get_game_ball(), self); // switch owner
    return 1;

    return 0;
}

int player_contest(Entity* self)
{
    if (!self || !self->onGround) return 0;
    self->velocity.z = JUMP_VELOCITY;
    self->onGround = 0;
    return 1;
}

void player_knockdown(Entity* self)
{
    PlayerData* playerData;
    if (!self || !self->data) return;
    playerData = (PlayerData*)self->data;

    if (player_has_powerup(self, POWERUP_INVINCIBILITY)) return;

    if (player_get_state(self) == PS_KNOCKED_DOWN)
    {
        ps_current(&playerData->states)->timer = KNOCKDOWN_TIME;
        return;
    }

    self->localRotation.x = 45; // visual to make player look like they fall over
    self->velocity.x = 0;
    self->velocity.y = 0;
    ps_push(&playerData->states, PS_KNOCKED_DOWN, KNOCKDOWN_TIME);
}

Entity* player_get_teammate(Entity* self)
{
    if (!self) return NULL;

    int i;
    for (i = 0; i < _playerCount; i++)
    {
        if (_players[i] != self && player_team(_players[i]) == player_team(self))
            return _players[i];
    }
    return NULL;
}

Entity* player_get_opponent(Entity* self, int which)
{
    int i;
    int found = 0;

    for (i = 0; i < _playerCount; i++)
    {
       if (player_team(_players[i]) == player_team(self)) continue;
       if (found == which)
           return _players[i];
       found++;
    }
    return NULL;
}

Entity* player_get_controlled()
{
    int i;
    for (i = 0; i < _playerCount; i++)
    {
        if (((PlayerData*)_players[i]->data)->brain == human_brain)
            return _players[i];
    }
    return NULL;
}

int player_get_count()
{
    return _playerCount;
}

Entity* player_get_by_index(int i)
{
    if (i < 0 || i >= _playerCount) return NULL;
    return _players[i];
}

int player_get_team(Entity* self)
{
    return player_team(self);
}

int player_is_human(Entity* self)
{
    if (!self) return 0;
    PlayerData* playerData;
    if (!self->data) return 0;
    playerData = (PlayerData*)self->data;
    PlayerBrain brain = ((PlayerData*)self->data)->brain;
    return(brain == human_brain || brain == human2_brain);
}
