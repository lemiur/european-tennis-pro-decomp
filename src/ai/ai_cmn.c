// ai_cmn.c -- helpers shared by the computer players
//
// All places in AI are turned so that the player's own end is at positive z and the right-hand side at positive x. Only
// tgt_z, the depth of the shot's target, is counted from the net into the opponent's half.
//
// Lengths in metres: 4.115 is half the width of a singles court and 1.37 the alley beside it for doubles. From the net
// it is 6.4 to the service line and 11.885 to the baseline. In the middle the net is 0.91 high.
//
// chk_course: 0 middle, 1 right, 2 left. chk_spin and spin: 0 flat, 1 slice, 2 topspin. power * 20 is how many frames
// the shot is charged for.

#include "common.h"

/*
================
ai_SetHitTime

Sets hit_p to where the ball passes the player, and returns when: an index into antcp_ball. When the ball doesn't come
that far, it is the second bounce
================
*/
int ai_SetHitTime(AI *ai)
{
    int cnt;
    float z;

    ai->hit_p.x = 0.0f;
    ai->hit_p.y = 0.0f;
    ai->hit_p.z = 0.0f;

    for (cnt = 0; cnt <= ai->plyr->ball->drop2_time; cnt++) {
        z = ai->plyr->antcp_ball[cnt].p.z * ai->end_sgn;
        if (z > ai->p.z) {
            ai->hit_p.x = ai->plyr->antcp_ball[cnt].p.x * ai->end_sgn;
            ai->hit_p.y = ai->plyr->antcp_ball[cnt].p.y;
            ai->hit_p.z = z;
            return cnt;
        }
    }
    cnt = ai->plyr->ball->drop2_time;
    ai->hit_p.x = ai->plyr->antcp_ball[cnt].p.x * ai->end_sgn;
    ai->hit_p.y = ai->plyr->antcp_ball[cnt].p.y;
    ai->hit_p.z = ai->plyr->antcp_ball[cnt].p.z * ai->end_sgn;
    return cnt;
}

/*
================
ai_GetHitDistX

Returns how far to the side of the player the ball will pass, or 10 when it doesn't come that far
================
*/
float ai_GetHitDistX(AI *ai)
{
    int cnt;
    float z;

    for (cnt = 0; cnt <= ai->plyr->ball->drop2_time; cnt++) {
        z = ai->plyr->antcp_ball[cnt].p.z * ai->end_sgn;
        if (z > ai->p.z) {
            return fabsf(ai->plyr->antcp_ball[cnt].p.x - ai->plyr->p.x);
        }
    }
    return 10.0f;
}

/*
================
ai_SetCheckParam

Notes the kind of shot that the ai_Score functions are to judge
================
*/
void ai_SetCheckParam(AI *ai, int spin, int course)
{
    ai->chk_spin = spin;
    ai->chk_course = course;
}

/*
================
ai_ScoreOppPlyrStandPos

Scores how far the opponent is from the place that chk_course aims at: 100 for 6 m and more. In doubles it is the
opponent who is nearer to it. The score is 0 when the opponent stands further out than that
================
*/
int ai_ScoreOppPlyrStandPos(AI *ai)
{
    float s = 0.0f;
    float d;
    float base_x;
    float x;
    MagVec *opp_p;

    opp_p = &ai->opp_p;
    base_x = (ai->chk_course == 0 ? 0 : ai->chk_course == 2 ? -1 : 1) * (4.115f - 1.5f);
    if (ai->plyr->opp_plyr->pair) {
        if (fabsf(ai->opp_p.x - base_x) > fabsf(ai->opp2_p.x - base_x)) {
            opp_p = &ai->opp2_p;
        }
    }
    if (ai->chk_course == 0 || ABS(base_x) >= ABS(opp_p->x)) {
        // guess: where the player sees the opponent at the depth of the service line
        x = opp_p->x - ai->p.x * (opp_p->z + 6.4f) / 6.4f * 0.4f;
        d = ABS(x - base_x) / 6.0f;
        s = MIN(1.0f, MAX(0.0f, d)) * 100.0f;
    }
    return s;
}

/*
================
ai_ScorePlyrShotSafety

Scores the player's record with this serve: the percentage that went in. Ten made-up serves are counted in, so that it
starts at 60 for flat, 80 for slice and 100 for topspin. Not called by anything; ai_sv.c has its own
================
*/
int ai_ScorePlyrShotSafety(AI *ai)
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
    course = ai_GetCourse(ai);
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
ai_ScorePlyrConcentration

