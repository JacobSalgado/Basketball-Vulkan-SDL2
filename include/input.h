#ifndef __INPUT_H__
#define __INPUT_H__

#include <SDL.h>

void input_update();

int key_pressed(SDL_Scancode key);

int key_down(SDL_Scancode key);

#endif
