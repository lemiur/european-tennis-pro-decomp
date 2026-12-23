// ai_sv.c -- the computer player's serves (alg_type 0)
//
// As in ai_bs.c, each algorithm first returns its score. Once it is chosen, it tosses the ball up in frame 60 and sets
// power, spin and target, and gives up (alg_no = -1) when the point has begun (stat 4).
//
// Left and right are the edges of the service box as the server sees it. From the deuce court (bit 0 of position clear)
// the box goes from x = -4.115 to 0, from the advantage court from 0 to 4.115; so left is the outside in the one and
// the middle line in the other. d is by how much a target misses the edge: up to 2 m at level 0, and little at level 8.
//
// The score adds up where the two players stand, how safe the serve has been, the concentration, what suits the
// character (score_charatype, by court, level and character), the surface (score_court) and chance.

#include "common.h"

static int ai_ScoreSvPlyrStandPos(AI *ai);
static int ai_ScoreSvOppPlyrStandPos(AI *ai);
static int ai_ScoreSvPlyrShotSafety(AI *ai);
static int ai_ScoreSvPlyrConcentration(AI *ai);
static int ai_SvGetCourse(AI *ai);

// by level: the power of a serve, and how far the angled serves in doubles spread, in cm
static float ai_pow_level[9] = { 0.3f, 0.5f, 0.7f, 0.85f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
static int ai_rnd_level[9] = { 100, 200, 280, 350, 450, 450, 450, 450, 450 };
static float x_side = 4.115f - 0.7f;    // where an angled serve begins to be shorter

/*
================
ai_AlgSvIdle

Walks to one side and back, and serves after ten seconds. Its score is 0, so another algorithm is chosen when any
has more
================
*/
int ai_AlgSvIdle(AI *ai)
{
    int s = 0;

    if (ai->alg_no < 0) {
        return s;
    } else {
        if (ai->time >= 300 && ai->time <= 360) {
            ai->move_x = 1.0f;
        } else if (ai->time >= 420 && ai->time <= 480) {
            ai->move_x = -1.0f;
        } else if (ai->time == 600) {
            ai->tossup_sw = 1;
            ai->power = 0.5f;
            ai->spin = 1;
            ai->tgt_x = 0.0f;
            ai->tgt_z = 10.0f;
        } else if (ai->plyr->stat == 4) {
            ai->alg_no = -1;
        }
        return 0;
    }
}

/*
================
ai_AlgSvLeftFlat

A hard, flat serve to the left edge. Rarely as a second serve
================
*/
int ai_AlgSvLeftFlat(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10 },
            { 17, 10, 17, 17, 17, 10, 17, 17, 17, 17, 10, 17, 17, 17, 10 },
            { 45, 45, 45, 45, 45, 50, 45, 45, 50, 45, 45, 45, 45, 45, 50 },
            { 62, 60, 62, 62, 62, 60, 62, 62, 60, 62, 60, 62, 62, 62, 60 },
            { 77, 71, 52, 65, 65, 71, 65, 65, 71, 77, 71, 52, 65, 65, 71 },
            { 80, 74, 55, 68, 68, 74, 68, 68, 74, 80, 74, 55, 68, 68, 74 },
            { 83, 77, 58, 71, 71, 77, 71, 71, 77, 83, 77, 58, 71, 71, 77 },
            { 86, 80, 61, 74, 74, 80, 74, 74, 80, 86, 80, 61, 74, 74, 80 },
            { 89, 83, 64, 77, 77, 83, 77, 77, 83, 89, 83, 64, 77, 77, 83 }
        },
        {
            { 16, 3, 17, 8, 10, 3, 13, 13, 13, 16, 3, 17, 8, 10, 3 },
            { 16, 3, 20, 16, 16, 15, 19, 19, 19, 16, 3, 20, 16, 16, 15 },
            { 35, 30, 45, 37, 37, 32, 40, 40, 40, 35, 30, 45, 37, 37, 32 },
            { 55, 40, 50, 53, 52, 37, 40, 40, 40, 55, 40, 50, 53, 52, 37 },
            { 62, 61, 53, 62, 55, 60, 55, 55, 55, 62, 61, 54, 62, 56, 50 },
            { 66, 65, 57, 66, 59, 64, 59, 59, 59, 66, 65, 58, 66, 60, 56 },
            { 70, 69, 61, 70, 63, 68, 63, 63, 63, 70, 69, 62, 70, 64, 60 },
            { 74, 73, 65, 74, 67, 72, 67, 67, 67, 74, 73, 66, 74, 68, 64 },
            { 78, 77, 69, 78, 71, 76, 71, 71, 71, 78, 77, 70, 78, 72, 68 }
        }
    };
    static int score_court[5] = { 30, 0, 100, 60 };
    static int second_bonus[9][17] = {
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -40, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -30, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40 },
        { -20, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30 },
        { -18, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26 },
        { -14, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23 },
        { -10, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 2);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no] * 1.5f;
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += ai_ScoreSvPlyrConcentration(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.5f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level];
            ai->spin = 0;
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 150.0f)) / 100.0f;
            if (ai->plyr->position & 1) {
                ai->tgt_x = d;
            } else {
                ai->tgt_x = -4.115f + d;
            }
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 125.0f)) / 100.0f;
            ai->tgt_z = 6.4f - 1.3f + d;
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_AlgSvLeftSlice

