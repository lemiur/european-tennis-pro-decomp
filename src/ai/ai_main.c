// ai_main.c -- the computer player: chooses an algorithm for the situation and runs it
//
// alg_type is the row and alg_no the column of ai_alg_func_tbl. While alg_no is negative, every algorithm of a row is
// called for its score; the one with the highest score is then called by each Ai_Exec until it sets alg_no to -1.
//
// In doubles, is_move is set for the player who leaves the ball to the partner and only moves.

#include "common.h"

static AI_ALG_FUNC *ai_alg_func_tbl[11][30] = {
    {    // 0: serve
        ai_AlgSvIdle, ai_AlgSvLeftFlat, ai_AlgSvLeftSlice, ai_AlgSvLeftSpin, ai_AlgSvRightFlat, ai_AlgSvRightSlice,
        ai_AlgSvRightSpin, ai_AlgSvTargetFlat, ai_AlgSvTargetSpin, ai_AlgSvTargetSlice, ai_AlgSvSafety
    },
    {    // 1: move
        ai_AlgMvIdle, ai_AlgMvBsCenter, ai_AlgMvNetDash, ai_AlgMvDeadZone, ai_AlgMvReturnPos
    },
    {    // 2: move, doubles
        ai_AlgMvDblsIdle, ai_AlgMvDblsBaseLine, ai_AlgMvDblsNetDash, ai_AlgMvDblsDeadZone, ai_AlgMvDblsReturnPos
    },
    {    // 3: run to the ball
        ai_AlgRnIdle, ai_AlgRnNormal
    },
    {    // 4: return a serve
        ai_AlgRtIdle, ai_AlgRtCrossRally, ai_AlgRtCrossHardHit, ai_AlgRtRevCrossRally, ai_AlgRtRevCrossHardHit,
        ai_AlgRtStraightRally, ai_AlgRtStraightHardHit, ai_AlgRtCenterRally, ai_AlgRtOpenSpace,
        ai_AlgRtShortCrossSlice, ai_AlgRtShortCrossSliceNetDash, ai_AlgRtShortCrossSpin, ai_AlgRtShortRevCrossSlice,
        ai_AlgRtShortRevCrossSliceNetDash, ai_AlgRtShortRevCrossSpin, ai_AlgRtNormal, ai_AlgRtDrop, ai_AlgRtMoonBall,
        ai_AlgRtAsimotoFlat, ai_AlgRtAsimotoSlice, ai_AlgRtAsimotoSpin, ai_AlgRtTarget, ai_AlgRtCrossLob,
        ai_AlgRtStraightLob
    },
    {    // 5: return a serve, doubles
        ai_AlgRtDblsIdle, ai_AlgRtDblsCrossRally, ai_AlgRtDblsCrossHardHit, ai_AlgRtDblsRevCrossRally,
        ai_AlgRtDblsRevCrossHardHit, ai_AlgRtDblsStraightHardHit, ai_AlgRtDblsOpenSpace, ai_AlgRtDblsShortCrossSlice,
        ai_AlgRtDblsShortCrossSliceNetDash, ai_AlgRtDblsShortCrossSpin, ai_AlgRtDblsShortRevCrossSlice,
        ai_AlgRtDblsShortRevCrossSliceNetDash, ai_AlgRtDblsShortRevCrossSpin, ai_AlgRtDblsNormal,
        ai_AlgRtDblsAsimotoFlat, ai_AlgRtDblsAsimotoSlice, ai_AlgRtDblsAsimotoSpin, ai_AlgRtDblsFrontCenterSoft,
        ai_AlgRtDblsFrontCenterHard, ai_AlgRtDblsTarget, ai_AlgRtDblsCrossLob, ai_AlgRtDblsStraightLob
    },
    {    // 6: stroke from the baseline
        ai_AlgBsIdle, ai_AlgBsCrossRally, ai_AlgBsCrossHardHit, ai_AlgBsRevCrossRally, ai_AlgBsRevCrossHardHit,
        ai_AlgBsStraightRally, ai_AlgBsStraightHardHit, ai_AlgBsCenterRally, ai_AlgBsOpenSpace, ai_AlgBsPowerSpin,
        ai_AlgBsShortCrossSlice, ai_AlgBsShortCrossSliceNetDash, ai_AlgBsShortCrossSpin, ai_AlgBsShortRevCrossSlice,
        ai_AlgBsShortRevCrossSliceNetDash, ai_AlgBsShortRevCrossSpin, ai_AlgBsApproach, ai_AlgBsNormal, ai_AlgBsDrop,
        ai_AlgBsMoonBall, ai_AlgBsAsimotoFlat, ai_AlgBsAsimotoSlice, ai_AlgBsAsimotoSpin, ai_AlgBsTarget,
        ai_AlgBsCrossLob, ai_AlgBsStraightLob
    },
    {    // 7: stroke from the baseline, doubles
        ai_AlgBsDblsIdle, ai_AlgBsDblsCrossRally, ai_AlgBsDblsCrossHardHit, ai_AlgBsDblsRevCrossRally,
        ai_AlgBsDblsRevCrossHardHit, ai_AlgBsDblsStraightHardHit, ai_AlgBsDblsOpenSpace, ai_AlgBsDblsShortCrossSlice,
        ai_AlgBsDblsShortCrossSliceNetDash, ai_AlgBsDblsShortCrossSpin, ai_AlgBsDblsShortRevCrossSlice,
        ai_AlgBsDblsShortRevCrossSliceNetDash, ai_AlgBsDblsShortRevCrossSpin, ai_AlgBsDblsApproach,
        ai_AlgBsDblsNormal, ai_AlgBsDblsAsimotoFlat, ai_AlgBsDblsAsimotoSlice, ai_AlgBsDblsAsimotoSpin,
        ai_AlgBsDblsFrontCenterSoft, ai_AlgBsDblsFrontCenterHard, ai_AlgBsDblsTarget, ai_AlgBsDblsCrossLob,
        ai_AlgBsDblsStraightLob
    },
    {    // 8: play at the net
        ai_AlgNtIdle, ai_AlgNtNormal, ai_AlgNtRally, ai_AlgNtHardHit, ai_AlgNtPowerSpin, ai_AlgNtAngle, ai_AlgNtDrop,
        ai_AlgNtTarget
    },
    {    // 9: play at the net, doubles
        ai_AlgNtDblsIdle, ai_AlgNtDblsNormal, ai_AlgNtDblsRally, ai_AlgNtDblsHardHit, ai_AlgNtDblsTarget,
        ai_AlgNtDblsAngle, ai_AlgNtDblsDrop, ai_AlgNtDblsLob
    },
    {    // 10: emergency
        ai_AlgEmIdle
    }
};