Scores the player's concentration for this kind of spin. Flat shots need it; the others get 60 to 80 points, more
when it is low
================
*/
int ai_ScorePlyrConcentration(AI *ai)
{
    float s = 0.0f;

    if (ai->chk_spin == 0) {
        s = ai->plyr->concentration * 100.0f;
    } else {
        s = 80.0f - ai->plyr->concentration * 20.0f;
    }
    return MIN(100.0f, MAX(0.0f, s));
}

/*
================
ai_GetCourse

Returns what a shot at chk_course is for the player's racket hand, as in the index of PLYR_SKILL_PARAM: 0 straight,
1 cross, 2 reverse cross
================
*/
int ai_GetCourse(AI *ai)
{
    PLYR *plyr;
    MagVec v;
    MagVec tgt;
    float ang;
    int course;

    plyr = ai->plyr;

    tgt.x = (ai->chk_course == 0 ? 0 : ai->chk_course == 2 ? -1 : 1) * 4.115f;
    tgt.z = -11.885f;
    tgt.y = 0.0f;
    RwV3dSub(&v, &tgt, &ai->p);
    ang = RAD2DEG(atan2f(-v.x, -v.z)) * plyr->fore_sgn * HAND_SIGN(plyr);
    course = fabsf(ang) <= 20.0f ? 0 : ang < 0.0f ? 1 : 2;

    return course;
}

/*
================
ai_ScoreGetTopTwo

Meant to return the average of the best two of three scores, 0 to 100

BUG: the limits are the wrong way round, so the result is always 0. The compiler works that out and leaves only the 0; the
release of December 2001 still has the whole expression
================
*/
int ai_ScoreGetTopTwo(int s1, int s2, int s3)
{
    if (s3 > s1 || s3 > s2) {
        if (s1 < s2) {
            s1 = s3;
        } else {
            s2 = s3;
        }
    }
    return MIN(0, MAX(100, (s1 + s2) / 2));
}

/*
================
ai_IsOppStayBack

Returns 1 when the opponent will be behind z = -8.4, near the baseline. In doubles it is the one on the side of
chk_course; for the middle it takes both
================
*/
int ai_IsOppStayBack(AI *ai)
{
    static float cmp_z = -8.4f;
    float z;
    float x1;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float x2;    // unused as well
    float left_z;
    float right_z;

    if (ai->plyr->score->plyr_num == 2) {
        z = ai->opp_p.z + ai->plyr->opp_plyr->v.z * 15.0f * ai->end_sgn;
        if (z < cmp_z) {
            return 1;
        } else {
            return 0;
        }
    } else {
        if (ai->opp_p.z < cmp_z && ai->opp2_p.z < cmp_z) {
            return 1;
        }
        if (ai->chk_course == 0) {
            if (ai->opp_p.z < cmp_z || ai->opp2_p.z < cmp_z) {
                return 0;
            }
        }
        if (ai->opp_p.x < ai->opp2_p.x) {
            left_z = ai->opp_p.z + ai->plyr->opp_plyr->v.z * ai->end_sgn;
            right_z = ai->opp2_p.z + ai->plyr->opp_plyr->pair->v.z * ai->end_sgn;
        } else {
            left_z = ai->opp2_p.z + ai->plyr->opp_plyr->pair->v.z * ai->end_sgn;
            right_z = ai->opp_p.z + ai->plyr->opp_plyr->v.z * ai->end_sgn;
        }
        if (ai->chk_course == 2) {
            if (left_z < cmp_z) {
                return 1;
            }
        } else {
            if (right_z < cmp_z) {
                return 1;
            }
        }
        return 0;
    }
}

