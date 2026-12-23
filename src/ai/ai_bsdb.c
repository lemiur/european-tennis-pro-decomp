// ai_bsdb.c -- the computer player's strokes from the baseline in doubles (alg_type 7)
//
// How the algorithms work, and what sgn, score_bonus and character_bonus are, is explained in ai_bs.c. ai_IsOppStayBack asks
// here for the opponent on the side of the course given to ai_SetCheckParam. Nothing reads alg_name.

#include "common.h"

static int ai_ScoreBsDblsGetTopTwo(AI *ai);
static int ai_ScoreBsDblsShotSpare(AI *ai);
static int ai_ScoreBsDblsCheckRecord(AI *ai);
static int ai_BsDblsChkOpenSpace(AI *ai);
static int ai_BsDblsSetTargetCourse(AI *ai);
static int ai_ScoreBsDblsApproachFrequency(AI *ai);

/*
================
ai_AlgBsDblsIdle

Does nothing. Another algorithm needs more than its score of 0 to be chosen
================
*/
int ai_AlgBsDblsIdle(AI *ai)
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
ai_AlgBsDblsCrossRally

A steady shot across the court to an opponent who stays back. For low levels
================
*/
int ai_AlgBsDblsCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 18, 15, 12, 7, 5, 5, 5, 5, 5 };
    static int character_bonus[17] = { 5, 15, 10, 10, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 0.5f, 0.5f, 0.5f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 200, 200, 200 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (!ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_CROSS_RALLY";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_CROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_CROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_CROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsCrossHardHit

A hard shot across the court to an opponent who stays back. For high levels, and only from a height of 1 or more
================
*/
int ai_AlgBsDblsCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 5, 8, 12, 15, 18, 18, 18, 18, 18 };
    static int character_bonus[17] = { 15, 20, 10, 15, 10, 15, 15, 5, 10, 10, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 300, 300, 300 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (!ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->hit_p.y < 1.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_CROSS_HARDHIT";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_CROSS_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_CROSS_HARDHIT_SLISE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_CROSS_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsRevCrossRally

A steady reverse cross to an opponent who stays back: a forehand from the backhand side of the court, or a backhand from
the forehand side. For low levels
================
*/
int ai_AlgBsDblsRevCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 5, 3, 0, 0, -10, -10, -10, -10, -10 };
    static int character_bonus[17] = { 5, 15, 10, 5, 10, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 0.5f, 0.5f, 0.5f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 200, 200, 200 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        if (!ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += ai_ScorePlyrConcentration(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_REVCROSS_RALLY";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_SLISE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsRevCrossHardHit

A hard reverse cross to an opponent who stays back. For high levels, and only from a height of 1 or more.
The names in alg_name are those of the steady shot
================
*/
int ai_AlgBsDblsRevCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_bonus[9] = { -10, -5, 0, 5, 10, 10, 10, 10, 10 };
    static int character_bonus[17] = { 15, 20, 10, 15, 10, 15, 15, 5, 10, 10, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };
    static int tgt_rnd_width_z[3] = { 300, 300, 300 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        if (!ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->hit_p.y < 1.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_REVCROSS_RALLY";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_REVCROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsStraightHardHit

A hard shot down the line. For high levels, and only from a height of 1 or more; a little more likely when the team is two
points ahead

The first test is never true: sgn is the sign of ai->p.x
================
*/
int ai_AlgBsDblsStraightHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_bonus[9] = { -5, 5, 5, 10, 15, 15, 15, 15, 15 };
    static int character_bonus[17] = { 15, 10, 5, 15, 5, 20, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn < 0.0f) {
            return 0;
        }
        if (ai->hit_p.y < 1.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        if (ai->plyr->score->point[ai->plyr->team] >= ai->plyr->score->point[ai->plyr->team ^ 1] + 2) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_STRAIGHT_HARDHIT";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_STRAIGHT_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_STRAIGHT_HARDHIT_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_STRAIGHT_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsOpenSpace

A hard shot into the gap that ai_BsDblsChkOpenSpace finds. For high levels
================
*/
int ai_AlgBsDblsOpenSpace(AI *ai)
{
    static char *alg_name;
    int spin_type;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int course;
    int hi_score = 0;    // never used
    float s = 0.0f;
    static int character_bonus[17] = { 10, 20, 10, 20, 15, 5, 5, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 3, 6, 9, 12, 15, 15, 15, 15, 15 };

    if (ai->alg_no < 0) {
        course = ai_BsDblsChkOpenSpace(ai);
        if (course < 0) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, course);
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScorePlyrConcentration(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);
        alg_name = "BS_DBLS_OPENSPACE";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai_SelectSpinType(ai);
            ai->mode = 1;
        } else {
            ai_SetDblsOpenSpaceTarget(ai);
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
            }
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "BS_DBLS_OPENSPACE_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "BS_DBLS_OPENSPACE_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "BS_DBLS_OPENSPACE_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsShortCrossSlice

A soft slice across the court that lands just behind the service line. Only for a low ball; for high levels, and when the
opponent stays back
================
*/
int ai_AlgBsDblsShortCrossSlice(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 0, 5, 9, 13, 17, 17, 17, 17, 17 };
    static int character_bonus[17] = { 5, 15, 10, 15, 20, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (ai->hit_p.y > 0.91f * 0.6f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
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
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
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
ai_AlgBsDblsShortCrossSliceNetDash

Switched off by the `return 0;`: its score is always 0. The release of December 2001 still has the code behind it, much
like that of ai_AlgBsShortCrossSliceNetDash
================
*/
int ai_AlgBsDblsShortCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_bonus[9] = { 0, 6, 12, 16, 20, 20, 20, 20, 20 };
    static int character_bonus[17] = { 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    return 0;
}

/*
================
ai_AlgBsDblsShortCrossSpin

A short topspin shot across the court. For high levels, and when the opponent stays back
================
*/
int ai_AlgBsDblsShortCrossSpin(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 4, 8, 12, 16, 20, 20, 20, 20, 20 };
    static int character_bonus[17] = { 10, 15, 20, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 4.5f + RANDOM_TO(100) / 100.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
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
ai_AlgBsDblsShortRevCrossSlice

A soft slice as a reverse cross that lands just behind the service line. Only for a low ball; for high levels, and
when the opponent stays back
================
*/
int ai_AlgBsDblsShortRevCrossSlice(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_REV_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 0, 4, 4, 8, 8, 8, 8, 8, 8 };
    static int character_bonus[17] = { 15, 20, 5, 10, 15, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        if (ai->hit_p.y > 0.91f * 0.6f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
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
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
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
ai_AlgBsDblsShortRevCrossSliceNetDash

Switched off, like ai_AlgBsDblsShortCrossSliceNetDash
================
*/
int ai_AlgBsDblsShortRevCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_REV_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_bonus[9] = { 0, 3, 5, 7, 10, 10, 10, 10, 10 };
    static int character_bonus[17] = { 10, 10, 10, 10, 10, 10, 15, 10, 10, 10, 10, 10, 10, 10, 10 };

    return 0;
}

/*
================
ai_AlgBsDblsShortRevCrossSpin

A short topspin shot as a reverse cross. For high levels, and when the opponent stays back
================
*/
int ai_AlgBsDblsShortRevCrossSpin(AI *ai)
{
    static char *alg_name = "BS_DBLS_SHORT_REV_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 0, 3, 3, 5, 5, 5, 5, 5, 5 };
    static int character_bonus[17] = { 5, 15, 20, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 4.5f + RANDOM_TO(100) / 100.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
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
ai_AlgBsDblsApproach

A soft, deep slice to the side of the opponent who is further back, to follow it to the net. Only from a metre or more
inside the baseline

BUG: alg_type is still 7 when alg_no becomes 2, and there number 2 is ai_AlgBsDblsCrossHardHit; the dash to the net is number
2 of type 2. The hard shot gives up in the next frame, and the player's next move is chosen as after any other shot
================
*/
int ai_AlgBsDblsApproach(AI *ai)
{
    static char *alg_name = "BS_DBLS_APPROACH";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 5, 5, 15, 20, 10, 10, 5, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -10, -5, 0, 5, 10, 10, 10, 10, 10 };

    if (fabsf(ai->opp_p.z) > fabsf(ai->opp2_p.z)) {
        sgn = SIGN(ai->opp_p.x);
    } else {
        sgn = SIGN(ai->opp2_p.x);
    }
    if (ai->alg_no < 0) {
        if (fabsf(ai->p.z) > 11.885f - 1.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreBsDblsApproachFrequency(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.0f);
            ai->mode = 1;
        } else {
            if (!ai->plyr->is_turn) {
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgBsDblsNormal

A soft flat shot without risk. For low levels, and when the player has lost concentration or has little time
================
*/
int ai_AlgBsDblsNormal(AI *ai)
{
    static char *alg_name = "BS_DBLS_NORMAL";
    float s = 0.0f;
    static int score_bonus[9] = { 5, 2, 0, -2, -5, -5, -5, -5, -5 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        s += score_bonus[ai->level];
        s += (1.0f - ai->plyr->concentration) * 10.0f;
        s += (100.0f - ai_ScoreBsDblsShotSpare(ai)) * 0.1f;
        if (ai_IsOppStayBack(ai)) {
            s += 10.0f;
        }
        s += (100.0f - ai_ScoreBsDblsCheckRecord(ai)) * 0.1f;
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
ai_AlgBsDblsAsimotoFlat

A short flat shot to the middle, at the opponents' feet (ashimoto: at the feet). Needs a ball at a height of 1 or more

guess: the test with cmp_z is the wrong way round. It lets the shot through only when both opponents stay back; in singles it
is for an opponent who has come forward
================
*/
int ai_AlgBsDblsAsimotoFlat(AI *ai)
{
    static char *alg_name = "BS_DBLS_ASIMOTO_FLAT";
    int s = 0;
    static float cmp_z = -8.4f;
    static int score_bonus[9] = { 15, 20, 25, 30, 35, 35, 35, 35, 35 };
    static int character_bonus[17] = { 15, 10, 5, 15, 10, 20, 10, 5, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, ai_BsDblsSetTargetCourse(ai));
        if (ai->opp_p.z > cmp_z || ai->opp2_p.z > cmp_z) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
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
ai_AlgBsDblsAsimotoSpin

A short topspin shot to the middle, at the opponents' feet

BUG: never chosen. The test with cmp_z leaves only the case that both opponents stay back, and the next one rules that out
================
*/
int ai_AlgBsDblsAsimotoSpin(AI *ai)
{
    static char *alg_name = "BS_DBLS_ASIMOTO_SPIN";
    int s = 0;
    static float cmp_z = -8.4f;
    static int score_bonus[9] = { 10, 15, 20, 25, 30, 30, 30, 30, 30 };
    static int character_bonus[17] = { 10, 15, 20, 10, 10, 5, 10, 15, 20, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, ai_BsDblsSetTargetCourse(ai));
        if (ai->opp_p.z > cmp_z || ai->opp2_p.z > cmp_z) {
            return 0;
        }
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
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
ai_AlgBsDblsAsimotoSlice

A short slice to the middle, at the feet of an opponent who has come forward. Middle levels like it best
================
*/
int ai_AlgBsDblsAsimotoSlice(AI *ai)
{
    static char *alg_name = "BS_DBLS_ASIMOTO_SLICE";
    int s = 0;
    static float cmp_z = -8.4f;
    static int score_bonus[9] = { 15, 20, 25, 25, 20, 15, 10, 5 };
    static int character_bonus[17] = { 10, 10, 5, 15, 20, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, ai_BsDblsSetTargetCourse(ai));
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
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
ai_AlgBsDblsFrontCenterSoft

A soft topspin shot between the opponents, when at least one of them has come forward. Low and middle levels like it best
================
*/
int ai_AlgBsDblsFrontCenterSoft(AI *ai)
{
    static char *alg_name = "BS_DBLS_FRONT_CENTER_SOFT";
    int s = 0;
    static int character_bonus[17] = { 5, 10, 15, 5, 10, 5, 15, 20, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 20, 25, 30, 25, 20, 15, 10, 5 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 2;
            ai->tgt_z = 4.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100) / 100.0f;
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
ai_AlgBsDblsFrontCenterHard

A hard flat shot between the opponents, when at least one of them has come forward. For high levels, and only from a height
of 1 or more
================
*/
int ai_AlgBsDblsFrontCenterHard(AI *ai)
{
    static char *alg_name = "BS_DBLS_FRONT_CENTER_HARD";
    int s = 0;
    static int character_bonus[17] = { 15, 10, 5, 15, 10, 20, 10, 5, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 15, 20, 25, 30, 35, 35, 35, 35, 35 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai->spin = 0;
            ai->tgt_z = 4.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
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
ai_AlgBsDblsTarget

A hard flat shot straight at the first opponent, who has come forward and stands near the middle
================
*/
int ai_AlgBsDblsTarget(AI *ai)
{
    static char *alg_name = "BS_DBLS_TARGET";
    int s = 0;
    static int score_bonus[9] = { 0, 5, 10, 15, 20, 20, 20, 20, 20 };
    static int character_bonus[17] = { 15, 15, 5, 10, 5, 20, 10, 5, 10, 10, 10, 10, 10, 10, 10 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, ai_BsDblsSetTargetCourse(ai));
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp_p.x) > 2.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.3f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 1.2f;
            ai->spin = 0;
            ai->tgt_z = 11.885f;
            ai->tgt_x = ai->opp_p.x;
            ai->mode = 1;
        } else {
            if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 30.0f < ai->power) {
                ai->power = ai->plyr->hit_time / 30.0f;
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
ai_AlgBsDblsCrossLob

A lob across the court over an opponent who has come forward. For low levels; only when the ball comes slowly and the first
opponent is nearer to the net than the second
================
*/
int ai_AlgBsDblsCrossLob(AI *ai)
{
    static char *alg_name = "BS_DBLS_CROSS_LOB";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 10, 7, 5, 2 };
    static int character_bonus[17] = { 10, 15, 20, 5, 10, 5, 15, 20, 10, 10, 10, 10, 10, 10, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp_p.z) > fabsf(ai->opp2_p.z)) {
            return 0;
        }
        if (ai->plyr->ball->spd > 0.8f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.2f;
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.25f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->lob_sw = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.0f);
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
ai_AlgBsDblsStraightLob

A lob down the line over an opponent who has come forward, under the same conditions as ai_AlgBsDblsCrossLob. More likely
when it goes over the first opponent's backhand
================
*/
int ai_AlgBsDblsStraightLob(AI *ai)
{
    static char *alg_name = "BS_DBLS_STRAIGHT_LOB";
    int s = 0;
    int sgn;
    static int score_bonus[9] = { 20, 15, 10, 5 };
    static int character_bonus[17] = { 5, 10, 20, 10, 5, 10, 10, 20, 10, 10, 10, 10, 10, 10, 10 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp_p.z) > fabsf(ai->opp2_p.z)) {
            return 0;
        }
        if (ai->plyr->ball->spd > 0.8f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no];
        s += ai_ScoreBsDblsGetTopTwo(ai) * 0.15f;
        if (sgn * HAND_SIGN(ai->plyr->opp_plyr) > 0) {
            s += 5;
        }
        s += ai_ScoreBsDblsCheckRecord(ai) * 0.2f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->lob_sw = 1;
            ai->tgt_z = 11.885f - 1.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 1.0f);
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
ai_ScoreBsDblsPlyrSkill

0 to 100: the player's skill with this spin and course

guess: skill.stroke was meant, as in ai_ScoreBsDblsPlyrShotSafety. side is the hand here, but the serves are sorted by court
================
*/
static int ai_ScoreBsDblsPlyrSkill(AI *ai)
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
ai_ScoreBsDblsPlyrShotSafety

0 to 100: how many of the player's strokes with this spin and course were good. Starts from 10 imagined
ones, 6 to 10 of them good, so that the first few shots don't count for much

guess: mode 1 was meant; 0 is for returning a serve
================
*/
static int ai_ScoreBsDblsPlyrShotSafety(AI *ai)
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
ai_ScoreBsDblsGetTopTwo

Meant to rate the shot by the best two of skill, safety and concentration

BUG: ai_ScoreGetTopTwo always returns 0, so this adds nothing to any score
================
*/
static int ai_ScoreBsDblsGetTopTwo(AI *ai)
{
    int s;

    s = ai_ScoreGetTopTwo(ai_ScoreBsDblsPlyrSkill(ai), ai_ScoreBsDblsPlyrShotSafety(ai), ai_ScorePlyrConcentration(ai));

    return s;
}

/*
================
ai_ScoreBsDblsPlyrStandPos

Not called by anything. 0 to 100: how near the player is to the middle
================
*/
int ai_ScoreBsDblsPlyrStandPos(AI *ai)
{
    float s;
    float d;

    d = 1.0f - ABS(ai->p.x) / 4.115f;
    s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    return s;
}

/*
================
ai_ScoreBsDblsShotSpare

0 to 100: how much time is left when the player has run to the ball. 50 frames or more give 100
================
*/
static int ai_ScoreBsDblsShotSpare(AI *ai)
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
ai_ScoreBsDblsCheckRecord

0 to 100: how often the opponent, in this situation, has hit to the same side and with the same spin as in
the last record
================
*/
static int ai_ScoreBsDblsCheckRecord(AI *ai)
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
ai_BsDblsChkOpenSpace

Returns the course into a gap (0 middle, 1 right, 2 left), or -1 if there is none. When an opponent is near the middle,
the player's position decides the side
================
*/
static int ai_BsDblsChkOpenSpace(AI *ai)
{
    int course = -1;

    if (fabsf(ai->opp_p.x) < 2.5f) {
        course = 2 - (ai->plyr->position & 1);
    } else if (fabsf(ai->opp2_p.x) < 2.5f) {
        course = (ai->plyr->position & 1) + 1;
    } else if (ai->opp_p.x * ai->opp2_p.x > 0.0f) {
        if (ai->opp_p.x > 0.0f) {
            course = 2;
        } else {
            course = 1;
        }
    } else if (fabsf(ai->opp_p.x - ai->opp2_p.x) > 6.0f) {
        course = 0;
    }
    return course;
}

/*
================
ai_BsDblsSetTargetCourse

Returns the course to the opponent who is nearer to the net: 1 right, 2 left
================
*/
static int ai_BsDblsSetTargetCourse(AI *ai)
{
    int course;
    float opp_x = 0.0f;

    if (fabsf(ai->opp_p.z) < fabsf(ai->opp2_p.z)) {
        opp_x = ai->opp_p.x;
    } else {
        opp_x = ai->opp2_p.x;
    }
    if (opp_x > 0.0f) {
        course = 1;
    } else {
        course = 2;
    }
    return course;
}

/*
================
ai_ScoreBsDblsApproachFrequency

0 to 100: how far inside the baseline the player is
================
*/
static int ai_ScoreBsDblsApproachFrequency(AI *ai)
{
    float s = 0.0f;
    float base = 11.885f;

    s = (base - fabsf(ai->p.z)) * 100.0f / (base - 7.4f);
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}

/*
================
ai_BsDblsRecordScoreDisp

Described the opponent's last recorded shot on the console: from where, to which side, how long and with which spin. The
release prints nothing any more; that of May 2001 has the texts

BUG: record holds 100 shots, so the index should be % 100. For the 51st to the 100th shot this finds an old one
================
*/
static void ai_BsDblsRecordScoreDisp(AI *ai)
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
        // nothing under this test in the release; 2001, line 1823: the same
    }

    if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 0) {
        // nothing under this test in the release; 2001, line 1827: the same
    } else if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 1) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}
