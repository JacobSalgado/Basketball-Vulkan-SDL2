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
    {"Restart", {540, 340, 200, 50}},
    {"Main Menu", {540, 410, 200, 50}},
};

static int selected = 0;

void results_enter()
{
    selected = 0;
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

    level_draw(level_get_current());
    entity_system_draw();

    gf2d_font_draw_line_tag("ROUND OVER", FT_H1, GFC_COLOR_WHITE, gfc_vector2d(500, 150));

    gfc_line_sprintf(buf, "Score: %d", score_get());
    ui_text(buf, 520, 240, GFC_COLOR_WHITE);
    gfc_line_sprintf(buf, "FG: %d/%d", s->shotsMade, s->shotsTaken);
    ui_text(buf, 520, 280, GFC_COLOR_WHITE);
    gfc_line_sprintf(buf, "Steals: %d  Blocks: %d", s->steals, s->blocks);
    ui_text(buf, 520, 320, GFC_COLOR_WHITE);

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        GFC_Color color = (i == selected) ? gfc_color(1, 1, 0, 1) : GFC_COLOR_WHITE;

        ui_text(buttons[i].label, buttons[i].rect.x, buttons[i].rect.y, color);
    }
    gf2d_mouse_draw();
}
