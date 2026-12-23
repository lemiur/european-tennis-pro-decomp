// game_bne.c -- bones that are turned after an animation has been played: head, hair, shoulders and arms
//
// An animation knows only a few heights and distances of the ball. Here the arm is turned and bent so that the racket
// really meets it. The angle and the bend come from game_AnimSetShotParamSub (game_anm.c).
// Bones: 3 chest, 5 to 7 shoulder, elbow and wrist of the arm with the racket, 8 the racket, 13 to 15 the other arm, 21 the
// head, 22 and 23 the long hair of faces 8 and 14. 11 always turns along with 5. Angles are in degrees.
// phase 32 is the replay, 33 the emotion after a point

#include "common.h"

float ang3 = 0.0f;    // not used: game_MoveHair has its own

/*
================
game_WatchBall

Turns the head towards the ball, or during a rally towards where it was 5 frames ago. The head goes 60 degrees to the side
at most, and slowly back to the front once the ball is behind the player
================
*/
void game_WatchBall(Game *game, PLYR *plyr, RhSkinAnimSkin *animskin)
{
    static MagVec vvv = { 1.0f, 0.0f, 0.0f };
    static int bone_no = 21;
    float ang0;
    float ang;
    float ang_d;
    MagVec v;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RwFrame *frame;
    PANM *panm;
    int j;

    if (game->phase == 33) {
        return;
    }
    if (plyr->stat == 0 || plyr->stat == 1) {
        return;
    }

    panm = &game->panm[plyr->no];
    if (animskin->skinanimdata) {
        frame = RhSkinFrameGetFrame(animskin, bone_no);
        SET_VECTOR(&v, 0.0f, 1.0f, 0.0f);
        RwV3dTransformVectors(&v, &v, 1, RwFrameGetMatrix(frame));
        ang0 = RAD2DEG(atan2f(v.x, -v.z));

        if (game->ball.stat == 4 && game->phase != 32) {
            j = 5;

            j = MAX(0, MIN(game->antcp_time, game->ball.time - j));
            RwV3dSub(&v, &game->antcp_ball[j].p, &plyr->p);
        } else {
            RwV3dSub(&v, &game->ball.p, &plyr->p);
        }
        ang_d = UTL_Adj180(RAD2DEG(atan2f(v.x, -v.z)) - ang0) * 0.7f;
        if (fabsf(ang_d) > 80.0f && fabsf(plyr->p.z) > plyr->ball->p.z * END_SIGN(plyr)) {
            ang_d = SIGN(ang_d) * 80.0f;
        }
        if (fabsf(ang_d) <= 80.0f) {
            if (fabsf(ang_d) > 60.0f) {
                ang_d = SIGN(ang_d) * 60.0f;
            }
            panm->face_ang = panm->face_ang * 0.6f + ang_d * 0.4f;
        } else {
            panm->face_ang *= 0.6f;
            if (fabsf(panm->face_ang) < 3.0f) {
                panm->face_ang = 0.0f;
            }
        }
    }
    if (panm->face_ang != 0.0f) {
        ske = animskin->skin->pCurrentSkeleton;
        frm = (RpSkinFrame *) (ske + 1);
        ang = panm->face_ang * HAND_SIGN(plyr);
        RtQuatRotate(&frm[bone_no].q, &vvv, ang, rwCOMBINEPOSTCONCAT);
        RpSkinUpdateMatrices(animskin->skin);
    }
}