/*
================
ai_ScoreOppWeakSide

Scores 100 when chk_course is the opponent's weak side. A shot down the middle in doubles gets it when both opponents
have their weak side there, and 50 when one has

BUG: weak_side_sgn is the opponent's own left or right, which is always the other way round from here. Multiplying it by
end_sgn is only right for a player at end 0; at the other end, the strong side gets the points
================
*/
int ai_ScoreOppWeakSide(AI *ai)
{
    int sgn;
    int left_sgn;
    int right_sgn;
    PLYR *left;
    PLYR *right;

    if (ai->plyr->score->plyr_num == 2) {
        if (ai->chk_course == 0) {
            return 0;
        }
        sgn = ai->plyr->opp_plyr->save.weak_side_sgn * ai->end_sgn;
        if (ai->chk_course == 2) {
            if (sgn > 0) {
                return 100;
            }
        } else {
            if (sgn < 0) {
                return 100;
            }
        }
    } else {
        if (ai->opp_p.x < ai->opp2_p.x) {
            left = ai->plyr->opp_plyr;
            right = ai->plyr->opp_plyr->pair;
        } else {
            left = ai->plyr->opp_plyr->pair;
            right = ai->plyr->opp_plyr;
        }
        left_sgn = left->save.weak_side_sgn * ai->end_sgn;
        right_sgn = right->save.weak_side_sgn * ai->end_sgn;
        if (ai->chk_course == 2) {
            if (left_sgn > 0) {
                return 100;
            }
        } else if (ai->chk_course == 1) {
            if (right_sgn < 0) {
                return 100;
            }
        } else {
            if (left_sgn > 0 && right_sgn < 0) {
                return 100;
            } else if (left_sgn > 0 || right_sgn < 0) {
                return 50;
            }
        }
    }
    return 0;
}

/*
================
ai_GetServer

Returns whoever is serving: the computer's own player, the opponent, the partner, or the opponent's partner
================
*/
PLYR *ai_GetServer(AI *ai)
{
    if (ai->plyr->is_server) {
        return ai->plyr;
    } else if (ai->plyr->opp_plyr->is_server) {
        return ai->plyr->opp_plyr;
    } else if (ai->plyr->pair->is_server) {
        return ai->plyr->pair;
    } else {
        return ai->plyr->opp_plyr->pair;
    }
}

/*
================
ai_GetPositionX

Returns where to stand, z metres from the net, to be in the middle of what the opponent can hit: on the line that halves
the angle between the ball and the two ends of the service line. In front of the service line only half as far out
================
*/
float ai_GetPositionX(AI *ai, float z)
{
    MagVec *bp;
    MagVec p0;
    MagVec p1;
    MagVec p2;
    MagVec p3;
    MagVec np1;
    MagVec np2;
    float x;

    z = fabsf(z);
    p2.x = ai->plyr->cort->width / 2.0f;
    p1.x = -p2.x;
    p1.z = p2.z = 6.4f;
    if (!ai->plyr->is_turn) {
        bp = &ai->plyr->ball->drop_p;
    } else {
        bp = &ai->plyr->antcp_ball[0].p;
    }
    p0.x = bp->x * ai->end_sgn;
    p0.z = bp->z * ai->end_sgn;
    p0.y = p1.y = p2.y = 0.0f;
    RwV3dSub(&p1, &p1, &p0);
    RwV3dSub(&p2, &p2, &p0);
    Magvec_NormalVector(&np1, &p1);
    Magvec_NormalVector(&np2, &p2);
    Magvec_RotateY(&p3, &p1, RAD2DEG(acosf(RwV3dDotProduct(&np1, &np2))) * 0.5f);
    x = p0.x + (fabsf(p0.z) + z) * p3.x / p3.z;
    if (z < 6.4f) {
        x *= 0.5f;
    }

    return x;
}

/*
================
ai_GetOpenSpaceSgn

Returns the side where the opponents have left room: 1 right, -1 left, 0 neither. Not called by anything
================
*/
int ai_GetOpenSpaceSgn(AI *ai)
{
    float cross_d;
    float straight_d;
    int sgn1;
    int sgn2;

    if (ai->plyr->score->plyr_num < 3) {
        if (fabsf(ai->plyr->p.z) > 6.4f) {
            cross_d = 1.0f;
            straight_d = -2.0f;
        } else {
            cross_d = 0.0f;
            straight_d = -2.0f;
        }
        // guess: a SIGN is missing, as the next test has one
        if (ai->opp_p.x * ai->plyr->ball->p.x * ai->end_sgn > cross_d) {
            return -SIGN(ai->p.x);
        } else if (ai->opp_p.x * SIGN(ai->plyr->ball->p.x * ai->end_sgn) < straight_d) {
            return SIGN(ai->p.x);
        }
    } else {
        sgn1 = sgn2 = 0;
        if (fabsf(ai->plyr->opp_plyr->p.x) > 1.0f) {
            sgn1 = ai->end_sgn * SIGN(ai->plyr->opp_plyr->p.x);
        }
        if (fabsf(ai->plyr->opp_plyr->pair->p.x) > 1.0f) {
            sgn2 = ai->end_sgn * SIGN(ai->plyr->opp_plyr->pair->p.x);
        }
        if (sgn1 * sgn2 >= 0) {
            return -SIGN(sgn1 + sgn2);
        }
    }
    return 0;
}

