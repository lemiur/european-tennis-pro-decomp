// ai_team.c -- the computer player of the team mode (game_mode 4)
//
// Here player 3 is the computer and plays alone at end 1 against three people, players 0 to 2 at end 0. This file takes the
// place of ai_main.c and its algorithms for that mode.

#include "common.h"

static int ai_team_AlgoIdle(AI *ai);
static int ai_team_AlgoReturn(AI *ai);

static LocalWork_team localwork_team;
static AI_ALG_FUNC *ai_func_tbl[] = { ai_team_AlgoIdle, ai_team_AlgoReturn };
static LocalWork_team *lwte = &localwork_team;

/*
================
ai_TeamSetParam

Notes where the player and the first opponent are, turned as in ai_SetParam (ai_main.c) for singles
================
*/
static int ai_TeamSetParam(AI *ai)
{
    MagVec *p;
    int sgn;

    sgn = END_SIGN(ai->plyr);
    ai->end_sgn = sgn;
    ai->p.x = ai->plyr->p.x * sgn;
    ai->p.y = ai->plyr->p.y;
    ai->p.z = ai->plyr->p.z * sgn;
    p = &ai->plyr->opp_plyr->p;
    ai->opp_p.x = p->x * sgn;
    ai->opp_p.y = p->y;
    ai->opp_p.z = p->z * sgn;

    ai->opp2_p = ai->opp_p;
    ai->p2p = ai->p;

    return 0;
}

/*
================
ai_SearchShootPoint

Aims the shot at a gap between the three opponents. ry has the directions from the ball in degrees: 0 to 2 are those to the
opponents, whose places are blurred by up to 1 m, and 3 to 5 those to -w, the middle and w on the service line
================
*/
static void ai_SearchShootPoint(AI *ai)
{
    float w;
    MagVec p0;
    MagVec p1;
    MagVec v;
    MagVec tgt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    MagVec p[3];
    float ry[6];
    float min_ry;
    float max_ry;
    float cmp_z;
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        p[i] = ai->other_ai[i]->plyr->p;
        p[i].x += (RANDOM_TO(200) - 100.0f) / 100.0f;
        p[i].z += (RANDOM_TO(200) - 100.0f) / 100.0f;
    }

    w = ai->plyr->cort->half_width - 1.0f;
    if (ai->plyr->lock) {
        p0 = ai->plyr->hit_p;
    } else {
        p0 = ai->plyr->ball->drop_p;
    }
    p0.y = 0.0f;
    for (i = 0; i < 6; i++) {
        if (i < 3) {
            p1 = p[i];
        } else if (i == 3) {
            SET_VECTOR(&p1, -w, 0.0f, 6.4f);
        } else if (i == 4) {
            SET_VECTOR(&p1, 0.0f, 0.0f, 6.4f);
        } else {
            SET_VECTOR(&p1, w, 0.0f, 6.4f);
        }
        RwV3dSub(&v, &p1, &p0);
        ry[i] = RAD2DEG(atan2f(v.x, v.z));
    }

    min_ry = MIN(ry[0], MIN(ry[1], ry[2]));
    max_ry = MAX(ry[0], MAX(ry[1], ry[2]));
    cmp_z = 7.4f;
    ai->power = 1.7f;
    ai->spin = 2;
    ai->drop_sw = 0;
    if (min_ry - 15.0f > ry[3]) {
        // nobody is near the side at -w
        ai->tgt_x = -w;
        ai->tgt_z = 6.4f;
    } else if (max_ry + 15.0f < ry[5]) {
        // nobody is near the side at w
        ai->tgt_x = w;
        ai->tgt_z = 6.4f;
    } else if (fabsf(ry[4] - ry[0]) > 15.0f && fabsf(ry[4] - ry[1]) > 10.0f && fabsf(ry[4] - ry[2]) > 10.0f) {
        // nobody is near the middle
        ai->tgt_x = 0.0f;
        ai->tgt_z = 6.4f;
    } else if (p[0].z < cmp_z && p[1].z < cmp_z && p[2].z < cmp_z) {
        // all of them are near the net: a soft, deep shot
        ai->power = 0.2f;
        ai->tgt_x = (RANDOM_TO((w - 0.5f) * 200.0f) - (w - 0.5f) * 100.0f) / 100.0f;
        ai->tgt_z = 11.885f - 0.5f;
    } else if (p[0].z >= cmp_z && p[1].z >= cmp_z && p[2].z >= cmp_z) {
        // all of them are far back: a drop shot
        ai->power = 0.1f;
        ai->tgt_x = (RANDOM_TO((w - 0.5f) * 200.0f) - (w - 0.5f) * 100.0f) / 100.0f;
        ai->tgt_z = 2.0f;
        ai->spin = 1;
        ai->drop_sw = 1;
    } else {
        // some are near the net: look for a gap between those
        min_ry = 999.0f;
        max_ry = -999.0f;
        for (i = 0; i < 3; i++) {
            if (p[i].z < cmp_z) {
                min_ry = MIN(min_ry, ry[i]);
                max_ry = MAX(max_ry, ry[i]);
            }
        }
        if (min_ry - 7.0f > ry[3]) {
            // they leave the side at -w free
            ai->tgt_x = -w;
            ai->tgt_z = 4.4f;
        } else if (max_ry + 7.0f < ry[5]) {
            // they leave the side at w free
            ai->tgt_x = w;
            ai->tgt_z = 4.4f;
        } else if (fabsf(min_ry - max_ry) > 20.0f) {
            // they are far apart: to the middle between them
            ai->tgt_x = 0.0f;
            for (i = j = 0; i < 3; i++) {
                if (p[i].z < cmp_z) {
                    ai->tgt_x += p[i].x;
                    j++;
                }
            }
            if (j == 0) {
                ai->tgt_x = 0.0f;
            } else {
                ai->tgt_x /= j;
            }
            ai->tgt_z = 6.4f - 3.0f;
        } else {
            // no gap: a soft, deep shot
            ai->power = 0.2f;
            ai->tgt_x = (RANDOM_TO((w - 0.5f) * 200.0f) - (w - 0.5f) * 100.0f) / 100.0f;
            ai->tgt_z = 11.885f - 0.5f;
        }
    }
    ai->tgt_x *= END_SIGN(ai->plyr);
}