/*
================
game_BoneRotate

Not called. A test: turns one bone of player 0 round and round. Up and down on the developers' pad choose the bone
================
*/
void game_BoneRotate(Game *game, PLYR *plyr, RhSkinAnimSkin *animskin)
{
    static MagVec vvv = { 0.0f, 0.0f, 1.0f };
    static int bone_no = 5;
    static int bone_no2 = 13;    // not used
    float ang;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float ang_d;    // unused as well
    MagVec v;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RwFrame *frame;
    MagMtx mtx;
    MagMtx mtx2;
    int j;    // unused as well

    if (plyr->no) {
        return;
    }
    if (IPT_dbg_pad->btn_e & 0x1000) {
        bone_no = MAX(0, bone_no - 1);
        printf("bone_no = %d\n", bone_no);
    } else if (IPT_dbg_pad->btn_e & 0x4000) {
        bone_no = MIN(35, bone_no + 1);
        printf("bone_no = %d\n", bone_no);
    }
    if (game->timer % 360 == 0) {
        frame = RhSkinFrameGetFrame(animskin, bone_no);
        mtx = *RwFrameGetMatrix(frame);
        RwMatrixInvert(&mtx2, &mtx);
        SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
        Magmtx_TransformRot(&mtx2, &vvv, &v);
    }
    ske = animskin->skin->pCurrentSkeleton;
    frm = (RpSkinFrame *) (ske + 1);
    RtQuatRotate(&frm[bone_no].q, &vvv, game->timer % 360, rwCOMBINEPOSTCONCAT);
    RpSkinUpdateMatrices(animskin->skin);
}

/*
================
game_MoveHair

Moves the long hair of faces 8, 11 and 14: bone 23 and then 22, which hangs on it. It swings to the side like a damped pendulum, driven
by the way the head has moved since the last frame, and hangs down however the head is tilted
================
*/
void game_MoveHair(Game *game, PLYR *plyr, RhSkinAnimSkin *animskin)
{
    static MagVec vv0 = { 1.0f, 0.0f, 0.0f };
    static int bone0 = 21;
    static MagVec vv1 = { 0.0f, 0.0f, 1.0f };
    static int bone1 = 22;
    static MagVec vv2 = { 0.0f, 0.0f, 1.0f };
    static int bone2 = 23;
    static MagVec vv3 = { 1.0f, 0.0f, 0.0f };
    static MagVec vv4 = { 0.0f, 0.0f, 1.0f };    // not used
    static int bone3 = 3;
    static MagVec mv2 = { 4.5039f, -5.3048f, -0.0097f };
    static float ang1 = 0.0f;
    static float ang2 = 0.0f;
    static float ang3 = 0.0f;
    static float ang4 = 0.0f;
    static float bone_len = 0.18896447f;
    float ang0;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float ang;
    float ang_d;
    float cur;
    float acc;
    MagVec v;
    MagVec r;
    MagVec hair_v;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RwFrame *frame;    // unused as well
    RtQuat q;    // unused as well
    RwMatrix mtx;
    RwMatrix mtx2;
    RwMatrix *mp;
    PANM *panm;
    int j;    // unused as well
    int bone_num;    // unused as well
    static const MagVec xAxis = { 1.0f, 0.0f, 0.0f };
    static const MagVec yAxis = { 0.0f, 1.0f, 0.0f };
    static const MagVec zAxis = { 0.0f, 0.0f, 1.0f };

    switch (plyr->save.face) {
    case 8:
    case 11:
    case 14:
        break;
    default:
        return;
    }

    panm = &game->panm[plyr->no];
    if (animskin->skinanimdata) {
        ske = animskin->skin->pCurrentSkeleton;
        frm = (RpSkinFrame *) (ske + 1);

        mp = RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone0));
        panm->hair_pp = panm->hair_p;
        panm->hair_p = mp->pos;
        if (Magvec_GetSizeVector(&panm->hair_pp) <= 0.0001f) {
            SET_VECTOR(&hair_v, 0.0f, 0.0f, 0.0f);
        } else {
            RwV3dSub(&hair_v, &panm->hair_p, &panm->hair_pp);
        }

        mtx2 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone3));
        Magmtx_TransformRot(&mtx2, &v, &yAxis);
        ang4 = -RAD2DEG(atan2f(v.y, Magvec_GetSizeVectorXZ(&v)));    // how far the chest leans

        RwV3dScale(&frm[bone2].t, &mv2, 0.0254f);    // inches to metres

        mtx2 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone0));
        Magmtx_TransformRot(&mtx2, &v, &yAxis);
        ang3 = -RAD2DEG(atan2f(v.y, Magvec_GetSizeVectorXZ(&v)));    // and the head
        ang = RAD2DEG(atan2f(v.x, v.z));
        Magmtx_TransformRot(&mtx2, &v, &xAxis);
        Magvec_RotateY(&v, &v, -ang);

        Magvec_RotateY(&hair_v, &hair_v, -ang);

        v.z = 0.0f;
        Magvec_NormalVector(&v, &v);
        ang = -RAD2DEG(acosf(RwV3dDotProduct(&v, &yAxis)));
        RwV3dCrossProduct(&r, &v, &yAxis);
        if (RwV3dDotProduct(&zAxis, &r) < 0.0f) {
            ang *= -1.0f;
        }
        cur = panm->hair_ang[0];
        acc = panm->hair_ang[1];

        if (fabsf(hair_v.x) > 0.03f) {
            if (fabsf(cur) < 45.0f) {
                acc += RAD2DEG(atan2f(hair_v.x, bone_len)) * (45.0f - fabsf(cur)) / 45.0f;
            }
        }

        ang -= cur;
        ang = UTL_Adj180(ang);
        if (fabsf(ang) > 2.0f) {
            acc += ang * 0.1f;
        } else {
            acc *= 0.7f;
            if (fabsf(acc) < 1.0f) {
                acc = 0.0f;
            }
        }
        acc *= 0.95f;
        acc = MIN(10.0f, MAX(-10.0f, acc));

        cur += acc;
        panm->hair_ang[0] = UTL_Adj180(cur);
        panm->hair_ang[1] = UTL_Adj180(acc);

        RtQuatRotate(&frm[bone1].q, &vv3, cur * 1.2f, rwCOMBINEPOSTCONCAT);
        RtQuatRotate(&frm[bone2].q, &vv3, cur, rwCOMBINEPOSTCONCAT);

        if (ang4 + 20.0f < ang3) {
            ang_d = MIN(30.0f, ang3 - (ang4 + 20.0f));
        } else if (ang4 - 20.0f > ang3) {
            ang_d = MAX(-30.0f, ang3 - (ang4 - 20.0f));
        } else {
            ang_d = 0.0f;
        }
        ang4 -= MAX(0.0f, ang3 - 15.0f);
        ang3 = MIN(30.0f, ang3);
        if (ang4 > 10.0f) {
            ang3 -= ang4 - 10.0f;
        }
        ang2 = -105.0f + ang3 * 0.8f;
        ang1 = ang2 + ang_d * 0.5f + 15.0f;
        RtQuatRotate(&frm[bone1].q, &vv1, ang1, rwCOMBINEPOSTCONCAT);
        RtQuatRotate(&frm[bone2].q, &vv2, ang2, rwCOMBINEPOSTCONCAT);
        RpSkinUpdateMatrices(animskin->skin);

        SET_VECTOR(&v, bone_len, 0.0f, 0.0f);
        Magmtx_Transform(RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone2)), &v, &v);

        mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone0));
        RwMatrixInvert(&mtx2, &mtx);
        Magmtx_Transform(&mtx2, &frm[bone1].t, &v);

        RpSkinUpdateMatrices(animskin->skin);
    }
}