/*
================
Ai_Init
================
*/
void Ai_Init(AI *ai, PLYR *plyr)
{
    ai->alg_type = -1;
    ai->alg_no = -1;
    ai->plyr = plyr;
    ai->hit_time = 999;
    ai->chk_rec_type = -1;
}

/*
================
ai_SetParam

Notes where the four players are, turned so that this player's own end is always the same. In singles, the places for
the partners get those of the two players
================
*/
static void ai_SetParam(AI *ai)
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
    if (ai->plyr->score->plyr_num < 3) {
        ai->opp2_p = ai->opp_p;
        ai->p2p = ai->p;
    } else {
        ai->p2p.x = ai->plyr->pair->p.x * sgn;
        ai->p2p.y = ai->plyr->pair->p.y;
        ai->p2p.z = ai->plyr->pair->p.z * sgn;
        p = &ai->plyr->opp_plyr->pair->p;
        ai->opp2_p.x = p->x * sgn;
        ai->opp2_p.y = p->y;
        ai->opp2_p.z = p->z * sgn;
    }
}

/*
================
ai_GetShotRecord

Collects in rec_tmp the opponent's recorded shots that were hit in the same situation as the last one. For returns
(types 4 and 5) four bits of the situation count; for the rest two of them and the lowest three bits of
spin_and_shot_type
================
*/
static void ai_GetShotRecord(AI *ai, int type)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int chk;
    int chk_end = 0;
    int rec_cnt = 0;    // set but never used, like the next two; the original is the same
    int outside_flag = 0;
    int inside_flag = 0;
    PLYR_SHOT_RECORD *rec_base;
    PLYR_SHOT_RECORD *rec_chk;

    ai->rec_tmp_num = 0;

    if (ai->plyr->opp_plyr->record_num[ai->chk_rec_type] < 100) {
        chk_end = ai->plyr->opp_plyr->record_num[ai->chk_rec_type];
    } else {
        chk_end = 100;
    }
    rec_base = &ai->plyr->opp_plyr->record[ai->chk_rec_type]
            [(ai->plyr->opp_plyr->record_num[ai->chk_rec_type] - 1) % 100];

    if (chk_end) {
        for (chk = 0; chk < chk_end; chk++) {
            rec_chk = &ai->plyr->opp_plyr->record[ai->chk_rec_type][chk];
            if (type == 4 || type == 5) {
                if ((rec_chk->situation & 1) == (rec_base->situation & 1)
                        && (rec_chk->situation & 2) == (rec_base->situation & 2)
                        && (rec_chk->situation & 0x10) == (rec_base->situation & 0x10)
                        && (rec_chk->situation & 0x20) == (rec_base->situation & 0x20)) {
                    ai->rec_tmp[ai->rec_tmp_num] = rec_chk;
                    ai->rec_tmp_num++;
                }
            } else {
                if ((rec_chk->spin_and_shot_type & 7) == (rec_base->spin_and_shot_type & 7)
                        && (rec_chk->situation & 0x10) == (rec_base->situation & 0x10)
                        && (rec_chk->situation & 0x20) == (rec_base->situation & 0x20)) {
                    ai->rec_tmp[ai->rec_tmp_num] = rec_chk;
                    ai->rec_tmp_num++;
                }
            }
        }
    }
}