A slice to the left edge. In doubles, the first serve of a right-hander from the deuce court is angled: the further out,
the shorter
================
*/
int ai_AlgSvLeftSlice(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float conc = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 60, 30, 60, 60, 60, 60, 60, 60, 50, 60, 30, 60, 60, 60, 60 },
            { 70, 30, 65, 70, 70, 60, 65, 65, 50, 70, 30, 65, 70, 70, 60 },
            { 82, 65, 82, 82, 82, 80, 82, 82, 50, 82, 65, 82, 82, 82, 80 },
            { 82, 72, 82, 90, 75, 80, 80, 80, 50, 82, 72, 82, 90, 75, 80 },
            { 82, 82, 92, 90, 85, 100, 90, 90, 50, 82, 82, 92, 90, 85, 100 },
            { 82, 82, 92, 90, 85, 100, 90, 90, 50, 82, 82, 92, 90, 85, 100 },
            { 82, 82, 92, 90, 85, 100, 90, 90, 50, 82, 82, 92, 90, 85, 100 },
            { 82, 82, 92, 90, 85, 100, 90, 90, 50, 82, 82, 92, 90, 85, 100 },
            { 82, 82, 92, 90, 85, 100, 90, 90, 50, 82, 82, 92, 90, 85, 100 }
        },
        {
            { 48, 28, 50, 48, 48, 48, 48, 48, 50, 48, 28, 50, 48, 48, 48 },
            { 60, 28, 60, 60, 64, 60, 57, 57, 50, 60, 28, 60, 60, 64, 60 },
            { 60, 42, 65, 58, 67, 58, 67, 67, 50, 60, 42, 65, 58, 67, 58 },
            { 58, 58, 58, 58, 57, 51, 58, 58, 50, 58, 58, 58, 58, 57, 51 },
            { 58, 58, 70, 78, 57, 81, 60, 60, 50, 58, 58, 70, 78, 57, 81 },
            { 58, 58, 70, 78, 57, 81, 60, 60, 50, 58, 58, 70, 78, 57, 81 },
            { 58, 58, 70, 78, 57, 81, 60, 60, 50, 58, 58, 70, 78, 57, 81 },
            { 58, 58, 70, 78, 57, 81, 60, 60, 50, 58, 58, 70, 78, 57, 81 },
            { 58, 58, 70, 78, 57, 81, 60, 60, 50, 58, 58, 70, 78, 57, 81 }
        }
    };
    static int score_court[5] = { 30, 0, 100, 60 };
    static int second_bonus[9][17] = {
        { -20, -20, -20, -15, -19, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20 },
        { -18, -18, -18, -13, -17, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18 },
        { -16, -16, -16, -11, -15, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16 },
        { -14, -14, -14, -9, -13, -14, -14, -14, -14, -14, -14, -14, -14, -14, -14 },
        { -12, -12, -12, -7, -11, -12, -12, -12, -12, -12, -12, -12, -12, -12, -12 },
        { -10, -10, -10, -5, -9, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, -3, -7, -9, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, -1, -5, -7, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, 0, -3, -5, -10, -10, -10, -10, -10, -10, -10, -10, -10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 2);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        conc = MIN(1.0f, MAX(0.0f, ai->plyr->concentration));
        if (!ai->plyr->score->second_service && (ai->plyr->position & 1)) {
            if (ai->plyr->save.lefty) {
                conc = 1.0f - conc;
            }
        }
        s += conc * 10.0f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.3f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    }

    if (ai->time == 60) {
        ai->tossup_sw = 1;
        ai->power = ai_pow_level[ai->level];
        ai->spin = 1;
        if (ai->plyr->position & 1) {
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
            ai->tgt_x = d;
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
            ai->tgt_z = 6.4f - d;
        } else {
            if (!ai->plyr->save.lefty && ai->plyr->score->plyr_num >= 3 && !ai->plyr->score->second_service) {
                d = RANDOM_TO(ai_rnd_level[ai->level]) / 100.0f;
                ai->tgt_x = -4.115f / 2.0f - d;
                if (ai->tgt_x <= -x_side) {
                    ai->tgt_z = 6.4f - 0.8f + (ai->tgt_x + x_side);
                    ai->tgt_x = -x_side;
                    ai->tgt_x -= RANDOM_TO(50) / 100.0f;
                } else {
                    d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 50.0f)) / 100.0f;
                    ai->tgt_z = 6.4f - 1.2f + d;
                }
            } else {
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 150.0f)) / 100.0f;
                ai->tgt_x = -4.115f + d;
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 50.0f)) / 100.0f;
                ai->tgt_z = 6.4f - d;
            }
        }
    } else if (ai->plyr->stat == 4) {
        ai->chk_rec_type = -1;
        ai->alg_no = -1;
    }

    return 0;
}

