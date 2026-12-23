// ai_rtdb.c -- algorithms for returning a serve in doubles
//
// They work like the ones for singles in ai_rt.c. score_bonus is indexed by the level and character_bonus by the
// character. ai_ScoreRtDblsGetTopTwo is always 0, so it adds nothing to any score.
//
// BUG: nearly all score_bonus tables have five entries, but the levels go from 0 to 8. The higher ones read what
// follows in memory. For the first four algorithms that is tgt_base_x from level 6 on, and 2.0f read as an integer is
// 1073741824: as long as one of these four isn't ruled out, no other algorithm has a chance.

#include "common.h"

static int ai_ScoreRtDblsGetTopTwo(AI *ai);
static int ai_ScoreRtDblsShotSpare(AI *ai);
static int ai_ScoreRtDblsCheckRecord(AI *ai);

/*
================
ai_AlgRtDblsIdle

Does nothing. With a score of 0 it is only chosen when no other algorithm scores more
================
*/
int ai_AlgRtDblsIdle(AI *ai)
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
ai_AlgRtDblsCrossRally

A steady return across the court, unless the opponent there stays back. For low levels, first serves and the deuce
court
================
*/
int ai_AlgRtDblsCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 55, 65, 85, 40, 65, 55, 50, 60, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 15, 12, 10, 7, 5 };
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
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (!(ai->plyr->position & 1)) {
            s += 5;
        }
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += RANDOM_TO(20);
        alg_name = "RT_DBLS_CROSS_RALLY";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_CROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_CROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_CROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsCrossHardHit

A fast return across the court, unless the opponent there stays back. For high levels, second serves and the deuce
court
================
*/
int ai_AlgRtDblsCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 70, 75, 75, 65, 45, 80, 50, 75, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 7, 10, 12, 15 };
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
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai->plyr->score->second_service) {
            s += 5;
        }
        if (!(ai->plyr->position & 1)) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.2f;
        s += RANDOM_TO(20);
        alg_name = "RT_DBLS_CROSS_HARDHIT";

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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_CROSS_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_CROSS_HARDHIT_SLISE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_CROSS_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsRevCrossRally

A steady return, reverse cross, unless the opponent there stays back. For low levels, first serves and the forehand
================
*/
int ai_AlgRtDblsRevCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 55, 65, 85, 40, 65, 55, 50, 60, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 15, 12, 10, 7, 5 };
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
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai->plyr->fore_sgn > 0) {
            s += 5;
        }
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.25f;
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += RANDOM_TO(20);
        alg_name = "RT_DBLS_REVCROSS_RALLY";

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin] - RANDOM_TO(tgt_rnd_width_z[ai->spin]) / 100.0f;
            ai->tgt_x = sgn * (tgt_base_x[ai->spin] + RANDOM_TO(tgt_rnd_width_x[ai->spin]) / 100.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsRevCrossHardHit

A fast return, reverse cross, unless the opponent there stays back. For high levels, second serves and the forehand
================
*/
int ai_AlgRtDblsRevCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 70, 75, 75, 65, 45, 80, 50, 75, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 7, 10, 12, 15 };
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
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai->plyr->fore_sgn > 0) {
            s += 5;
        }
        if (ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += ai_ScorePlyrConcentration(ai) * 0.15f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.2f;
        s += RANDOM_TO(20);
        alg_name = "RT_DBLS_REVCROSS_RALLY";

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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_REVCROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsStraightHardHit

A fast return down the line. Rather when the team is two points ahead. Chance counts twice as much on two of the court
surfaces
================
*/
int ai_AlgRtDblsStraightHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int spin_type;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int hi_score = 0;    // set but never used; the original is the same
    int sgn;
    int cort_surface;
    static int character_bonus[17] = { 70, 75, 75, 65, 45, 80, 50, 75, 50, 50, 50, 50, 50, 50, 50 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };    // unused in the original as well; see the target below
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };    // unused as well

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));

        s += character_bonus[ai->plyr->chara_no] * 0.1f;
        s += ai_ScoreOppPlyrStandPos(ai) * 0.3f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai->plyr->score->point[ai->plyr->team] >= ai->plyr->score->point[ai->plyr->team ^ 1] + 2) {
            s += 10;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
        cort_surface = ai->plyr->cort->surface;
        if (cort_surface == 1 || cort_surface == 2) {
            s += RANDOM_TO(40) - 20;
        } else {
            s += RANDOM_TO(20);
        }
        alg_name = "RT_DBLS_STRAIGHT_HARDHIT";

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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_STRAIGHT_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_STRAIGHT_HARDHIT_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_STRAIGHT_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsOpenSpace

A fast return to where the opponents have left room, followed until the hit. Rather for second serves
================
*/
int ai_AlgRtDblsOpenSpace(AI *ai)
{
    static char *alg_name;
    int spin_type;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int course;    // unused as well
    int hi_score = 0;    // set but never used; the original is the same
    float s = 0.0f;
    static int character_bonus[17] = { 65, 75, 70, 75, 45, 80, 50, 75, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 7, 10, 12, 15 };

    if (ai->alg_no < 0) {
        ai_SetDblsOpenSpaceTarget(ai);
        ai_SetCheckParam(ai, 0, SIGN2COURSE(SIGN(ai->tgt_x)));

        s += character_bonus[ai->plyr->chara_no] * 0.1f;
        if (ai->plyr->score->second_service) {
            s += 10.0f;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScorePlyrConcentration(ai) * 0.15f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.2f;
        s += RANDOM_TO(20);
        alg_name = "RT_DBLS_OPENSPACE";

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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_DBLS_OPENSPACE_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_DBLS_OPENSPACE_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_DBLS_OPENSPACE_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsShortCrossSlice

A short slice across the court, rather when the opponent there stays back. Only for a ball that is lower than 60% of
the net
================
*/
int ai_AlgRtDblsShortCrossSlice(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 45, 60, 70, 50, 60, 35, 50, 35, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (ai->hit_p.y > 0.91f * 0.6f) {
            return 0;
        }
        ai_SetCheckParam(ai, 1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsShortCrossSliceNetDash

Switched off, like ai_AlgBsDblsShortCrossSliceNetDash (ai_bsdb.c): the release of December 2001 has the code behind the
`return 0;`
================
*/
int ai_AlgRtDblsShortCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_CROSS_SLICE_NETDASH";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int character_bonus[17] = { 70, 15, 15, 65, 85, 70, 50, 15, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

    return 0;
}

/*
================
ai_AlgRtDblsShortCrossSpin

A short topspin return across the court, rather when the opponent there stays back
================
*/
int ai_AlgRtDblsShortCrossSpin(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 45, 60, 70, 50, 60, 35, 50, 35, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }

        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = RANDOM_TO(100) / 100.0f + 4.5f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsShortRevCrossSlice

A short slice, reverse cross, rather when the opponent there stays back. Only for a ball that is lower than 60% of the
net
================
*/
int ai_AlgRtDblsShortRevCrossSlice(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_REV_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 45, 60, 70, 50, 60, 35, 50, 35, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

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
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsShortRevCrossSliceNetDash

Switched off, like ai_AlgRtDblsShortCrossSliceNetDash
================
*/
int ai_AlgRtDblsShortRevCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_REV_CROSS_SLICE_NETDASH";
    int s = 0;
    int sgn;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int character_bonus[17] = { 70, 15, 15, 65, 85, 70, 50, 15, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

    return 0;
}

/*
================
ai_AlgRtDblsShortRevCrossSpin

A short topspin return, reverse cross, rather when the opponent there stays back
================
*/
int ai_AlgRtDblsShortRevCrossSpin(AI *ai)
{
    static char *alg_name = "RT_DBLS_SHORT_REV_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 45, 60, 70, 50, 60, 35, 50, 35, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 5, 10, 15, 20, 25 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = RANDOM_TO(100) / 100.0f + 4.5f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 0.75f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsNormal

A slow flat return without a plan, up to 3 m from the middle. For low levels, and for a player who is short of time,
not concentrated, or surprised by the serve
================
*/
int ai_AlgRtDblsNormal(AI *ai)
{
    static char *alg_name = "RT_DBLS_NORMAL";
    float s = 0.0f;
    static int score_bonus[5] = { 20, 15, 10, 5 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        s += score_bonus[ai->level];
        s += (1.0f - ai->plyr->concentration) * 10.0f;
        s += (100.0f - ai_ScoreRtDblsShotSpare(ai)) * 0.15f;
        if (ai_IsOppStayBack(ai)) {
            s += 5.0f;
        }
        s += (100.0f - ai_ScoreRtDblsCheckRecord(ai)) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 0;
            ai->tgt_z = 11.885f - 3.0f;
            ai->tgt_x = (RANDOM_TO(600) - 300) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsAsimotoFlat

A flat return to the feet (Japanese: ashimoto) of opponents who come forward. Only for a ball that is at least 1 m
high
================
*/
int ai_AlgRtDblsAsimotoFlat(AI *ai)
{
    static char *alg_name = "RT_DBLS_ASIMOTO_FLAT";
    int s = 0;
    int course;
    static int character_bonus[17] = { 40, 55, 35, 60, 50, 75, 50, 55, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 25, 30, 35, 40, 45 };

    if (ai->alg_no < 0) {
        if (ai_GetServer(ai)->position & 1) {
            course = 1;
        } else {
            course = 2;
        }
        ai_SetCheckParam(ai, 0, course);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.2f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 0;
            ai->tgt_z = 5.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsAsimotoSpin

A topspin return to the feet of opponents who come forward
================
*/
int ai_AlgRtDblsAsimotoSpin(AI *ai)
{
    static char *alg_name = "RT_DBLS_ASIMOTO_SPIN";
    int s = 0;
    int course;
    static int character_bonus[17] = { 35, 45, 60, 40, 60, 35, 50, 45, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 30, 35, 40, 45, 50 };

    if (ai->alg_no < 0) {
        if (ai_GetServer(ai)->position & 1) {
            course = 1;
        } else {
            course = 2;
        }
        ai_SetCheckParam(ai, 2, course);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.2f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai->spin = 2;
            ai->tgt_z = 3.0f;
            ai->tgt_x = (RANDOM_TO(200) - 100) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsAsimotoSlice

A slice to the feet of opponents who come forward. Rather for first serves
================
*/
int ai_AlgRtDblsAsimotoSlice(AI *ai)
{
    static char *alg_name = "RT_DBLS_ASIMOTO_SLICE";
    int s = 0;
    int course;
    static int character_bonus[17] = { 35, 45, 45, 50, 65, 35, 50, 40, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 25, 30, 35, 40, 45 };

    if (ai->alg_no < 0) {
        if (ai_GetServer(ai)->position & 1) {
            course = 1;
        } else {
            course = 2;
        }
        ai_SetCheckParam(ai, 1, course);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            ai->tgt_x = (RANDOM_TO(200) - 100) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsFrontCenterSoft

A slow topspin return, short down the middle, unless both opponents stay back. Rather for first serves
================
*/
int ai_AlgRtDblsFrontCenterSoft(AI *ai)
{
    static char *alg_name = "RT_DBLS_FRONT_CENTER_SOFT";
    int s = 0;
    static int character_bonus[17] = { 35, 40, 50, 45, 65, 35, 50, 45, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[9] = { 25, 30, 35, 40, 45 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsFrontCenterHard

A fast, flat return, short down the middle, unless both opponents stay back. Only for a ball that is at least 1 m
high, and rather for first serves
================
*/
int ai_AlgRtDblsFrontCenterHard(AI *ai)
{
    static char *alg_name = "RT_DBLS_FRONT_CENTER_HARD";
    int s = 0;
    static int character_bonus[17] = { 45, 55, 30, 60, 50, 70, 50, 50, 55, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 25, 30, 35, 40, 45 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.15f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsTarget

A fast, flat return straight at opp_plyr, who must be near the middle, when the opponent on the server's side comes
forward. Rather for second serves
================
*/
int ai_AlgRtDblsTarget(AI *ai)
{
    static char *alg_name = "RT_DBLS_TARGET";
    int s = 0;
    int course;
    static int character_bonus[17] = { 50, 45, 40, 55, 35, 80, 50, 60, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 15, 20, 25, 30, 35 };

    if (ai->alg_no < 0) {
        if (ai_GetServer(ai)->position & 1) {
            course = 1;
        } else {
            course = 2;
        }
        ai_SetCheckParam(ai, 0, course);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp_p.x) > 2.0f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.25f;
        if (ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsCrossLob

A lob across the court when the opponent there comes forward. Only while opp_plyr is nearer to the net than the
partner
================
*/
int ai_AlgRtDblsCrossLob(AI *ai)
{
    static char *alg_name = "RT_DBLS_CROSS_LOB";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 25, 60, 70, 35, 35, 55, 50, 35, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 40, 35, 30, 25, 20 };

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
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.25f;
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtDblsStraightLob

A lob down the line when the opponent there comes forward, rather over opp_plyr's backhand. Only while opp_plyr's
partner is nearer to the net
================
*/
int ai_AlgRtDblsStraightLob(AI *ai)
{
    static char *alg_name = "RT_DBLS_STRAIGHT_LOB";
    int s = 0;
    int sgn;
    static int character_bonus[17] = { 25, 60, 80, 35, 35, 55, 50, 40, 50, 50, 50, 50, 50, 50, 50 };
    static int score_bonus[5] = { 30, 27, 25, 22, 20 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (fabsf(ai->opp2_p.z) > fabsf(ai->opp_p.z)) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += character_bonus[ai->plyr->chara_no] * 0.2f;
        s += ai_ScoreRtDblsGetTopTwo(ai) * 0.25f;
        if (sgn * HAND_SIGN(ai->plyr->opp_plyr) > 0) {
            s += 10;
        }
        s += ai_ScoreRtDblsCheckRecord(ai) * 0.15f;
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
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }

        return 0;
    }
}

/*
================
ai_ScoreRtDblsPlyrSkill

Scores the player's skill in this shot: speed, spin and accuracy, weighted by the kind of spin

BUG: this is the skill in serving. stroke is the one for returns. It makes no difference, because ai_ScoreGetTopTwo
always returns 0
================
*/
static int ai_ScoreRtDblsPlyrSkill(AI *ai)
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
    mode = 1;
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
ai_ScoreRtDblsPlyrShotSafety

Scores the player's record with this stroke: the percentage that went in. Ten made-up strokes are counted in, so that
it starts at 60 for flat, 80 for slice and 100 for topspin

BUG: mode 1 is the record of rallies. Returns have 0: see "rtrn" and "rlly" in game_GetSkill. It makes no difference,
because ai_ScoreGetTopTwo always returns 0
================
*/
static int ai_ScoreRtDblsPlyrShotSafety(AI *ai)
{
    int side;
    int mode;
    int course;
    int spin;
    float s;
    float default_point;
    PLYR_SHOT_PARAM *param;

    side = ai->plyr->fore_sgn > 0 ? 0 : 1;
    mode = 1;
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
ai_ScoreRtDblsGetTopTwo

Meant to combine the best two of three scores. Always 0: see ai_ScoreGetTopTwo
================
*/
static int ai_ScoreRtDblsGetTopTwo(AI *ai)
{
    int s;

    s = ai_ScoreGetTopTwo(ai_ScoreRtDblsPlyrSkill(ai), ai_ScoreRtDblsPlyrShotSafety(ai), ai_ScorePlyrConcentration(ai));

    return s;
}

/*
================
ai_ScoreRtDblsPlyrStandPos

Scores how near the player is to the middle: 100 there, 0 at the sideline. Not called by anything
================
*/
static int ai_ScoreRtDblsPlyrStandPos(AI *ai)
{
    float s;
    float d;

    d = 1.0f - ABS(ai->p.x) / 4.115f;
    s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    return s;
}

/*
================
ai_ScoreRtDblsShotSpare

Scores the time that is left over after running to where the ball comes down, at 0.13 a frame: 100 for 50 frames and
more
================
*/
static int ai_ScoreRtDblsShotSpare(AI *ai)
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
    move_time = d / speed;
    mag_point = 100.0f / base_point;
    s = (time - move_time) * mag_point;
    s = MIN(100, MAX(0, s));
    return s;
}

/*
================
ai_ScoreRtDblsCheckRecord

Scores how well the serve could be foreseen: the percentage of the server's serves in this situation that went like
the last one in rec_tmp, to the same side, as deep and with the same spin
================
*/
static int ai_ScoreRtDblsCheckRecord(AI *ai)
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
                && (rec_tmp->situation & 0x40) == (rec_base->situation & 0x40)
                && (rec_tmp->situation & 0x80) == (rec_base->situation & 0x80)
                && (rec_tmp->spin_and_shot_type & 0x38) == (rec_base->spin_and_shot_type & 0x38)) {
            cnt++;
        }
    }
    s = (cnt - 1) * 100 / ai->rec_tmp_num;
    return s;
}

/*
================
ai_RtDblsRecordScoreDisp

Described the last serve recorded for the opponent on the console: which court, from where, first or second, to which side,
how long and with which spin. The release prints nothing any more; that of May 2001 has the texts

BUG: record holds 100 shots, so the index should be % 100. For the 51st to the 100th serve this finds an old one
================
*/
static void ai_RtDblsRecordScoreDisp(AI *ai)
{
    PLYR_SHOT_RECORD *rec_test;

    rec_test = &ai->plyr->opp_plyr->record[0][(ai->plyr->opp_plyr->record_num[0] - 1) % 50];

    if (rec_test->situation & 2) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    if (rec_test->situation & 0x10) {
        // nothing under this test in the release
    } else if (rec_test->situation & 0x20) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    if (rec_test->situation & 1) {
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
        // nothing under this test in the release; 2001, line 1731: the same
    }

    if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 0) {
        // nothing under this test in the release; 2001, line 1735: the same
    } else if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 1) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}
