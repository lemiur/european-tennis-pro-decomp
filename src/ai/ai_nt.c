// ai_nt.c -- the computer player's play at the net in singles (alg_type 8)
//
// Used up to 7.4 m from the net. As in ai_bs.c, each algorithm first returns its score, and once it is chosen, it sets
// power, spin and target (mode 0) and gives up (alg_no = -1) when it is no longer the player's turn. level_bonus goes
// by level and character_bonus by character. Nothing reads alg_name.
//
// hit_time / 15 is the most power that a volley gets, hit_time / 30 a ball that has bounced.
//
// BUG: level goes up to 8, but in ai_AlgNtAngle, ai_AlgNtDrop and ai_AlgNtTarget level_bonus has only 5 entries. Level
// 5 reads the gap behind the table, which is 0, and levels 6 to 8 the first three entries of character_bonus.

#include "common.h"

static int ai_ScoreNtCheckRecord(AI *ai);

/*
================
ai_AlgNtIdle
================
*/
int ai_AlgNtIdle(AI *ai)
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
ai_AlgNtNormal

A soft slice to any place behind the service line. For low levels, for a fast ball, and when the opponent's shots
don't follow a pattern

BUG: s is never set to 0, so the score starts with what is on the stack
================
*/
int ai_AlgNtNormal(AI *ai)
{
    static char *alg_name = "NT_NORMAL";
    float s;
    static int level_bonus[9] = { 10, 8, 6, 4, 2, 2, 2, 2, 2 };

    if (ai->alg_no < 0) {
        s += 5.0f;
        s += level_bonus[ai->level];
        if (ai->plyr->ball->spd > 0.8f) {
            s += RANDOM_TO(30);
        }
        s += (100.0f - ai_ScoreNtCheckRecord(ai)) * 0.2f;

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 1;
            ai->tgt_z = RANDOM_TO(200) / 100.0f + 6.4f;
            ai->tgt_x = (RANDOM_TO(700) - 350.0f) / 100.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtRally

A soft, deep slice to the side away from the opponent. For low levels, and for a ball below the height of the net
================
*/
int ai_AlgNtRally(AI *ai)
{
    static char *alg_name = "NT_RALLY";
    int s = 0;
    int sgn;
    float d;
    static int level_bonus[9] = { 15, 12, 9, 6, 3, 3, 3, 3, 3 };
    static int character_bonus[17] = { 5, 15, 20, 5, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        s += 15;
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai->hit_p.y < 1.067f) {
            s += 10;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->tgt_z = 11.885f - 0.5f - RANDOM_TO(100) / 100.0f;
            if (ai->plyr->ball->drop_p.z * ai->end_sgn <= ai->p.z) {
                ai->power = 0.15f;
                if (fabsf(ai->plyr->ball->drop_p.z) < 3.0f) {
                    ai->tgt_z -= 2.0f;
                }
            }
            ai->spin = 1;
            sgn = -SIGN(ai->opp_p.x);
            d = 1.0f - ai->level / 8.0f;
            ai->tgt_x = (ai->plyr->cort->half_width - 0.25f - d) * sgn;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtHardHit

A hard shot to the side away from the opponent, a metre deeper than the opponent stands. For high levels; hardly ever
for a low ball. With little time left after the bounce it gets less power, or topspin if the opponent is at the net
================
*/
int ai_AlgNtHardHit(AI *ai)
{
    static char *alg_name = "NT_HARDHIT";
    int s = 0;
    int sgn;
    float d;
    static int level_bonus[9] = { 10, 20, 30, 40, 50, 50, 50, 50, 50 };
    static int character_bonus[17] = { 20, 10, 5, 15, 10, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai->hit_p.y < 1.21f) {
            s -= 50;
        }
        s += RANDOM_TO(30);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinTypeNet(ai);
            ai->tgt_z = MIN(11.885f - 1.0f, MAX(6.4f, fabsf(ai->opp_p.z) + 1.0f));
            if (ai->spin == 0) {
                alg_name = "NT_HARDHIT_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "NT_HARDHIT_SLICE";
            } else {
                alg_name = "NT_HARDHIT_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            sgn = -SIGN(ai->opp_p.x);
            d = (1.0f - ai->level / 8.0f) * 2.0f;
            ai->tgt_x = (ai->plyr->cort->half_width - 0.5f - d) * sgn;
            if (ai->plyr->hit_time_valid) {
                if (ai->plyr->hit_time / 30.0f < ai->power && ai->plyr->hit_time >= ai->plyr->ball->drop_time) {
                    ai->power = ai->plyr->hit_time / 30.0f;
                    if (fabsf(ai->opp_p.z) < 7.4f) {
                        ai->spin = 2;
                        ai->power = 1.2f;
                    } else {
                        ai->tgt_z = 11.885f - 1.0f;
                    }
                } else if (ai->plyr->hit_time < ai->plyr->ball->drop_time) {
                    if (ai->plyr->hit_time / 15.0f < ai->power) {
                        ai->power = ai->plyr->hit_time / 15.0f;
                    }
                }
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtPowerSpin

A hard topspin shot past an opponent at the net. Only when the ball bounces in front of the player and there is time;
level 8 always takes it then
================
*/
int ai_AlgNtPowerSpin(AI *ai)
{
    static char *alg_name = "NT_POWER_SPIN";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int level_bonus[9] = { 0, 10, 30, 35, 40, 45, 50, 55, 60 };
    static int character_bonus[17] = { 5, 15, 20, 5, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (fabsf(ai->opp_p.z) > 7.4f) {
            return 0;
        }
        if (fabsf(ai->plyr->ball->drop_p.z) > fabsf(ai->p.z)) {
            return 0;
        }
        if (ai->hit_time < 30) {
            return 0;
        }
        if (ai->level == 0) {
            return 0;
        }
        if (!ai_ChkPowerSpin(ai)) {
            return 0;
        }
        if (ai->level == 8) {
            return 100;
        }
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai->hit_p.y < 1.067f) {
            s += 20;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai->spin = 2;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn || ai->is_move) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        ai_SetHardHitTgtX(ai);
        ai_SetHardHitTgtZ(ai);

        return 0;
    }
}

/*
================
ai_AlgNtAngle

A short, hard shot across the court. Only for a high ball, and when the opponent is on the same side as the player;
better the further out the player and the further back the opponent
================
*/
int ai_AlgNtAngle(AI *ai)
{
    static char *alg_name = "NT_ANGLE";
    float s = 0.0f;
    static int level_bonus[5] = { -15, -5, 8, 12, 15 };
    static int character_bonus[17] = { 10, 15, 10, 15, 20, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (ai->p.x * ai->opp_p.x < 0.0f) {
            return 0;
        }
        if (ai->hit_p.y < 1.067f + 0.1f) {
            return 0;
        }
        s += 10.0f;
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += fabsf(ai->p.x) / 4.115f * 25.0f;
        if (fabsf(ai->opp_p.z) > 7.4f) {
            s += fabsf(ai->opp_p.z) / (11.885f + 1.0) * 15.0f;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinTypeNet(ai);
            ai->tgt_z = 4.4f;
            ai->tgt_x = (ai->plyr->cort->half_width - (9 - ai->level) / 9.0f * 3.0f) * -SIGN(ai->p.x);
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time / 15.0f < ai->power && ai->plyr->hit_time_valid) {
                ai->power = ai->plyr->hit_time / 15.0f;
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgNtDrop

A drop shot straight ahead. Only when the opponent is back from the net: the further back, and the nearer the player is
to the net, the better
================
*/
int ai_AlgNtDrop(AI *ai)
{
    static char *alg_name = "NT_DROP";
    int sgn;
    float s = 0.0f;
    static int level_bonus[5] = { -5, -2, 0, 2, 5 };
    static int character_bonus[17] = { 5, 10, 15, 10, 15, 5, 10, 20, 10, 10, 10, 10, 10, 10, 10 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (fabsf(ai->opp_p.z) <= 7.4f) {
            return 0;
        }
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (fabsf(ai->opp_p.z) > 7.4f) {
            if (fabsf(ai->opp_p.z) > 11.885f + 2.5f) {
                s += 30.0f;
            } else {
                s += (fabsf(ai->opp_p.z) - 7.4f) / (11.885f + 2.5f - 7.4f) * 30.0f;
            }
        }
        s -= (MAX(2.0f, MIN(6.4f, ai->p.z)) - 2.0f) * 20.0f / 4.4f;
        s += RANDOM_TO(20);

        return s;
    }

    if (ai->mode == 0) {
        ai->power = 0.25f;
        ai->spin = 1;
        ai->drop_sw = 1;
        ai->tgt_z = 6.4f - 3.0f - ai->level / 8.0f * 2.0f;
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f);
        ai->mode = 1;
    } else {
        if (!ai->plyr->is_turn) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }
    }

    return 0;
}

/*
================
ai_AlgNtTarget

A hard shot at the feet of an opponent at the net, for a high ball
================
*/
int ai_AlgNtTarget(AI *ai)
{
    static char *alg_name = "NT_TARGET";
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float s = 0.0f;
    static int level_bonus[5] = { -15, -5, 5, 12, 15 };
    static int character_bonus[17] = { 20, 10, 5, 15, 10, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        if (ai->hit_p.y < 1.067f + 0.1f) {
            return 0;
        } else if (fabsf(ai->opp_p.z) > 7.4f) {
            return 0;
        } else {
            s += 20.0f;
        }

        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += (7.4f - fabsf(ai->opp_p.z)) / 7.4f * 20.0f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinTypeNet(ai);
            ai->tgt_z = ai->opp_p.z + 1.0f;
            ai->tgt_x = ai->opp_p.x;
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
ai_ScoreNtShotSpare

0 to 100: how much time is left when the player has run to the ball. 50 frames or more give 100. Not called by anything
================
*/
static int ai_ScoreNtShotSpare(AI *ai)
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
ai_ScoreNtCheckRecord

0 to 100: how often the opponent, in this situation, has hit to the same side and with the same spin as in
the last record
================
*/
static int ai_ScoreNtCheckRecord(AI *ai)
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