/*
================
game_StretchArms

Bends or stretches the arm with the racket within the last 5 frames before the hit, and takes that back in the 5 after it. k is
how straight the arm shall be: the cosine of the angle between the upper arm and the line from the shoulder to the wrist.
k2 goes from 0 to 1 as the hit comes nearer. A replay has both recorded
================
*/
void game_StretchArms(Game *game, int plyr_no)
{
    static int bone0 = 5;
    static int bone1 = 6;
    static int bone2 = 7;
    static int bone3 = 11;
    static int bone4 = 8;
    PANM *panm;
    PLYR *plyr;
    RhSkinAnimSkin *animskin;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RwFrame *frame;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RtQuat q;    // unused as well
    RwMatrix m0;
    RwMatrix m1;
    RwMatrix m2;
    RwMatrix m3;
    RwMatrix m4;
    RwMatrix mtx;
    RwMatrix mtx2;    // unused as well
    MagVec p0;
    MagVec p1;
    MagVec p2;
    MagVec v01;
    MagVec v02;
    MagVec axis;
    MagVec a;
    MagVec rct1;
    MagVec rct2;
    MagVec rct_rot_axis;
    float k2;
    float sgn;
    float ang;
    float nasu_ang;
    float ang_d1;
    float ang_d2;
    float d_old;
    float d_new;
    static float k = 0.99f;

    panm = &game->panm[plyr_no];
    plyr = panm->plyr;
    sgn = HAND_SIGN(plyr);
    animskin = panm->skin[0];
    ske = animskin->skin->pCurrentSkeleton;
    frm = (RpSkinFrame *) (ske + 1);
    if (!animskin->skinanimdata) {
        return;
    }

    if (game->phase == 32) {
        k = panm->arm_k;
        k2 = panm->arm_k2;
    } else {
        if (panm->plyr->hit_time < game->ball.time) {
            return;
        }
        k = panm->shot.arm_k;
        if (k <= 0.0f) {
            return;
        }

        k = MIN(1.0f, MAX(0.1f, k));
        if (plyr->is_turn && game->ball.time > 0) {
            k2 = 1.0f - MIN(1.0f, (panm->plyr->hit_time - game->ball.time) / 5.0f);
        } else {
            k2 = 1.0f - MIN(1.0f, game->ball.time / 5.0f);
        }
        panm->arm_k = k;
        panm->arm_k2 = MIN(1.0f, k2);
    }
    if (k2 <= 0.0f) {
        return;
    }

    m0 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone0));
    m1 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone1));
    m2 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone2));
    m3 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone3));
    m4 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone4));
    p0 = m0.pos;
    p1 = m1.pos;
    p2 = m2.pos;
    rct1 = m4.right;
    RwV3dSub(&v01, &p1, &p0);
    RwV3dSub(&v02, &p2, &p0);

    RwV3dCrossProduct(&axis, &v02, &v01);
    Magvec_NormalVector(&axis, &axis);
    RwMatrixInvert(&mtx, &m0);
    Magmtx_TransformRot(&mtx, &a, &axis);
    ang = RAD2DEG(acosf(k));
    nasu_ang = RAD2DEG(acosf(RwV3dDotProduct(&v01, &v02) / (Magvec_GetSizeVector(&v01) * Magvec_GetSizeVector(&v02))));
    ang_d1 = nasu_ang - ang;
    ang_d1 *= k2 * sgn;
    RtQuatRotate(&frm[bone0].q, &a, ang_d1, rwCOMBINEPOSTCONCAT);

    RwMatrixInvert(&mtx, &m3);
    Magmtx_TransformRot(&mtx, &a, &axis);
    RtQuatRotate(&frm[bone3].q, &a, ang_d1, rwCOMBINEPOSTCONCAT);

    // 10.2068 and 8.3799 inches: the upper arm and the forearm of the model
    d_old = sinf(DEG2RAD(nasu_ang)) * (10.2068f * 0.0254f);
    d_new = sinf(DEG2RAD(ang)) * (10.2068f * 0.0254f);
    ang_d2 = RAD2DEG(acosf(d_new / (8.3799f * 0.0254f))) - RAD2DEG(acosf(d_old / (8.3799f * 0.0254f)));
    ang_d2 *= k2 * sgn;
    RwMatrixInvert(&mtx, &m1);
    Magmtx_TransformRot(&mtx, &a, &axis);
    RtQuatRotate(&frm[bone1].q, &a, -ang_d1 - ang_d2, rwCOMBINEPOSTCONCAT);

    RwMatrixInvert(&mtx, &m2);
    Magmtx_TransformRot(&mtx, &a, &axis);
    RtQuatRotate(&frm[bone2].q, &a, ang_d2, rwCOMBINEPOSTCONCAT);

    RpSkinUpdateMatrices(animskin->skin);

    // the racket keeps the direction it had
    m4 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, bone4));
    rct2 = m4.right;

    RwV3dCrossProduct(&rct_rot_axis, &rct1, &rct2);
    nasu_ang = Magvec_GetAngleV(&rct1, &rct2);

    RwMatrixInvert(&mtx, &m4);
    Magmtx_TransformRot(&mtx, &a, &rct_rot_axis);
    RtQuatRotate(&frm[bone4].q, &a, nasu_ang, rwCOMBINEPOSTCONCAT);

    RpSkinUpdateMatrices(animskin->skin);
}