/*
================
ai_GetDblsOppSafetySideSgn

Returns the side that is safer to play to in doubles, 1 right or -1 left: the one without opponents; else across the
court if the opponent there is away from the net; else where the opponent is further back
================
*/
int ai_GetDblsOppSafetySideSgn(AI *ai)
{
    PLYR *opp;
    PLYR *opp2;
    float cmp_z;
    int sgn;

    if (ai->plyr->opp_plyr->p.x * ai->plyr->p.x < 0.0f) {
        opp = ai->plyr->opp_plyr;
    } else {
        opp = ai->plyr->opp_plyr->pair;
    }
    opp2 = opp->pair;
    cmp_z = 7.4f;
    sgn = SIGN(ai->p.x);
    if (sgn == 0) {
        sgn = 1;
    }
    if (opp->p.x * opp2->p.x > 0.0f) {
        return -SIGN(ai->opp_p.x);
    } else if (fabsf(opp->p.z) > cmp_z) {
        return -sgn;
    } else if (fabsf(opp2->p.z) > fabsf(opp->p.z)) {
        return sgn;
    } else {
        return -sgn;
    }
}

/*
================
ai_ChoiceRecType

Picks chk_rec_type, the list of the opponent's recorded shots that the ai_Score...CheckRecord functions look at: returns
for a serve, and for a run to the ball the shots of the kind that it was hit with
================
*/
void ai_ChoiceRecType(AI *ai)
{
    if (ai->alg_type == 0) {
        ai->chk_rec_type = 1;
    } else if (ai->alg_type == 3) {
        if (ai->plyr->ball->shot_type == 3) {
            ai->chk_rec_type = 0;
        } else if (ai->plyr->ball->shot_type == 2) {
            ai->chk_rec_type = 2;
        } else if (ai->plyr->ball->shot_type == 1) {
            ai->chk_rec_type = 4;
        } else {
            ai->chk_rec_type = 3;
        }
    }
}

/*
================
ai_AddPrevAlg

Notes the algorithm that ends in prev_alg_type and prev_alg_no, which hold the last three
================
*/
void ai_AddPrevAlg(AI *ai)
{
    int i;

    for (i = 2; i > 0; i--) {
        ai->prev_alg_type[i] = ai->prev_alg_type[i - 1];
        ai->prev_alg_no[i] = ai->prev_alg_no[i - 1];
    }
    ai->prev_alg_type[0] = ai->alg_type;
    ai->prev_alg_no[0] = ai->alg_no;
}

/*
================
ai_SelectSpinType

Chooses the spin for a stroke by the height of the ball: flat above the net, slice or topspin below. For a hard shot
(power 1.2) at a high ball the power goes up to 3. Returns, late balls and low balls near the net have their own rules
================
*/
void ai_SelectSpinType(AI *ai)
{
    // the characters who play a slice with the backhand
    static char tbl[15][2] = {
        { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 1 }, { 0, 1 }, { 0, 1 }, { 0, 0 },
        { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 1 }, { 0, 0 }
    };
    int sd;

    sd = ai->plyr->fore_sgn > 0 ? 0 : 1;
    if (ai->hit_p.y > 0.91f && ai->level >= 2) {
        ai->spin = 0;
        if (ai->level == 2) {
            ai->spin = RANDOM_TO(100) % 3;
        }
        if (ai->hit_p.y > 1.21f && ai->power == 1.2f && ai->level >= 4) {
            ai->power = 3.0f;
        }
    } else if (tbl[ai->plyr->chara_no][sd] && ai->hit_p.y > 0.91f * 0.6f) {
        ai->spin = 1;
    } else {
        ai->spin = 2;
    }
    if (ai->alg_type == 4 || ai->alg_type == 5) {
        if (ai->power == 1.2f) {
            ai->spin = 0;
            if (ai->hit_p.y < 0.91f * 0.6f) {
                ai->spin = 2;
            } else {
                if (ai->hit_p.y > 1.21f) {
                    ai->power = 3.0f;
                }
            }
        }
    } else if (ai->hit_time < 20) {
        ai->spin = 1;
        ai->power = 0.4f;
    }
    // a stroke or a volley, but not ai_AlgBsPowerSpin or ai_AlgNtPowerSpin
    if ((ai->alg_type == 6 && ai->alg_no != 9) || (ai->alg_type == 8 && ai->alg_no != 4)) {
        if (fabsf(ai->hit_p.z) < 6.4f && ai->hit_p.y <= 0.91f) {
            ai->spin = 2;
            ai->power = 0.8f;
            if (ai->hit_p.z < 3.2f) {
                ai->power = 0.4f;
            }
        }
    }
}

