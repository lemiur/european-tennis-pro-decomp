// ai_bs.c -- the computer player's strokes from the baseline in singles (alg_type 6)
//
// Every algorithm has two parts. While ai->alg_no is negative, ai_ThinkNextAlg asks each for its score, and the highest
// wins; 0 means that the shot is out of the question. The one chosen is then called in every frame: it sets power and spin
// once (mode 0), aims, and gives up (alg_no = -1) when it is no longer the player's turn.
//
// sgn is the side that the ball goes to, 1 for the player's right and -1 for the left. fore_sgn is 1 for a forehand and -1
// for a backhand. A cross goes to the side away from the racket, and a reverse cross to the racket's side. level is the
// computer's strength, 0 to 8. score_bonus goes by level and score_charatype by character.
//
// Nothing reads alg_name, nor the tgt_ tables here; ai_bsdb.c uses most of its own.

#include "common.h"

static int ai_ScoreBsGetTopTwo(AI *ai);
static int ai_ScoreBsShotSpare(AI *ai);
static int ai_ScoreBsLobFrequency(AI *ai);
static int ai_ScoreBsApproachFrequency(AI *ai);
static int ai_ScoreBsPowerSpinFrequency(AI *ai);
static int ai_ScoreBsCheckRecord(AI *ai);
static int ai_ScoreBsOpenSpace(AI *ai, int sgn);

/*
================
ai_AlgBsIdle

Does nothing. Another algorithm needs more than its score of 0 to be chosen
================
*/
int ai_AlgBsIdle(AI *ai)
{
    int s = 0;

    if (ai->alg_no < 0) {
        s = 0;
        return s;
    } else {
        return 0;
    }
}

/*
================
ai_AlgBsCrossRally

A steady shot across the court. For low levels, and when the opponent stays back

guess: the first test should have sgn in place of fore_sgn, as in ai_bsdb.c and ai_rt.c. This way it rules the shot out
where it fits best, in the corner on the side of the stroke. The other shots across the court have the same test
================
*/
int ai_AlgBsCrossRally(AI *ai)
{
    static char *alg_name = "BS_CROSS_RALLY";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 15, 10, 10, 15, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 0, -5, -10, -15, -15, -15, -15, -15 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 0.5f, 0.5f, 0.5f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 200, 200, 200 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
        }
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.2f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - 2.5f + ai->level / 8.0f * 2.0f;
            if (ai->spin == 0) {
                alg_name = "BS_CROSS_RALLY_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_CROSS_RALLY_SLICE";
            } else {
                alg_name = "BS_CROSS_RALLY_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.5f + ai->level / 8.0f * 2.0f);

        return 0;
    }
}