/*
================
ai_team_AlgoIdle

Waits for the serve. Nothing reads ret_flag
================
*/
static int ai_team_AlgoIdle(AI *ai)
{
    lwte->ret_flag = 0;

    return 0;
}

/*
================
ai_team_AlgoReturn

Runs to the ball, and aims while it is on its way
================
*/
static int ai_team_AlgoReturn(AI *ai)
{
    float tx;
    float tz;
    float px;
    float pz;
    float len;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    tx = ai->plyr->ball->drop_p.x;
    tz = ai->plyr->ball->drop_p.z - 3.0f;

    px = ai->plyr->p.x;
    pz = ai->plyr->p.z;

    ai->move_x = 0.0f;
    ai->move_z = 0.0f;

    if (!ai->plyr->lock) {
        if (pz < ai->plyr->ball->drop2_p.z && ai->plyr->is_turn) {
            // to within 2 m of a place 3 m behind the bounce
            if (tx - 2.0f > px) {
                ai->move_x = -1.0f;
            }
            if (tx + 2.0f < px) {
                ai->move_x = 1.0f;
            }
            if (tz - 2.0f > pz) {
                ai->move_z = -1.0f;
            }
            if (tz + 2.0f < pz) {
                ai->move_z = 1.0f;
            }
        } else {
            // further back, 11.5 to 13 m behind that place
            if (tx - 2.0f > px) {
                ai->move_x = -1.0f;
            }
            if (tx + 2.0f < px) {
                ai->move_x = 1.0f;
            }
            if (tz - 13.0f > pz) {
                ai->move_z = -1.0f;
            }
            if (tz - 11.5f < pz) {
                ai->move_z = 1.0f;
            }
        }
    }

    if (!ai->plyr->is_turn) {
        return 0;
    }
    if (!ai->plyr->lock) {
        ai_SearchShootPoint(ai);
    } else if (ai->plyr->hit_time - ai->plyr->ball->time == 50) {
        ai_SearchShootPoint(ai);
    }

    return 0;
}

/*
================
ai_TeamSetAIType
================
*/
static void ai_TeamSetAIType(AI *ai, int type)
{
    ai->alg_type = type;
}

/*
================
ai_team_SelectAlgo

Waits until the server's stat is past 0 and 1, the serve
================
*/
static int ai_team_SelectAlgo(AI *ai)
{
    int server;

    server = ai->plyr->score->server;
    if (ai->other_ai[server]->plyr->stat < 2) {
        ai_TeamSetAIType(ai, 0);
    } else {
        ai_TeamSetAIType(ai, 1);
    }
    return 0;
}

/*
================
Ai_TeamAiExec

Called in every frame, in place of Ai_Exec
================
*/
void Ai_TeamAiExec(AI *ai)
{
    int no;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    Ai_ClearSwitch(ai);
    ai_TeamSetParam(ai);

    ai_team_SelectAlgo(ai);

    ai_func_tbl[ai->alg_type](ai);

    ai->time++;
}