/*
================
ai_SelectSpinTypeNet

Chooses the spin for a volley: flat for a high ball, with full power for a hard shot, else a soft slice. The better the
level, the lower a ball counts as high
================
*/
void ai_SelectSpinTypeNet(AI *ai)
{
    if (ai->hit_p.y > 0.91f + 0.5f - ai->level / 8.0f * 0.2f && ai->level >= 2) {
        ai->spin = 0;
        if (ai->hit_p.y > 0.91f + 0.5f && ai->power == 1.2f && ai->level >= 4) {
            ai->power = 3.0f;
        }
    } else {
        ai->spin = 1;
        ai->power = 0.8f;
    }
}

/*
================
ai_SetDblsOpenSpaceTarget

Aims at the empty side, between the two opponents or past one of them, wherever there seems to be room
================
*/
void ai_SetDblsOpenSpaceTarget(AI *ai)
{
    float side = 4.115f + 1.37f;

    if (ai->opp_p.x * ai->opp2_p.x > 0.0f) {
        ai->tgt_x = (side - 1.0f) * SIGN(-ai->opp_p.x);
        ai->tgt_z = 11.885f - 1.0f;
    } else if (fabsf(ai->opp_p.x - ai->opp2_p.x) > 6.0f) {
        ai->tgt_x = (ai->opp_p.x + ai->opp2_p.x) / 2.0f;
        ai->tgt_z = fabsf((ai->opp_p.z + ai->opp2_p.z) / 2.0f);
    } else if (ai->p.x * ai->opp_p.x > 0.0f && fabsf(ai->opp_p.x) < 2.5f) {
        ai->tgt_x = (side - 1.0f) * SIGN(ai->opp_p.x);
        ai->tgt_z = fabsf(ai->opp_p.z);
    } else if (ai->p.x * ai->opp2_p.x > 0.0f && fabsf(ai->opp2_p.x) < 2.5f) {
        ai->tgt_x = (side - 1.0f) * SIGN(ai->opp2_p.x);
        ai->tgt_z = fabsf(ai->opp2_p.z);
    } else if (ai->p.x * ai->opp_p.x < 0.0f && fabsf(ai->opp_p.x) < 2.5f) {
        ai->tgt_x = (side - 1.0f) * SIGN(ai->opp_p.x);
        ai->tgt_z = fabsf(ai->opp_p.z);
    } else if (ai->p.x * ai->opp2_p.x < 0.0f && fabsf(ai->opp2_p.x) < 2.5f) {
        ai->tgt_x = (side - 1.0f) * SIGN(ai->opp2_p.x);
        ai->tgt_z = fabsf(ai->opp2_p.z);
    } else {
        if (fabsf(ai->opp_p.x) < fabsf(ai->opp2_p.x)) {
            if (side - fabsf(ai->opp_p.x) > fabsf(ai->opp_p.x - ai->opp2_p.x)) {
                ai->tgt_x = (side - 1.0f) * SIGN(ai->opp_p.x);
                ai->tgt_z = fabsf(ai->opp_p.z);
            } else {
                ai->tgt_x = (ai->opp_p.x + ai->opp2_p.x) / 2.0f;
                ai->tgt_z = fabsf((ai->opp_p.z + ai->opp2_p.z) / 2.0f);
            }
        } else {
            if (side - fabsf(ai->opp2_p.x) > fabsf(ai->opp_p.x - ai->opp2_p.x)) {
                ai->tgt_x = (side - 1.0f) * SIGN(ai->opp2_p.x);
                ai->tgt_z = fabsf(ai->opp2_p.z);
            } else {
                ai->tgt_x = (ai->opp_p.x + ai->opp2_p.x) / 2.0f;
                ai->tgt_z = fabsf((ai->opp_p.z + ai->opp2_p.z) / 2.0f);
            }
        }
    }
    if (ai->spin != 2) {
        ai->tgt_z = MAX(ai->p.z, ai->tgt_z);
    }
    ai->tgt_z = MIN(ai->tgt_z, 11.885f - 1.0f);
}