/*
================
game_RotateLeftHand

Turns the forearm of the other arm so that its hand holds the racket: for strokes with both hands
================
*/
void game_RotateLeftHand(RhSkinAnimSkin *animskin, float sgn)
{
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    static MagVec vr = { 0.1f, 0.0f, 0.0f };
    MagVec v;
    MagVec pe;
    MagVec ph;
    MagVec ax;
    MagVec veh;
    MagVec pr;
    MagMtx mtx;
    MagMtx mtx2;
    MagMtx mtx3;
    float ang;

    ske = animskin->skin->pCurrentSkeleton;
    frm = (RpSkinFrame *) (ske + 1);
    RpSkinUpdateMatrices(animskin->skin);
    mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, 8));
    Magmtx_Transform(&mtx, &pr, &vr);
    mtx2 = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, 15));

    mtx = *RwFrameGetMatrix(RhSkinFrameGetFrame(animskin, 14));
    pe = mtx.pos;
    ph = mtx2.pos;
    RwV3dSub(&v, &pr, &pe);
    RwV3dSub(&veh, &ph, &pe);
    RwV3dCrossProduct(&ax, &v, &veh);
    Magvec_NormalVector(&ax, &ax);
    RwMatrixInvert(&mtx3, &mtx);
    Magmtx_TransformRot(&mtx3, &ax, &ax);
    ang = Magvec_GetAngleV(&v, &veh) * sgn;
    RtQuatRotate(&frm[14].q, &ax, ang, rwCOMBINEPOSTCONCAT);
    RpSkinUpdateMatrices(animskin->skin);
}

