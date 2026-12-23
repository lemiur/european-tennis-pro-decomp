// ai_mvdb.c -- where to stand in doubles while the ball is on its way to the opponents, or the partner's to take
//
// Like all algorithms, each ai_Alg function is called in two ways: while alg_no is negative it returns its score as a
// candidate, and once it is chosen, it does its work. They end by setting alg_no to -1. The places of the four players
// decide which one it is; nothing is left to chance.
//
// ai_AlgMvDblsBaseLine, ai_AlgMvDblsNetDash and ai_AlgMvDblsDeadZone work in the same way. mode 0 picks the place, 1
// goes there, and 2 waits, and goes back to 0 when the partner or the opponent whose shot it is has moved too far from
// where they were (tmp_p2x, tmp_opp_x). guess: the limit for the opponent should have a plus like the partner's. With
// the minus it is below 0 for levels under 4, which then pick a new place all the time.
//
// ai_cmn.c explains the coordinates. alg_name is not used by anything in the original either.

#include "common.h"

static void ai_MvDblsSetReturnPos(AI *ai, float space, float gosa);
static void ai_MvDblsThinkRecord(AI *ai);
static float ai_MvDblsReturnThinkRecord(AI *ai);
static void ai_MvDblsSetPosX(AI *ai);
static int ai_ChkNextHitter(AI *ai);
static void ai_UnLock(AI *ai);

/*
================
ai_AlgMvDblsIdle
================
*/
int ai_AlgMvDblsIdle(AI *ai)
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
ai_AlgMvDblsBaseLine