/*
================
ai_InitWork
================
*/
void ai_InitWork(AI *ai)
{
    int i;

    ai->time = 0;
    ai->wait = 0;
    ai->mode = 0;

    for (i = 0; i < 8; i++) {
        ai->wk_i[i] = 0;
        ai->wk_f[i] = 0.0f;
        SET_VECTOR(&ai->wk_v[i], 0.0f, 0.0f, 0.0f);
    }
}

/*
================
ai_SetNextAlgType

Not called by anything. In the release of May 2001 Ai_Exec called it when the player already had an algorithm
================
*/
static void ai_SetNextAlgType(AI *ai)
{
    int no;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int s;    // unused as well
    int hi_score;    // unused as well
    int type;
    int i;    // unused as well
    int n;    // unused as well
    AI_ALG_FUNC *func;    // unused as well

    type = ai_GetAlgType(ai);

    if (ai->alg_type == ai->prev_alg_type[0]
            && (ai->alg_type == 6 || ai->alg_type == 4 || ai->alg_type == 7 || ai->alg_type == 5)) {
        if (type == 1 || type == 2) {
            ai->hit_time = 999;
        }
        ai->alg_type = type;
        ai_InitWork(ai);
    }
}

/*
================
ai_ChkMovePriority

Says who should take the ball: 2 is this player, 1 the partner, 0 undecided. Returns 3 while the ball's stat is 0 or 3
================
*/
static int ai_ChkMovePriority(AI *ai)
{
    float hp_x = 0.0f;
    float hp2p_x = 0.0f;
    float hp_z;
    float hp2p_z;
    float dx;
    float dx2p;
    float dz;
    float dz2p;
    float d;
    float d2p;
    float abs_d;
    float abs_d2p;
    int sgn = ai->end_sgn;
    int i;
    int drop_shot;

    if (ai->plyr->ball->stat == 3 || ai->plyr->ball->stat == 0) {
        return 3;
    }

    // a high ball: whoever is on the side where it comes down, else whoever is nearer to that place
    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].p.y > 3.5f) {
            if (ai->plyr->ball->drop_p.x * sgn * ai->p.x > 0.0f && ai->p.x * ai->p2p.x < 0.0f) {
                return 2;
            } else if (ai->plyr->ball->drop_p.x * sgn * ai->p2p.x > 0.0f && ai->p.x * ai->p2p.x < 0.0f) {
                return 1;
            } else {
                hp_x = ai->plyr->ball->drop_p.x * sgn;
                dx = fabsf(ai->p.x - hp_x);
                hp_z = ai->plyr->ball->drop_p.z * sgn;
                dz = fabsf(ai->p.z - hp_z);
                d = sqrt(dx * dx + dz * dz);
                hp2p_x = ai->plyr->ball->drop_p.x * sgn;
                dx2p = fabsf(ai->p2p.x - hp2p_x);
                hp2p_z = ai->plyr->ball->drop_p.z * sgn;
                dz2p = fabsf(ai->p2p.z - hp2p_z);
                d2p = sqrt(dx2p * dx2p + dz2p * dz2p);
                if (d > d2p) {
                    return 1;
                } else {
                    return 2;
                }
            }
        }

        if (ai->plyr->antcp_ball[i].stat == 5) {
            break;
        }
    }

    // any other ball: follow its path and compare how far each player is from it when it passes them
    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].stat == 5) {
            // the path ends before it has passed both
            if (hp_x != 0.0f && hp2p_x == 0.0f) {
                if (abs_d < 3.0f) {
                    return 2;
                }
            } else if (hp_x == 0.0f && hp2p_x != 0.0f) {
                if (abs_d2p < 3.0f) {
                    return 1;
                }
            }

            hp_x = ai->plyr->ball->drop2_p.x * sgn;
            dx = fabsf(ai->p.x - hp_x);
            hp_z = ai->plyr->ball->drop2_p.z * sgn;
            dz = fabsf(ai->p.z - hp_z);
            d = sqrt(dx * dx + dz * dz);
            hp2p_x = ai->plyr->ball->drop_p.x * sgn;    // guess: drop2_p was meant, as for the player
            dx2p = fabsf(ai->p2p.x - hp2p_x);
            hp2p_z = ai->plyr->ball->drop_p.z * sgn;
            dz2p = fabsf(ai->p2p.z - hp2p_z);
            d2p = sqrt(dx2p * dx2p + dz2p * dz2p);

            if (d2p + 2.0f < d) {
                return 1;
            } else if (d + 2.0f < d2p) {
                return 2;
            } else {
                return 0;
            }
        }

        if (ai->plyr->antcp_ball[i].p.z * sgn >= ai->p.z) {
            if (hp_x == 0.0f) {
                hp_x = ai->plyr->antcp_ball[i].p.x * sgn;
                d = ai->p.x - hp_x;
                abs_d = fabsf(d);
            }
            if (hp2p_x != 0.0f) {
                if (abs_d2p + 2.0f < abs_d) {
                    return 1;
                } else if (abs_d + 2.0f < abs_d2p) {
                    return 2;
                } else {
                    return 0;
                }
            }
        }

        if (ai->plyr->antcp_ball[i].p.z * sgn >= ai->p2p.z) {
            if (hp2p_x == 0.0f) {
                hp2p_x = ai->plyr->antcp_ball[i].p.x * sgn;
                d2p = ai->p2p.x - hp2p_x;
                abs_d2p = fabsf(d2p);
            }
            if (fabsf(ai->plyr->ball->drop2_p.z) < 6.4f) {
                drop_shot = 1;
            } else {
                drop_shot = 0;
            }
            if (hp_x != 0.0f) {
                if (abs_d2p + 2.0f < abs_d) {
                    if (ai->p.z < ai->p2p.z - 2.0f) {
                        if (abs_d < 5.0f && drop_shot) {
                            return 2;
                        }
                    }
                    return 1;
                } else if (abs_d + 2.0f < abs_d2p) {
                    if (ai->p2p.z < ai->p.z - 2.0f) {
                        if (abs_d < 5.0f && drop_shot) {    // guess: abs_d2p was meant
                            return 1;
                        }
                    }
                    return 2;
                } else if (ai->p.z < ai->p2p.z - 2.0f) {
                    if (abs_d > abs_d2p && abs_d2p > 4.5f) {
                        return 1;
                    }
                } else if (ai->p2p.z < ai->p.z - 2.0f) {
                    if (abs_d2p > abs_d && abs_d > 4.5f) {
                        return 2;
                    }
                }
            }
        }
    }
}

