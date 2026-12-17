#ifndef __ROUND_H__
#define __ROUND_H__

typedef struct
{
    int score;
    int shotsTaken;
    int shotsMade;
    int threesMade;
    int dunks;
    int steals;
    int blocks;
    int powerupsUsed;
} RoundStats;

RoundStats* round_get_stats();

float round_get_time_left();

#endif
