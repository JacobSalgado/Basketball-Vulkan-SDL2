#include "simple_logger.h"

#include "entity.h"

#include "round.h"
#include "gamestate.h"
#include "audio.h"
#include "ui.h"

#define ROUND_LENGTH 120.0f

static RoundStats stats;
static float timeLeft;

RoundStats* round_get_stats()
{
    return &stats;
}

float round_get_time_left()
{
    return timeLeft;
}

void round_enter()
{
    //game_reset();
    memset(&stats, 0, sizeof(stats));
    timeLeft = ROUND_LENGTH;
}

void round_exit()
{

}

void round_update(float deltaTime)
{
    entity_system_think();
    entity_system_update(deltaTime);

    timeLeft -= deltaTime;
    if (timeLeft <= 0)
    {
        timeLeft = 0;
        //TODO: put buzzer sound
        //gamestate_request(GS_ROUND_OVER);
    }
}

void round_draw()
{

}
