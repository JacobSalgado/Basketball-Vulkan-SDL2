#ifndef __GAMESTATE_H__
#define __GAMESTATE_H__

typedef enum
{
    GS_MENU,
    GS_PLAYING,
    GS_ROUND_OVER,
    GS_REPLAY,
    GS_MAX
} GameState;

typedef struct
{
    void (*enter)(void);
    void (*exit)(void);
    void (*update)(float deltaTime);
    void (*draw)(void);
} GameStateDef;

void gamestate_init(GameState start);

void gamestate_request(GameState next);

void gamestate_update(float deltaTime);

void gamestate_draw();

void gamestate_quit();

int gamestate_should_quit();

GameState gamestate_get_current();

GameState gamestate_get_previous();

#endif
