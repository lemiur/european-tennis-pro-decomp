// score.c -- counting points, games and sets, and whose serve it is

#include "common.h"

/*
================
score_NextServer

Passes the serve on: to the other side in singles, in the order 0, 2, 1, 3 in doubles. The first call gives it to 0
================
*/
void score_NextServer(ScoreInfo *score)
{
    static int next[4] = { 2, 3, 1, 0 };

    if (score->server < 0 || score->plyr_num < 2) {
        score->server = 0;
    } else if (score->plyr_num < 3) {
        score->server ^= 1;
    } else {
        score->server = next[score->server];
    }
}

/*
================
Score_InitMatch
================
*/
void Score_InitMatch(ScoreInfo *score)
{
    int i;
    int j;

    for (i = 0; i < 2; i++) {
        score->point[i] = 0;
        score->set_cnt[i] = 0;
        for (j = 0; j < 5; j++) {
            score->game_cnt[j][i] = 0;
        }
    }
    score->server = -1;
}

/*
================
Score_InitSet

Starts a set. With set_compo 0 it is a single tie-break
================
*/
void Score_InitSet(ScoreInfo *score)
{
    int cur_set;

    cur_set = CURRENT_SET(score);
    score->game_cnt[cur_set][0] = score->game_cnt[cur_set][1] = 0;
    score->tie_break = score->set_compo == 0;
}

/*
================
Score_InitGame
================
*/
void Score_InitGame(ScoreInfo *score)
{
    score->point[0] = score->point[1] = 0;
    score_NextServer(score);
}

/*
================
Score_InitPoint

Starts a point. In a tie-break the serve changes after every odd point
================
*/
void Score_InitPoint(ScoreInfo *score)
{
    score->second_service = FALSE;
    if (score->tie_break && ADVANTAGE_COURT(score)) {
        score_NextServer(score);
    }
}

/*
================
Score_GetPhase

Returns how far the match has gone: 0 early, 1 in the middle, 2 near the end
================
*/
int Score_GetPhase(ScoreInfo *score)
{
    int t;
    int s;

    if (score->total_set >= 2) {
        t = CURRENT_SET(score);
        if (t == 0) {
            return 0;
        } else if (t * 2 > score->total_set) {
            return 2;
        } else {
            return 1;
        }
    } else {
        t = MAX(score->point[0], score->point[1]);
        s = score->point[0] + score->point[1];
        if (score->set_compo == 0) {
            if (t < 3) {
                return 0;
            } else if (t >= 5) {
                return 2;
            } else {
                return 1;
            }
        } else {
            t = MAX(score->game_cnt[0][0], score->game_cnt[0][1]);
            s = score->game_cnt[0][0] + score->game_cnt[0][1];
            if (score->set_compo == 1) {
                if (t < 2) {
                    return 0;
                } else if (t >= 2) {
                    return 2;
                } else {
                    return 1;    // never reached
                }
            } else {
                if (t < 3 && s < 4) {
                    return 0;
                } else if (t >= 4) {
                    return 2;
                } else {
                    return 1;
                }
            }
        }
    }
}

/*
================
Score_AddPoint

Gives get_team a point. Returns what it decided: 0 only the point, 1 the game, 2 the set, 3 the match
================
*/
int Score_AddPoint(ScoreInfo *score, int get_team)
{
    int cur_set;

    score->point[get_team]++;
    cur_set = CURRENT_SET(score);
    if (score->tie_break) {
        if (score->set_compo == 0) {
            score->game_cnt[cur_set][get_team] = score->point[get_team];
        }
        if (score->point[get_team] < 7 || score->point[get_team] < score->point[get_team ^ 1] + 2) {
            return 0;
        }
        if (score->set_compo) {
            score->game_cnt[cur_set][get_team]++;
        }
    } else {
        if (score->point[get_team] < 4 || score->point[get_team] < score->point[get_team ^ 1] + 2) {
            return 0;
        }
        score->game_cnt[cur_set][get_team]++;
        if (score->set_compo == 1) {
            if (score->game_cnt[cur_set][get_team] < 3) {
                return 1;
            }
        } else {
            if (score->game_cnt[cur_set][get_team] < 6 ||
                score->game_cnt[cur_set][get_team] < score->game_cnt[cur_set][get_team ^ 1] + 2) {
                return 1;
            }
        }
    }

    score->set_cnt[get_team]++;
    if (score->set_cnt[get_team] * 2 < score->total_set) {
        return 2;
    }
    return 3;
}

/*
================
Score_WhoseGamePoint

Returns the team that wins the game with the next point, or -1
================
*/
int Score_WhoseGamePoint(ScoreInfo *score)
{
    int i;
    int t;

    if (score->point[0] == score->point[1]) {
        return -1;
    }
    i = score->point[0] > score->point[1] ? 0 : 1;
    t = score->tie_break ? 7 : 4;
    if (score->point[i] >= t - 1) {
        return i;
    }
    return -1;
}

/*
================
Score_WhoseSetPoint

Returns the team that wins the set with the next point, or -1
================
*/
int Score_WhoseSetPoint(ScoreInfo *score)
{
    int i;
    int t;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int cur_set;

    if (score->tie_break) {
        return Score_WhoseGamePoint(score);
    } else {
        i = Score_WhoseGamePoint(score);
        if (i < 0) {
            return -1;
        }
        cur_set = CURRENT_SET(score);
        if (score->set_compo == 1) {
            if (score->game_cnt[cur_set][i] == 2) {
                return i;
            }
        } else {
            if (score->game_cnt[cur_set][i] > score->game_cnt[cur_set][i ^ 1] && score->game_cnt[cur_set][i] >= 5) {
                return i;
            }
        }
    }
    return -1;
}

/*
================
Score_WhoseMatchPoint

Returns the team that wins the match with the next point, or -1
================
*/
int Score_WhoseMatchPoint(ScoreInfo *score)
{
    int c0;
    int c1;

    c0 = score->set_cnt[0];
    c1 = score->set_cnt[1];
    if (c0 == c1) {
        if (c0 + c1 + 1 < score->total_set) {
            return -1;
        }
        return Score_WhoseSetPoint(score);
    } else if (c0 > c1) {
        if ((c0 + 1) * 2 > score->total_set && Score_WhoseSetPoint(score) == 0) {
            return 0;
        }
    } else {
        if ((c1 + 1) * 2 > score->total_set && Score_WhoseSetPoint(score) == 1) {
            return 1;
        }
    }
    return -1;
}