/*
================
ai_SetDblsMovePlyr

Sets is_move of both partners by who should take the ball, unless that is undecided
================
*/
static void ai_SetDblsMovePlyr(AI *ai)
{
    int flag = ai_ChkMovePriority(ai);

    if (flag) {
        if (flag == 1) {
            ai->is_move = 1;
            if (ai->plyr->pair->is_cpu) {
                ai->other_ai[ai->plyr->pair->no]->is_move = 0;
            }
        } else if (flag == 2) {
            ai->is_move = 0;
            if (ai->plyr->pair->is_cpu) {
                ai->other_ai[ai->plyr->pair->no]->is_move = 1;
            }
        }

        ai->chk_move_plyr = 1;
        if (ai->plyr->pair->is_cpu) {
            ai->other_ai[ai->plyr->pair->no]->chk_move_plyr = 1;
        }
    }
}

/*
================
ai_ChangeMove

Changes over who takes the ball in doubles. With pair set this player takes it, else the partner. Whoever only moves
from now on stops preparing a shot
================
*/
static void ai_ChangeMove(AI *ai, int pair)
{
    if (pair) {
        ai->is_move = 0;
        if (ai->plyr->pair->is_cpu) {
            ai->other_ai[ai->plyr->pair->no]->is_move = 1;
            ai->other_ai[ai->plyr->pair->no]->plyr->lock = 0;
            ai->other_ai[ai->plyr->pair->no]->plyr->lock_ready = 0;
            ai->other_ai[ai->plyr->pair->no]->plyr->charge_cnt = 0;
            ai->other_ai[ai->plyr->pair->no]->plyr->charge_cnt_rec = 0;
        }
    } else {
        if (ai->plyr->pair->is_cpu) {
            ai->other_ai[ai->plyr->pair->no]->is_move = 0;
        }
        ai->is_move = 1;
        ai->plyr->lock = 0;
        ai->plyr->lock_ready = 0;
        ai->plyr->charge_cnt = 0;
        ai->plyr->charge_cnt_rec = 0;
    }
}

