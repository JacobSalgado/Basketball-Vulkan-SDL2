#include "simple_logger.h"

#include "gfc_types.h"

#include "player.h"
#include "player_ai.h"
#include "basketball.h"
#include "backboard.h"
#include "game_physics.h"

#define AI_SHOOT_RANGE 60.0f
#define AI_STEAL_RANGE 20.0f
#define AI_BLOCK_RANGE 25.0f
#define AI_STEAL_COOLDOWN 1.0f

static GFC_Vector2D ai_direction_to(Entity* self, GFC_Vector3D target, float stopDistance)
{
    float distanceX = target.x - self->localPosition.x;
    float distanceY = target.y - self->localPosition.y;
    float length = sqrtf(distanceX * distanceX + distanceY * distanceY);
    if (length < stopDistance || length == 0)
        return gfc_vector2d(0,0);

    return gfc_vector2d(distanceX / length, distanceY / length);
}

/// distance of one entity to a position on the court
static float ai_distance(Entity* a, GFC_Vector3D b)
{
    float distanceX = a->localPosition.x - b.x;
    float distanceY = a->localPosition.y - b.y;

    return sqrtf(distanceX * distanceX + distanceY * distanceY);
}

/// nearest player on the other team
static Entity* ai_closest_opponent(Entity* self)
{
    if (!self) return;
    
    Entity* ball;
    Entity* owner;

    Entity* teammate = player_get_teammate(self);
    //Entity* opponent = player_get_opponent(self);
}

/// distance to the nearest defender; bigger = more open
static float ai_openness(Entity* who)
{
    if (!who) return;
    //TODO: compare the distance between the teammate and the opponent. If the teammate is x distance from their opponent,
    // gauge that value and then return how open they are 
}

/// the only way modes change
static void ai_set_mode(Entity* self, AIMode mode)
{
    if (!self) return;
    PlayerData* playerData;
    if (!self->data) return;
    playerData = (PlayerData*)self->data;

    AIState* ai;
    ai = &playerData->aiState;

    Entity* ball;
    Entity* owner;

    ball = get_game_ball();
    if (!ball) return; // check
    owner = ball_get_owner(ball);

    if (!owner)
        ai->mode = AIM_LOOSE_BALL;
    else if (owner == self)
        ai->mode = AIM_OFFENSE_BALL;
    else if (player_get_team(owner) == playerData->team)
        ai->mode = AIM_OFFENSE_SUPPORT;
    else
        ai->mode = AIM_DEFENSE;
}

void ai_brain(Entity* self, PlayerIntent* out)
{
    GFC_Vector3D rim;

    if (!self || !out) return;
    PlayerData* playerData;
    if (!self->data) return;
    playerData = (PlayerData*)self->data;

    AIState* ai;
    ai = &playerData->aiState;

    Entity* ball;
    Entity* owner;

    ball = get_game_ball();
    if (!ball) return;
    owner = ball_get_owner(ball);
    rim = backboard_get_rim_position();

    ai_set_mode(self, ai->mode);

    switch (ai->mode)
    {
        case AIM_LOOSE_BALL:
            out->move = ai_direction_to(self, ball->localPosition, 0);
            break;

        case AIM_OFFENSE_BALL:
            if (ai_distance(self, rim) > AI_SHOOT_RANGE)
            {
                out->move = ai_direction_to(self, rim, AI_SHOOT_RANGE);
            }
            else if (self->onGround)
            {
                out->jump = 1;
                // releases between 70% and 100% of the way to the apex, so that the AI misses sometimnes
                ai->decisionTimer = (JUMP_VELOCITY / GRAVITY) * (0.7f + 0.3f * gfc_crandom());
            }
            else if (ai->decisionTimer <= 0)
            {
                out->shoot = 1;
            }
            break;

        case AIM_OFFENSE_SUPPORT:
        {
            // teammate tries to get open on the opposite side of the rim from the ball
            float side;
            if (owner->localPosition.x > rim.x)
                side = -1.0f;
            else
                side = 1.0f;

            GFC_Vector3D spot = gfc_vector3d(rim.x + side * 40.0f, rim.y + 40.0f, 0);
            out->move = ai_direction_to(self, spot, 5.0f);
            break;
        }

        case AIM_DEFENSE:
        {
            // guard the ball owner if no teammate is close, else another opponent teammate
            Entity* teammate = player_get_teammate(self);
            Entity* guard = owner;
            if (teammate && ai_distance(teammate, owner->localPosition) < ai_distance(self, owner->localPosition))
            {
                if (player_get_opponent(self, 0) == owner)
                    guard = player_get_opponent(self, 1);
                else
                    guard = player_get_opponent(self, 0);
            }

            if (!guard) guard = owner;
            ai->guarding = guard;

            // standing between opponent and rim
            GFC_Vector3D guardingPosition = guard->localPosition;
            GFC_Vector3D spot = gfc_vector3d(guardingPosition.x + (rim.x - guardingPosition.x) * 0.2f,
                                             guardingPosition.y + (rim.y - guardingPosition.y) * 0.2f, 0);
            out->move = ai_direction_to(self, spot, 3.0f);

            if (guard == owner)
            {
                float distance = ai_distance(self, owner->localPosition);
                if (!owner->onGround && distance < AI_BLOCK_RANGE)
                    out->block = 1;
                else if (distance < AI_STEAL_RANGE && ai->decisionTimer <= 0)
                {
                    out->steal = 1;
                    ai->decisionTimer = AI_STEAL_COOLDOWN; // NO SPAMMING STEALS
                }
            }
            break;
        }
        default:
            break;
    }
}
