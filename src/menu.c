#include "simple_logger.h"

#include "input.h"
#include "ui.h"
#include "gamestate.h"
#include "audio.h"

#define OPTION_COUNT 2

static const char* options[] = {"Play", "Quit"};

static int selected = 0;

static void activate(int index)
{
    switch(index) {
        case 0:
            //gamestate_request(GS_PLAYING);
            break;
        case 1:
            //gamestate_quit();
            break;
    }
}

void menu_enter()
{
    selected = 0;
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
}

void menu_draw()
{
    ui_text("BASKETBALL JAM", 500, 200, gfc_color(1, 0.5, 0, 1));

    for (int i = 0; i < OPTION_COUNT; i++)
    {
        GFC_Color color;
        if (i == selected)
        {
            color = gfc_color(1,1,0,1);
        }
        else
        {
            color = gfc_color(1,1,1,1);
        }

        ui_text(options[i], 560, 350 + i * 60, color);
    }
}
