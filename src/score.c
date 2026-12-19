#include "simple_logger.h"

#include "score.h"

static int _scores[TEAM_COUNT] = {0};

void score_add(int team, int points)
{
    if (team < 0 || team >= TEAM_COUNT) return;
    _scores[team] += points;
    slog("team %d scores %d (total %d)", team + 1, points, _scores[team]);
}

int score_get(int team)
{
    if (team < 0 || team >= TEAM_COUNT) return 0;
    return _scores[team];
}

void score_reset()
{
   for (int i = 0; i < TEAM_COUNT; i++)
       _scores[i] = 0;
}
