#include "simple_logger.h"

#include "gf2d_font.h"
#include "gf3d_vgraphics.h"
#include "gf2d_mouse.h"

#include "entity.h"
#include "level.h"
#include "audio.h"
#include "input.h"
#include "ui.h"
#include "gamestate.h"
#include "menu.h"

#define OPTION_COUNT 2

typedef struct
{
    const char* label;
    GFC_Rect    rect;
} MenuButton;

static MenuButton buttons[] =
{
    {"Play", {540, 340, 200, 50}},
    {"Quit", {540, 410, 200, 50}},
};

static int selected = 0;
static int _menuMusic = -1;

static void activate(int index)
{
    switch(index) {
        case 0:
            gamestate_request(GS_PLAYING);
            break;
        case 1:
            gamestate_quit();
            break;
    }
}

void menu_enter()
{
    GFC_Matrix4* view = gf3d_vgraphics_get_view_matrix();

    selected = 0;
    entity_clear_all();

    // fixed camera looking at court
    if (view)
    {
        gfc_matrix4_view(*view, gfc_vector3d(0, 200, 120), gfc_vector3d(0, 0, 0), gfc_vector3d(0, 0, 1));
    }

    if (_menuMusic < 0)
        _menuMusic = audio_load_music("audio/menu.mp3");
    audio_stop_music();
    if (_menuMusic >= 0)
        audio_play_music(_menuMusic);
}

void menu_exit()
{

}

void menu_update(float deltaTime)
{
    if (key_pressed(SDL_SCANCODE_UP) || key_pressed(SDL_SCANCODE_W))
        selected = (selected - 1 + OPTION_COUNT) % OPTION_COUNT;

    if (key_pressed(SDL_SCANCODE_DOWN) || key_pressed(SDL_SCANCODE_S))
        selected = (selected + 1) % OPTION_COUNT;

    if (key_pressed(SDL_SCANCODE_RETURN) || key_pressed(SDL_SCANCODE_SPACE))
        activate(selected);

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        if (!gf2d_mouse_in_rect(buttons[i].rect)) continue;
        selected = i;
        if (gf2d_mouse_button_pressed(0)) // left click
            activate(i);
    }
}

void menu_draw()
{
    static int logged = 0;
    if (!logged)
    {
        slog ("menu_draw running!!!");
        logged = 1;
    }
    level_draw(level_get_current());

    gf2d_font_draw_line_tag("BASKETBALL JAM", FT_Score, GFC_COLOR_BLACK, gfc_vector2d(480, 200));

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        GFC_Color color;
        if (i == selected)
            color = gfc_color(1,1,0,1);
        else
            color = GFC_COLOR_BLACK;

        ui_text(buttons[i].label, buttons[i].rect.x, buttons[i].rect.y, color);
    }
    gf2d_mouse_draw();
}
