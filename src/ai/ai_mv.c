// ai_mv.c -- where to stand in singles while the ball is on its way to the opponent
//
// Like all algorithms, each ai_Alg function is called in two ways: while alg_no is negative it returns its score as a
// candidate, and once it is chosen, it does its work. They end by setting alg_no to -1. Where the player stands decides
// which one it is, except at the baseline: there ai_AlgMvBsCenter and ai_AlgMvNetDash compete.
//
// ai_cmn.c explains the coordinates. alg_name is not used by anything in the original either.

#include "common.h"

static void ai_MvSetReturnPos(AI *ai, float space, float gosa);
static void ai_MvThinkRecord(AI *ai);
static float ai_MvReturnThinkRecord(AI *ai);
static int ai_MvThinkRectype(AI *ai);

/*
================
ai_AlgMvIdle
================
*/
int ai_AlgMvIdle(AI *ai)
{
    int s;

    if (ai->alg_no < 0) {
        s = 0;
        return s;
    } else {
        return 0;
    }
}

/*
================
ai_AlgMvBsCenter

From the baseline: goes to the middle, about a metre behind it. Strokers (type 3) and weaker players choose it more
often
================
*/
int ai_AlgMvBsCenter(AI *ai)
{
    static char *alg_name = "MV_BS_CENTER";
    static int level_bonus[9] = { 10, 8, 5, 2 };
    static int chara_bonus[17] = { 10, 15, 20, 10, 3, 10, 15, 12, 12, 20, 10, 15, 3, 8, 10 };
    int s;
    float cl_x;
    float cl_z;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 6.4f) {
            return 0;
        } else if (fabsf(ai->p.z) <= 6.4f) {
            return 0;
        } else {
            s = RANDOM_TO(30) + 20;
            s += level_bonus[ai->level];
            s += chara_bonus[ai->plyr->chara_no];
            if (ai->plyr->save.type == 3) {
                s += 20;
            }
        }

        return s;
    } else {
        if (ai->mode == 0) {
            ai->mv_tgt.z = 11.885f + 1.0f + ai->level / 8.0f;
            ai->mv_tgt.x = 0.0f;
            ai_InitMoveToTgt(ai);
            ai_MvThinkRecord(ai);
            ai->mode++;
        }
        ai->move_x = ai->move_z = 0.0f;
        if (ai->plyr->is_turn) {
            ai->alg_no = -1;
        } else if (ai->mode == 1) {
            cl_x = (1.0f - ai->level / 8.0f) * 4.0f + 0.5f;
            cl_z = (1.0f - ai->level / 8.0f) * 2.0f + 0.5f;
            if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
                ai->mode++;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgMvNetDash

Goes to the net, or stays there: the only choice in front of the service line. From the baseline it is one for net
players and all-round players (types 0 and 1), the more so the nearer they are
================
*/
int ai_AlgMvNetDash(AI *ai)
{
    static char *alg_name = "MV_NET_DASH";
    static float mv_cl_x[5] = { 1.5f, 1.2f, 1.0f, 0.7f, 0.5f };
    static float mv_cl_z[5] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    static int level_bonus[9] = { 0, 2, 3, 4, 5, 5, 5, 5, 5 };
    static int chara_bonus[17] = { 10, 0, 0, 5, 10, 5, 0, 0, 0, 0, 5, 0, 10, 5 };
    float s = 0.0f;
    float d;
    float tz;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float cl_x;
    float cl_z;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 6.4f) {
            return 0;
        } else if (fabsf(ai->p.z) <= 6.4f) {
            return 100;
        } else if (ai->plyr->save.type == 3 || ai->plyr->save.type == 2) {
            return 0;
        }
        d = 1.0f - (fabsf(ai->p.z) - 7.4f) / (11.885f + 2.0f - 7.4f);
        if (d > 0.0f) {
            s = d * 20.0f + 0.0f + RANDOM_TO(3000) / 100.0f;
        }
        if (ai->plyr->save.type == 0) {
            s += 20.0f;
        }
        s += level_bonus[ai->level];
        s += chara_bonus[ai->plyr->chara_no];

        return s;
    }

    if (ai->mode == 0) {
        ai->mv_tgt.z = (1.0f - ai->level / 8.0f) * (RANDOM_TO(200) / 100.0f) + (6.4f - 4.0f);
        if (ai->plyr->save.type == 3 || ai->plyr->save.type == 2) {
            ai->mv_tgt.z += 0.5f;
        }
        ai->mv_tgt.x = ai_GetPositionX(ai, ai->mv_tgt.z);

        ai_InitMoveToTgt(ai);
        ai_MvThinkRecord(ai);
        ai->mode++;
    }
    if (ai->mode == 1) {
        if (ai->level >= 5 && ai->plyr->opp_plyr->lob_shot) {
            ai->mv_tgt.z = 5.4f;
        }
        cl_x = (1.0f - ai->level / 8.0f) * 2.0f + 0.5f;
        cl_z = (1.0f - ai->level / 8.0f) * 1.5f + 0.5f;
        if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
            ai->mode++;
        }
        if (ai->plyr->is_turn == 1) {
            ai->alg_no = -1;
        }
    } else {
        if (ai->plyr->is_turn == 1) {
            ai->alg_no = -1;
        }
    }

    return 0;
}