Goes to the baseline, or stays there: from the baseline when both opponents have come forward, and from the net when an
opponent is about to smash and the partner is back as well
================
*/
int ai_AlgMvDblsBaseLine(AI *ai)
{
    static char *alg_name = "MV_DBLS_BASELINE";
    int s = 0;    // unused: 2001 has a `return s;` behind the tests, which nothing reaches
    float cl_x;
    float cl_z;
    float opp_x;
    float p2x;

    if (ai->plyr->lock) {
        ai_UnLock(ai);
    }
    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (fabsf(ai->p.z) <= 7.4f) {
            if (ai->tmp_lob) {
                // nothing under this test in the release
            } else {
                // nothing under this test in the release
            }

            if (ai->tmp_lob && fabsf(ai->p2p.z) >= 11.885f - 3.0f) {
                if (ai_ChkDblsOppSmash(ai)) {
                    return 100;
                }
            }
            return 0;
        } else if (ai->plyr->is_server && ai->plyr->ball->stat == 3) {
            return 0;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 7.4f) {
            return 0;
        } else if (fabsf(ai->opp_p.z) >= 11.885f - 1.0f || fabsf(ai->opp2_p.z) >= 11.885f - 1.0f) {
            return 0;
        } else {
            return 100;
        }
    } else {
        if (ai->mode == 0) {
            ai->mv_tgt.z = 11.885f + 1.0f;
            ai_MvDblsSetPosX(ai);
            ai_InitMoveToTgt(ai);
            ai_MvDblsThinkRecord(ai);
            ai->mode++;
        }
        ai->move_x = ai->move_z = 0.0f;
        if (ai->plyr->is_turn && !ai->is_move && ai->chk_move_plyr) {
            ai->alg_no = -1;
        } else if (ai->mode == 1) {
            cl_x = (1.0f - ai->level / 8.0f) * 4.0f + 0.75f;
            cl_z = (1.0f - ai->level / 8.0f) * 2.0f + 0.5f;
            if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
                ai->mode++;
            }
        }
        if (ai->tmp_pair) {
            opp_x = ai->opp2_p.x;
        } else {
            opp_x = ai->opp_p.x;
        }
        if (ai->plyr->pair->hit_time_valid) {
            p2x = ai->plyr->pair->hit_p.x * ai->end_sgn;
        } else {
            p2x = ai->p2p.x;
        }
        if (ai->mode == 2) {
            if ((ai->plyr->is_turn && fabsf(ai->p2p.x - ai->tmp_p2x) > (1.0f - ai->level / 8.0f) * 2.0f + 1.0f)
                    || (!ai->plyr->is_turn && fabsf(opp_x - ai->tmp_opp_x) > 1.0f - (1.0f - ai->level / 8.0f) * 2.0f)) {
                ai->tmp_p2x = p2x;
                ai->tmp_opp_x = opp_x;
                ai->mode = 0;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgMvDblsNetDash

Goes to the net, or stays there: from the net, after a serve of one's own, and from the baseline while an opponent is
at the other one. With a partner further back the depth depends on where the partner and the opponents are
================
*/
int ai_AlgMvDblsNetDash(AI *ai)
{
    static char *alg_name = "MV_DBLS_NET_DASH";
    static float cmp_z = 9.4f;
    int s = 0;    // unused: 2001 has a `return s;` behind the tests, which nothing reaches
    float d;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float tz;    // unused as well
    float cl;    // unused as well
    float cl_x;
    float cl_z;
    float opp_x;
    float p2x;
    int gankozin;    // "stubborn person": an opponent who stays at the baseline
    MagVec dv;    // unused as well

    if (ai->plyr->lock) {
        ai_UnLock(ai);
    }
    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (fabsf(ai->p.z) <= 7.4f) {
            return 100;
        } else if (ai->plyr->is_server && ai->plyr->ball->stat == 3) {
            return 100;
        } else if (fabsf(ai->opp_p.z) >= 11.885f - 1.0f || fabsf(ai->opp2_p.z) > 11.885f - 1.0f) {
            return 100;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 7.4f) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (ai->mode == 0) {
            ai->mv_tgt.z = 5.9f;
            if (fabsf(ai->p2p.z) > fabsf(ai->p.z)) {
                if (fabsf(ai->plyr->opp_plyr->p.z) > cmp_z || fabsf(ai->plyr->opp_plyr->pair->p.z) > cmp_z) {
                    gankozin = 1;
                } else {
                    gankozin = 0;
                }
                if (fabsf(ai->p2p.z) < cmp_z) {
                    ai->mv_tgt.z = 2.2f;
                } else if (gankozin && ai->plyr->pair->stat != 2) {
                    ai->mv_tgt.z = 3.7f;
                } else {
                    ai->mv_tgt.z = 6.4f - 0.2f;
                }
            }
            ai_MvDblsSetPosX(ai);
            ai_InitMoveToTgt(ai);
            ai_MvDblsThinkRecord(ai);
            ai->mode++;
        }
        if (ai->mode == 1) {
            cl_x = (1.0f - ai->level / 8.0f) * 4.0f + 0.75f;
            cl_z = (1.0f - ai->level / 8.0f) * 2.0f + 0.5f;
            if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
                ai->mode++;
            }
            if (ai->plyr->is_turn && !ai->is_move && ai->chk_move_plyr) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        } else {
            if (ai->plyr->is_turn && !ai->is_move && ai->chk_move_plyr) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            } else if (ai->mode == 2) {
                if (ai->tmp_pair) {
                    opp_x = ai->opp2_p.x;
                } else {
                    opp_x = ai->opp_p.x;
                }
                if (ai->plyr->pair->hit_time_valid) {
                    p2x = ai->plyr->pair->hit_p.x * ai->end_sgn;
                } else {
                    p2x = ai->p2p.x;
                }
                if ((ai->plyr->is_turn && fabsf(ai->p2p.x - ai->tmp_p2x) > (1.0f - ai->level / 8.0f) * 2.0f + 1.0f)
                        || (!ai->plyr->is_turn && fabsf(opp_x - ai->tmp_opp_x) > 1.0f - (1.0f - ai->level / 8.0f) * 2.0f)) {
                    ai->tmp_p2x = p2x;
                    ai->tmp_opp_x = opp_x;
                    ai->mode = 0;
                }
            }
        }

        return 0;
    }
}

