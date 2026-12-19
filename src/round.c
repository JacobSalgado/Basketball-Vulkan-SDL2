#include "simple_logger.h"

#include "gfc_input.h"
#include "gf3d_vgraphics.h"

#include "entity.h"
#include "level.h"
#include "player.h"
#include "basketball.h"
#include "collision.h"
#include "score.h"
#include "audio.h"
#include "ui.h"
#include "gamestate.h"
#include "round.h"

#define ROUND_LENGTH 120.0f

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
}

static void round_camera()
{
    Entity* camera = player_get_controlled();
    GFC_Matrix4 *view = gf3d_vgraphics_get_view_matrix();
    if (!camera || !view) return;
    gfc_matrix4_view(
        *view,
        gfc_vector3d(camera->localPosition.x, camera->localPosition.y + 100, camera->localPosition.z + 15), // position
        camera->localPosition,
        gfc_vector3d(0, 0, 1));
}

void round_enter()
{
    Level* level = level_get_current();

    round_reset();
    memset(&stats, 0, sizeof(stats));
    timeLeft = ROUND_LENGTH;

    // TODO: buzzer sound to implement
}

void round_exit()
{

}

void round_update(float deltaTime)
{
    static int logged = 0;
    if (!logged) { slog("controllers: %d", gfc_input_controller_get_count()); logged = 1; }
    gfc_input_controller_slog(0);   // logs whichever buttons/axes are active on controller 0

    GFC_TextWord name;
    static GFC_TextWord lastName = "";

    // TEMP in round_update
    if (gfc_input_command_pressed("p2_jump"))  slog("P2 TEST: jump");
    if (gfc_input_command_pressed("p2_shoot")) slog("P2 TEST: shoot");
    if (gfc_input_command_pressed("p2_pass"))  slog("P2 TEST: pass");
    if (gfc_input_command_down("p2_forward"))  slog("P2 TEST: stick up");
    if (gfc_input_command_down("p2_leftward")) slog("P2 TEST: stick left");

    // raw button indices
    for (Uint32 b = 0; b < 20; b++)
        if (gfc_input_controller_button_pressed_by_index(0, b))
            slog("P2 TEST: button index %u pressed", b);

    // mapped names (buttons + sticks), logged only when it changes
    if (gfc_input_get_active_controller_input(name, 0))
    {
        if (strcmp(name, lastName) != 0)
        {
            slog("P2 TEST: active input '%s'", name);
            gfc_word_cpy(lastName, name);
        }
    }
    else lastName[0] = '\0';

    entity_system_think();
    entity_system_update(deltaTime);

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

    timeLeft -= deltaTime;
    if (timeLeft <= 0)
    {
        timeLeft = 0;
        //TODO: put buzzer sound
        gamestate_request(GS_ROUND_OVER);
    }
}

void round_draw()
{
    GFC_TextLine buffer;
    int time = (int)timeLeft;

    level_draw(level_get_current());
    entity_system_draw();

    gfc_line_sprintf(buffer, "%d:%02d", time / 60, time % 60);
    ui_text(buffer, 600, 10, GFC_COLOR_WHITE);

    gfc_line_sprintf(buffer, "Score: %d", score_get());
    ui_text(buffer, 10, 10, GFC_COLOR_WHITE);
}