/*
================
game_AnmRplyRotShoulder

Turns the shoulder as it was recorded for the replay. Returns 0 if none of the recorded animations is a shot
================
*/
int game_AnmRplyRotShoulder(Game *game, int plyr_no, RhSkinAnimSkin *animskin)
{
    PANM *panm;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    GameAnimShotData shot_data;
    int i;
    int index;
    int value;

    value = 0;

    panm = &game->panm[plyr_no];

    for (i = 0; i < 4; i++) {
        index = game->rply_anm[plyr_no][game->rply_anm_cur].anm_no[i];
        if (index >= 70 && index < 233) {
            value = 1;
            break;
        }
    }

    if (value) {
        shot_data = game_AnimGetShotData(panm, index);
        ske = animskin->skin->pCurrentSkeleton;
        frm = (RpSkinFrame *) (ske + 1);
        RtQuatRotate(&frm[5].q, &shot_data.shoulder_rot, game->rply_anm[plyr_no][game->rply_anm_cur].shoulder_rot,
                rwCOMBINEPOSTCONCAT);
        RtQuatRotate(&frm[11].q, &shot_data.rot_right, game->rply_anm[plyr_no][game->rply_anm_cur].shoulder_rot,
                rwCOMBINEPOSTCONCAT);
        RpSkinUpdateMatrices(animskin->skin);
        return 1;
    } else {
        return 0;
    }
}