/*
================
ai_ChkLob

Sets tmp_lob of both partners if the ball will rise above 3.5 on its way
================
*/
static void ai_ChkLob(AI *ai)
{
    int i;

    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].p.y > 3.5f) {
            ai->tmp_lob = 1;
            if (ai->plyr->pair->is_cpu) {
                ai->other_ai[ai->plyr->pair->no]->tmp_lob = 1;
            }
            break;
        }

        if (ai->plyr->antcp_ball[i].stat == 5) {
            ai->tmp_lob = 0;
            if (ai->plyr->pair->is_cpu) {
                ai->other_ai[ai->plyr->pair->no]->tmp_lob = 0;
            }
            break;
        }
    }

    ai->chk_lob = 1;
    if (ai->plyr->pair->is_cpu) {
        ai->other_ai[ai->plyr->pair->no]->chk_lob = 1;
    }
}

/*
================
Ai_SetAlgNoDirect

Has the algorithm chosen again, with 100 points more for number no of the given type
================
*/
void Ai_SetAlgNoDirect(AI *ai, int type, int no)
{
    ai->alg_no = -1;
    ai->force_alg_type = type;
    ai->force_alg_no = no;
}

/*
================
Ai_ClearSwitch

Clears the movement, the switches and the power that an algorithm has set
================
*/
void Ai_ClearSwitch(AI *ai)
{
    ai->move_x = ai->move_z = 0.0f;
    ai->tossup_sw = 0;
    ai->lob_sw = 0;
    ai->drop_sw = 0;
    ai->power = 0.0f;
}

/*
================
ai_CheckEmergency

Has a doubles player who is dashing to the net go back to the baseline when an opponent is about to smash
================
*/
void ai_CheckEmergency(AI *ai)
{
    int type;
    int no;

    no = -1;

    if (ai->alg_type == 2 && ai->alg_no == 2) {
        if (ai_ChkDblsOppSmash(ai)) {
            type = 2;
            no = 1;
        }
    }

    if (no >= 0) {
        ai_AddPrevAlg(ai);
        ai->alg_type = type;
        ai->alg_no = no;
        ai_InitWork(ai);
    }
}