/*
================
ai_AlgSvLeftSpin

A topspin serve to the left edge, better as a second serve. In doubles, the first serve of a left-hander from the deuce
court is angled
================
*/
int ai_AlgSvLeftSpin(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float conc = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 27, 27, 42, 27, 27, 27, 27, 27, 27, 27, 42, 27, 27, 27, 30 },
            { 35, 40, 45, 35, 40, 35, 40, 40, 35, 40, 45, 35, 40, 35, 40 },
            { 45, 47, 48, 45, 45, 42, 45, 45, 45, 47, 48, 45, 45, 42, 50 },
            { 45, 45, 55, 30, 30, 35, 45, 45, 45, 45, 55, 30, 30, 35, 50 },
            { 35, 40, 55, 30, 30, 40, 45, 45, 35, 40, 55, 30, 30, 40, 50 },
            { 35, 40, 55, 30, 30, 40, 45, 45, 35, 40, 55, 30, 30, 40, 50 },
            { 35, 40, 55, 30, 30, 40, 45, 45, 35, 40, 55, 30, 30, 40, 50 },
            { 35, 40, 55, 30, 30, 40, 45, 45, 35, 40, 55, 30, 30, 40, 50 },
            { 35, 40, 55, 30, 30, 40, 45, 45, 35, 40, 55, 30, 30, 40, 50 }
        },
        {
            { 15, 15, 35, 18, 16, 15, 15, 15, 15, 15, 35, 18, 16, 15, 30 },
            { 25, 25, 45, 29, 35, 30, 35, 35, 25, 25, 45, 29, 35, 30, 40 },
            { 27, 30, 48, 30, 30, 25, 35, 35, 27, 30, 48, 30, 30, 25, 50 },
            { 29, 25, 40, 20, 12, 18, 17, 17, 29, 25, 40, 20, 12, 18, 50 },
            { 35, 30, 41, 20, 12, 30, 30, 30, 35, 30, 41, 20, 12, 30, 50 },
            { 35, 30, 41, 20, 12, 30, 30, 30, 35, 30, 41, 20, 12, 30, 50 },
            { 35, 30, 41, 20, 12, 30, 30, 30, 35, 30, 41, 20, 12, 30, 50 },
            { 35, 30, 41, 20, 12, 30, 30, 30, 35, 30, 41, 20, 12, 30, 50 },
            { 35, 30, 41, 20, 12, 30, 30, 30, 35, 30, 41, 20, 12, 30, 50 }
        }
    };
    static int second_bonus[9][17] = {
        { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 10 },
        { 8, 8, 7, 8, 8, 8, 8, 8, 8, 8, 7, 8, 8, 8, 10 },
        { 8, 8, 10, 8, 8, 8, 8, 8, 8, 8, 10, 8, 8, 8, 10 },
        { 8, 8, 10, 10, 10, 10, 10, 10, 8, 8, 10, 10, 10, 10, 10 },
        { 5, 5, 5, 7, 7, 7, 7, 7, 5, 5, 5, 7, 7, 7, 10 },
        { 5, 5, 5, 7, 7, 7, 7, 7, 5, 5, 5, 7, 7, 7, 10 },
        { 5, 5, 5, 7, 7, 7, 7, 7, 5, 5, 5, 7, 7, 7, 10 },
        { 5, 5, 5, 7, 7, 7, 7, 7, 5, 5, 5, 7, 7, 7, 10 },
        { 5, 5, 5, 7, 7, 7, 7, 7, 5, 5, 5, 7, 7, 7, 10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 2);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        conc = MIN(1.0f, MAX(0.0f, ai->plyr->concentration));
        if (!ai->plyr->score->second_service) {
            conc = 1.0f - conc;
        }
        s += conc * 10.0f;
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.2f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.3f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    }

    if (ai->time == 60) {
        ai->tossup_sw = 1;
        ai->power = ai_pow_level[ai->level];
        ai->spin = 2;
        if (ai->plyr->position & 1) {
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
            ai->tgt_x = d;
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
            ai->tgt_z = 6.4f - d;
        } else {
            if (ai->plyr->save.lefty && ai->plyr->score->plyr_num >= 3 && !ai->plyr->score->second_service) {
                d = RANDOM_TO(ai_rnd_level[ai->level]) / 100.0f;
                ai->tgt_x = -4.115f / 2.0f - d;
                if (ai->tgt_x <= -x_side) {
                    ai->tgt_z = 6.4f - 0.8f + (ai->tgt_x + x_side);
                    ai->tgt_x = -x_side;
                    ai->tgt_x -= RANDOM_TO(70) / 100.0f;
                } else {
                    d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
                    ai->tgt_z = 6.4f - 1.2f + d;
                }
            } else {
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
                ai->tgt_x = -4.115f + d;
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
                ai->tgt_z = 6.4f - d;
            }
        }
    } else if (ai->plyr->stat == 4) {
        ai->chk_rec_type = -1;
        ai->alg_no = -1;
    }

    return 0;
}

/*
================
ai_AlgSvRightFlat

A hard, flat serve to the right edge. Rarely as a second serve
================
*/
int ai_AlgSvRightFlat(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10 },
            { 17, 10, 17, 17, 17, 10, 17, 17, 17, 17, 10, 17, 17, 17, 10 },
            { 45, 45, 45, 45, 45, 50, 45, 45, 50, 45, 45, 45, 45, 45, 50 },
            { 62, 60, 62, 62, 62, 60, 62, 62, 60, 62, 60, 62, 62, 62, 60 },
            { 77, 71, 52, 65, 65, 71, 65, 65, 71, 77, 71, 52, 65, 65, 71 },
            { 80, 74, 55, 68, 68, 74, 68, 68, 74, 80, 74, 55, 68, 68, 74 },
            { 83, 77, 58, 71, 71, 77, 71, 71, 77, 83, 77, 58, 71, 71, 77 },
            { 86, 80, 61, 74, 74, 80, 74, 74, 80, 86, 80, 61, 74, 74, 80 },
            { 89, 83, 64, 77, 77, 83, 77, 77, 83, 89, 83, 64, 77, 77, 83 }
        },
        {
            { 16, 3, 17, 8, 10, 3, 13, 13, 13, 16, 3, 17, 8, 10, 3 },
            { 16, 3, 20, 16, 16, 15, 19, 19, 19, 16, 3, 20, 16, 16, 15 },
            { 35, 30, 45, 37, 37, 32, 40, 40, 40, 35, 30, 45, 37, 37, 32 },
            { 55, 40, 50, 53, 52, 37, 40, 40, 40, 55, 40, 50, 53, 52, 37 },
            { 62, 61, 53, 62, 55, 60, 55, 55, 55, 62, 61, 54, 62, 56, 50 },
            { 66, 65, 57, 66, 59, 64, 59, 59, 59, 66, 65, 58, 66, 60, 56 },
            { 70, 69, 61, 70, 63, 68, 63, 63, 63, 70, 69, 62, 70, 64, 60 },
            { 74, 73, 65, 74, 67, 72, 67, 67, 67, 74, 73, 66, 74, 68, 64 },
            { 78, 77, 69, 78, 71, 76, 71, 71, 71, 78, 77, 70, 78, 72, 68 }
        }
    };
    static int score_court[5] = { 30, 0, 100, 60 };
    static int second_bonus[9][17] = {
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -40, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50, -50 },
        { -30, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40, -40 },
        { -20, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30 },
        { -18, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26 },
        { -14, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23, -23 },
        { -10, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 1);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += ai_ScoreSvPlyrConcentration(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.5f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level];
            ai->spin = 0;
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
            if (ai->plyr->position & 1) {
                ai->tgt_x = 4.115f - d;
            } else {
                ai->tgt_x = -d;
            }
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 75.0f)) / 100.0f;
            ai->tgt_z = 6.4f - d;
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_AlgSvRightSlice