/*
================
ai_AlgMvDeadZone

Between the service line and the baseline, where nobody should stay: goes forward from the front part, and from further
back to the net or behind the baseline, as the character prefers
================
*/
int ai_AlgMvDeadZone(AI *ai)
{
    static char *alg_name = "MV_DEADZONE";
    int s = 0;
    float cl_x;
    float cl_z;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 6.4f) {
            return 100;
        }
        return 0;
    }

    if (ai->mode == 0) {
        if (fabsf(ai->p.z) > 11.885f - 2.0f) {
            if (ai->plyr->chara_no == 4 || ai->plyr->chara_no == 13) {
                ai->mv_tgt.z = 6.4f - 2.5f;
            } else {
                ai->mv_tgt.z = 11.885f + 0.5f;
            }
        } else if (fabsf(ai->p.z) > 11.885f - 3.0f) {
            if (ai->plyr->chara_no == 1 || ai->plyr->chara_no == 2 || ai->plyr->chara_no == 10
                    || ai->plyr->chara_no == 12) {
                ai->mv_tgt.z = 11.885f + 0.5f;
            } else {
                ai->mv_tgt.z = 6.4f - 3.0f;
            }
        } else {
            ai->mv_tgt.z = 6.4f - 3.5f;
        }
        if (ai->mv_tgt.z < 6.4f && ai->level < 3) {
            ai->mv_tgt.z += (3 - ai->level) * 0.5f;
        }
        ai->mv_tgt.x = ai_GetPositionX(ai, ai->mv_tgt.z);
        ai_InitMoveToTgt(ai);
        ai_MvThinkRecord(ai);
        ai->mode++;
    }
    ai->move_x = ai->move_z = 0.0f;
    if (ai->plyr->is_turn) {
        ai->alg_no = -1;
    } else if (ai->mode == 1) {
        cl_x = (1.0f - ai->level / 8.0f) * 2.5f;
        cl_z = 1.0f - ai->level / 8.0f;
        if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
            ai->mode++;
        }
    }

    return 0;
}

