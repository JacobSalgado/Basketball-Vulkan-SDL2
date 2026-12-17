#ifndef __GAMESTATE_H__
#define __GAMESTATE_H__

typedef enum
{
    GS_MENU,
    GS_PLAYING,
    GS_ROUND_OVER,
    GS_MAX
} GameState;

typedef struct
{
    void (*enter)(void);
    void (*exit)(void);
    void (*update)(float deltaTime);
    void (*draw)(void);
} GameStateDef;

void gamestate_init(GameStateStatus start);

void gamestate_request(GameStateStatus next);

void gamestate_update(float deltaTime);

void gamestate_draw(void);

int gamestate_quit(void);

#endif