A slice to the right edge. In doubles, the first serve of a left-hander from the advantage court is angled
================
*/
int ai_AlgSvRightSlice(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float conc = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 50, 20, 50, 50, 50, 50, 50, 50, 50, 50, 20, 50, 50, 50, 50 },
            { 65, 25, 55, 60, 60, 60, 60, 60, 50, 65, 25, 55, 60, 60, 60 },
            { 72, 55, 62, 60, 75, 70, 70, 70, 50, 72, 55, 62, 60, 75, 70 },
            { 62, 70, 62, 70, 70, 70, 70, 70, 50, 62, 70, 62, 70, 70, 70 },
            { 62, 70, 77, 80, 85, 90, 80, 80, 50, 62, 70, 77, 80, 85, 90 },
            { 62, 70, 77, 80, 85, 90, 80, 80, 50, 62, 70, 77, 80, 85, 90 },
            { 62, 70, 77, 80, 85, 90, 80, 80, 50, 62, 70, 77, 80, 85, 90 },
            { 62, 70, 77, 80, 85, 90, 80, 80, 50, 62, 70, 77, 80, 85, 90 },
            { 62, 70, 77, 80, 85, 90, 80, 80, 50, 62, 70, 77, 80, 85, 90 }
        },
        {
            { 55, 20, 50, 58, 58, 50, 50, 50, 50, 55, 20, 50, 58, 58, 50 },
            { 69, 20, 70, 68, 63, 62, 65, 65, 50, 69, 20, 70, 68, 63, 62 },
            { 71, 49, 80, 73, 72, 68, 75, 75, 50, 71, 49, 80, 73, 72, 68 },
            { 71, 55, 75, 80, 80, 60, 70, 70, 50, 71, 55, 75, 80, 80, 60 },
            { 71, 71, 85, 88, 91, 90, 85, 85, 50, 71, 71, 85, 88, 91, 90 },
            { 71, 71, 85, 88, 91, 90, 85, 85, 50, 71, 71, 85, 88, 91, 90 },
            { 71, 71, 85, 88, 91, 90, 85, 85, 50, 71, 71, 85, 88, 91, 90 },
            { 71, 71, 85, 88, 91, 90, 85, 85, 50, 71, 71, 85, 88, 91, 90 },
            { 71, 71, 85, 88, 91, 90, 85, 85, 50, 71, 71, 85, 88, 91, 90 }
        }
    };
    static int score_court[5] = { 100, 30, 0, 60, 30 };
    static int second_bonus[9][17] = {
        { -20, -20, -20, -15, -19, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20 },
        { -18, -18, -18, -13, -17, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18 },
        { -16, -16, -16, -11, -15, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16 },
        { -14, -14, -14, -9, -13, -14, -14, -14, -14, -14, -14, -14, -14, -14, -14 },
        { -12, -12, -12, -7, -11, -12, -12, -12, -12, -12, -12, -12, -12, -12, -12 },
        { -10, -10, -10, -5, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, -3, -9, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, -1, -7, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10 },
        { -10, -10, -10, 0, -5, -8, -10, -10, -10, -10, -10, -10, -10, -10, -10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 1);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        conc = MIN(1.0f, MAX(0.0f, ai->plyr->concentration));
        if (!ai->plyr->score->second_service && !(ai->plyr->position & 1)) {
            if (!ai->plyr->save.lefty) {
                conc = 1.0f - conc;
            }
        }
        s += conc * 10.0f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.3f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    }

    if (ai->time == 60) {
        ai->tossup_sw = 1;
        ai->power = ai_pow_level[ai->level];
        ai->spin = 1;
        if (ai->plyr->position & 1) {
            if (ai->plyr->save.lefty && ai->plyr->score->plyr_num >= 3 && !ai->plyr->score->second_service) {
                d = RANDOM_TO(ai_rnd_level[ai->level]) / 100.0f;
                ai->tgt_x = 4.115f / 2.0f + d;
                if (ai->tgt_x >= x_side) {
                    ai->tgt_z = 6.4f - 0.8f - x_side;    // BUG: tgt_x is missing; ai_AlgSvRightSpin has it
                    ai->tgt_x = x_side;
                    ai->tgt_x -= RANDOM_TO(80) / 100.0f;
                } else {
                    d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
                    ai->tgt_z = 6.4f - 1.2f + d;
                }
            } else {
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
                ai->tgt_x = 4.115f - d;
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 75.0f)) / 100.0f;
                ai->tgt_z = 6.4f - d;
            }
        } else {
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
            ai->tgt_x = -d;
            ai->tgt_z = 6.4f - d;
        }
    } else if (ai->plyr->stat == 4) {
        ai->chk_rec_type = -1;
        ai->alg_no = -1;
    }

    return 0;
}

