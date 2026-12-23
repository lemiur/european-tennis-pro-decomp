// ai_rt.c -- algorithms for returning a serve in singles
//
// Like all algorithms, each of these is called in two ways: while alg_no is negative it returns its score as a
// candidate, where 0 rules it out. Once it is chosen, it sets the shot in its first call (mode 0): power, spin, tgt_x
// and tgt_z. It gives up its place (alg_no = -1) when the ball has been hit, which sets the player's stat to 4.
//
// sgn is the side the shot goes to, 1 right and -1 left. A cross goes to the side away from the racket, a reverse
// cross to the racket's side, and a straight shot stays on the side where the player stands. Places and lengths: see
// ai_cmn.c.
//
// score_bonus is indexed by the level, 0 to 8, and score_charatype by the character. k grows with the level as well,
// from 0.56 to 5: the better the level, the nearer to the lines the shot may go. ai_ScoreRtGetTopTwo is always 0, so
// it adds nothing to any score.

#include "common.h"

static int ai_ScoreRtGetTopTwo(AI *ai);
static int ai_ScoreRtPlyrStandPos(AI *ai);
static int ai_ScoreRtShotSpare(AI *ai);
static int ai_ScoreRtCheckRecord(AI *ai);
static int ai_ScoreRtLobFrequency(AI *ai);

/*
================
ai_AlgRtIdle

Does nothing. With a score of 0 it is only chosen when no other algorithm scores more
================
*/
int ai_AlgRtIdle(AI *ai)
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
ai_AlgRtCrossRally

A steady return across the court. For low levels, first serves and the deuce court
================
*/
int ai_AlgRtCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    float k;
    static int score_charatype[17] = { 5, 15, 20, 10, 15, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 10, 5, 0, -5, -10, -10, -10, -10, -10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 2.5f, 2.5f, 2.5f };
    static int tgt_rnd_width_x[3] = { 40, 40, 40 };
    static int tgt_rnd_width_z[3] = { 40, 40, 40 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
            if (!(ai->plyr->position & 1)) {
                s += 5;
            }
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.05f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            k = (ai->level + 1) * 5.0f / 9.0f;
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin];
            ai->tgt_z += RANDOM_TO((int) (tgt_rnd_width_z[ai->spin] * k)) / 100.0f;
            ai->tgt_x = tgt_base_x[ai->spin];
            ai->tgt_x += RANDOM_TO((int) (tgt_rnd_width_x[ai->spin] * k)) / 100.0f;
            ai->tgt_x *= sgn;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_CROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_CROSS_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_CROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtCrossHardHit

A hard return across the court. For high levels, and for second serves to the forehand
================
*/
int ai_AlgRtCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    float k;
    static int score_charatype[17] = { 15, 20, 10, 15, 10, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -20, -5, 0, 5, 10 };    // guess: levels 5 to 8 were forgotten; they get 0
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 4.0f, 4.0f, 4.0f };
    static int tgt_rnd_width_x[3] = { 40, 40, 40 };
    static int tgt_rnd_width_z[3] = { 60, 60, 60 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
        }
        if (ai->plyr->score->second_service && ai->plyr->fore_sgn > 0) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.1f;
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai_SelectSpinType(ai);
            k = (ai->level + 1) * 5.0f / 9.0f;
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin];
            ai->tgt_z += RANDOM_TO((int) (tgt_rnd_width_z[ai->spin] * k)) / 100.0f;
            ai->tgt_x = tgt_base_x[ai->spin];
            ai->tgt_x += RANDOM_TO((int) (tgt_rnd_width_x[ai->spin] * k)) / 100.0f;
            ai->tgt_x *= sgn;
            ai->mode = 1;
        } else {
            ai_NoTimePowerControl(ai);
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_CROSS_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_CROSS_HARDHIT_SLISE";
        } else if (ai->spin == 2) {
            alg_name = "RT_CROSS_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtRevCrossRally

A steady return, reverse cross. For low levels, first serves, and an opponent who stays at the baseline
================
*/
int ai_AlgRtRevCrossRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    float k;
    static int score_charatype[17] = { 5, 10, 15, 10, 10, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 0, -5, -10, -15 };    // guess: levels 5 to 8 were forgotten; they get 0
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 2.5f, 2.5f, 2.5f };
    static int tgt_rnd_width_x[3] = { 40, 40, 40 };
    static int tgt_rnd_width_z[3] = { 40, 40, 40 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        if (!ai_IsOppStayBack(ai)) {
            s -= 20;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            k = (ai->level + 1) * 5.0f / 9.0f;
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin];
            ai->tgt_z += RANDOM_TO((int) (tgt_rnd_width_z[ai->spin] * k)) / 100.0f;
            ai->tgt_x = tgt_base_x[ai->spin];
            ai->tgt_x += RANDOM_TO((int) (tgt_rnd_width_x[ai->spin] * k)) / 100.0f;
            ai->tgt_x *= sgn;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_REVCROSS_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_REVCROSS_RALLY_SLISE";
        } else if (ai->spin == 2) {
            alg_name = "RT_REVCROSS_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtRevCrossHardHit

A hard return, reverse cross. For high levels, second serves to the forehand, and an opponent who stays at the
baseline
================
*/
int ai_AlgRtRevCrossHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    float k;
    static int score_charatype[17] = { 15, 20, 5, 15, 5, 15, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -20, -5, 0, 5, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 4.0f, 4.0f, 4.0f };
    static int tgt_rnd_width_x[3] = { 40, 40, 40 };
    static int tgt_rnd_width_z[3] = { 60, 60, 60 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->p.x * sgn > ai->plyr->cort->width * -0.5f) {
            s += 5;
        }
        if (ai->plyr->fore_sgn > 0 && ai->plyr->score->second_service) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai_SelectSpinType(ai);
            k = (ai->level + 1) * 5.0f / 9.0f;
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin];
            ai->tgt_z += RANDOM_TO((int) (tgt_rnd_width_z[ai->spin] * k)) / 100.0f;
            ai->tgt_x = tgt_base_x[ai->spin];
            ai->tgt_x += RANDOM_TO((int) (tgt_rnd_width_x[ai->spin] * k)) / 100.0f;
            ai->tgt_x *= sgn;
            ai->mode = 1;
        } else {
            ai_NoTimePowerControl(ai);
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_REVCROSS_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_REVCROSS_HARDHIT_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_REVCROSS_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtStraightRally

A steady return down the line. For low levels, first serves, and an opponent who stays at the baseline. The lower the
level, the more room is left to the lines
================
*/
int ai_AlgRtStraightRally(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 15, 5, 15, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 3, 0, -4, -8, -8, -8, -8, -8 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };    // unused in the original as well

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn < 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (!ai->plyr->score->second_service) {
            s += 5;
        }
        if (!ai_IsOppStayBack(ai)) {
            s -= 20;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.1f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            if (!ai_IsOppStayBack(ai) && ai->spin == 2) {
                ai->tgt_z = 11.885f - 3.0f;
            } else {
                ai->tgt_z = 11.885f - 1.0f - (1.0f - ai->level / 8.0f) * 2.0f;
            }
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - tgt_base_x[ai->spin] - (1.0f - ai->level / 8.0f) * 2.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_STRAIGHT_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_STRAIGHT_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_STRAIGHT_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtStraightHardHit

A hard return down the line. For high levels, in the advantage court or against a second serve
================
*/
int ai_AlgRtStraightHardHit(AI *ai)
{
    static char *alg_name;
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 15, 15, 5, 20, 10, 20, 5, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -18, -4, 0, 5, 10, 10, 10, 10, 10 };
    static float tgt_base_x[3] = { 0.75f, 0.75f, 0.75f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };    // unused in the original as well

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn < 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, -1, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (ai->plyr->position & 1) {
            s += 5.0f;
        } else if (ai->plyr->score->second_service) {
            s += 5.0f;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreOppWeakSide(ai) * 0.05f;
        if (!ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.15f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai_SelectSpinType(ai);
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - tgt_base_x[ai->spin] - (1.0f - ai->level / 8.0f) * 2.0f);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);
        if (ai->spin == 0) {
            alg_name = "RT_STRAIGHT_HARDHIT_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_STRAIGHT_HARDHIT_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_STRAIGHT_HARDHIT_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtCenterRally

A steady return down the middle, from a player who stands there. For low levels, first serves, the deuce court, and an
opponent who stays at the baseline

BUG: the random number is in centimetres and tgt_base_x in metres, so the target is up to 2 m to the right of the
middle and never to the left
================
*/
int ai_AlgRtCenterRally(AI *ai)
{
    static char *alg_name;
    float s = 0.0f;
    static int score_charatype[17] = { 10, 5, 15, 5, 15, 10, 15, 20, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 0, -5, -15, -25, -25, -25, -25, -25 };
    static float tgt_base_x[3] = { 2.0f, 2.0f, 2.0f };
    static float tgt_base_z[3] = { 1.0f, 1.0f, 1.0f };
    static int tgt_rnd_width_x[3] = { 200, 200, 200 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, -1, 0);
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreRtPlyrStandPos(ai) * 0.15f;
        if (!ai->plyr->score->second_service) {
            s += 5.0f;
        }
        if (!(ai->plyr->position & 1)) {
            s += 5.0f;
        }
        s += 15.0f;
        if (!ai_IsOppStayBack(ai)) {
            s -= 20.0f;
        }
        s += ai_ScorePlyrConcentration(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.8f;
            ai_SelectSpinType(ai);
            ai->tgt_z = 11.885f - tgt_base_z[ai->spin];
            ai->tgt_x = (RANDOM_TO(tgt_rnd_width_x[ai->spin]) - tgt_base_x[ai->spin]) / 100.0f;
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        if (ai->spin == 0) {
            alg_name = "RT_CENTER_RALLY_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_CENTER_RALLY_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_CENTER_RALLY_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtOpenSpace

A hard return to the side away from the opponent, followed until the hit. For high levels: nothing else counts but the
character
================
*/
int ai_AlgRtOpenSpace(AI *ai)
{
    static char *alg_name;
    int s = 0;
    float x;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 10, 15, 15, 20, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { -10, 0, 20, 30, 45, 45, 45, 45, 45 };

    if (ai->alg_no < 0) {
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += RANDOM_TO(30);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 3.0f;
            ai_SelectSpinType(ai);
            ai->mode = 1;
        } else {
            if (ai->plyr->stat == 4) {
                ai->chk_rec_type = -1;
                ai->alg_no = -1;
            }
        }
        ai_SetHardHitTgtX(ai);
        ai_SetHardHitTgtZ(ai);
        ai_NoTimePowerControl(ai);
        if (ai->spin == 0) {
            alg_name = "RT_OPENSPACE_FLAT";
        } else if (ai->spin == 1) {
            alg_name = "RT_OPENSPACE_SLICE";
        } else if (ai->spin == 2) {
            alg_name = "RT_OPENSPACE_SPIN";
        }

        return 0;
    }
}

/*
================
ai_AlgRtShortCrossSlice

A short slice across the court. Only for a ball that is lower than 60% of the net
================
*/
int ai_AlgRtShortCrossSlice(AI *ai)
{
    static char *alg_name = "RT_SHORT_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 5, 15, 20, 10, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 2, 5, 8, 10, 10, 10, 10, 10 };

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
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.25f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.25f;
        s += RANDOM_TO(20);

        return s;
    }

    if (ai->mode == 0) {
        if (ai->plyr->antcp_ball[ai->hit_time].p.y > 1.5f) {
            ai->power = 0.8f;
            ai->tgt_z = 6.9f;
        } else {
            ai->power = 0.4f;
            ai->tgt_z = 6.4f - 3.5f;
        }
        ai->spin = 1;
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

/*
================
ai_AlgRtShortCrossSliceNetDash

A short slice across the court, to go to the net behind it. Only for a low ball; never for strokers (type 3), and
rather for net players (type 0)

BUG: alg_no 2 is meant for the type "move", where it is ai_AlgMvNetDash. The type isn't changed, so it is
ai_AlgRtCrossHardHit, which gives up at once
================
*/
int ai_AlgRtShortCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "RT_SHORT_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;
    static int score_charatype[17] = { 15, 0, 0, 10, 20, 15, 10, 0, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 5, 10, 15, 20, 20, 20, 20, 20 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (ai->hit_p.y > 0.91f * 0.6f) {
            return 0;
        }
        if (ai->plyr->save.type == 3) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.15f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.15f;
        if (ai->plyr->save.type == 0) {
            s += 10.0f;
        }
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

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
                ai_AddPrevAlg(ai);
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtShortCrossSpin

A short topspin return across the court. For high levels, and for an opponent who comes forward
================
*/
int ai_AlgRtShortCrossSpin(AI *ai)
{
    static char *alg_name = "RT_SHORT_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 15, 20, 10, 5, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 3, 5, 7, 10, 10, 10, 10, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (!ai_IsOppStayBack(ai)) {
            s += 10;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.2f;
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
ai_AlgRtShortRevCrossSlice

A short slice, reverse cross. Only for a ball that is lower than 60% of the net
================
*/
int ai_AlgRtShortRevCrossSlice(AI *ai)
{
    static char *alg_name = "RT_SHORT_REV_CROSS_SLICE";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 10, 5, 15, 20, 10, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 4, 4, 8, 8, 8, 8, 8, 8 };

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
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.25f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.25f;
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
ai_AlgRtShortRevCrossSliceNetDash

A short slice, reverse cross, to go to the net behind it. Only for a low ball; never for strokers (type 3), and rather
for net players (type 0)

BUG: alg_no 2 is meant for the type "move", where it is ai_AlgMvNetDash. The type isn't changed, so it is
ai_AlgRtCrossHardHit, which gives up at once
================
*/
int ai_AlgRtShortRevCrossSliceNetDash(AI *ai)
{
    static char *alg_name = "RT_SHORT_REV_CROSS_SLICE_NETDASH";
    float s = 0.0f;
    int sgn;
    static int score_charatype[17] = { 15, 0, 0, 10, 20, 15, 10, 0, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 3, 5, 7, 10, 10, 10, 10, 10 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        if (ai->hit_p.y > 0.91f * 0.6f) {
            return 0;
        }
        if (ai->plyr->save.type == 3) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreOppPlyrStandPos(ai) * 0.2f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.2f;
        if (ai->plyr->save.type == 0) {
            s += 10.0f;
        }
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
                ai_AddPrevAlg(ai);
                ai->chk_rec_type = -1;
                ai->alg_no = 2;
            }
        }

        return 0;
    }
}

/*
================
ai_AlgRtShortRevCrossSpin

A short topspin return, reverse cross. For high levels, and for an opponent who comes forward
================
*/
int ai_AlgRtShortRevCrossSpin(AI *ai)
{
    static char *alg_name = "RT_SHORT_REV_CROSS_SPIN";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 10, 15, 20, 10, 5, 5, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 0, 3, 3, 5, 5, 5, 5, 5, 5 };

    sgn = ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        if (ai->p.x * sgn > 0.0f) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        if (!ai_IsOppStayBack(ai)) {
            s += 5;
        }
        s += ai_ScoreOppPlyrStandPos(ai) * 0.25f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.25f;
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
ai_AlgRtNormal

A slow flat return without a plan, up to 3 m from the middle. For low levels, and for a player who is short of time,
not concentrated, or surprised by the serve
================
*/
int ai_AlgRtNormal(AI *ai)
{
    static char *alg_name = "RT_NORMAL";
    float s = 0.0f;
    static int score_bonus[9] = { 0, -5, -10, -15, -20, -20, -20, -20, -20 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        s += score_bonus[ai->level];
        s += (1.0f - ai->plyr->concentration) * 10.0f;
        s += (100.0f - ai_ScoreRtShotSpare(ai)) * 0.1f;
        if (ai_IsOppStayBack(ai)) {
            s += 10.0f;
        }
        s += (100.0f - ai_ScoreRtCheckRecord(ai)) * 0.1f;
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
ai_AlgRtDrop

A drop shot on the player's own side, while the opponent is far from the net. Rather from inside the baseline, and
when the player is ahead
================
*/
int ai_AlgRtDrop(AI *ai)
{
    static char *alg_name = "RT_DROP";
    int s = 0;
    int sgn;
    float d;
    static int score_charatype[17] = { 10, 5, 15, 5, 10, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 10, 13, 15, 18, 20, 20, 20, 20, 20 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, SIGN2COURSE(sgn));
        if (fabsf(ai->opp_p.z) <= 7.4f) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        // BUG: the opponent's z is negative, so this never adds anything
        d = MIN(3.0f, ai->opp_p.z - 11.885f);
        if (d > 0.0f) {
            s += d / 3.0f * 10.0f;
        }
        d = MIN(3.0f, 11.885f - ai->p.z);
        if (d > 0.0f) {
            s += d / 3.0f * 10.0f;
        }
        s += ai_ScoreRtGetTopTwo(ai) * 0.1f;
        if (ai->plyr->score->point[ai->plyr->team] > ai->plyr->score->point[ai->plyr->team ^ 1]) {
            s += 10;
        }
        s += RANDOM_TO(20);

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.25f;
            ai->spin = 0;
            ai->drop_sw = 1;
            ai->tgt_z = 3.0f;
            ai->tgt_x = sgn * (ai->plyr->cort->half_width - 2.0f);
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
ai_AlgRtMoonBall

A slow topspin ball, deep down the middle. For low levels, first serves, a player who was driven far out, and an
opponent who stays at the baseline
================
*/
int ai_AlgRtMoonBall(AI *ai)
{
    static char *alg_name = "RT_MOON_BALL";
    float s = 0.0f;
    static int score_charatype[17] = { 5, 10, 20, 10, 15, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 0, -5, -10, -15, -15, -15, -15, -15 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += (100.0f - ai_ScoreRtPlyrStandPos(ai)) * 0.2f;
        s += ai_ScoreRtGetTopTwo(ai) * 0.15f;
        if (!ai->plyr->score->second_service) {
            s += 5.0f;
        }
        if (ai_IsOppStayBack(ai)) {
            s += 5.0f;
        }
        s += ai_ScoreRtCheckRecord(ai) * 0.05f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->mode == 0) {
            ai->power = 0.4f;
            ai->spin = 2;
            ai->tgt_z = 11.885f - 1.0f;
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
ai_AlgRtAsimotoFlat

A flat return to the feet (Japanese: ashimoto) of an opponent who comes forward. Only for a ball that is at least 1 m
high
================
*/
int ai_AlgRtAsimotoFlat(AI *ai)
{
    static char *alg_name = "RT_ASIMOTO_FLAT";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 15, 10, 5, 15, 10, 20, 15, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 10, 20, 30, 35, 40, 40, 40, 40, 40 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        if (ai->plyr->antcp_ball[ai->hit_time].p.y < 1.0f) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreRtGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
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
ai_AlgRtAsimotoSpin

A topspin return to the feet of an opponent who comes forward
================
*/
int ai_AlgRtAsimotoSpin(AI *ai)
{
    static char *alg_name = "RT_ASIMOTO_SPIN";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 10, 15, 20, 5, 10, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 20, 30, 40, 45, 50, 50, 50, 50, 50 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreRtGetTopTwo(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.05f;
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
ai_AlgRtAsimotoSlice

A slice to the feet of an opponent who comes forward
================
*/
int ai_AlgRtAsimotoSlice(AI *ai)
{
    static char *alg_name = "RT_ASIMOTO_SLICE";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 10, 10, 5, 15, 20, 5, 10, 10, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 15, 25, 35, 40, 45, 45, 45, 45, 45 };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 0);
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s += score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreRtGetTopTwo(ai) * 0.05f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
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
ai_AlgRtTarget

A fast, flat return straight at an opponent who comes forward near the middle
================
*/
int ai_AlgRtTarget(AI *ai)
{
    static char *alg_name = "RT_TARGET";
    int s = 0;
    int course;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int score_charatype[17] = { 15, 10, 5, 15, 5, 20, 10, 5, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 5, 15, 25, 30, 35, 35, 35, 35, 35 };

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
        s += ai_ScoreRtGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtCheckRecord(ai) * 0.15f;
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
            ai_NoTimePowerControl(ai);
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
ai_AlgRtCrossLob

A lob across the court over an opponent who comes forward. The better the level, the more it matters how near the net
the opponent is
================
*/
int ai_AlgRtCrossLob(AI *ai)
{
    static char *alg_name = "RT_CROSS_LOB";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 5, 10, 20, 10, 15, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 40, 30, 20, 10 };

    sgn = -ai->plyr->fore_sgn * HAND_SIGN(ai->plyr);
    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        if (ai->p.x * sgn > 2.0f) {
            return 0;
        }
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai_ScoreRtGetTopTwo(ai) * 0.1f;
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
        s += ai->level / 8.0f * 0.8f * ai_ScoreRtLobFrequency(ai);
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
ai_AlgRtStraightLob

A lob down the line over an opponent who comes forward, rather over the backhand. The better the level, the more it
matters how near the net the opponent is
================
*/
int ai_AlgRtStraightLob(AI *ai)
{
    static char *alg_name = "RT_STRAIGHT_LOB";
    int s = 0;
    int sgn;
    static int score_charatype[17] = { 5, 10, 20, 10, 15, 5, 10, 15, 10, 10, 10, 10, 10, 10, 10 };
    static int score_bonus[9] = { 40, 30, 20, 10 };

    sgn = SIGN(ai->p.x);
    if (ai->alg_no < 0) {
        if (ai_IsOppStayBack(ai)) {
            return 0;
        }
        ai_SetCheckParam(ai, 2, SIGN2COURSE(sgn));
        s = score_bonus[ai->level];
        s += score_charatype[ai->plyr->chara_no];
        s += ai->level / 8.0f * 0.8f * ai_ScoreRtLobFrequency(ai);
        s += ai_ScoreRtGetTopTwo(ai) * 0.05f;
        if (sgn * HAND_SIGN(ai->plyr->opp_plyr) > 0) {
            s += 5;
        }
        s += ai_ScoreRtCheckRecord(ai) * 0.1f;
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
ai_ScoreRtPlyrSkill

Scores the player's skill in this shot: speed, spin and accuracy, weighted by the kind of spin

BUG: this is the skill in serving. stroke is the one for returns. It makes no difference, because ai_ScoreGetTopTwo
always returns 0
================
*/
static int ai_ScoreRtPlyrSkill(AI *ai)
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
ai_ScoreRtPlyrShotSafety

Scores the player's record with this stroke: the percentage that went in. Ten made-up strokes are counted in, so that
it starts at 60 for flat, 80 for slice and 100 for topspin

BUG: mode 1 is the record of rallies. Returns have 0: see "rtrn" and "rlly" in game_GetSkill. It makes no difference,
because ai_ScoreGetTopTwo always returns 0
================
*/
static int ai_ScoreRtPlyrShotSafety(AI *ai)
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
ai_ScoreRtGetTopTwo

Meant to combine the best two of three scores. Always 0: see ai_ScoreGetTopTwo
================
*/
static int ai_ScoreRtGetTopTwo(AI *ai)
{
    int s;

    s = ai_ScoreGetTopTwo(ai_ScoreRtPlyrSkill(ai), ai_ScoreRtPlyrShotSafety(ai), ai_ScorePlyrConcentration(ai));

    return s;
}

/*
================
ai_ScoreRtPlyrStandPos

Scores how near the player is to the middle: 100 there, 0 at the sideline
================
*/
static int ai_ScoreRtPlyrStandPos(AI *ai)
{
    float s;
    float d;

    d = 1.0f - ABS(ai->p.x) / 4.115f;
    s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    return s;
}

/*
================
ai_ScoreRtShotSpare

Scores the time that is left over after running to where the ball comes down, at 0.13 a frame: 100 for 50 frames and
more
================
*/
static int ai_ScoreRtShotSpare(AI *ai)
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
ai_ScoreRtCheckRecord

Scores how well the serve could be foreseen: the percentage of the server's serves in this situation that went like
the last one in rec_tmp, to the same side, as deep and with the same spin
================
*/
static int ai_ScoreRtCheckRecord(AI *ai)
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
ai_ScoreRtLobFrequency

Scores how near the opponent is to the net: 100 within 4 m, 0 from 11.4 m on. A random part is added, up to 25 either
way at level 0 and nothing at level 8
================
*/
static int ai_ScoreRtLobFrequency(AI *ai)
{
    float s = 0.0f;
    float base = 7.4f;
    float z;
    int r;

    z = MAX(0.0f, -ai->opp_p.z - 4.0f);
    if (z > base) {
        return 0;
    }
    s = (base - z) * 100.0f / base;
    r = (1.0f - ai->level / 8.0f) * 50.0f;
    if (r > 0) {
        s += RANDOM_TO(r) - r / 2;
    }
    s = MIN(100.0f, MAX(0.0f, s));
    return s;
}

/*
================
ai_RtRecordScoreDisp

Described the last serve recorded for the opponent on the console: which court, from where, first or second, to which side,
how long and with which spin. The release prints nothing any more; that of May 2001 has the texts

BUG: record holds 100 shots, so the index should be % 100. For the 51st to the 100th serve this finds an old one
================
*/
static void ai_RtRecordScoreDisp(AI *ai)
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
        // nothing under this test in the release; 2001, line 1889: the same
    }

    if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 0) {
        // nothing under this test in the release; 2001, line 1893: the same
    } else if ((rec_test->spin_and_shot_type & 0x38) >> 3 == 1) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}
