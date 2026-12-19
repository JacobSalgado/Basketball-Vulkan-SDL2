#include "simple_logger.h"

#include "gf2d_sprite.h"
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

static SJson* _levelList = NULL;
static int _levelCount = 0;
static int _levelIndex = 0;

static Sprite* _menuBackground =NULL;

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

static const char* level_list_get(int i, const char* key)
{
    return sj_object_get_value_as_string(sj_array_get_nth(_levelList, i), key);
}

void menu_enter()
{
    if (!_menuBackground)
        _menuBackground = gf2d_sprite_load_image("images/menu.jpg");

    if (_menuMusic < 0)
        _menuMusic = audio_load_music("audio/menu.mp3");
    audio_stop_music();
    if (_menuMusic >= 0)
        audio_play_music(_menuMusic);

    if (!_levelList)
    {
        SJson* json = sj_load("levels/levels.json");
        _levelList = sj_object_get_value(json, "levels");
        _levelCount = sj_array_get_count(_levelList);
    }
}

void menu_exit()
{

}

void menu_update(float deltaTime)
{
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
    if (_menuBackground)
        gf2d_sprite_draw_image(_menuBackground, gfc_vector2d(0,0));

    gf2d_font_draw_line_tag("BASKETBALL JAM", FT_Score, GFC_COLOR_ORANGE, gfc_vector2d(480, 200));

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        GFC_Color color;
        if (i == selected)
            color = GFC_COLOR_YELLOW;
        else
            color = GFC_COLOR_WHITE;

        ui_text(buttons[i].label, buttons[i].rect.x, buttons[i].rect.y, color);
    }
    gf2d_mouse_draw();
}