/*
================
ai_GetAlgType

Returns the type of algorithm that fits the situation. In doubles, first settles who takes the ball
================
*/
int ai_GetAlgType(AI *ai)
{
    int type;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (ai->plyr->score->plyr_num >= 3) {
        if (!ai->plyr->is_turn && (ai->chk_move_plyr || ai->other_ai[ai->plyr->pair->no]->chk_move_plyr)) {
            ai->chk_move_plyr = 0;
            ai->is_move = 0;
            if (ai->plyr->pair->is_cpu) {
                ai->other_ai[ai->plyr->pair->no]->chk_move_plyr = 0;
                ai->other_ai[ai->plyr->pair->no]->is_move = 0;
            }
        }

        if (ai->plyr->pair->is_cpu) {
            if (ai->tmp_turn != ai->plyr->is_turn) {
                ai->chk_lob = 0;
                ai->other_ai[ai->plyr->pair->no]->chk_lob = 0;
            }
            ai->tmp_turn = ai->plyr->is_turn;
            ai->other_ai[ai->plyr->pair->no]->tmp_turn = ai->plyr->is_turn;
        } else {
            if (ai->tmp_turn != ai->plyr->pair->is_turn) {
                ai->chk_lob = 0;
            }
            ai->tmp_turn = ai->plyr->pair->is_turn;
        }

        if (!ai->chk_lob) {
            ai_ChkLob(ai);
        }
        if (!ai->chk_move_plyr && ai->plyr->is_turn) {
            ai_SetDblsMovePlyr(ai);
        }
        if (ai->is_move && ai->p2p.z < ai->plyr->ball->p.z * ai->end_sgn
                && ai->p.z > ai->p2p.z && ai->p.z > ai->plyr->ball->p.z * ai->end_sgn) {
            ai_ChangeMove(ai, 1);
        }
    }

    if (ai->plyr->stat == 0 || ai->plyr->stat == 1) {
        type = 0;
    } else if (ai->plyr->stat == 3) {
        if (ai->plyr->pair->is_server) {
            type = 9;
        } else {
            type = 2;
        }
    } else if (!ai->plyr->is_turn || ai->is_move) {
        if (ai->plyr->score->plyr_num < 3) {
            type = 1;
        } else {
            type = 2;
        }
    } else if (ai->hit_time == 999) {
        type = 3;
    } else if (ai->plyr->stat == 2) {
        if (ai->plyr->score->plyr_num < 3) {
            type = 4;
        } else {
            type = 5;
        }
    } else {
        if (fabsf(ai->p.z) > 7.4f) {
            if (ai->plyr->score->plyr_num < 3) {
                type = 6;
            } else {
                type = 7;
            }
        } else {
            if (ai->plyr->score->plyr_num < 3) {
                type = 8;
            } else {
                type = 9;
            }
        }
    }

    return type;
}

/*
================
ai_ThinkNextAlg

Chooses the algorithm with the highest score and notes the one before it
================
*/
void ai_ThinkNextAlg(AI *ai)
{
    int no;
    int s;
    int hi_score;
    int type;
    int i;
    int n;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    AI_ALG_FUNC *func;

    type = ai_GetAlgType(ai);
    ai_GetShotRecord(ai, type);

    no = -1;
    hi_score = -1;

    for (i = 0;; i++) {
        ai->alg_chk_no = i;
        func = ai_alg_func_tbl[type][i];
        if (!func) {
            break;
        }
        s = func(ai);
        if (type == ai->force_alg_type && i == ai->force_alg_no) {
            s += 100;
            ai->force_alg_type = -1;
        }
        if (s > hi_score) {
            no = i;
            hi_score = s;
        }
    }

    if ((ai->alg_type != 1 && type == 1) || (ai->alg_type != 2 && type == 2)) {
        ai->hit_time = 999;
    }
    ai_AddPrevAlg(ai);
    ai->alg_type = type;
    ai->alg_no = no;
    ai_InitWork(ai);
}

/*
================
Ai_Exec

Runs the computer player: chooses an algorithm if there is none, and calls it. Hangs with a message when the table entry
isn't a code address
================
*/
void Ai_Exec(AI *ai)
{
    AI_ALG_FUNC *func;
    int no;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    Ai_ClearSwitch(ai);
    ai_SetParam(ai);
    ai_CheckEmergency(ai);
    if (ai->plyr->stat == 3) {
        return;
    }

    if (ai->plyr->ball->shot_type == 3 && ai->plyr->ball->let) {
        ai->plyr->lock = 0;
        if (ai->plyr->pair) {
            ai->plyr->pair->lock = 0;
        }
    } else {
        if (ai->chk_rec_type == -1) {
            ai_ChoiceRecType(ai);
        }
        if (ai->alg_no < 0) {
            ai_ThinkNextAlg(ai);
        }

        func = ai_alg_func_tbl[ai->alg_type][ai->alg_no];
        if ((int) func < 0x100000 || (int) func > 0x300000) {
            printf("type = %d  /  alg_no = %d\n", ai->alg_type, ai->alg_no);
            for (;;) {
            }
        }
        func(ai);

        if (!ai->plyr->is_turn && ai->chk_smash) {
            ai->chk_smash = 0;
        }
        if (ai->plyr->hit_time_valid) {
            if (ai->chk_smash && ai->plyr->hit_time != ai->hit_time_tmp) {
                ai->chk_smash = 0;
            }
            ai->hit_time_tmp = ai->plyr->hit_time;
            if (ai->plyr->is_turn && !ai->is_move && !ai->chk_smash) {
                ai_ChkSmash(ai);
            }
        }
    }
    ai->time++;
}
