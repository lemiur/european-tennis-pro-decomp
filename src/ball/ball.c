// ball.c -- the ball's flight: gravity, spin, the net, bounces and walls
//
// Lengths are in metres and times in frames, 50 a second. 0.0325 is the ball's radius, 1.067 the height of the net at
// the posts, and 9.8 gravity. v is the speed, pv and ppv those of the last two frames, pp the last position. rs is the
// spin in degrees a frame, around axis. stat: 0 in the hand, 1 a trick before the serve, 2 tossed up, 3 served,
// 4 in play, 5 dead

#include "common.h"

/*
================
BALL_InitShot

Resets the state for a new shot. v is already set
================
*/
void BALL_InitShot(BALL *ball)
{
    ball->v0 = ball->pv = ball->v;
    ball->bound_cnt = 0;
    ball->time = 0;
    ball->bound_in = 0;
    ball->let = 0;
    ball->slip = 0;
    ball->wall_reflect = 0;
    ball->powerful = 0;
    ball->slip = 0;
    ball->drop_time = -1;
    ball->drop2_time = -1;
}

/*
================
ball_NetProc

Stops the ball when it has flown into the net in this frame, between pp and p, and returns 1. chk_net_ofst is added to
the height of the net. The real ball has 0; only then can a ball that touches the upper edge roll over it
================
*/
int ball_NetProc(BALL *ball, float chk_net_ofst, Cort *cort)
{
    int j0;    // unused in the original as well: the debug info lists it
    int j1;    // unused as well
    int j2;
    float dy;
    float k;
    float cmp_y;
    MagVec p;
    MagVec v;

    cmp_y = 1.067f + 0.0325f + chk_net_ofst;
    if (ball->p.y > cmp_y && ball->pp.y > cmp_y) {
        return 0;
    }
    if (ball->let) {
        return 0;
    }
    j2 = 0;
    if (ball->p.z * ball->pp.z <= 0.0f) {
        j2 = 2;
    }
    if (!j2) {
        return 0;
    }

    RwV3dSub(&v, &ball->p, &ball->pp);
    k = fabsf(ball->pp.z / v.z);
    RwV3dScale(&v, &v, k);
    RwV3dAdd(&p, &v, &ball->pp);
    dy = p.y - (CORT_GetNetHeight(cort, p.x) + chk_net_ofst);
    if (dy > 0.0325f) {
        return 0;
    }

    if (CORT_GetNetHeight(cort, p.x) == 0.0f) {
        return 0;
    }

    if (j2) {
        ball->p = p;
    } else {
        ball->p = ball->pp;
    }
    ball->p.z = ball->v.z < 0.0f ? 0.0445f : -0.0445f;
    ball->pv = ball->v;
    ball->v.x *= 0.45f;
    ball->v.y *= 0.45f;
    if (chk_net_ofst == 0.0f && dy > -0.05f) {
        if (dy > 0.01f) {
            dy /= 0.0325f;
            k = 45.0f - RAD2DEG(asinf(dy));
            k = 1.0f - MAX(0.0f, MIN(1.0f, fabsf(k) / 45.0f));

            ball->v.z *= dy * 0.2 + 0.02f;
            ball->v.y = Magvec_GetSizeVector(&ball->pv) * 0.12f * k + 0.003f;
            ball->p.z *= -1.0f;
        } else {
            ball->v.z *= -0.2f;
        }
    } else {
        ball->v.x *= 0.5f;
        if (ball->v.y > 0.0f) {
            ball->v.y *= 0.5f;
        }
        ball->v.z *= -0.1f;
    }

    ball->pp = ball->p;
    ball->pv = ball->v;
    ball->rs *= 0.01f;
    if (ball->bound_cnt == 0) {
        ball->let = 1;
    }
    ball->net = 1;

    return 1;
}

/*
================
BALL_Rotate

Turns the ball that is drawn
================
*/
void BALL_Rotate(BALL *ball)
{
    float r;
    MagMtx mtx;

    Magmtx_InitMatrix(&mtx);
    r = MAX(-100.0f, MIN(100.0f, ball->rs));
    RwMatrixRotate(&mtx, &ball->axis, r, rwCOMBINEPRECONCAT);
    Magmtx_RotateZXY(&mtx, &ball->r);
    Magmtx_GetMatrixAngle(&mtx, &ball->r);
}

