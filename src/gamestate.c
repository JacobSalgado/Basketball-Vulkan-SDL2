#include "simple_logger.h"

#include "gamestate.h"

static GameState current;
static GameState pending;
static int isPending = 0;

static void enter(GameState state)
{
    switch (state)
    {
        case GS_MENU:
    }
}
