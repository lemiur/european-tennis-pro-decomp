// ai_ntdb.c -- the computer player's play at the net in doubles (alg_type 9)
//
// How the algorithms work is explained in ai_nt.c. Here they also give up when the partner takes the ball (is_move).

#include "common.h"

static int ai_ScoreNtDblsCheckRecord(AI *ai);
static int ai_ScoreNtDblsLobFrequency(AI *ai, float opp_z);

/*
================
ai_AlgNtDblsIdle

For the partner of the server until the point begins (stat 3): does nothing. Ai_Exec returns before it chooses anything
in that state, so this is never used
================
*/
int ai_AlgNtDblsIdle(AI *ai)
{
    int s;

    if (ai->alg_no < 0) {
        if (ai->plyr->stat == 3) {
            s = 100;
        } else {
            s = 0;
        }
        return s;
    } else {
        if (ai->plyr->stat != 3) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }
        return 0;
    }
}

/*
================
ai_AlgNtDblsNormal

A soft slice to the safer side, behind the service line. For low levels, for a fast ball, and when the opponent's shots
don't follow a pattern
================
*/
int ai_AlgNtDblsNormal(AI *ai)
{
    static char *alg_name = "NT_DBLS_NORMAL";
    float sgn;
    float s = 0.0f;
    static int level_bonus[9] = { 15, 12, 9, 6, 3, 3, 3, 3, 3 };

    if (ai->alg_no < 0) {
        s += 15.0f;
        s += level_bonus[ai->level];
        if (ai->plyr->ball->spd > 0.8f) {
            s += RANDOM_TO(30);
        }
        s += (100.0f - ai_ScoreNtDblsCheckRecord(ai)) * 0.3f;

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 1;
            ai->tgt_z = RANDOM_TO(200) / 100.0f + 6.4f;
            sgn = ai_GetDblsOppSafetySideSgn(ai);
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f - (RANDOM_TO(300) - 150.0f) / 100.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsRally

A soft, deep slice to the safer side. For low levels, and for a ball below the height of the net
================
*/
int ai_AlgNtDblsRally(AI *ai)
{
    static char *alg_name = "NT_DBLS_RALLY";
    int s = 0;
    int sgn;
    static int level_bonus[9] = { 12, 9, 6, 3 };
    static int character_bonus[17] = { 5, 15, 20, 5, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        s += 20;
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai->hit_p.y < 1.067f) {
            s += 15;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            if (ai->plyr->ball->drop_p.z * ai->end_sgn <= ai->p.z) {
                ai->power = 0.15f;
                if (fabsf(ai->plyr->ball->drop_p.z) < 3.0f) {
                    ai->tgt_z -= 2.0f;    // BUG: tgt_z is only set below
                }
            }
            ai->spin = 1;
            ai->tgt_z = 11.885f - 0.5f - RANDOM_TO(100) / 100.0f;
            sgn = ai_GetDblsOppSafetySideSgn(ai);
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.0f - (RANDOM_TO(100) - 50.0f) / 100.0f);
            if (ai->spin == 0) {
                alg_name = "NT_DBLS_RALLY_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "NT_DBLS_RALLY_SLICE";
            } else {
                alg_name = "NT_DBLS_RALLY_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsHardHit

A hard shot to where the opponents leave room: flat for a volley, topspin after the bounce. For high levels, and not for
a ball that is too low. With little time left it gets less power
================
*/
int ai_AlgNtDblsHardHit(AI *ai)
{
    static char *alg_name = "NT_DBLS_HARDHIT";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float d;    // unused as well
    static int level_bonus[9] = { 15, 20, 35, 45, 50, 50, 50, 50, 50 };
    static int character_bonus[17] = { 20, 10, 5, 15, 10, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += RANDOM_TO(20);
        if (fabsf(ai->plyr->ball->drop_p.z) > fabsf(ai->hit_p.z)) {
            if (ai->hit_p.y < 1.2f) {
                return 0;
            }
        } else {
            if (ai->hit_p.y < 0.3f) {
                return 0;
            }
        }

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            if (fabsf(ai->plyr->ball->drop_p.z) > fabsf(ai->hit_p.z)) {
                ai->spin = 0;
            } else {
                ai->spin = 2;
            }
            if (ai->level == 0 && ai->spin == 2) {
                ai->power = 0.9f;
            }
            if (ai->spin == 0) {
                alg_name = "NT_DBLS_HARDHIT_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "NT_DBLS_HARDHIT_SLICE";
            } else {
                alg_name = "NT_DBLS_HARDHIT_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            ai_SetDblsOpenSpaceTarget(ai);
            if (ai->plyr->hit_time_valid) {
                if (ai->plyr->hit_time / 30.0f < ai->power && ai->plyr->hit_time >= ai->plyr->ball->drop_time) {
                    ai->power = ai->plyr->hit_time / 30.0f;
                } else if (ai->plyr->hit_time < ai->plyr->ball->drop_time) {
                    if (ai->plyr->hit_time / 15.0f < ai->power) {
                        ai->power = ai->plyr->hit_time / 15.0f;
                    }
                }
            }
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsTarget

A hard shot at the opponent who is nearer to the net, for a high ball
================
*/
int ai_AlgNtDblsTarget(AI *ai)
{
    static char *alg_name = "NT_DBLS_TARGET";
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float s = 0.0f;
    float d;    // unused as well
    float opp_x;
    float opp_z;
    static int level_bonus[9] = { 3, 6, 9, 12, 15, 15, 15, 15, 15 };
    static int character_bonus[17] = { 20, 10, 5, 15, 10, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (ai->hit_p.y < 1.067f + 0.1f) {
            return 0;
        } else if (fabsf(ai->opp_p.z) > 7.4f && fabsf(ai->opp2_p.z) > 7.4f) {
            return 0;
        } else {
            s += 20.0f;
        }

        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];

        if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
            opp_z = fabsf(ai->opp_p.z);
        } else {
            opp_z = fabsf(ai->opp2_p.z);
        }

        s += (6.4f + 1.0 - opp_z) / (6.4f + 1.0) * 20.0f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
                opp_x = ai->opp_p.x;
            } else {
                opp_x = ai->opp2_p.x;
            }
            ai->tgt_z = 5.4f;
            ai->tgt_x = opp_x;
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 15.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 15.0f;
            }
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsAngle

A short, hard shot across the court, for a high ball. opp is the opponent who has to cover the far side: the better the
closer to the middle and the further back. Not when both are on that side
================
*/
int ai_AlgNtDblsAngle(AI *ai)
{
    static char *alg_name = "NT_DBLS_ANGLE";
    float s = 0.0f;
    float opp_x;
    float opp_z;
    PLYR *opp;
    static int level_bonus[9] = { 5, 10, 15, 20, 25, 25, 25, 25, 25 };
    static int character_bonus[17] = { 10, 15, 10, 15, 20, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (ai->hit_p.y < 1.067f + 0.1f) {
            return 0;
        }
        s += 5.0f;
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai->p.x >= 0.0f) {
            if (ai->opp_p.x >= 0.0f) {
                if (ai->opp2_p.x >= 0.0f) {
                    if (fabsf(ai->opp_p.x) < fabsf(ai->opp2_p.x)) {
                        opp_x = ai->opp_p.x;
                        opp_z = ai->opp_p.z;
                        opp = ai->plyr->opp_plyr;
                    } else {
                        opp_x = ai->opp2_p.x;
                        opp_z = ai->opp2_p.z;
                        opp = ai->plyr->opp_plyr->pair;
                    }
                } else {
                    opp_x = ai->opp2_p.x;
                    opp_z = ai->opp2_p.z;
                    opp = ai->plyr->opp_plyr->pair;
                }
            } else {
                if (ai->opp2_p.x >= 0.0f) {
                    opp_x = ai->opp_p.x;
                    opp_z = ai->opp_p.z;
                    opp = ai->plyr->opp_plyr;
                } else {
                    return 0;
                }
            }
        } else {
            if (ai->opp_p.x >= 0.0f) {
                if (ai->opp2_p.x >= 0.0f) {
                    return 0;
                } else {
                    opp_x = ai->opp_p.x;
                    opp_z = ai->opp_p.z;
                    opp = ai->plyr->opp_plyr;
                }
            } else {
                if (ai->opp2_p.x >= 0.0f) {
                    opp_x = ai->opp2_p.x;
                    opp_z = ai->opp2_p.z;
                    opp = ai->plyr->opp_plyr->pair;
                } else {
                    if (fabsf(ai->opp_p.x) < fabsf(ai->opp2_p.x)) {
                        opp_x = ai->opp_p.x;
                        opp_z = ai->opp_p.z;
                        opp = ai->plyr->opp_plyr;
                    } else {
                        opp_x = ai->opp2_p.x;
                        opp_z = ai->opp2_p.z;
                        opp = ai->plyr->opp_plyr->pair;
                    }
                }
            }
        }
        if (ai->p.x * opp_x > 0.0f) {
            s += 25.0f;
        } else if (fabsf(opp_z) < 7.4f && fabsf(opp->pair->p.z) > 7.4f) {
            s -= 10.0f;
        } else {
            s += (4.115f + 1.37f - fabsf(opp_x)) / (4.115f + 1.37f) * 20.0f;
        }
        s += fabsf(opp_z) / (11.885f + 1.0f) * 10.0f;
        if (ai->plyr->opp_plyr->chara_no == 1 || ai->plyr->opp_plyr->chara_no == 2) {
            s += 5.0f;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 4.4f;
            ai->tgt_x = (ai->plyr->cort->half_width - 3.0f + ai->level / 8.0f * 2.5f) * -SIGN(ai->p.x);
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 15.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 15.0f;
            }
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsDrop

A drop shot in front of the opponent who is further back, for a slow ball. Not when both are at the net
================
*/
int ai_AlgNtDblsDrop(AI *ai)
{
    static char *alg_name = "NT_DBLS_DROP";
    int sgn;
    float s = 0.0f;
    float opp_z;
    float opp_no;
    static int level_bonus[9] = { 2, 4, 6, 8, 10, 10, 10, 10, 10 };
    static int character_bonus[17] = { 5, 10, 15, 10, 15, 5, 10, 20, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (fabsf(ai->opp_p.z) <= 7.4f && fabsf(ai->opp2_p.z) <= 7.4f) {
            return 0;
        }
        if (ai->plyr->ball->spd > 0.8f) {
            return 0;
        }
        s += 5.0f;
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];

        if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
            opp_no = ai->plyr->opp_plyr->no;
            opp_z = fabsf(ai->opp_p.z);
        } else {
            opp_no = ai->plyr->opp_plyr->pair->no;
            opp_z = fabsf(ai->opp2_p.z);
        }
        s += MIN(30.0f, opp_z * 30.0f / (11.885f + 1.0f));
        // guess: chara_no was meant, as in ai_AlgNtDblsAngle; no is only the number of the player in the match
        if (opp_no == 1.0f || opp_no == 2.0f) {
            s += 10.0f;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.25f;
            ai->spin = 1;
            ai->drop_sw = 1;
            ai->tgt_z = (1.0f - ai->level / 8.0f) * 3.5f + 1.5f;
            if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
                sgn = SIGN(ai->opp2_p.x);
            } else {
                sgn = SIGN(ai->opp_p.x);
            }
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDblsLob

A lob over the opponent who is nearer to the net, for a slow ball. Only when one of them is within 4.4 m of it
================
*/
int ai_AlgNtDblsLob(AI *ai)
{
    static char *alg_name = "NT_DBLS_LOB";
    int s = 0;
    int sgn;
    float opp_no;
    float opp_z;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int character_bonus[17] = { 5, 10, 20, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (fabsf(ai->opp_p.z) > 4.4f && fabsf(ai->opp2_p.z) > 4.4f) {
            return 0;
        }
        if (ai->plyr->ball->spd > 0.8f) {
            return 0;
        }
        s = 0;
        s += character_bonus[ai->plyr->chara_no];
        if (fabsf(ai->opp_p.z) <= 7.4f && fabsf(ai->opp2_p.z) <= 7.4f) {
            s += 10.0f;
        }
        if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
            s += ai_ScoreNtDblsLobFrequency(ai, fabsf(ai->opp_p.z)) * 0.2f;
            s += ai_ScoreNtDblsLobFrequency(ai, fabsf(ai->opp2_p.z)) * 0.3f;
            opp_no = ai->plyr->opp_plyr->no;
        } else {
            s += ai_ScoreNtDblsLobFrequency(ai, fabsf(ai->opp_p.z)) * 0.3f;
            s += ai_ScoreNtDblsLobFrequency(ai, fabsf(ai->opp2_p.z)) * 0.2f;
            opp_no = ai->plyr->opp_plyr->pair->no;
        }
        s += RANDOM_TO(40);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 2;
            ai->lob_sw = 1;
            ai->tgt_z = 11.885f - 1.0f;
            if (fabsf(ai->opp_p.z) <= fabsf(ai->opp2_p.z)) {
                sgn = SIGN(ai->opp_p.x);
            } else {
                sgn = SIGN(ai->opp2_p.x);
            }
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_ScoreNtDblsShotSpare

0 to 100: how much time is left when the player has run to the ball. 50 frames or more give 100. Not called by anything
================
*/
static int ai_ScoreNtDblsShotSpare(AI *ai)
{
    int s;
    int time;
    int move_time;
    float d;
    float mag_point;
    static float speed = 0.13f;
    static int base_point = 50;

    time = ai->hit_time - ai->plyr->ball->time;
    d = ABS(ai->plyr->p.x - ai->plyr->ball->drop_p.x);
    move_time = (int) (d / speed);
    mag_point = 100.0f / base_point;
    s = (int) ((time - move_time) * mag_point);
    s = MIN(100, MAX(0, s));
    return s;
}

/*
================
ai_ScoreNtDblsCheckRecord

0 to 100: how often the opponent, in this situation, has hit to the same side and with the same spin as in
the last record
================
*/
static int ai_ScoreNtDblsCheckRecord(AI *ai)
{
    int s = 0;
    int chk;
    int chk_end = 0;
    int cnt = 0;
    int base_num = 0;
    PLYR_SHOT_RECORD *rec_base;
    PLYR_SHOT_RECORD *rec_tmp;

    if (ai->rec_tmp_num < 2) {
        return 0;
    } else if (ai->rec_tmp_num >= 100) {
        chk_end = 100;
    } else {
        chk_end = ai->rec_tmp_num;
    }
    base_num = (ai->rec_tmp_num - 1) % 100;
    rec_base = ai->rec_tmp[base_num];
    for (chk = 0; chk < chk_end; chk++) {
        rec_tmp = ai->rec_tmp[chk];
        if ((rec_tmp->situation & 4) == (rec_base->situation & 4)
                && (rec_tmp->situation & 8) == (rec_base->situation & 8)
                && (rec_tmp->spin_and_shot_type & 0x38) == (rec_base->spin_and_shot_type & 0x38)) {
            cnt++;
        }
    }
    s = (cnt - 1) * 100 / ai->rec_tmp_num;
    return s;
}

/*
================
ai_ScoreNtDblsLobFrequency

0 to 100: how close to the net an opponent at opp_z is, give or take up to 25 by chance (nothing at level 8)
================
*/
static int ai_ScoreNtDblsLobFrequency(AI *ai, float opp_z)
{
    float s = 0.0f;
    float base = 4.4f;
    float z;
    int r;

    z = MAX(0.0f, opp_z - 3.0f);
    if (z > base) {
        return 0;
    }
    s = (base - z) * 100.0f / base;
    r = (int) ((1.0f - ai->level / 8.0f) * 50.0f);
    if (r > 0) {
        s += RANDOM_TO(r) - r / 2;
    }
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}