/*
================
BALL_Move

Moves the ball on by one frame. Below 0, chk_net_ofst switches the net off. Without calc_bound a bounce is only counted
and its place noted, and there are no walls
================
*/
void BALL_Move(BALL *ball, float chk_net_ofst, int calc_bound, Cort *cort)
{
    MagMtx mtx;    // unused in the original as well: the debug info lists it
    MagVec v;
    MagVec a;
    MagVec mv;
    MagVec up;
    MagVec spn_v;
    float y;
    float y2;
    float k;
    float s;
    float r;
    float d;
    float scl;
    float ret;
    float ret2;
    int z_hit;

    if (ball->time == 0) {
        ball->p0 = ball->p;
    }
    ball->pre_bound_cnt = ball->bound_cnt;
    ball->ppv = ball->pv;
    ball->pv = ball->v;
    ball->pp = ball->p;
    ball->net = 0;
    ball->wall_reflect = 0;
    if (ball->stat == 0 || ball->stat == 5) {
        SET_VECTOR(&ball->v, 0.0f, 0.0f, 0.0f);
        return;
    } else if (ball->stat == 1) {
        return;
    }

    RwV3dAdd(&v, &ball->pv, &ball->ppv);
    RwV3dScale(&v, &v, 0.5f);
    RwV3dAdd(&ball->p, &ball->p, &v);
    if (ball->stat == 2) {
        ball->v.y -= 9.8f / 50.0f / 50.0f;
        BALL_Rotate(ball);
        return;
    }
    if (ball->p.y > ball->top_p.y) {
        ball->top_p = ball->p;
    }
    if (chk_net_ofst >= 0.0f) {
        if (ball_NetProc(ball, chk_net_ofst, cort)) {
            return;
        }
    }
    y = 0.0325f - 0.01f;
    if (ball->p.y < y && v.y < 0.0f) {
        if (v.y < -0.0001f) {
            y2 = ball->p.y - y;
            k = 1.0f - y2 / v.y;
            RwV3dScale(&v, &v, k);
            RwV3dAdd(&ball->p, &ball->pp, &v);
        }
        ball->p.y = y;
        if (calc_bound) {
            ball->v.y *= cort->bound_yk;
            if (ball->powerful && ball->spin_type == 2 && ball->bound_cnt == 0) {
                ball->v.y *= 0.75f;
            }
            s = ball->rs * (0.0325f * 2.0f * 3.1415927f) / 360.0f;
            SET_VECTOR(&up, 0.0f, 1.0f, 0.0f);
            RwV3dCrossProduct(&spn_v, &ball->axis, &up);
            Magvec_ResizeVector(&spn_v, &spn_v, s);
            RwV3dSub(&v, &spn_v, &ball->v);
            s = ball->v.x * v.x + ball->v.z * v.z;
            d = Magvec_GetSizeVectorXZ(&v);
            k = cort->bound_xzk;
            r = RAD2DEG(atan2f(fabsf(ball->v.y), Magvec_GetSizeVectorXZ(&ball->v)));
            if (r > 15.0f) {
                s = 0.0f;
            }
            if (s < 0.0f && d > cort->slip_limit) {
                ball->v.x *= k;
                ball->v.z *= k;
                ball->slip = 1;
            } else {
                if (ball->bound_cnt == 0 && d > 0.01f) {
                    ball->v.x *= k * 0.7f;
                    ball->v.z *= k * 0.7f;
                } else {
                    ball->v.x *= k;
                    ball->v.z *= k;
                }
                RwV3dScale(&v, &v, 0.15f);
                v.y = 0.0f;
                RwV3dAdd(&ball->v, &ball->v, &v);
                ball->slip = 0;
            }
            RwV3dCrossProduct(&ball->axis, &up, &ball->v);
            Magvec_NormalVector(&ball->axis, &ball->axis);
            ball->rs = Magvec_GetSizeVectorXZ(&ball->v) * 360.0f / (0.0325f * 2.0f * 3.1415927f);
            ball->pv = ball->v;
        }
        if (ball->bound_cnt == 0) {
            ball->drop_p = ball->p;
        } else if (ball->bound_cnt == 1) {
            ball->drop2_p = ball->p;
        }
        ball->bound_cnt++;
    }
    if (calc_bound) {
        if (ball->p.y < cort->wall.y) {
            d = cort->wall.z - 0.1f;
            z_hit = 0;
            if (fabsf(ball->p.z) >= d && fabsf(ball->pp.z) < d) {
                ball->p.z = d * SIGN(ball->p.z);
                ball->v.z *= -0.35f;
                ball->pv = ball->v;
                ball->rs = 0.0f;
                ball->wall_reflect = 1;
                if (ball->bound_cnt == 0) {
                    ball->drop_p = ball->p;
                } else if (ball->bound_cnt == 1) {
                    ball->drop2_p = ball->p;
                }
                ball->bound_cnt++;
                z_hit = 1;
            }
            d = cort->wall.x - 0.1f;
            if (fabsf(ball->p.x) >= d && fabsf(ball->pp.x) < d) {
                ball->p.x = d * SIGN(ball->p.x);
                ball->v.x *= -0.35f;
                ball->rs = 0.0f;
                if (!z_hit) {
                    ball->pv = ball->v;
                    ball->wall_reflect = 1;
                    if (ball->bound_cnt == 0) {
                        ball->drop_p = ball->p;
                    }
                }
                if (ball->bound_cnt == 1) {
                    ball->drop2_p = ball->p;
                }
                ball->bound_cnt++;
            }
        }
    }

    ret = Magvec_NormalVector(&v, &ball->v);
    ret2 = Magvec_NormalVector(&a, &ball->axis);
    if (ret != 0.0f && ret2 != 0.0f) {
        k = 1.0f - fabsf(RwV3dDotProduct(&v, &a));
        s = k * 0.0325f * 2.0f * 3.1415927f * ball->rs / 360.0f;
        s *= Magvec_GetSizeVector(&ball->v);
        RwV3dCrossProduct(&mv, &a, &v);
        RwV3dScale(&mv, &mv, s * 0.01f);
        RwV3dAdd(&ball->v, &ball->v, &mv);
    }
    ball->rs *= 0.996f;
    scl = ball->grav_k == 1.0f ? 0.997f : 0.99f;
    RwV3dScale(&ball->v, &ball->v, scl);
    ball->v.y -= ball->grav_k * (9.8f / 50.0f / 50.0f);

    if (chk_net_ofst == 0.0f && calc_bound) {
        BALL_Rotate(ball);
    }
    ball->spd = Magvec_GetSizeVector(&ball->v);
    ball->time++;
}