/*
================
ai_ChkPowerSpin

Returns 0 when the ball would be hit while it is still coming up from the bounce, 1 when a power spin is possible
================
*/
int ai_ChkPowerSpin(AI *ai)
{
    float t;
    float t2;
    float y;
    float rx;
    float f;
    float spd;

    spd = Magvec_GetSizeVectorXZ(&ai->plyr->antcp_ball[ai->hit_time].v);

    t = ai->plyr->antcp_ball[ai->hit_time].time - ai->plyr->antcp_ball[ai->hit_time].drop_time;
    f = ai->plyr->save.skill.rising_shot;
    if (ai->plyr->ball->shot_type == 3) {
        t2 = 30.0f - f * 5.0f;
        y = ai->plyr->save.height * (1.2f - f * 0.3f);
        f = ai->plyr->antcp_ball[ai->hit_time].v.y - 0.01f;
    } else {
        t2 = 20.0f - f * 5.0f;
        y = ai->plyr->save.height * (1.0f - f * 0.3f);
        f = ai->plyr->antcp_ball[ai->hit_time].v.y - 0.02f;
    }
    rx = RAD2DEG(atan2f(MAX(0.0f, f), MAX(0.0001f, spd)));
    if (ai->plyr->antcp_ball[ai->hit_time].p.y < y && t >= 0.0f && t < t2 && rx > 5.0f) {
        return 0;
    }

    return 1;
}

/*
================
ai_ChkSmash

Once it is known when the ball will be hit: aims away from the opponents if it will be high enough for a smash, and
takes the power out of a flat volley from the back of the court. Only for strokes and net play
================
*/
void ai_ChkSmash(AI *ai)
{
    int sgn = 0;
    float dc;
    float d1p;
    float d2p;

    if (ai->alg_type == 8 || ai->alg_type == 6) {
        if (ai->plyr->hit_time < ai->plyr->ball->drop_time) {
            if (ai->plyr->antcp_ball[ai->plyr->hit_time].p.y >= 2.7f) {
                ai->tgt_z = 11.885f - 1.5f;
                sgn = SIGN(-ai->opp_p.x);
                ai->tgt_x = sgn * (4.115f - 1.0f);
                ai->chk_smash = 1;
            } else if (fabsf(ai->p.z) >= 7.4f && !ai->drop_sw && !ai->lob_sw
                    && ai->plyr->antcp_ball[ai->plyr->hit_time].bound_cnt == 0 && ai->spin == 0) {
                ai->power = 0.4f;
                ai->chk_smash = 1;
            }
        }
    } else if (ai->alg_type == 9 || ai->alg_type == 7) {
        if (ai->plyr->hit_time < ai->plyr->ball->drop_time) {
            if (ai->plyr->antcp_ball[ai->plyr->hit_time].p.y >= 2.7f) {
                ai->tgt_z = 11.885f - 1.5f;
                if (ai->opp_p.x * ai->opp2_p.x > 0.0f) {
                    sgn = SIGN(-ai->opp_p.x);
                } else {
                    dc = fabsf(ai->opp_p.x - ai->opp2_p.x);
                    d1p = 4.115f + 1.37f - fabsf(ai->opp_p.x);
                    d2p = 4.115f + 1.37f - fabsf(ai->opp2_p.x);
                    if (dc > d1p && dc > d2p) {
                        sgn = 0;
                    } else if (d1p >= d2p) {
                        sgn = SIGN(ai->opp_p.x);
                    } else {
                        sgn = SIGN(ai->opp2_p.x);
                    }
                }
                if (sgn) {
                    ai->tgt_x = sgn * (4.115f + 1.37f - 1.0f);
                } else {
                    ai->tgt_x = (ai->opp_p.x + ai->opp2_p.x) / 2.0f;
                }
                ai->chk_smash = 1;
            } else if (fabsf(ai->p.z) >= 7.4f && !ai->drop_sw && !ai->lob_sw
                    && ai->plyr->antcp_ball[ai->plyr->hit_time].bound_cnt == 0 && ai->spin == 0) {
                ai->power = 0.4f;
                ai->chk_smash = 1;
            }
        }
    }
}

