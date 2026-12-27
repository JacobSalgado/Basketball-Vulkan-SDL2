#include "simple_logger.h"

#include "gamestate.h"
#include "menu.h"
#include "round.h"
#include "results.h"
#include "replay.h"

static GameStateDef _states[GS_MAX];
static GameState _previous = GS_MENU;
static GameState _current = GS_MENU;
static GameState _pending = GS_MENU;
static int _isPending = 0;
static int _quit = 0;

void gamestate_init(GameState start)
{
    _states[GS_MENU] = (GameStateDef){menu_enter, menu_exit, menu_update, menu_draw};
    _states[GS_PLAYING] = (GameStateDef){round_enter, round_exit, round_update, round_draw};
    _states[GS_ROUND_OVER] = (GameStateDef){results_enter, results_exit, results_update, results_draw};
    _states[GS_REPLAY] = (GameStateDef) {replay_enter, replay_exit, replay_update, replay_draw};

    _current = start;
    _isPending = 0;
    _quit = 0;
    if (_states[_current].enter)
        _states[_current].enter();
}

void gamestate_request(GameState next)
{
    if (next < 0 || next >= GS_MAX) return;
    _pending = next;
    _isPending = 1;
}

void gamestate_update(float deltaTime)
{
    // pending gamestate
    if (_isPending)
    {
        _isPending = 0;
        if (_states[_current].exit)
            _states[_current].exit();
        slog("gamestate %d -> %d", _current, _pending);
        _current = _pending;
        _previous = _previous;
        if (_states[_current].enter)
            _states[_current].enter();
    }

    // update the game state
    if (_states[_current].update)
        _states[_current].update(deltaTime);
}

void gamestate_draw()
{
    if (_states[_current].draw)
        _states[_current].draw();
}

void gamestate_quit()
{
    _quit = 1;
}

int gamestate_should_quit()
{
    return _quit;
}

GameState gamestate_get_current()
{
    return _current;
}

GameState gamestate_get_previous()
{
    return _previous;
}