/*
================
BALL_MoveFast

Moves the ball on to where it first touches the ground: BALL_Move in one go, without the net and the walls. time doesn't
change
================
*/
void BALL_MoveFast(BALL *ball)
{
    register float k;
    register float s;
    register float scl;
    register float grav_k;
    register float bl_rs;
    // in the scratchpad, the fast memory at 0x70000000. A register with a constant value leaves no debug record, so the names
    // are those of December 2001. v is the mean of the last two speeds, a the axis of the spin, mv what the spin adds to bl_v
    register float *bl_ppv = (float *) 0x70001000;
    register float *bl_pv = (float *) 0x70001080;
    register float *bl_v = (float *) 0x70001100;
    register float *bl_pp = (float *) 0x70001180;
    register float *bl_p = (float *) 0x70001200;
    register float *v = (float *) 0x70001300;
    register float *a = (float *) 0x70001380;
    register float *mv = (float *) 0x70001400;
    float y;
    float y2;
    float ret;    // unused in the original as well: the debug info lists it
    float ret2;

    BALL_InitShot(ball);
    ball->stat = 4;
    ball->p0 = ball->p;
    ret2 = Magvec_NormalVector((MagVec *) a, &ball->axis);
    a[3] = 0.0f;
    scl = ball->grav_k == 1.0f ? 0.997f : 0.99f;
    grav_k = ball->grav_k;

    // a macro in the original, which got &ball->pv: four stores on one line, through the address of the vector
    bl_pv[0] = (&ball->pv)->x;
    bl_pv[1] = (&ball->pv)->y;
    bl_pv[2] = (&ball->pv)->z;
    bl_pv[3] = 0.0f;
    bl_v[0] = (&ball->v)->x;
    bl_v[1] = (&ball->v)->y;
    bl_v[2] = (&ball->v)->z;
    bl_v[3] = 0.0f;
    bl_p[0] = ball->p.x;
    bl_p[1] = ball->p.y;
    bl_p[2] = ball->p.z;
    bl_p[3] = 0.0f;
    bl_rs = ball->rs;

    while (1) {
        sceVu0CopyVector(bl_ppv, bl_pv);
        sceVu0CopyVector(bl_pv, bl_v);
        sceVu0CopyVector(bl_pp, bl_p);

        sceVu0AddVector(v, bl_pv, bl_ppv);
        sceVu0ScaleVector(v, v, 0.5f);
        sceVu0AddVector(bl_p, bl_p, v);

        if (v[1] < 0.0f && bl_p[1] < 0.0325f - 0.01f) {
            break;
        }

        bl_v[3] = 0.0f;
        sceVu0Normalize(v, bl_v);
        if ((v[0] != 0.0f || v[1] != 0.0f || v[2] != 0.0f) && ret2 != 0.0f) {
            k = 1.0f - fabsf(sceVu0InnerProduct(v, a));
            s = k * 0.0325f * 2.0f * 3.1415927f * bl_rs / 360.0f;
            s *= Magvec_GetSizeVector((MagVec *) bl_v);
            sceVu0OuterProduct(mv, a, v);
            sceVu0ScaleVector(mv, mv, s * 0.01f);
            sceVu0AddVector(bl_v, bl_v, mv);
        }
        bl_rs *= 0.996f;
        sceVu0ScaleVector(bl_v, bl_v, scl);
        bl_v[1] -= grav_k * (9.8f / 50.0f / 50.0f);
    }
    y = 0.0325f - 0.01f;
    if (v[1] < -0.0001f) {
        y2 = bl_p[1] - y;
        k = 1.0f - y2 / v[1];
        sceVu0ScaleVector(v, v, k);
        sceVu0AddVector(bl_p, bl_pp, v);
    }
    bl_p[1] = y;
    SET_VECTOR(&ball->p, bl_p[0], bl_p[1], bl_p[2]);
    SET_VECTOR(&ball->pp, bl_pp[0], bl_pp[1], bl_pp[2]);
    SET_VECTOR(&ball->ppv, bl_ppv[0], bl_ppv[1], bl_ppv[2]);
    SET_VECTOR(&ball->pv, bl_pv[0], bl_pv[1], bl_pv[2]);
    SET_VECTOR(&ball->v, bl_v[0], bl_v[1], bl_v[2]);
    ball->rs = bl_rs;

    ball->drop_p = ball->p;
    ball->bound_cnt++;
}