/*
================
ai_AlgMvDblsDeadZone

Between the service line and the baseline, where nobody should stay: goes to the service line, or from further back
behind the baseline, as the character prefers. Not when an opponent is behind the other baseline
================
*/
int ai_AlgMvDblsDeadZone(AI *ai)
{
    static char *alg_name = "MV_DBLS_DEADZONE";
    int s = 0;    // unused: 2001 has a `return s;` behind the tests, which nothing reaches
    float cl_x;
    float cl_z;
    float opp_x;
    float p2x;

    if (ai->plyr->lock) {
        ai_UnLock(ai);
    }
    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 0;
        } else if (fabsf(ai->opp_p.z) >= 11.885f || fabsf(ai->opp2_p.z) >= 11.885f) {
            return 0;
        } else if (ai->p.z <= 11.885f - 1.0f && ai->p.z > 7.4f) {
            return 100;
        } else if (ai->plyr->is_server && ai->plyr->ball->stat == 3) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (ai->mode == 0) {
            if (fabsf(ai->p.z) > 11.885f - 2.0f) {
                if (ai->plyr->chara_no == 4) {
                    ai->mv_tgt.z = 5.9f;
                } else {
                    ai->mv_tgt.z = 11.885f + 0.5f;
                }
            } else if (fabsf(ai->p.z) > 11.885f - 3.0f) {
                if (ai->plyr->chara_no == 1 || ai->plyr->chara_no == 2) {
                    ai->mv_tgt.z = 11.885f + 0.5f;
                } else {
                    ai->mv_tgt.z = 5.9f;
                }
            } else {
                ai->mv_tgt.z = 5.9f;
            }
            ai_MvDblsSetPosX(ai);
            ai_InitMoveToTgt(ai);
            ai_MvDblsThinkRecord(ai);
            ai->mode++;
        }
        ai->move_x = ai->move_z = 0.0f;
        if (ai->plyr->is_turn && !ai->is_move && ai->chk_move_plyr) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        } else if (ai->mode == 1) {
            cl_x = (1.0f - ai->level / 8.0f) * 2.5f + 0.75f;
            cl_z = 1.0f - ai->level / 8.0f + 0.5f;
            if (!ai_MoveToTgt(ai, cl_x, cl_z)) {
                ai->mode++;
            }
        } else if (ai->mode == 2) {
            if (ai->tmp_pair) {
                opp_x = ai->opp2_p.x;
            } else {
                opp_x = ai->opp_p.x;
            }
            if (ai->plyr->pair->hit_time_valid) {
                p2x = ai->plyr->pair->hit_p.x * ai->end_sgn;
            } else {
                p2x = ai->p2p.x;
            }
            if ((ai->plyr->is_turn && fabsf(ai->p2p.x - ai->tmp_p2x) > (1.0f - ai->level / 8.0f) * 2.0f + 1.0f)
                    || (!ai->plyr->is_turn && fabsf(opp_x - ai->tmp_opp_x) > 1.0f - (1.0f - ai->level / 8.0f) * 2.0f)) {
                ai->tmp_p2x = p2x;
                ai->tmp_opp_x = opp_x;
                ai->mode = 0;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgMvDblsReturnPos

While waiting for a serve: follows the server sideways, until the serve is hit
================
*/
int ai_AlgMvDblsReturnPos(AI *ai)
{
    static char *alg_name = "MV_DBLS_RETURN_POS";
    int s;    // unused: see ai_AlgMvDblsBaseLine
    float space;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 2) {
            return 100;
        } else {
            return 0;
        }
    } else {
        space = ai_MvDblsReturnThinkRecord(ai);
        ai_MvDblsSetReturnPos(ai, space, 0.3f);
        if (ai->plyr->opp_plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_MvDblsSetReturnPos

Moves sideways to where the serve is to be expected: see ai_MvSetReturnPos. Here the server can be either opponent
================
*/
static void ai_MvDblsSetReturnPos(AI *ai, float space, float gosa)
{
    float center;

    center = ai_GetServer(ai)->position & 1 ? -2.0f : 2.0f;
    center += space;
    if (ai->plyr->opp_plyr->is_server) {
        center -= ai->opp_p.x / 1.55f;
    } else {
        center -= ai->opp2_p.x / 1.55f;
    }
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
ai_MvDblsThinkRecord

Shifts mv_tgt sideways, up to a quarter of the court, to where the opponent's recorded shots have gone. Needs at least
10 recorded shots
================
*/
static void ai_MvDblsThinkRecord(AI *ai)
{
    int i;
    int s = 0;    // set but never used, in the original as well
    int rec_type = 0;
    int rec_num = 0;
    int rec_cnt_max = 0;
    int left = 0;
    int right = 0;
    static float d_max = (4.115f + 1.37f) / 2.0f;
    PLYR_SHOT_RECORD *rec;

    if (ai->plyr->stat == 2) {
        rec_type = 0;
    } else if (fabsf(ai->opp_p.z) < 11.885f / 2.0f) {
        rec_type = 4;
    } else {
        rec_type = 3;
    }
    rec = ai->plyr->opp_plyr->record[rec_type];
    rec_num = ai->plyr->opp_plyr->record_num[rec_type];
    if (rec_num >= 10) {
        if (rec_num > 100) {
            rec_cnt_max = 100;
        } else {
            rec_cnt_max = rec_num;
        }
        for (i = 0; i < rec_cnt_max; i++) {
            if (rec[i].situation & 4) {
                left++;
            } else if (rec[i].situation & 8) {
                right++;
            }
        }
        ai->mv_tgt.x += (float) (left - right) / rec_cnt_max * d_max;
    }
}

/*
================
ai_MvDblsReturnThinkRecord

Returns how far to shift the place for a return: a little to where the server's recorded serves to this court went.
Needs at least 6 recorded serves
================
*/
static float ai_MvDblsReturnThinkRecord(AI *ai)
{
    int i;
    int cnt = 0;
    int rec_num = 0;
    int rec_cnt_max = 0;
    int left = 0;
    int right = 0;
    static float d_max_x = (4.115f + 1.37f) / 4.0f;
    float space = 0.0f;
    PLYR_SHOT_RECORD *rec;

    if (ai->plyr->opp_plyr->is_server) {
        rec = ai->plyr->opp_plyr->record[0];
        rec_num = ai->plyr->opp_plyr->record_num[0];
    } else {
        rec = ai->plyr->opp_plyr->pair->record[0];
        rec_num = ai->plyr->opp_plyr->pair->record_num[0];
    }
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
        space = (float) (left - right) / cnt * d_max_x * 0.2f;
    }

    return space;
}

/*
================
ai_MvDblsSetPosX

Sets the x of mv_tgt. When the partner takes the ball, that is the half which the partner leaves open. Otherwise it is
the middle of what the next hitter can reach of the player's own half; the lower the level, the further off it is to one
side. Also notes in tmp_pair which opponent the next hitter is, and in tmp_opp_x and tmp_p2x where that one and the
partner are
================
*/
static void ai_MvDblsSetPosX(AI *ai)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int flag = 0;    // set but never used
    float opp_x;
    float opp_z;
    float wr;
    float wl;
    float range_z;
    float hp_x;    // unused as well
    float hit_x = ai->plyr->pair->hit_p.x * ai->end_sgn;
    float base = (4.115f + 1.37f) / 2.0f;
    float space = (8 - ai->level) * 0.3f;
    float half_w;
    float line;

    if (ai->is_move) {
        if (ai->plyr->pair->hit_time_valid) {
            if (hit_x <= ai->p.x) {
                if (hit_x > 1.5f) {
                    ai->mv_tgt.x = -base + (hit_x - base) / 2.0f;
                } else {
                    ai->mv_tgt.x = base + (hit_x + base) / 2.0f;
                }
            } else {
                if (hit_x < -1.5f) {
                    ai->mv_tgt.x = base + (hit_x + base) / 2.0f;
                } else {
                    ai->mv_tgt.x = -base + (hit_x - base) / 2.0f;
                }
            }
        } else {
            if (ai->p2p.x <= ai->p.x) {
                ai->mv_tgt.x = base + (ai->p2p.x + base) / 2.0f;
            } else {
                ai->mv_tgt.x = -base + (ai->p2p.x - base) / 2.0f;
            }
        }
    } else {
        half_w = 4.115f + 1.37f;
        // this has no effect: mv_tgt.x is set again below
        if (fabsf(ai->p2p.x) > half_w) {
            ai->mv_tgt.x = 0.0f;
        }
        if (ai->plyr->ball->stat == 3) {
            opp_x = ai->plyr->ball->drop_p.x * ai->end_sgn;
            opp_z = ai->plyr->ball->drop_p.z * ai->end_sgn;
            if (ai->plyr->opp_plyr->is_returner) {
                ai->tmp_pair = 0;
            } else {
                ai->tmp_pair = 1;
            }
        } else {
            if (ai_ChkNextHitter(ai)) {
                opp_x = ai->opp2_p.x;
                opp_z = ai->opp2_p.z;
                ai->tmp_pair = 1;
            } else {
                opp_x = ai->opp_p.x;
                opp_z = ai->opp_p.z;
                ai->tmp_pair = 0;
            }
            if (ai->plyr->ball->bound_cnt == 0) {
                opp_x = ai->plyr->ball->drop_p.x;
                opp_z = ai->plyr->ball->drop_p.z;
                if (ai->plyr->ball->drop2_time > 0) {
                    opp_x = (ai->plyr->ball->drop2_p.x + opp_x) * 0.5f;
                    opp_z = (ai->plyr->ball->drop2_p.z + opp_z) * 0.5f;
                }
                opp_x *= ai->end_sgn;
                opp_z *= ai->end_sgn;
            }
        }
        line = 4.4f;
        range_z = (ai->mv_tgt.z - opp_z) / (line - opp_z);
        if (ai->p.z < line) {
            range_z *= 0.8f;
        }

        if (ai->p.x > ai->p2p.x) {
            wr = opp_x + (half_w - opp_x) * range_z;
            wl = opp_x - range_z * opp_x;
        } else {
            wr = opp_x + -opp_x * range_z;
            wl = opp_x - (half_w + opp_x) * range_z;
        }
        ai->mv_tgt.x = (wr + wl) / 2.0f;
        ai->mv_tgt.x = MIN(half_w + 0.5f, MAX(-half_w - 0.5f, ai->mv_tgt.x));
        ai->mv_tgt.x += space * SIGN((RANDOM_TO(200) - 100.0f) / 100.0f);
    }

    if (ai->tmp_pair) {
        ai->tmp_opp_x = ai->opp2_p.x;
    } else {
        ai->tmp_opp_x = ai->opp_p.x;
    }
    if (ai->plyr->pair->hit_time_valid) {
        ai->tmp_p2x = hit_x;
    } else {
        ai->tmp_p2x = ai->p2p.x;
    }
}

/*
================
ai_ChkNextHitter

Says which opponent will take the ball: 0 for opp_plyr, 1 for the partner. A lob is for the one on the side where it
comes down, or the nearer one; any other ball is for the one whom it passes more closely
================
*/
static int ai_ChkNextHitter(AI *ai)
{
    float hp_x = 0.0f;
    float hp_z;
    float hp2p_x = 0.0f;
    float hp2p_z;
    float dx;
    float dz;
    float d;
    float dx2p;
    float dz2p;
    float d2p;
    int i;
    int sgn = ai->end_sgn;

    if (ai->tmp_lob) {
        if (ai->plyr->ball->drop_p.x * sgn * ai->opp_p.x > 0.0f && ai->opp_p.x * ai->opp2_p.x < 0.0f) {
            return 0;
        } else if (ai->plyr->ball->drop_p.x * sgn * ai->opp2_p.x > 0.0f && ai->opp_p.x * ai->opp2_p.x < 0.0f) {
            return 1;
        } else {
            hp_x = ai->plyr->ball->drop_p.x * sgn;
            dx = fabsf(ai->opp_p.x - hp_x);
            hp_z = ai->plyr->ball->drop_p.z * sgn;
            dz = fabsf(ai->opp_p.z - hp_z);
            d = sqrt(dx * dx + dz * dz);
            hp2p_x = ai->plyr->ball->drop_p.x * sgn;
            dx2p = fabsf(ai->opp2_p.x - hp2p_x);
            hp2p_z = ai->plyr->ball->drop_p.z * sgn;
            dz2p = fabsf(ai->opp2_p.z - hp2p_z);
            d2p = sqrt(dx2p * dx2p + dz2p * dz2p);
            if (d < d2p) {
                return 0;
            } else {
                return 1;
            }
        }
    }

    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].stat == 5) {
            hp_x = ai->plyr->ball->drop_p.x * sgn;
            dx = fabsf(ai->opp_p.x - hp_x);
            hp_z = ai->plyr->ball->drop_p.z * sgn;
            dz = fabsf(ai->opp_p.z - hp_z);
            d = sqrt(dx * dx + dz * dz);
            hp2p_x = ai->plyr->ball->drop_p.x * sgn;
            dx2p = fabsf(ai->opp2_p.x - hp2p_x);
            hp2p_z = ai->plyr->ball->drop_p.z * sgn;
            dz2p = fabsf(ai->opp2_p.z - hp2p_z);
            d2p = sqrt(dx2p * dx2p + dz2p * dz2p);
            if (d < d2p) {
                return 0;
            } else {
                return 1;
            }
        }

        if (ai->plyr->antcp_ball[i].p.z * sgn <= ai->opp_p.z) {
            if (hp_x == 0.0f) {
                hp_x = ai->plyr->antcp_ball[i].p.x * sgn;
                dx = fabsf(ai->opp_p.x - hp_x);
            }
            if (hp2p_x != 0.0f) {
                if (dx < dx2p) {
                    return 0;
                } else {
                    return 1;
                }
            }
        }

        if (ai->plyr->antcp_ball[i].p.z * sgn <= ai->opp2_p.z) {
            if (hp2p_x == 0.0f) {
                hp2p_x = ai->plyr->antcp_ball[i].p.x * sgn;
                dx2p = fabsf(ai->opp2_p.x - hp2p_x);
            }
            if (hp_x != 0.0f) {
                if (dx < dx2p) {
                    return 0;
                } else {
                    return 1;
                }
            }
        }
    }
}

/*
================
ai_UnLock

Stops preparing a shot
================
*/
static void ai_UnLock(AI *ai)
{
    ai->plyr->lock = 0;
    ai->plyr->lock_ready = 0;
    ai->plyr->charge_cnt = 0;
    ai->plyr->charge_cnt_rec = 0;
}