/*
================
ai_AlgSvRightSpin

A topspin serve to the right edge, better as a second serve. In doubles, the first serve of a right-hander from the
advantage court is angled
================
*/
int ai_AlgSvRightSpin(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float conc = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 22, 25, 37, 25, 25, 25, 25, 25, 22, 25, 37, 25, 25, 25, 30 },
            { 30, 35, 40, 35, 40, 35, 40, 40, 30, 35, 40, 35, 40, 35, 40 },
            { 40, 40, 45, 40, 40, 40, 40, 40, 40, 40, 45, 40, 40, 40, 50 },
            { 40, 40, 50, 20, 20, 40, 40, 40, 40, 40, 50, 20, 20, 40, 50 },
            { 40, 40, 50, 30, 30, 40, 40, 40, 40, 40, 50, 30, 30, 40, 50 },
            { 40, 40, 50, 30, 30, 40, 40, 40, 40, 40, 50, 30, 30, 40, 50 },
            { 40, 40, 50, 30, 30, 40, 40, 40, 40, 40, 50, 30, 30, 40, 50 },
            { 40, 40, 50, 30, 30, 40, 40, 40, 40, 40, 50, 30, 30, 40, 50 },
            { 40, 40, 50, 30, 30, 40, 40, 40, 40, 40, 50, 30, 30, 40, 50 }
        },
        {
            { 43, 41, 62, 42, 43, 41, 42, 42, 43, 41, 62, 42, 43, 41, 40 },
            { 42, 43, 52, 41, 48, 41, 45, 45, 42, 43, 62, 41, 48, 41, 40 },
            { 43, 48, 64, 47, 46, 39, 48, 48, 43, 48, 64, 47, 46, 39, 50 },
            { 43, 35, 55, 35, 20, 29, 40, 40, 43, 35, 55, 35, 20, 29, 50 },
            { 40, 40, 58, 40, 20, 40, 40, 40, 40, 40, 58, 40, 20, 40, 50 },
            { 40, 40, 58, 40, 20, 40, 40, 40, 40, 40, 58, 40, 20, 40, 50 },
            { 40, 40, 58, 40, 20, 40, 40, 40, 40, 40, 58, 40, 20, 40, 50 },
            { 40, 40, 58, 40, 20, 40, 40, 40, 40, 40, 58, 40, 20, 40, 50 },
            { 40, 40, 58, 40, 20, 40, 40, 40, 40, 40, 58, 40, 20, 40, 50 }
        }
    };
    static int second_bonus[9][17] = {
        { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 10 },
        { 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 10 },
        { 7, 7, 10, 7, 7, 7, 7, 7, 7, 7, 10, 7, 7, 7, 10 },
        { 7, 3, 10, 10, 10, 5, 10, 10, 7, 3, 10, 10, 10, 5, 10 },
        { 1, 1, 5, 6, 6, 6, 6, 6, 1, 1, 5, 6, 6, 6, 10 },
        { 1, 1, 5, 6, 6, 6, 6, 6, 1, 1, 5, 6, 6, 6, 10 },
        { 1, 1, 5, 6, 6, 6, 6, 6, 1, 1, 5, 6, 6, 6, 10 },
        { 1, 1, 5, 6, 6, 6, 6, 6, 1, 1, 5, 6, 6, 6, 10 },
        { 1, 1, 5, 6, 6, 6, 6, 6, 1, 1, 5, 6, 6, 6, 10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 1);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        conc = MIN(1.0f, MAX(0.0f, ai->plyr->concentration));
        if (!ai->plyr->score->second_service) {
            conc = 1.0f - conc;
        }
        s += conc * 15.0f;
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.15f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.3f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    }

    if (ai->time == 60) {
        ai->tossup_sw = 1;
        ai->power = ai_pow_level[ai->level];
        ai->spin = 2;
        if (ai->plyr->position & 1) {
            if (!ai->plyr->save.lefty && ai->plyr->score->plyr_num >= 3 && !ai->plyr->score->second_service) {
                d = RANDOM_TO(ai_rnd_level[ai->level]) / 100.0f;
                ai->tgt_x = 4.115f / 2.0f + d;
                if (ai->tgt_x >= x_side) {
                    ai->tgt_z = 6.4f - 0.8f - (ai->tgt_x - x_side);
                    ai->tgt_x = 4.115f - 0.7f;
                    ai->tgt_x -= RANDOM_TO(70) / 100.0f;
                } else {
                    d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 100.0f)) / 100.0f;
                    ai->tgt_z = 6.4f - d;
                }
            } else {
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
                ai->tgt_x = 4.115f - d;
                d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 75.0f)) / 100.0f;
                ai->tgt_z = 6.4f - 0.1f - d;
            }
        } else {
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 200.0f)) / 100.0f;
            ai->tgt_x = -d;
            d = RANDOM_TO((int) ((9 - ai->level) / 9.0f * 75.0f)) / 100.0f;
            ai->tgt_z = 6.4f - 0.1f - d;
        }
    } else if (ai->plyr->stat == 4) {
        ai->chk_rec_type = -1;
        ai->alg_no = -1;
    }

    return 0;
}

