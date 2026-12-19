#include "simple_logger.h"

#include "gfc_input.h"
#include "gf2d_font.h"
#include "gf2d_mouse.h"

#include "entity.h"
#include "level.h"
#include "score.h"
#include "round.h"
#include "ui.h"
#include "gamestate.h"
#include "results.h"

#define OPTION_COUNT 2

typedef struct
{
    const char* label;
    GFC_Rect    rect;
} ResultsButton;

static ResultsButton buttons[] =
{
    {"Restart", {540, 410, 200, 50}},
    {"Main Menu", {540, 480, 200, 50}},
};

static int selected = 0;
static Sprite* _resultsBackground = NULL;

void results_enter()
{
    selected = 0;
    if (!_resultsBackground)
        _resultsBackground = gf2d_sprite_load_image("images/results.jpg");
}

void results_exit()
{

}

void results_update(float deltaTime)
{
    if (gfc_input_command_pressed("forward"))
        selected = (selected - 1 + OPTION_COUNT) % OPTION_COUNT;
    if (gfc_input_command_pressed("backward"))
        selected = (selected + 1) % OPTION_COUNT;
    if (gfc_input_command_pressed("jump"))
        gamestate_request(selected == 0 ? GS_PLAYING : GS_MENU);

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        if (!gf2d_mouse_in_rect(buttons[i].rect)) continue;
        selected = i;
        if (gf2d_mouse_button_pressed(0)) // left click
            gamestate_request(i == 0 ? GS_PLAYING : GS_MENU);
    }
}

void results_draw()
{
    GFC_TextLine buf;
    RoundStats *s = round_get_stats();

    if (_resultsBackground)
        gf2d_sprite_draw_image(_resultsBackground, gfc_vector2d(0,0));

    int s1 = score_get(0), s2 = score_get(1);
    const char *winner;
    if (s1 > s2)
        winner = "AWAY WINS!";
    else if (s2 > s1)
        winner = "HOME WINS!";
    else
        winner = "TIE GAME";

    gf2d_font_draw_line_tag((char*)winner, FT_Score, GFC_COLOR_LIGHTGREEN, gfc_vector2d(480, 150));

    gfc_line_sprintf(buf, "AWAY: %d    HOME: %d", s1, s2);
    ui_text(buf, 480, 230, GFC_COLOR_WHITE);

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        GFC_Color color;
        if (i == selected)
            color = gfc_color(1, 1, 0, 1);
        else
            color = GFC_COLOR_WHITE;

        ui_text(buttons[i].label, buttons[i].rect.x, buttons[i].rect.y, color);
    }
    gf2d_mouse_draw();
}
