#include "simple_logger.h"

#include "input.h"

static Uint8 current[SDL_NUM_SCANCODES];
static Uint8 previous[SDL_NUM_SCANCODES];

void input_update()
{
    memcpy(previous, current, SDL_NUM_SCANCODES);
    memcpy(current, SDL_GetKeyboardState(NULL), SDL_NUM_SCANCODES);
}

int key_pressed(SDL_Scancode key)
{
    return current[key] && !previous[key];
}

int key_down(SDL_Scancode key)
{
    return current[key];
}