/*
================
ai_AlgBsCrossHardHit

A hard shot across the court. For high levels, and when the opponent is far from where it goes
================
*/
int ai_AlgBsCrossHardHit(AI *ai)
{
    static char *alg_name = "BS_CROSS_HARDHIT";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 20, 15, 20, 5, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -15, -10, -5, 0, 5, 5, 5, 5, 5 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 300, 300, 300 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.25f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreBsCheckRecord(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            if (ai->spin == 0) {
                alg_name = "BS_CROSS_HARDHIT_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_CROSS_HARDHIT_SLICE";
            } else {
                alg_name = "BS_CROSS_HARDHIT_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.5f + ai->level / 8.0f * 2.0f);
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsRevCrossRally

A steady reverse cross: a forehand from the backhand side of the court, or a backhand from the forehand side. For low
levels, and when the opponent stays back
================
*/
int ai_AlgBsRevCrossRally(AI *ai)
{
    static char *alg_name = "BS_REVCROSS_RALLY";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 15, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, -5, -10, -15, -20, -20, -20, -20, -20 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 0.5f, 0.5f, 0.5f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 200, 200, 200 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.2f;
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - 2.5f + ai->level / 8.0f * 2.0f;
            if (ai->spin == 0) {
                alg_name = "BS_REVCROSS_RALLY_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_REVCROSS_RALLY_SLICE";
            } else {
                alg_name = "BS_REVCROSS_RALLY_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.5f + ai->level / 8.0f * 2.0f);

        return 0;
    }
}

/*
================
ai_AlgBsRevCrossHardHit

A hard reverse cross. For high levels
================
*/
int ai_AlgBsRevCrossHardHit(AI *ai)
{
    static char *alg_name = "BS_REVCROSS_HARDHIT";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 20, 10, 10, 10, 20, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -15, -10, -5, 0, 5, 5, 5, 5, 5 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 300, 300, 300 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.25f;
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai_IsOppStayBack(ai)) {
            s += 5.0f;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            if (ai->spin == 0) {
                alg_name = "BS_REVCROSS_HARDHIT_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_REVCROSS_HARDHIT_SLICE";
            } else {
                alg_name = "BS_REVCROSS_HARDHIT_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.5f + ai->level / 8.0f * 2.0f);
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsStraightRally

A steady shot down the line, from the side of the stroke. For low levels, and when the opponent stays back
================
*/
int ai_AlgBsStraightRally(AI *ai)
{
    static char *alg_name = "BS_STRAIGHT_RALLY";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 5, 10, 15, 10, 15, 10, 20, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 8, 4, -2, -5, -10, -10, -10, -10, -10 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn < 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.2f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - 1.0f;
            if (ai->spin == 0) {
                alg_name = "BS_STRAIGHT_RALLY_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_STRAIGHT_RALLY_SLICE";
            } else {
                alg_name = "BS_STRAIGHT_RALLY_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsStraightHardHit

A very hard shot down the line, from the side of the stroke. For high levels, and above all when the opponent has come
forward
================
*/
int ai_AlgBsStraightHardHit(AI *ai)
{
    static char *alg_name = "BS_STRAIGHT_HARDHIT";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 20, 15, 10, 5, 15, 5, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -5, 0, 4, 7, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn < 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.25f;
        if (!ai_IsOppStayBack(ai)) {
            s += 15;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai_SelectSpinType(ai);
            if (ai->spin == 0) {
                alg_name = "BS_STRAIGHT_HARDHIT_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_STRAIGHT_HARDHIT_SLICE";
            } else {
                alg_name = "BS_STRAIGHT_HARDHIT_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsCenterRally

A steady shot to the middle. For low levels, and when the player stands near the middle too
================
*/
int ai_AlgBsCenterRally(AI *ai)
{
    static char *alg_name = "BS_CENTER_RALLY";
    float s = 0.0f;
    static int score_charatype[17] = { 5, 10, 20, 10, 15, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 8, 4, 0, -3, -7, -7, -7, -7, -7 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 0.5f, 0.5f, 0.5f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, 0);
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsPlyrStandPos(ai) * 0.1f;
        if (ai_IsOppStayBack(ai)) {
            s += 5.0f;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100.0f) / 100.0f;
            if (ai->spin == 0) {
                alg_name = "BS_CENTER_RALLY_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_CENTER_RALLY_SLICE";
            } else {
                alg_name = "BS_CENTER_RALLY_TOPSPIN";
            }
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
ai_AlgBsOpenSpace

A hard shot to where the opponent isn't. The first choice of high levels, more so of hard hitters and strokers (play
styles 2 and 3); level 0 never does it
================
*/
int ai_AlgBsOpenSpace(AI *ai)
{
    static char *alg_name = "BS_OPENSPACE";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 15, 20, 15, 20, 5, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 10, 20, 30, 40, 40, 40, 40, 40 };

    if (ai->alg_no < 0) {
        if (ai->level == 0) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->plyr->save.type == 3 || ai->plyr->save.type == 2) {
            s += 10;
        }
        s += RANDOM_TO(30);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            if (ai->spin == 0) {
                alg_name = "BS_OPENSPACE_FLAT";
            } else if (ai->spin == 1) {
                alg_name = "BS_OPENSPACE_SLICE";
            } else {
                alg_name = "BS_OPENSPACE_TOPSPIN";
            }
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai_SetHardHitTgtX(ai);
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsPowerSpin

A hard topspin shot past an opponent at the net. Only when the ball bounces in front of the player and there is time; more
likely when it is hit from below the height of the net
================
*/
int ai_AlgBsPowerSpin(AI *ai)
{
    static char *alg_name = "BS_POWER_SPIN";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int level_bonus[9] = { 0, 10, 30, 40, 45, 45, 45, 45, 45 };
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
        if (!ai_ChkPowerSpin(ai)) {
            return 0;
        }
        if (ai->level == 0) {
            return 0;
        }
        s += level_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsPowerSpinFrequency(ai) * 0.2f;
        if (ai->hit_p.y < 1.067f) {
            s += 10;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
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
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsShortCrossSlice

A soft slice across the court that lands just behind the service line. Middle levels like it best
================
*/
int ai_AlgBsShortCrossSlice(AI *ai)
{
    static char *alg_name = "BS_SHORT_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 5, 5, 15, 15, 5, 20, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 5, 10, 15, 20, 20, 15, 10, 5 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.25f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
                ai->power = 0.8f;
            } else {
                ai->power = 0.4f;
            }
            ai->spin = 1;
            ai->tgt_z = 6.9f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsShortCrossSliceNetDash

The short slice across the court, to follow it to the net. For net players (play style 0), and never for strokers (3)

BUG: alg_type is still 6 when alg_no becomes 2, and there number 2 is ai_AlgBsCrossHardHit; the dash to the net is number 2
of type 1. The hard shot gives up in the next frame, and the player's next move is chosen as after any other shot
================
*/
int ai_AlgBsShortCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "BS_SHORT_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;
    static int score_charatype[17] = { 15, 5, 0, 15, 20, 5, 10, 0, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 5, 10, 15, 20, 20, 20, 20, 20 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        if (ai->plyr->save.type == 3) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += 20.0f;
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->plyr->save.type == 0) {
            s += 10.0f;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.2f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
                ai->power = 0.8f;
            } else {
                ai->power = 0.4f;
            }
            ai->spin = 1;
            ai->tgt_z = 6.9f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai_AddPrevAlg(ai);
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsShortCrossSpin

A short topspin shot across the court. For high levels, and when the opponent has come forward
================
*/
int ai_AlgBsShortCrossSpin(AI *ai)
{
    static char *alg_name = "BS_SHORT_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 20, 15, 15, 10, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 6, 12, 18, 21, 24, 24, 24, 24, 24 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (!ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.2f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 4.5f + RANDOM_TO(100) / 100.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsShortRevCrossSlice

A soft slice as a reverse cross that lands just behind the service line

guess: the first test is a copy from ai_AlgBsShortCrossSlice; the other reverse crosses compare with 0
================
*/
int ai_AlgBsShortRevCrossSlice(AI *ai)
{
    static char *alg_name = "BS_SHORT_REV_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 15, 5, 15, 15, 5, 20, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 4, 4, 8, 8, 8, 8, 8, 8 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.25f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
                ai->power = 0.8f;
            } else {
                ai->power = 0.4f;
            }
            ai->spin = 1;
            ai->tgt_z = 6.9f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsShortRevCrossSliceNetDash

The short slice as a reverse cross, to follow it to the net. BUG: see ai_AlgBsShortCrossSliceNetDash
================
*/
int ai_AlgBsShortRevCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "BS_SHORT_REV_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;
    static int score_charatype[17] = { 15, 5, 5, 15, 20, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 3, 5, 7, 10, 10, 10, 10, 10 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->plyr->save.type == 0) {
            s += 10.0f;
        }
        if (ai->plyr->save.type == 3) {
            return 0;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.3f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
                ai->power = 0.8f;
            } else {
                ai->power = 0.4f;
            }
            ai->spin = 1;
            ai->tgt_z = 6.9f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai_AddPrevAlg(ai);
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsShortRevCrossSpin

A short topspin shot as a reverse cross. For high levels, and when the opponent has come forward
================
*/
int ai_AlgBsShortRevCrossSpin(AI *ai)
{
    static char *alg_name = "BS_SHORT_REV_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 20, 15, 15, 10, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 5, 10, 12, 15, 15, 15, 15, 15 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.2f;
        if (!ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 4.5f + RANDOM_TO(100) / 100.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsApproach

A soft, deep slice down the line, to follow it to the net. Only from a metre or more inside the baseline. For net
players, and never for strokers. BUG: see ai_AlgBsShortCrossSliceNetDash
================
*/
int ai_AlgBsApproach(AI *ai)
{
    static char *alg_name = "BS_APPROACH";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 5, 5, 15, 20, 10, 10, 5, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -10, -5, 0, 5, 10, 10, 10, 10, 10 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (fabsf(ai->p.z) > 11.885f - 1.0f) {
            return 0;
        }
        if (ai->plyr->save.type == 3) {
            return 0;
        }
        ai_SetCheckParam(ai, 1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsApproachFrequency(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += ai_ScoreBsOpenSpace(ai, sgn) * 0.15f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        if (ai->plyr->save.type == 0) {
            s += 10.0f;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreBsCheckRecord(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai_AddPrevAlg(ai);
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f + (RANDOM_TO(50) - 25.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsNormal

A soft flat shot without risk. For low levels, and when the player has lost concentration or has little time
================
*/
int ai_AlgBsNormal(AI *ai)
{
    static char *alg_name = "BS_NORMAL";
    float s = 0.0f;
    static int score_bonus[9] = { 5, 2, 0, -2, -5, -5, -5, -5, -5 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        s += score_bonus[ai->level];
        s += (1.0f - ai->plyr->concentration) * 15.0f;
        s += (100.0f - ai_ScoreBsShotSpare(ai)) * 0.15f;
        if (ai_IsOppStayBack(ai)) {
            s += 10.0f;
        }
        s += (100.0f - ai_ScoreBsCheckRecord(ai)) * 0.2f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 0;
            ai->tgt_z = 11.885f - 3.0f;
            ai->tgt_x = (RANDOM_TO(600) - 300.0f) / 100.0f;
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
ai_AlgBsDrop

A drop shot. Only when the opponent is a metre or more behind the service line: the further back they are, and the nearer the
player is to the net, the better
================
*/
int ai_AlgBsDrop(AI *ai)
{
    static char *alg_name = "BS_DROP";
    int s = 0;
    int sgn;
    float d;
    static int score_charatype[17] = { 10, 5, 15, 10, 20, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 10, 15, 20, 25, 25, 25, 25, 25 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, SIGN2COURSE(sgn));
        if (fabsf(ai->opp_p.z) <= 7.4f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        d = MIN(5.0f, fabsf(ai->opp_p.z) - (11.885f - 1.0f));
        if (d > 0.0f) {
            s += d / 4.0f * 20.0f;
        }
        d = MIN(3.0f, 11.885f - fabsf(ai->p.z));
        if (d > 0.0f) {
            s += d / 3.0f * 15.0f;
        }
        s += ai_ScoreBsGetTopTwo(ai) * 0.05f;
        s += RANDOM_TO(25);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.25f;
            ai->spin = 1;
            ai->drop_sw = 1;
            ai->tgt_z = 3.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.5f - (RANDOM_TO(100) - 50.0f) / 100.0f);

        return 0;
    }
}

/*
================
ai_AlgBsMoonBall

A slow, deep topspin shot to the middle. For low levels, when the opponent stays back, and when the player is far from the
middle
================
*/
int ai_AlgBsMoonBall(AI *ai)
{
    static char *alg_name = "BS_MOON_BALL";
    int s = 0;
    static int score_charatype[17] = { 5, 10, 20, 10, 15, 5, 15, 20, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 15, 12, 8, 4 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += (100.0f - ai_ScoreBsPlyrStandPos(ai)) * 0.15f;
        s += ai_ScoreBsGetTopTwo(ai) * 0.15f;
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreBsCheckRecord(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 2;
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100.0f) / 100.0f;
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
ai_AlgBsAsimotoFlat

A flat shot at the feet of an opponent who has come forward (ashimoto: at the feet). Needs a ball at a height of 1 or more
================
*/
int ai_AlgBsAsimotoFlat(AI *ai)
{
    static char *alg_name = "BS_ASIMOTO_FLAT";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 15, 10, 5, 15, 10, 20, 10, 5, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 10, 15, 20, 25, 30, 30, 30, 30, 30 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.2f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 0;
            ai->tgt_z = 5.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100.0f) / 100.0f;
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
ai_AlgBsAsimotoSpin

A topspin shot at the feet of an opponent who has come forward
================
*/
int ai_AlgBsAsimotoSpin(AI *ai)
{
    static char *alg_name = "BS_ASIMOTO_SPIN";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 5, 15, 20, 15, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 10, 15, 20, 25, 30, 30, 30, 30, 30 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 3.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100.0f) / 100.0f;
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
ai_AlgBsAsimotoSlice

A slice at the feet of an opponent who has come forward
================
*/
int ai_AlgBsAsimotoSlice(AI *ai)
{
    static char *alg_name = "BS_ASIMOTO_SLICE";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 10, 10, 20, 15, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 15, 20, 25, 30, 35, 35, 35, 35, 35 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
                ai->power = 0.8f;
            } else {
                ai->power = 0.4f;
            }
            ai->spin = 1;
            ai->tgt_z = 4.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100.0f) / 100.0f;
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
ai_AlgBsTarget

A hard flat shot straight at an opponent who has come forward and stands near the middle
================
*/
int ai_AlgBsTarget(AI *ai)
{
    static char *alg_name = "BS_TARGET";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 15, 10, 5, 15, 5, 20, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 5, 10, 15, 20, 20, 20, 20, 20 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp_p.x) > 2.0f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.3f;
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai->spin = 0;
            ai->tgt_z = 11.885f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = ai->opp_p.x;
        ai_NoTimePowerControl(ai);

        return 0;
    }
}

/*
================
ai_AlgBsCrossLob

A lob across the court over an opponent at the net. For low levels
================
*/
int ai_AlgBsCrossLob(AI *ai)
{
    static char *alg_name = "BS_CROSS_LOB";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 5, 10, 20, 15, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 40, 30, 20, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * ai->plyr->fore_sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (fabsf(ai->opp_p.z) > 7.4f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsLobFrequency(ai) * 0.8f;
        s += ai_ScoreBsCheckRecord(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->lob_sw = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f + ai->level / 8.0f * 1.5f);

        return 0;
    }
}

/*
================
ai_AlgBsStraightLob

A lob down the line over an opponent at the net. For low levels; more likely when it goes over the backhand
================
*/
int ai_AlgBsStraightLob(AI *ai)
{
    static char *alg_name = "BS_STRAIGHT_LOB";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 20, 15, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 40, 30, 20, 10 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (fabsf(ai->opp_p.z) > 7.4f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsGetTopTwo(ai) * 0.2f;
        s += ai_ScoreBsLobFrequency(ai) * 0.8f;
        if (sgn * HAND_SIGN(ai->plyr->opp_plyr) > 0) {
            s += 5;
        }
        s += ai_ScoreBsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->lob_sw = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f + ai->level / 8.0f * 1.5f);

        return 0;
    }
}

/*
================
ai_ScoreBsPlyrSkill

0 to 100: the player's skill with this spin and course

guess: skill.stroke was meant, as in ai_ScoreBsPlyrShotSafety. side is the hand here, but the serves are sorted by court
================
*/
static int ai_ScoreBsPlyrSkill(AI *ai)
{
    int s = 0;
    int side;
    int mode;
    int course;
    int spin;
    static int ai_skill_score[3][3] = {
        { 80, 0, 20 },
        { 30, 20, 50 },
        { 20, 20, 60 }
    };
    PLYR_SHOT_PARAM *param;

    side = ai->plyr->fore_sgn > 0 ? 0 : 1;
    mode = 0;
    course = ai_GetCourse(ai);
    spin = ai->chk_spin;
    param = &ai->plyr->save.skill.serve[side][mode][course][spin];
    s += param->speed * ai_skill_score[spin][0];
    s += param->spin * ai_skill_score[spin][1];
    s += param->accuracy * ai_skill_score[spin][2];
    s = MIN(100.0f, MAX(0.0f, s));

    return s;
}

/*
================
ai_ScoreBsPlyrShotSafety

0 to 100: how many of the player's strokes with this spin and course were good. Starts from 10 imagined
ones, 6 to 10 of them good, so that the first few shots don't count for much

guess: mode 1 was meant; 0 is for returning a serve
================
*/
static int ai_ScoreBsPlyrShotSafety(AI *ai)
{
    int side;
    int mode;
    int course;
    int spin;
    float s;
    float default_point;
    PLYR_SHOT_PARAM *param;

    side = ai->plyr->fore_sgn > 0 ? 0 : 1;
    mode = 0;
    course = ai_GetCourse(ai);
    spin = ai->chk_spin;
    param = &ai->plyr->save.skill.stroke[side][mode][course][spin];
    if (spin == 0) {
        default_point = 6.0f;
    } else if (spin == 1) {
        default_point = 8.0f;
    } else if (spin == 2) {
        default_point = 10.0f;
    }
    s = (param->success_shot_cnt + default_point) / (param->total_shot_cnt + 10.0f) * 100.0f;

    return s;
}

/*
================
ai_ScoreBsGetTopTwo

Meant to rate the shot by the best two of skill, safety and concentration

BUG: ai_ScoreGetTopTwo always returns 0, so this adds nothing to any score
================
*/
static int ai_ScoreBsGetTopTwo(AI *ai)
{
    int s;

    s = ai_ScoreGetTopTwo(ai_ScoreBsPlyrSkill(ai), ai_ScoreBsPlyrShotSafety(ai), ai_ScorePlyrConcentration(ai));

    return s;
}

/*
================
ai_ScoreBsPlyrStandPos

0 to 100: how near the player is to the middle
================
*/
int ai_ScoreBsPlyrStandPos(AI *ai)
{
    float s;
    float d;

    d = 1.0f - ABS(ai->p.x) / 4.115f;
    s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    return s;
}

/*
================
ai_ScoreBsShotSpare

0 to 100: how much time is left when the player has run to the ball. 50 frames or more give 100
================
*/
static int ai_ScoreBsShotSpare(AI *ai)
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
ai_ScoreBsLobFrequency

0 to 100: how close to the net the opponent is, give or take up to 45 by chance (30 at level 8)
================
*/
static int ai_ScoreBsLobFrequency(AI *ai)
{
    float s = 0.0f;
    float base = 4.4f;
    float z;
    int r;

    z = MAX(0.0f, fabsf(ai->opp_p.z) - 3.0f);
    if (z > base) {
        return 0;
    }
    s = (base - z) * 100.0f / base;
    r = (int) ((1.0f - ai->level / 8.0f) * 30.0f + 60.0f);
    if (r > 0) {
        s += RANDOM_TO(r) - r / 2;
    }
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}

/*
================
ai_ScoreBsApproachFrequency

0 to 100: how far inside the baseline the player is
================
*/
static int ai_ScoreBsApproachFrequency(AI *ai)
{
    float s = 0.0f;
    float base = 11.885f;

    s = (base - fabsf(ai->p.z)) * 100.0f / (base - 7.4f);
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}

/*
================
ai_ScoreBsPowerSpinFrequency

The percentage of drop shots among the opponent's shots in this situation, without the last one

BUG: subtracts the last one even when it wasn't a drop shot, so the result can be negative
================
*/
static int ai_ScoreBsPowerSpinFrequency(AI *ai)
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
        if (rec_tmp->spin_and_shot_type & 0x80) {
            cnt++;
        }
    }
    s = (cnt - 1) * 100 / ai->rec_tmp_num;
    return s;
}

/*
================
ai_ScoreBsCheckRecord

0 to 100: how often the opponent, in this situation, has hit to the same side and with the same spin as in
the last record
================
*/
static int ai_ScoreBsCheckRecord(AI *ai)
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
ai_ScoreBsOpenSpace

0 to 100: how far the opponent is from where the shot would go

guess: half the width (4.115) was meant in place of 8.23, as in the targets of the shots; this place is beside the court
================
*/
static int ai_ScoreBsOpenSpace(AI *ai, int sgn)
{
    int s = 0;
    float tgt = sgn * (8.23f - 2.5f + ai->level / 8.0f * 2.0f);

    s = (int) (fabsf(ai->opp_p.x - tgt) * 100.0f / 4.115f);
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}

/*
================
ai_BsThinkRectype

Not called by anything. Tells whether the ball reaches the player before it bounces (4, a volley) or not (3, a stroke)

BUG: the second test doesn't turn z with end_sgn, so it is wrong at end 1
================
*/
static int ai_BsThinkRectype(AI *ai)
{
    int i;

    for (i = 0;; i++) {
        if (ai->plyr->antcp_ball[i].p.z * ai->end_sgn >= ai->p.z) {
            return 4;
        }
        if (ai->plyr->antcp_ball[i].p.z >= ai->plyr->ball->drop_p.z) {
            return 3;
        }
    }
}

/*
================
ai_BsRecordScoreDisp

Described the opponent's last recorded shot on the console: from where, to which side, how long and with which spin. The
release prints nothing any more; that of May 2001 has the texts

BUG: record holds 100 shots, so the index should be % 100. For the 51st to the 100th shot this finds an old one
================
*/
static void ai_BsRecordScoreDisp(AI *ai)
{
    PLYR_SHOT_RECORD *rec_test;

    rec_test = &ai->plyr->opp_plyr->record[ai->chk_rec_type]
            [(ai->plyr->opp_plyr->record_num[ai->chk_rec_type] - 1) % 50];

    if (rec_test->situation & 0x10) {
        // nothing under this test in the release
    } else if (rec_test->situation & 0x20) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    if (rec_test->situation & 4) {
        // nothing under this test in the release
    } else if (rec_test->situation & 8) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
    if (rec_test->situation & 0x40) {
        // nothing under this test in the release
    } else if (rec_test->situation & 0x80) {
        // nothing under this test in the release; 2001, line 2044: the same
    }

    if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 0) {
        // nothing under this test in the release; 2001, line 2048: the same
    } else if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 1) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}
