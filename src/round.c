#include "simple_logger.h"

#include "gfc_input.h"
#include "gf3d_vgraphics.h"

#include "entity.h"
#include "level.h"
#include "player.h"
#include "basketball.h"
#include "backboard.h"
#include "collision.h"
#include "score.h"
#include "audio.h"
#include "ui.h"
#include "gamestate.h"
#include "round.h"
#include "lighting.h"
#include "replay.h"
#include "particle.h"
#include "effects.h"

#define ROUND_LENGTH 120.0f

static GFC_Vector3D _cameraTarget;
static RoundStats stats;
static float timeLeft;
static int _buzzer = -1;

RoundStats* round_get_stats()
{
    return &stats;
}

float round_get_time_left()
{
    return timeLeft;
}

static void round_reset()
{
    entity_clear_all();
    score_reset();
    level_spawn_entities(level_get_current());
    replay_clear();
    particle_clear();
}

static void round_camera()
{
    GFC_Matrix4 *view = gf3d_vgraphics_get_view_matrix();
    Entity* ball = get_game_ball();
    GFC_Vector3D ballParent;

    if (!view || !ball) return;
    if (ball->parent)
        ballParent = ball->worldPosition;
    else
        ballParent = ball->localPosition;

    _cameraTarget.x += (ballParent.x - _cameraTarget.x) * 0.1f;
    _cameraTarget.y += (ballParent.y - _cameraTarget.y) * 0.1f;

    gfc_matrix4_view(
        *view,
        gfc_vector3d(_cameraTarget.x * 0.05f, _cameraTarget.y + 140, 100.0f), // behind + above
        _cameraTarget,
        gfc_vector3d(0, 0, 1));
}

void round_enter()
{
    if (gamestate_get_previous() == GS_REPLAY) return; // resuming round, not a new round

    Level* level = level_get_current();

    round_reset();
    memset(&stats, 0, sizeof(stats));
    timeLeft = ROUND_LENGTH;

    _cameraTarget = gfc_vector3d(0,0,0);

    // TODO: buzzer sound to implement
}

void round_exit()
{

}

void round_update(float deltaTime)
{
    entity_system_think();
    entity_system_update(deltaTime);
    lighting_update(deltaTime);

    particle_update(deltaTime);
    effects_update(deltaTime);

    GFC_Box court = collision_get_court();
    for (int i = 0; i < player_get_count(); i++)
    {
        Entity* player = player_get_by_index(i);
        collision_boundary(player, court);
        entity_check_collisions(player);
    }
    collision_boundary(get_game_ball(), court);

    round_camera();

    // debug restart
    if (gfc_input_key_pressed("r")) gamestate_request(GS_PLAYING);

    // instant replay test button
    if (gfc_input_key_pressed("p"))
        gamestate_request(GS_REPLAY);

    GFC_Vector3D rim = backboard_get_rim_position();
    if (gfc_input_key_pressed("1")) effect_made_burst(rim);
    if (gfc_input_key_pressed("2")) effect_green_release(rim);
    if (gfc_input_key_pressed("3")) effect_rim_fire(rim, 3.0f);

    timeLeft -= deltaTime;
    if (timeLeft <= 0)
    {
        timeLeft = 0;
        //TODO: put buzzer sound
        gamestate_request(GS_ROUND_OVER);
    }

    replay_record();
    static int t = 0;
    if (++t % GAME_FPS == 0)
        slog ("replay frames: %d", replay_frame_count());
}

void round_draw()
{
    GFC_TextLine buffer;
    int time = (int)timeLeft;

    level_draw(level_get_current());
    entity_system_draw();
    particle_draw();

    gfc_line_sprintf(buffer, "AWAY: %d", score_get(0));
    ui_text(buffer, 30, 10, GFC_COLOR_LIGHTBLUE); // blue, left

    gfc_line_sprintf(buffer, "%d:%02d", time / 60, time % 60);
    ui_text(buffer, 920, 10, GFC_COLOR_WHITE); // clock, center

    gfc_line_sprintf(buffer, "HOME: %d", score_get(1));
    ui_text(buffer, 1600, 10, GFC_COLOR_LIGHTRED); // red, right
}