/*
================
BALL_MoveFastChkNet

The same, but stops at the net, or after max_cnt frames. Below 0, chk_net_ofst switches the net off
================
*/
void BALL_MoveFastChkNet(BALL *ball, float chk_net_ofst, int max_cnt, Cort *cort)
{
    register float k;
    register float s;
    register float scl;
    register float grav_k;
    register float bl_rs;
    // in the scratchpad, the fast memory at 0x70000000. A register with a constant value leaves no debug record, so the names
    // are those of December 2001. v is the mean of the last two speeds, a the axis of the spin, mv what the spin adds to bl_v
    register float *bl_ppv = (float *) 0x70001000;
    register float *bl_pv = (float *) 0x70001080;
    register float *bl_v = (float *) 0x70001100;
    register float *bl_pp = (float *) 0x70001180;
    register float *bl_p = (float *) 0x70001200;
    register float *v = (float *) 0x70001300;
    register float *a = (float *) 0x70001380;
    register float *mv = (float *) 0x70001400;
    register float cmp_y;
    register int cnt;
    float y;
    float y2;
    float ret;    // unused in the original as well: the debug info lists it
    float ret2;

    ball->p0 = ball->p;
    ret2 = Magvec_NormalVector((MagVec *) a, &ball->axis);
    a[3] = 0.0f;
    scl = ball->grav_k == 1.0f ? 0.997f : 0.99f;
    grav_k = ball->grav_k;

    if (chk_net_ofst >= 0.0f) {
        cmp_y = 1.067f + 0.0325f + chk_net_ofst;
    } else {
        cmp_y = -1.0f;
    }
    cnt = max_cnt - 1;

    // a macro in the original, which got &ball->pv: four stores on one line, through the address of the vector
    bl_pv[0] = (&ball->pv)->x;
    bl_pv[1] = (&ball->pv)->y;
    bl_pv[2] = (&ball->pv)->z;
    bl_pv[3] = 0.0f;
    bl_v[0] = (&ball->v)->x;
    bl_v[1] = (&ball->v)->y;
    bl_v[2] = (&ball->v)->z;
    bl_v[3] = 0.0f;
    bl_p[0] = ball->p.x;
    bl_p[1] = ball->p.y;
    bl_p[2] = ball->p.z;
    bl_p[3] = 0.0f;
    bl_rs = ball->rs;

    while (1) {
        sceVu0CopyVector(bl_ppv, bl_pv);
        sceVu0CopyVector(bl_pv, bl_v);
        sceVu0CopyVector(bl_pp, bl_p);

        sceVu0AddVector(v, bl_pv, bl_ppv);
        sceVu0ScaleVector(v, v, 0.5f);
        sceVu0AddVector(bl_p, bl_p, v);
        if ((bl_p[1] <= cmp_y || bl_pp[1] <= cmp_y) && bl_p[2] * bl_pp[2] <= 0.0f) {
            SET_VECTOR(&ball->p, bl_p[0], bl_p[1], bl_p[2]);
            SET_VECTOR(&ball->pp, bl_pp[0], bl_pp[1], bl_pp[2]);
            SET_VECTOR(&ball->ppv, bl_ppv[0], bl_ppv[1], bl_ppv[2]);
            SET_VECTOR(&ball->pv, bl_pv[0], bl_pv[1], bl_pv[2]);
            SET_VECTOR(&ball->v, bl_v[0], bl_v[1], bl_v[2]);
            ball->rs = bl_rs;
            if (ball_NetProc(ball, chk_net_ofst, cort)) {
                bl_p[0] = ball->p.x;
                bl_p[1] = ball->p.y;
                bl_p[2] = ball->p.z;
                bl_p[3] = 0.0f;
                bl_pp[0] = (&ball->pp)->x;
                bl_pp[1] = (&ball->pp)->y;
                bl_pp[2] = (&ball->pp)->z;
                bl_pp[3] = 0.0f;
                bl_ppv[0] = (&ball->ppv)->x;
                bl_ppv[1] = (&ball->ppv)->y;
                bl_ppv[2] = (&ball->ppv)->z;
                bl_ppv[3] = 0.0f;
                bl_pv[0] = (&ball->pv)->x;
                bl_pv[1] = (&ball->pv)->y;
                bl_pv[2] = (&ball->pv)->z;
                bl_pv[3] = 0.0f;
                bl_v[0] = (&ball->v)->x;
                bl_v[1] = (&ball->v)->y;
                bl_v[2] = (&ball->v)->z;
                bl_v[3] = 0.0f;
                bl_rs = ball->rs;
                return;
            }
        }

        if (v[1] < 0.0f && bl_p[1] < 0.0325f - 0.01f) {
            break;
        }

        bl_v[3] = 0.0f;
        sceVu0Normalize(v, bl_v);
        if ((v[0] != 0.0f || v[1] != 0.0f || v[2] != 0.0f) && ret2 != 0.0f) {
            k = 1.0f - fabsf(sceVu0InnerProduct(v, a));
            s = k * 0.0325f * 2.0f * 3.1415927f * bl_rs / 360.0f;
            s *= Magvec_GetSizeVector((MagVec *) bl_v);
            sceVu0OuterProduct(mv, a, v);
            sceVu0ScaleVector(mv, mv, s * 0.01f);
            sceVu0AddVector(bl_v, bl_v, mv);
        }
        bl_rs *= 0.996f;
        sceVu0ScaleVector(bl_v, bl_v, scl);
        bl_v[1] -= grav_k * (9.8f / 50.0f / 50.0f);
        if (--cnt < 0) {
            break;
        }
    }

    if (cnt >= 0) {
        y = 0.0325f - 0.01f;
        if (v[1] < -0.0001f) {
            y2 = bl_p[1] - y;
            k = 1.0f - y2 / v[1];
            sceVu0ScaleVector(v, v, k);
            sceVu0AddVector(bl_p, bl_pp, v);
        }
        bl_p[1] = y;
    }
    SET_VECTOR(&ball->p, bl_p[0], bl_p[1], bl_p[2]);
    SET_VECTOR(&ball->pp, bl_pp[0], bl_pp[1], bl_pp[2]);
    SET_VECTOR(&ball->ppv, bl_ppv[0], bl_ppv[1], bl_ppv[2]);
    SET_VECTOR(&ball->pv, bl_pv[0], bl_pv[1], bl_pv[2]);
    SET_VECTOR(&ball->v, bl_v[0], bl_v[1], bl_v[2]);
    ball->rs = bl_rs;
    if (cnt >= 0) {
        ball->drop_p = ball->p;
        ball->bound_cnt++;
    }
}