/*
================
game_RotateShoulder

Turns the arm with the racket up or down at the shoulder, so that the racket is at the ball's height at the hit. The angle
grows to gap_angle.end in the last 5 frames before the hit and goes back afterwards
================
*/
void game_RotateShoulder(Game *game, int plyr_no)
{
    PANM *panm;
    GameAnimShotData shot_data;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RhSkinAnimSkin *animskin;
    int impact_frame;

    panm = &game->panm[plyr_no];
    if (panm->plyr->hit_time < game->ball.time) {
        return;
    }
    shot_data = game_AnimGetShotData(panm, panm->index);

    animskin = panm->skin[0];
    ske = animskin->skin->pCurrentSkeleton;
    frm = (RpSkinFrame *) (ske + 1);

    impact_frame = shot_data.impact_frame + 1;
    if (panm->cur >= impact_frame - animskin->skinanimdata->speed * 5.0f) {
        if (panm->shot.gap_angle.cur == 0.0f && panm->plyr->hit_time - game->ball.time > 0) {
            panm->shot.gap_angle.delta = panm->shot.gap_angle.end / (panm->plyr->hit_time - game->ball.time + 1);
            panm->shot.gap_angle.cur = 0.0f;
        }

        if (panm->cur >= impact_frame) {
            panm->shot.gap_angle.cur -= panm->shot.gap_angle.delta;
        } else {
            panm->shot.gap_angle.cur += panm->shot.gap_angle.delta;
        }
        if (panm->shot.gap_angle.cur * panm->shot.gap_angle.delta < 0.0f) {
            panm->shot.gap_angle.cur = 0.0f;
        }
        if (fabs(panm->shot.gap_angle.cur) > fabs(panm->shot.gap_angle.end)) {
            panm->shot.gap_angle.cur = panm->shot.gap_angle.end;
        }
        if (panm->cur >= impact_frame - 1 && panm->cur <= impact_frame + 1) {
            panm->shot.gap_angle.cur = panm->shot.gap_angle.end;
        }
        RtQuatRotate(&frm[5].q, &shot_data.shoulder_rot, panm->shot.gap_angle.cur, rwCOMBINEPOSTCONCAT);
        RtQuatRotate(&frm[11].q, &shot_data.rot_right, panm->shot.gap_angle.cur, rwCOMBINEPOSTCONCAT);
    }

    RpSkinUpdateMatrices(animskin->skin);
}

/*
================
game_WatchBallEyes

Not called. game_WatchBall for the eyes, but bones 22 and 23 are the hair in game_MoveHair
================
*/
void game_WatchBallEyes(Game *game, PLYR *plyr, RhSkinAnimSkin *animskin)
{
    static MagVec vvv = { 1.0f, 0.0f, 0.0f };
    static int bone_no[2] = { 22, 23 };
    float ang;
    float ang_d;
    MagVec v;
    RpSkinSkeleton *ske;
    RpSkinFrame *frm;
    RwFrame *frame;
    PANM *panm;
    int i;
    int j;

    if (game->phase == 33) {
        return;
    }
    if (plyr->stat == 0 || plyr->stat == 1) {
        return;
    }

    panm = &game->panm[plyr->no];
    for (i = 0; i < 2; i++) {
        frame = RhSkinFrameGetFrame(animskin, bone_no[i]);
        SET_VECTOR(&v, 0.0f, 1.0f, 0.0f);
        RwV3dTransformVectors(&v, &v, 1, RwFrameGetMatrix(frame));
        ang = RAD2DEG(atan2f(v.x, -v.z));
        if (game->ball.stat == 4) {
            j = 5;

            j = MAX(0, MIN(game->antcp_time, game->ball.time - j));
            RwV3dSub(&v, &game->antcp_ball[j].p, &plyr->p);
        } else {
            RwV3dSub(&v, &game->ball.p, &plyr->p);
        }
        ang_d = UTL_Adj180(RAD2DEG(atan2f(v.x, -v.z)) - ang) * 0.7f;
        if (fabsf(ang_d) > 80.0f && fabsf(plyr->p.z) > plyr->ball->p.z * END_SIGN(plyr)) {
            ang_d = SIGN(ang_d) * 80.0f;
        }
        if (fabsf(ang_d) <= 80.0f) {
            if (fabsf(ang_d) > 60.0f) {
                ang_d = SIGN(ang_d) * 60.0f;
            }
            panm->face_ang = panm->face_ang * 0.6f + ang_d * 0.4f;
        } else {
            panm->face_ang *= 0.6f;
            if (fabsf(panm->face_ang) < 3.0f) {
                panm->face_ang = 0.0f;
            }
        }
        if (panm->face_ang != 0.0f) {
            ske = animskin->skin->pCurrentSkeleton;
            frm = (RpSkinFrame *) (ske + 1);
            ang = panm->face_ang * HAND_SIGN(plyr);
            RtQuatRotate(&frm[bone_no[i]].q, &vvv, ang, rwCOMBINEPOSTCONCAT);
            RpSkinUpdateMatrices(animskin->skin);
        }
    }
}