/*
================
ai_AlgSvTargetFlat

A hard, flat serve straight at the returner
================
*/
int ai_AlgSvTargetFlat(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float wariai = 0.0f;
    static int score_charatype[2][9][17] = {
        {
            { 20, 10, 20, 20, 20, 10, 20, 20, 20, 10, 20, 20, 20, 10, 50 },
            { 20, 5, 18, 20, 20, 5, 20, 20, 20, 5, 18, 20, 20, 5, 50 },
            { 40, 30, 40, 40, 26, 35, 40, 40, 40, 30, 40, 40, 26, 35, 50 },
            { 50, 47, 50, 50, 30, 47, 50, 50, 50, 47, 50, 50, 30, 47, 50 },
            { 60, 60, 50, 40, 25, 60, 60, 60, 60, 60, 50, 40, 25, 60, 50 },
            { 60, 60, 50, 40, 25, 60, 60, 60, 60, 60, 50, 40, 25, 60, 50 },
            { 60, 60, 50, 40, 25, 60, 60, 60, 60, 60, 50, 40, 25, 60, 50 },
            { 60, 60, 50, 40, 25, 60, 60, 60, 60, 60, 50, 40, 25, 60, 50 },
            { 60, 60, 50, 40, 25, 60, 60, 60, 60, 60, 50, 40, 25, 60, 50 }
        },
        {
            { 23, 10, 30, 25, 25, 10, 20, 20, 50, 23, 10, 30, 25, 25, 10 },
            { 23, 10, 28, 25, 25, 10, 25, 25, 50, 23, 10, 28, 25, 25, 10 },
            { 40, 30, 50, 42, 30, 28, 42, 42, 50, 40, 30, 50, 42, 30, 28 },
            { 51, 38, 50, 48, 33, 35, 45, 45, 50, 51, 38, 50, 48, 33, 35 },
            { 61, 61, 50, 50, 35, 58, 60, 60, 50, 61, 61, 50, 50, 35, 58 },
            { 61, 61, 50, 50, 35, 58, 60, 60, 50, 61, 61, 50, 50, 35, 58 },
            { 61, 61, 50, 50, 35, 58, 60, 60, 50, 61, 61, 50, 50, 35, 58 },
            { 61, 61, 50, 50, 35, 58, 60, 60, 50, 61, 61, 50, 50, 35, 58 },
            { 61, 61, 50, 50, 35, 58, 60, 60, 50, 61, 61, 50, 50, 35, 58 }
        }
    };
    static int score_court[5] = { 30, 0, 100, 60 };
    static int second_bonus[9][17] = {
        { -15, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30, -30 },
        { -14, -28, -28, -28, -28, -28, -28, -28, -28, -28, -28, -28, -28, -28, -28 },
        { -13, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26, -26 },
        { -12, -24, -24, -24, -24, -24, -24, -24, -24, -24, -24, -24, -24, -24, -24 },
        { -11, -22, -22, -22, -22, -22, -22, -22, -22, -22, -22, -22, -22, -22, -22 },
        { -10, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20, -20 },
        { -9, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18, -18 },
        { -8, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16, -16 },
        { -5, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 0, 0);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.05f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += ai_ScoreSvPlyrConcentration(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.5f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level];
            ai->spin = 0;
            d = RANDOM_TO(80) / 100.0f;
            ai->tgt_z = 6.4f - d;
            wariai = (ai->p.z + ai->tgt_z) / (ai->p.z - ai->opp_p.z);
            d = fabsf(ai->opp_p.x - ai->p.x) * wariai;
            if (ai->plyr->position & 1) {
                ai->tgt_x = ai->p.x + d;
                if (ai->tgt_x < 0.2f || ai->tgt_x > 4.115f) {
                    ai->tgt_x = 0.5f;
                }
            } else {
                ai->tgt_x = ai->p.x - d;
                if (ai->tgt_x > 0.2f || ai->tgt_x < -4.115f) {    // guess: -0.2 was meant, as in the next two serves
                    ai->tgt_x = -0.5f;
                }
            }
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_AlgSvTargetSpin

A topspin serve at the returner, shifted to the side by x_rev, which depends on the court and the hand
================
*/
int ai_AlgSvTargetSpin(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float wariai = 0.0f;
    static float x_rev[2][2] = {
        { 0.5f, -0.3f },
        { -0.5f, 0.8f }
    };
    static int score_charatype[2][9][17] = {
        {
            { 50, 60, 70, 60, 60, 60, 60, 60, 50, 60, 70, 60, 60, 60, 50 },
            { 45, 50, 62, 55, 45, 50, 50, 50, 45, 50, 62, 55, 45, 50, 50 },
            { 45, 40, 62, 35, 40, 35, 40, 40, 45, 40, 62, 35, 40, 35, 50 },
            { 45, 45, 55, 25, 25, 45, 45, 45, 45, 45, 55, 25, 25, 45, 50 },
            { 35, 35, 50, 25, 25, 35, 35, 35, 35, 35, 50, 25, 25, 35, 50 },
            { 35, 35, 50, 25, 25, 35, 35, 35, 35, 35, 50, 25, 25, 35, 50 },
            { 35, 35, 50, 25, 25, 35, 35, 35, 35, 35, 50, 25, 25, 35, 50 },
            { 35, 35, 50, 25, 25, 35, 35, 35, 35, 35, 50, 25, 25, 35, 50 },
            { 35, 35, 50, 25, 25, 35, 35, 35, 35, 35, 50, 25, 25, 35, 50 }
        },
        {
            { 53, 60, 78, 63, 63, 60, 55, 55, 53, 60, 78, 63, 63, 60, 50 },
            { 53, 52, 78, 62, 50, 57, 54, 54, 53, 52, 78, 62, 50, 57, 50 },
            { 43, 38, 65, 45, 40, 32, 42, 42, 43, 38, 65, 45, 40, 32, 50 },
            { 44, 38, 55, 30, 25, 36, 40, 40, 44, 38, 55, 30, 25, 36, 50 },
            { 38, 38, 55, 38, 25, 39, 38, 38, 38, 38, 55, 38, 25, 39, 50 },
            { 38, 38, 55, 38, 25, 39, 38, 38, 38, 38, 55, 38, 25, 39, 50 },
            { 38, 38, 55, 38, 25, 39, 38, 38, 38, 38, 55, 38, 25, 39, 50 },
            { 38, 38, 55, 38, 25, 39, 38, 38, 38, 38, 55, 38, 25, 39, 50 },
            { 38, 38, 55, 38, 25, 39, 38, 38, 38, 38, 55, 38, 25, 39, 50 }
        }
    };
    static int second_bonus[9][17] = {
        { 15, 12, 10, 12, 0, 10, 10, 10, 15, 12, 10, 12, 0, 10, 10 },
        { 10, 10, 7, 10, 0, 10, 10, 10, 10, 10, 7, 10, 0, 10, 10 },
        { 12, 12, 10, 12, 0, 10, 10, 10, 12, 12, 10, 12, 0, 10, 10 },
        { 10, 10, 10, 15, 0, 10, 10, 10, 10, 10, 10, 15, 0, 10, 10 },
        { 7, 7, 5, 12, 0, 7, 7, 7, 7, 7, 5, 12, 0, 7, 10 },
        { 7, 7, 5, 12, 0, 7, 7, 7, 7, 7, 5, 12, 0, 7, 10 },
        { 7, 7, 5, 12, 0, 7, 7, 7, 7, 7, 5, 12, 0, 7, 10 },
        { 7, 7, 5, 12, 0, 7, 7, 7, 7, 7, 5, 12, 0, 7, 10 },
        { 7, 7, 5, 12, 0, 7, 7, 7, 7, 7, 5, 12, 0, 7, 10 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 2, 0);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.15f;
        s += ai_ScoreSvPlyrConcentration(ai) * 0.15f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.3f;
        s += RANDOM_TO(20);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level];
            ai->spin = 2;
            d = RANDOM_TO(70) / 100.0f;
            ai->tgt_z = 5.9f - d;
            wariai = (ai->p.z + ai->tgt_z) / (ai->p.z - ai->opp_p.z);
            d = fabsf(ai->opp_p.x - ai->p.x) * wariai;
            d += x_rev[ai->plyr->position & 1][ai->plyr->save.lefty] * HAND_SIGN(ai->plyr);
            if (ai->plyr->position & 1) {
                ai->tgt_x = ai->p.x + d;
                if (ai->tgt_x < 0.2f || ai->tgt_x > 4.115f) {
                    ai->tgt_x = 0.5f;
                }
            } else {
                ai->tgt_x = ai->p.x - d;
                if (ai->tgt_x > -0.2f || ai->tgt_x < -4.115f) {
                    ai->tgt_x = -0.5f;
                }
            }
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_AlgSvTargetSlice

A slice at the returner, shifted to the side by x_rev, which depends on the court and the hand
================
*/
int ai_AlgSvTargetSlice(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;
    float conc = 0.0f;
    float wariai = 0.0f;
    static float x_rev[2][2] = {
        { 0.0f, -0.5f },
        { 0.0f, 0.5f }
    };
    static int score_charatype[2][9][17] = {
        {
            { 42, 0, 42, 42, 42, 42, 42, 42, 42, 0, 42, 42, 42, 42, 50 },
            { 55, 0, 45, 50, 50, 50, 50, 50, 55, 0, 45, 50, 50, 50, 50 },
            { 70, 25, 45, 50, 70, 50, 50, 50, 70, 25, 45, 50, 70, 50, 50 },
            { 45, 50, 45, 65, 80, 50, 50, 50, 45, 50, 45, 65, 80, 50, 50 },
            { 45, 45, 50, 55, 70, 65, 50, 50, 45, 45, 50, 55, 70, 65, 50 },
            { 45, 45, 50, 55, 70, 65, 50, 50, 45, 45, 50, 55, 70, 65, 50 },
            { 45, 45, 50, 55, 70, 65, 50, 50, 45, 45, 50, 55, 70, 65, 50 },
            { 45, 45, 50, 55, 70, 65, 50, 50, 45, 45, 50, 55, 70, 65, 50 },
            { 45, 45, 50, 55, 70, 65, 50, 50, 45, 45, 50, 55, 70, 65, 50 }
        },
        {
            { 43, 0, 50, 50, 50, 40, 50, 50, 43, 0, 50, 50, 50, 40, 50 },
            { 60, 0, 70, 62, 58, 52, 60, 60, 60, 0, 70, 62, 58, 52, 50 },
            { 65, 5, 60, 57, 75, 40, 60, 60, 65, 5, 60, 57, 75, 40, 50 },
            { 57, 32, 45, 58, 85, 29, 50, 50, 57, 32, 45, 58, 85, 29, 50 },
            { 60, 60, 65, 60, 85, 59, 64, 64, 60, 60, 65, 60, 85, 59, 50 },
            { 60, 60, 65, 60, 85, 59, 64, 64, 60, 60, 65, 60, 85, 59, 50 },
            { 60, 60, 65, 60, 85, 59, 64, 64, 60, 60, 65, 60, 85, 59, 50 },
            { 60, 60, 65, 60, 85, 59, 64, 64, 60, 60, 65, 60, 85, 59, 50 },
            { 60, 60, 65, 60, 85, 59, 64, 64, 60, 60, 65, 60, 85, 59, 50 }
        }
    };
    static int score_court[5] = { 100, 30, 0, 60, 30 };
    static int second_bonus[9][17] = {
        { 0 },
        { 0 },
        { 3, 3, 7, 3, 0, 3, 5, 5, 3, 3, 7, 3, 0, 3 },
        { 10, 5, 10, 0, 0, 5, 0, 0, 10, 5, 10, 0, 0, 5 },
        { 3, 3, 5, 0, 0, 3, 3, 3, 3, 3, 5, 0, 0, 3 },
        { 3, 3, 5, 0, 0, 3, 3, 3, 3, 3, 5, 0, 0, 3 },
        { 3, 3, 5, 0, 0, 3, 3, 3, 3, 3, 5, 0, 0, 3 },
        { 3, 3, 5, 0, 0, 3, 3, 3, 3, 3, 5, 0, 0, 3 },
        { 3, 3, 5, 0, 0, 3, 3, 3, 3, 3, 5, 0, 0, 3 }
    };
    static int doubles_bonus[9][17] = { { 0 } };

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 0);
        if (ai->plyr->score->second_service) {
            s += second_bonus[ai->level][ai->plyr->chara_no];
        }
        if (ai->plyr->score->plyr_num >= 3) {
            s += doubles_bonus[ai->level][ai->plyr->chara_no];
        }
        s += ai_ScoreSvPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvOppPlyrStandPos(ai) * 0.1f;
        s += ai_ScoreSvPlyrShotSafety(ai) * 0.1f;
        s += ai_ScoreSvPlyrConcentration(ai) * 0.1f;
        s += score_charatype[ai->plyr->position & 1][ai->level][ai->plyr->chara_no] * 0.2f;
        s += score_court[ai->plyr->cort->surface] * 0.1f;
        s += RANDOM_TO(30);
        s = MIN(100.0f, MAX(0.0f, s));

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level];
            ai->spin = 1;
            d = RANDOM_TO(120) / 100.0f;
            ai->tgt_z = 6.4f - d;
            wariai = (ai->p.z + ai->tgt_z) / (ai->p.z - ai->opp_p.z);
            d = ABS(ai->opp_p.x - ai->p.x) * wariai;
            d += x_rev[ai->plyr->position & 1][ai->plyr->save.lefty] * HAND_SIGN(ai->plyr);
            if (ai->plyr->position & 1) {
                ai->tgt_x = ai->p.x + d;
                if (ai->tgt_x < 0.2f || ai->tgt_x > 4.115f) {
                    ai->tgt_x = 0.5f;
                }
            } else {
                ai->tgt_x = ai->p.x - d;
                if (ai->tgt_x > -0.2f || ai->tgt_x < -4.115f) {
                    ai->tgt_x = -0.5f;
                }
            }
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_AlgSvSafety

A soft topspin serve into the middle of the service box. Only as a second serve below level 3, and more likely on
surface 1, the slowest
================
*/
int ai_AlgSvSafety(AI *ai)
{
    float s = 0.0f;
    float d = 0.0f;

    if (ai->alg_no < 0) {
        ai_SetCheckParam(ai, 1, 0);
        if (ai->plyr->score->second_service && ai->level < 3) {
            s += ai_ScoreSvPlyrConcentration(ai) * 0.4f;
            if (ai->plyr->cort->surface == 1) {
                s += 25.0f;
            }
            s += RANDOM_TO(35);
        }

        return s;
    } else {
        if (ai->time == 60) {
            ai->tossup_sw = 1;
            ai->power = ai_pow_level[ai->level] - 0.2f;
            ai->spin = 2;
            d = RANDOM_TO(100) / 100.0f - 0.5f;
            ai->tgt_x = 4.115f / 2.0f + d;
            if (!(ai->plyr->position & 1)) {
                ai->tgt_x *= -1.0f;
            }
            d = RANDOM_TO(100) / 100.0f - 0.5f;
            ai->tgt_z = 6.4f / 2.0f + d;
        } else if (ai->plyr->stat == 4) {
            ai->chk_rec_type = -1;
            ai->alg_no = -1;
        }

        return 0;
    }
}

/*
================
ai_ScoreSvPlyrStandPos

0 to 100: how well the course suits the place of the server. To the outside it is better from further out, to the middle
line from the middle; by chance for a serve at the returner
================
*/
static int ai_ScoreSvPlyrStandPos(AI *ai)
{
    float s;
    float d;

    d = ABS(ai->p.x) / 4.115f;
    if (!(ai->plyr->position & 1)) {
        if (ai->chk_course == 0) {
            s = RANDOM_TO(100);
        } else if (ai->chk_course == 2) {
            s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
        } else if (ai->chk_course == 1) {
            d = 1.0f - d;
            s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
        }
    } else if (ai->plyr->position & 1) {
        if (ai->chk_course == 0) {
            s = RANDOM_TO(100);
        } else if (ai->chk_course == 2) {
            d = 1.0f - d;
            s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
        } else if (ai->chk_course == 1) {
            s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
        }
    }

    return s;
}

/*
================
ai_ScoreSvOppPlyrStandPos

0 to 100: how far the returner is from where the serve will pass at the baseline. 5 m or more give 100; by chance for a
serve at the returner
================
*/
static int ai_ScoreSvOppPlyrStandPos(AI *ai)
{
    float s;
    float d;
    float ball_x;
    float base_x;
    float wariai;
    static int serve_type[2][3] = {
        { 0, 0, -1 },
        { 0, 1, 0 }
    };

    if (ai->chk_course == 0) {
        s = RANDOM_TO(100);
    } else {
        // on from the service line to the returner's baseline ("wariai": ratio)
        wariai = (11.885f + 11.885f) / (11.885f + 6.4f);
        ball_x = serve_type[ai->plyr->position & 1][ai->chk_course] * 4.115f;
        base_x = (ball_x - ai->p.x) * wariai + ai->p.x;
        d = ABS(ai->opp_p.x - base_x) / 5.0f;
        s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    }
    return s;
}

/*
================
ai_ScoreSvServeMode

0 to 100: which spin suits a first and a second serve, with more for the favourite serves of three characters. Not
called by anything
================
*/
static int ai_ScoreSvServeMode(AI *ai)
{
    int s = 0;
    static int ai_servemode_score[2][3] = {
        { 80, 50, 30 },
        { 20, 50, 80 }
    };

    s = ai_servemode_score[ai->plyr->score->second_service][ai->chk_spin];
    if (!ai->plyr->score->second_service) {
        if (ai->plyr->chara_no == 4) {
            if (ai->plyr->position & 1) {
                if (ai->chk_spin == 1) {
                    s += 20;
                }
            }
        }
    } else {
        if (ai->plyr->chara_no == 2) {
            if (ai->chk_spin == 2) {
                s += 20;
            }
        }
        if (ai->chk_spin == 1) {
            if (ai->plyr->chara_no == 4) {
                if (ai->plyr->position & 1) {
                    s += 15;
                } else {
                    s += 10;
                }
            } else if (ai->plyr->chara_no == 3) {
                s += 10;
            }
        }
    }
    return s;
}

/*
================
ai_ScoreSvPlyrSkill

0 to 100: how good the player is at this serve; for each spin, speed, spin and accuracy count differently. Not called by
anything
================
*/
static int ai_ScoreSvPlyrSkill(AI *ai)
{
    int s = 0;
    int side;
    int mode;
    int course;
    int spin;
    static int ai_skill_score[3][3] = {
        { 80, 0, 20 },
        { 30, 40, 30 },
        { 20, 20, 60 }
    };
    PLYR_SHOT_PARAM *param;

    side = ai->plyr->position & 1;
    mode = ai->plyr->score->second_service;
    course = ai_SvGetCourse(ai);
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
ai_ScoreSvPlyrShotSafety

Scores the player's record with this serve: the percentage that went in. Ten made-up serves are counted in, so that it
starts at 60 for flat, 80 for slice and 100 for topspin
================
*/
static int ai_ScoreSvPlyrShotSafety(AI *ai)
{
    int side;
    int mode;
    int course;
    int spin;
    float s;
    float default_point;
    PLYR_SHOT_PARAM *param;

    side = ai->plyr->position & 1;
    mode = ai->plyr->score->second_service;
    course = ai_SvGetCourse(ai);
    spin = ai->chk_spin;
    param = &ai->plyr->save.skill.serve[side][mode][course][spin];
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
ai_ScoreSvPlyrConcentration

0 to 100: the concentration, turned round for topspin, which is for a player who has lost it
================
*/
static int ai_ScoreSvPlyrConcentration(AI *ai)
{
    float s = 0.0f;

    s = MIN(1.0f, MAX(0.0f, ai->plyr->concentration)) * 100.0f;
    if (ai->chk_spin == 2) {
        s = 100.0f - s;
    }
    return s;
}

/*
================
ai_SvGetCourse

Returns the course of the algorithm that is asked for its score: 1 for the right edge, 2 for the left

guess: 3 and 6, the topspin serves, were forgotten; they get 0
================
*/
static int ai_SvGetCourse(AI *ai)
{
    int course = 0;

    if (ai->alg_chk_no == 1 || ai->alg_chk_no == 2) {
        course = 2;
    } else if (ai->alg_chk_no == 4 || ai->alg_chk_no == 5) {
        course = 1;
    }
    return course;
}