/*
================
ai_AlgMvReturnPos

While waiting for a serve: follows the server sideways, until the serve is hit
================
*/
int ai_AlgMvReturnPos(AI *ai)
{
    static char *alg_name = "MV_RETURN_POS";
    int s;
    float space;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            s = 100;
        } else {
            s = 0;
        }

        return s;
    } else {
        space = ai_MvReturnThinkRecord(ai);
        ai_MvSetReturnPos(ai, space, 0.2f);
        if (ai->plyr->opp_plyr->stat == 4) {
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_MvSetReturnPos

Moves sideways to where the serve is to be expected: further out the further out the server stands, and by space. gosa
("error") is how much the place may be off. Doesn't turn back while the server stands still

  wk_i[0]  the direction of the last move
  wk_i[1]  set when the server hasn't moved since the last frame
  wk_f[0]  where the server was then
================
*/
static void ai_MvSetReturnPos(AI *ai, float space, float gosa)
{
    float center;

    center = ai_GetServer(ai)->position & 1 ? -4.115f / 1.75f : 4.115f / 1.75f;
    center += space;
    center += -ai->opp_p.x / 1.7f;
    ai->move_x = 0.0f;
    if (ai->p.x > center + gosa) {
        if (ai->wk_i[1] == 0 || ai->wk_i[0] != 1) {
            ai->move_x = -1.0f;
        }
    } else if (ai->p.x < center - gosa) {
        if (ai->wk_i[1] == 0 || ai->wk_i[0] != -1) {
            ai->move_x = 1.0f;
        }
    }
    ai->wk_i[1] = ai->wk_f[0] == ai->plyr->opp_plyr->p.x;
    ai->wk_f[0] = ai->plyr->opp_plyr->p.x;
    if (ai->move_x != 0.0f) {
        ai->wk_i[0] = ai->move_x;
    }
}

/*
================
ai_MvThinkRecord

Shifts mv_tgt to where the opponent's recorded shots have gone: up to 2 m to the side, half as much at the net, and up
to 2 m forward or back for short and deep shots, and again for drop shots and lobs. Needs at least 10 recorded shots

BUG: left and right are the opponent's, as in ai_ScoreOppWeakSide, and end_sgn turns them the wrong way for a player
at end 1. ai_MvDblsThinkRecord doesn't have it
================
*/
static void ai_MvThinkRecord(AI *ai)
{
    int i;
    int cnt;
    int rec_type;
    int rec_num;
    int rec_cnt_max;
    int left;
    int right;
    int asai;    // "shallow"
    int hukai;    // "deep"
    int drop;
    int lob;
    static float d_max_x = 4.115f / 2.0f;
    float d_max_x_nt = d_max_x / 2.0f;
    static float d_max_z = 2.0f;
    PLYR_SHOT_RECORD *rec;

    cnt = rec_type = rec_num = rec_cnt_max = left = right = asai = hukai = drop = lob = 0;
    if (ai->plyr->opp_plyr->stat == 2) {
        rec_type = 1;
    } else {
        rec_type = ai_MvThinkRectype(ai);
    }
    rec = ai->plyr->opp_plyr->record[rec_type];
    rec_num = ai->plyr->opp_plyr->record_num[rec_type];
    if ((rec_type != 2 && rec_num >= 10) || (rec_type == 2 && rec_num >= 6)) {
        if (rec_num > 100) {
            rec_cnt_max = 100;
        } else {
            rec_cnt_max = rec_num;
        }
        for (i = 0; i < rec_cnt_max; i++) {
            // BUG: this compares 2 with 1, so no return to the advantage court counts, and the divisions are by 0
            if ((rec_type == 1 && (rec[i].situation & 2) == (ai->plyr->position & 1)) || rec_type != 1) {
                if (rec[i].situation & 4) {
                    left++;
                } else if (rec[i].situation & 8) {
                    right++;
                }
                if (rec[i].situation & 0x40) {
                    asai++;
                } else if (rec[i].situation & 0x80) {
                    hukai++;
                }
                if (rec[i].spin_and_shot_type & 0x80) {
                    drop++;
                } else if (rec[i].spin_and_shot_type & 0x40) {
                    lob++;
                }
                cnt++;
            }
        }
        if (ai->alg_no == 2) {
            ai->mv_tgt.x += (float) (left - right) / cnt * d_max_x_nt * ai->end_sgn;
        } else {
            ai->mv_tgt.x += (float) (left - right) / cnt * d_max_x * ai->end_sgn;
        }
        ai->mv_tgt.z += (float) (hukai - asai) / cnt * d_max_z;
        ai->mv_tgt.z += (float) (lob - drop) / cnt * d_max_z;
    }
}

/*
================
ai_MvReturnThinkRecord

Returns how far to shift the place for a return: up to a metre to where the server's recorded serves to this court
went. Needs at least 6 recorded serves
================
*/
static float ai_MvReturnThinkRecord(AI *ai)
{
    int i;
    int cnt;
    int rec_num;
    int rec_cnt_max;
    int left;
    int right;
    static float d_max_x = 4.115f / 4.0f;
    float space = 0.0f;
    PLYR_SHOT_RECORD *rec;

    cnt = rec_num = rec_cnt_max = left = right = 0;
    rec = ai->plyr->opp_plyr->record[0];
    rec_num = ai->plyr->opp_plyr->record_num[0];
    if (rec_num >= 6) {
        if (rec_num > 100) {
            rec_cnt_max = 100;
        } else {
            rec_cnt_max = rec_num;
        }
        for (i = 0; i < rec_cnt_max; i++) {
            if (((rec[i].situation & 2) >> 1) == (ai->plyr->position & 1)) {
                if (rec[i].situation & 4) {
                    left++;
                } else if (rec[i].situation & 8) {
                    right++;
                }
                cnt++;
            }
        }
        space = d_max_x * ((float) (left - right) / cnt);
    }
    return space;
}

/*
================
ai_MvThinkRectype

Returns which list of records fits the opponent's next shot: 4 for a volley, 3 for a stroke

BUG: the ball flies towards the opponent's negative z, so the first test is true at once and the result is always 4.
ai_ChkNextHitter has <=
================
*/
static int ai_MvThinkRectype(AI *ai)
{
    int i;

    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].p.z * ai->end_sgn >= ai->opp_p.z) {
            return 4;
        }
        if (fabsf(ai->plyr->antcp_ball[i].p.z) >= fabsf(ai->plyr->ball->drop_p.z)) {
            return 3;
        }
    }
}