/*
================
ai_SetHardHitTgtX

Aims a hard shot at the side away from the opponent. The lower the level, the more room is left to the line
================
*/
void ai_SetHardHitTgtX(AI *ai)
{
    float x;

    x = ai->opp_p.x - ai->p.x * (ai->opp_p.z + 6.4f) / 6.4f * 0.4f;
    ai->tgt_x = (ai->plyr->cort->half_width - 0.25f - (1.0f - ai->level / 8.0f)) * -SIGN(x);
}

/*
================
ai_SetHardHitTgtZ

Aims a hard shot as deep as the opponent stands, but not deeper than the level and not shorter than the spin allows
================
*/
void ai_SetHardHitTgtZ(AI *ai)
{
    float opp_z;
    float opp_v;
    float min_z;
    PLYR *opp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    opp_z = -ai->opp_p.z;
    opp_v = ai->plyr->opp_plyr->v.z * ai->end_sgn;
    if (opp_z < 11.885f && opp_v < 0.0f) {
        // BUG: the opponent is moving back here, so in half a second opp_z will be greater, not less
        opp_z -= fabsf(opp_v) * 50.0f * 0.5f;
    }
    if (ai->spin == 0) {
        min_z = 11.885f - 1.0f;
    } else if (ai->spin == 2) {
        min_z = 6.4f - 3.0f;
    } else {
        min_z = 11.885f - 2.0f;
    }
    ai->tgt_z = MAX(min_z, MIN(opp_z, 11.885f - 2.5f + ai->level / 8.0f * 2.0f));
}

/*
================
ai_NoTimePowerControl

Below level 8, limits the power to what can be charged in the time that is left until the hit
================
*/
void ai_NoTimePowerControl(AI *ai)
{
    if (ai->level < 8) {
        if (ai->plyr->hit_time_valid && ai->plyr->hit_time / 20.0f < ai->power) {
            ai->power = ai->plyr->hit_time / 20.0f;
        }
    }
}

/*
================
ai_ChkDblsOppSmash

Returns 1 when one of the two opponents is about to smash
================
*/
int ai_ChkDblsOppSmash(AI *ai)
{
    if (ai->plyr->opp_plyr->lock && ai->plyr->opp_plyr->shot_type == 2) {
        return 1;
    }
    if (ai->plyr->opp_plyr->pair->lock && ai->plyr->opp_plyr->pair->shot_type == 2) {
        return 1;
    }
    return 0;
}

/*
================
ai_InitMoveToTgt

Starts a run to mv_tgt: notes the direction, by which ai_MoveToTgt sees that the player has passed it
================
*/
void ai_InitMoveToTgt(AI *ai)
{
    RwV3dSub(&ai->mv_dv, &ai->mv_tgt, &ai->p);
}

/*
================
ai_MoveToTgt

Moves the player towards mv_tgt. Closer than cl_x and cl_z counts as there. Returns 0 on arrival
================
*/
int ai_MoveToTgt(AI *ai, float cl_x, float cl_z)
{
    MagVec dv;

    ai->move_x = ai->move_z = 0.0f;
    RwV3dSub(&dv, &ai->mv_tgt, &ai->p);
    if (ai->mv_dv.x * dv.x < 0.0f) {
        dv.x = 0.0f;
    }
    if (ai->mv_dv.z * dv.z < 0.0f) {
        dv.z = 0.0f;
    }
    if (dv.z > cl_z) {
        ai->move_z = 1.0f;
    } else if (dv.z < -cl_z) {
        ai->move_z = -1.0f;
    }
    if (dv.x > cl_x) {
        ai->move_x = 1.0f;
    } else if (dv.x < -cl_x) {
        ai->move_x = -1.0f;
    }
    // BUG: this has no effect, because move_x and move_z are already set
    if (dv.x != 0.0f && fabsf(dv.x) > cl_x * 4.0f && fabsf(dv.z) < cl_z * 2.0f) {
        dv.z = 0.0f;
    } else if (dv.z != 0.0f && fabsf(dv.x) < cl_x * 2.0f && fabsf(dv.z) > cl_z * 4.0f) {
        dv.x = 0.0f;
    }
    if (ai->move_x == 0.0f && ai->move_z == 0.0f) {
        return 0;
    } else {
        return 1;
    }
}
