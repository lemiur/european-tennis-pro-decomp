// calg.c -- camera algorithms: functions that move a camera, one of which runs each frame
//
// calg->watch says how the camera should look: from p to t, with yd upwards. The wk members are each algorithm's own.

#include "common.h"

/*
================
CALG_Keep

Leaves the camera where it is
================
*/
void CALG_Keep(Calg *calg)
{
}

/*
================
CALG_PadControl

Flies the camera with the debug pad:
  right stick, R1, L1     move
  left stick              turn
  cross                   slowly, and with R2 or L2 roll
  square                  back to the position wk_v0 and the angles wk_v1
  triangle                look at the target
  L2                      no roll
  R2 with right, left     speed wk[0], an index of spd_tbl
  R2 with up, down        zoom wk[1]
On the second pad, R2 with up, down sets the near clip plane wk[2], with right, left the far one wk[3], and with L2 resets both
================
*/
void CALG_PadControl(Calg *calg)
{
    MagMtx mtx;
    MagVec *v;
    MagVec vv;
    float k;
    Ipt *ipt;
    Ipt *ipt2;
    static float spd_tbl[8] = { 0.1f, 0.2f, 0.5f, 0.75f, 1.0f, 2.0f, 3.0f, 4.0f };

    if (calg->mode == 0) {
        CAM_SetNearClip(calg->cam, 0.1f);
        calg->wk[0] = 4.0f;
        calg->wk[1] = 1.0f;
        calg->wk[2] = 1.0f;
        calg->wk[3] = 200.0f;
        CAM_SetNearClip(calg->cam, calg->wk[2]);
        CAM_SetFarClip(calg->cam, calg->wk[3]);
        calg->mode = 1;
    }
    ipt = IPT_dbg_pad;
    ipt2 = IPT_dbg_pad2;
    SET_VECTOR(&calg->wk_v2, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&calg->wk_v3, 0.0f, 0.0f, 0.0f);
    k = ipt->btn & 0x40 ? 0.02f : 0.2f;
    k *= spd_tbl[(int) calg->wk[0]];
    if (abs(ipt->ax2) >= 65) {
        calg->wk_v2.x += ipt->ax2 / -310.0f * k;
    }
    if (abs(ipt->ay2) >= 65) {
        calg->wk_v2.y += ipt->ay2 / -310.0f * k;
    }
    if (abs(ipt->ax) >= 65) {
        calg->wk_v3.y += ipt->ax / -30.0f * k;
    }
    if (abs(ipt->ay) >= 65) {
        calg->wk_v3.x -= ipt->ay / -30.0f * k;
    }
    if (ipt->btn & 8) {
        if (!(ipt->btn & 4)) {
            calg->wk_v2.z += k * 1.5f;
        }
    } else if (ipt->btn & 4) {
        calg->wk_v2.z -= k * 1.5f;
    }
    if (ipt->btn & 0x40) {
        if (ipt->btn & 2) {
            calg->wk_v3.z += k * 2.0f;
        } else if (ipt->btn & 1) {
            calg->wk_v3.z -= k * 2.0f;
        }
    }

    Magmtx_InitMatrix(&mtx);
    Magmtx_Translate(&mtx, &calg->cam->p);
    Magmtx_RotateZXY(&mtx, &calg->cam->r);

    Magmtx_Translate(&mtx, &calg->wk_v2);
    Magmtx_RotateZXY(&mtx, &calg->wk_v3);

    v = &mtx.pos;
    calg->cam->p = *v;

    SET_VECTOR(v, 0.0f, 0.0f, 0.0f);

    RwMatrixUpdate(&mtx);
    Magmtx_GetMatrixAngle(&mtx, &calg->cam->r);
    if (ipt->btn_e & 0x80) {
        calg->cam->p = calg->wk_v0;
        calg->cam->r = calg->wk_v1;
    } else if (ipt->btn & 0x10) {
        if (calg->tgt_p) {
            vv.x = calg->tgt_p->x;
            vv.y = calg->tgt_p->y;
            vv.z = calg->tgt_p->z;
        }
        // BUG: without a target vv was never set
        CAM_WatchPnt(calg->cam, &vv);
    } else if (!(ipt->btn & 0x40)) {
        if (ipt->btn & 1) {
            calg->cam->r.z = 0.0f;
        } else if (ipt->btn & 2) {
            if (ipt->btn_e & 0x2000) {
                calg->wk[0] = MIN(7.0f, calg->wk[0] + 1.0f);
            } else if (ipt->btn_e & 0x8000) {
                calg->wk[0] = MAX(0.0f, calg->wk[0] - 1.0f);
            } else if (ipt->btn & 0x1000) {
                calg->wk[1] = MIN(100.0f, calg->wk[1] * 1.03f);
            } else if (ipt->btn & 0x4000) {
                calg->wk[1] = MAX(0.01f, calg->wk[1] * 0.971f);
            }
        }
    }
    if (ipt2->btn & 2) {
        if (ipt2->btn & 1) {
            calg->wk[2] = 1.0f;
            calg->wk[3] = 200.0f;
        } else if (ipt2->btn & 0x1000) {
            calg->wk[2] = MIN(20.0f, calg->wk[2] * 1.01f);
            calg->wk[2] = MIN(calg->wk[3] - 1.0f, calg->wk[2]);
        } else if (ipt2->btn & 0x4000) {
            calg->wk[2] = MAX(0.001f, calg->wk[2] * 0.991f);
        } else if (ipt2->btn & 0x2000) {
            calg->wk[3] = MIN(500.0f, calg->wk[3] * 1.01f);
        } else if (ipt2->btn & 0x8000) {
            calg->wk[3] = MAX(0.001f, calg->wk[3] * 0.991f);
            calg->wk[3] = MAX(calg->wk[2] + 1.0f, calg->wk[3]);
        }
        CAM_SetNearClip(calg->cam, calg->wk[2]);
        CAM_SetFarClip(calg->cam, calg->wk[3]);
    }
    CALG_SetFocus(calg, calg->wk[1] * 4.5f);
}

/*
================
CALG_Watch

Looks at the target from calg->watch.p
================
*/
void CALG_Watch(Calg *calg)
{
    calg->watch.t = *calg->tgt_p;
    CALG_SetCamByView(calg);
}

/*
================
CALG_FlyNormal

For the first 30 frames the view from a point below the target and ahead of it, then from one beside wk_v0. Only sets
calg->watch: unlike the others, it doesn't pass that on to the camera
================
*/
void CALG_FlyNormal(Calg *calg)
{
    float ang;

    if (calg->timer < 30) {
        ang = RAD2DEG(atan2f(calg->tgt_v->z, calg->tgt_v->x));
        calg->watch.t = *calg->tgt_p;
        calg->watch.p = *calg->tgt_p;
        calg->watch.p.y -= 5.0 * 1.2;
        calg->watch.p.x += cosf(DEG2RAD(ang)) * (5.0 * 1.2);
        calg->watch.p.z += sinf(DEG2RAD(ang)) * (5.0 * 1.2);
    } else {
        calg->watch.t = *calg->tgt_p;
        calg->watch.p = calg->wk_v0;
        calg->watch.p.x += 4.8f;
        calg->watch.p.z += 4.8f;
        calg->watch.p.y += 5.0f * 1.2f;
    }
}

/*
================
CALG_MoveLinear

Moves in wk[3] seconds from wk_v0 to wk_v1, while the point it looks at goes from wk_v2 to wk_v3
================
*/
void CALG_MoveLinear(Calg *calg)
{
    MagVec v;
    float k;
    int lastTime;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (calg->timer < calg->wk[3] * 60.0f) {
        k = calg->timer / (calg->wk[3] * 60.0f);
        RwV3dSub(&v, &calg->wk_v1, &calg->wk_v0);
        RwV3dScale(&v, &v, k);
        RwV3dAdd(&calg->watch.p, &v, &calg->wk_v0);
        RwV3dSub(&v, &calg->wk_v3, &calg->wk_v2);
        RwV3dScale(&v, &v, k);
        RwV3dAdd(&calg->watch.t, &v, &calg->wk_v2);
    } else {
        calg->watch.p = calg->wk_v1;
        calg->watch.t = calg->wk_v3;
    }

    CALG_SetCamByView(calg);
}

/*
================
CALG_MoveLinearFromNowWatch

Moves in wk[3] seconds from where calg->watch is now to wk_v1, looking at wk_v3 in the end
================
*/
void CALG_MoveLinearFromNowWatch(Calg *calg)
{
    MagVec v;
    float k;
    int lastTime;

    lastTime = (int) (calg->wk[3] * 60.0f - calg->timer);
    if (lastTime <= 0) {
        calg->watch.p = calg->wk_v1;
        calg->watch.t = calg->wk_v3;
    } else if (lastTime > 0) {
        k = 1.0f / lastTime;
        RwV3dSub(&v, &calg->wk_v1, &calg->watch.p);
        RwV3dScale(&v, &v, k);
        RwV3dAdd(&calg->watch.p, &v, &calg->watch.p);
        RwV3dSub(&v, &calg->wk_v3, &calg->watch.t);
        RwV3dScale(&v, &v, k);
        RwV3dAdd(&calg->watch.t, &v, &calg->watch.t);
    }

    CALG_SetCamByView(calg);
}

/*
================
CALG_MoveRotate

Moves in wk[3] seconds from wk_v0 to wk_v1, while the point it looks at goes from wk_v2 to wk_v3 and the zoom wk[0] from
wk[1] to wk[2]. Turns around the point it looks at the shorter way, instead of moving in a straight line
================
*/
void CALG_MoveRotate(Calg *calg)
{
    MagVec watchVec;
    MagVec startWatchVec;
    MagVec endWatchVec;
    float distNowPtoD;
    float distStartPtoD;
    float distEndPtoD;
    float startWatchTheta;
    float endWatchTheta;
    float nowPercentage;
    float rotTheta;

    distStartPtoD = Magvec_GetDistanceXZ(&calg->wk_v0, &calg->wk_v2);
    distEndPtoD = Magvec_GetDistanceXZ(&calg->wk_v1, &calg->wk_v3);

    RwV3dSub(&startWatchVec, &calg->wk_v2, &calg->wk_v0);
    startWatchTheta = UTL_GetRotY(startWatchVec.x, startWatchVec.z);

    RwV3dSub(&endWatchVec, &calg->wk_v3, &calg->wk_v1);
    endWatchTheta = UTL_GetRotY(endWatchVec.x, endWatchVec.z);

    rotTheta = startWatchTheta - endWatchTheta;
    if (rotTheta <= -180.0) {
        rotTheta += 360.0f;
    }
    if (rotTheta > 180.0) {
        rotTheta -= 360.0f;
    }

    nowPercentage = calg->timer / (calg->wk[3] * 60.0f);

    if (nowPercentage < 1.0f) {
        calg->watch.t.x = calg->wk_v2.x * (1.0f - nowPercentage) + calg->wk_v3.x * nowPercentage;
        calg->watch.t.y = calg->wk_v2.y * (1.0f - nowPercentage) + calg->wk_v3.y * nowPercentage;
        calg->watch.t.z = calg->wk_v2.z * (1.0f - nowPercentage) + calg->wk_v3.z * nowPercentage;
    } else {
        calg->watch.t = calg->wk_v3;
    }

    if (nowPercentage < 1.0f) {
        rotTheta *= nowPercentage;
        distNowPtoD = (1.0f - nowPercentage) * distStartPtoD + distEndPtoD * nowPercentage;
    } else {
        distNowPtoD = distEndPtoD;
    }

    Magvec_RotateY(&watchVec, &startWatchVec, -rotTheta);

    Magvec_MoveVectorSclXZ(&calg->watch.p, &watchVec, &calg->watch.t, distNowPtoD * -1.0);
    if (nowPercentage < 1.0f) {
        calg->watch.p.y = calg->wk_v0.y * (1.0f - nowPercentage) + calg->wk_v1.y * nowPercentage;
        calg->wk[0] = calg->wk[1] * (1.0f - nowPercentage) + calg->wk[2] * nowPercentage;
    } else {
        calg->watch.p = calg->wk_v1;
        calg->watch.t = calg->wk_v3;
        calg->wk[0] = calg->wk[2];
    }

    CAM_SetFocus(calg->cam, calg->wk[0]);
    CALG_SetCamByView(calg);
}

/*
================
CALG_Exec

Changes the algorithm if next_alg_no asks for it, and runs it. The numbers from 0 are those of usr_func_tbl, and -2 to -6
those of this file
================
*/
void CALG_Exec(Calg *calg, CalgFunc **usr_func_tbl)
{
    static CalgFunc *calg_func_tbl[5] = { CALG_Keep, CALG_PadControl, CALG_Watch, CALG_FlyNormal, CALG_MoveLinear };

    if (calg->next_alg_no != -1) {
        calg->old_alg_no = calg->alg_no;
        calg->alg_no = calg->next_alg_no;
        calg->next_alg_no = -1;
        calg->mode = 0;
        calg->timer = 0;
        calg->sys_timer = 0;
        if (calg->alg_no < -1) {
            calg->func = calg_func_tbl[-calg->alg_no - 2];
        } else {
            calg->func = usr_func_tbl[calg->alg_no];
        }
    }

    if (calg->func) {
        calg->func(calg);
        calg->timer++;
        calg->sys_timer++;
    }
}

/*
================
CALG_Init
================
*/
void CALG_Init(Calg *calg, Cam *cam)
{
    calg->cam = cam;
    SET_VECTOR(&calg->watch.yd, 0.0f, 1.0f, 0.0f);
    SET_VECTOR(&calg->watch.p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&calg->watch.t, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&cam->r, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&cam->p, 0.0f, 0.0f, 0.0f);
    calg->func = CALG_Keep;
    calg->alg_no = -2;
    calg->next_alg_no = -1;
    calg->old_alg_no = 0;
    calg->mode = 0;
    calg->timer = calg->sys_timer = 0;
    calg->focus_x = cam->fx;
    calg->focus_y = cam->fy;
}

/*
================
CALG_SetCamByView

Sets the position and the angles of the camera from calg->watch
================
*/
void CALG_SetCamByView(Calg *calg)
{
    MagVec *p;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwReal xz;
    MagVec v;
    MagMtx mtx;

    calg->cam->p = calg->watch.p;
    RwV3dSub(&v, &calg->watch.t, &calg->watch.p);

    xz = Magvec_GetSizeVectorXZ(&v);
    calg->cam->r.x = -RAD2DEG(atan2f(v.y, xz));
    calg->cam->r.y = RAD2DEG(atan2f(v.x, v.z));

    Magmtx_InitMatrix(&mtx);
    Magmtx_RotateX(&mtx, -calg->cam->r.x);
    Magmtx_RotateY(&mtx, -calg->cam->r.y);
    SET_VECTOR(&v, 0.0f, 1.0f, 0.0f);
    Magvec_NormalVector(&calg->watch.yd, &calg->watch.yd);
    Magmtx_Transform(&mtx, &v, &calg->watch.yd);
    calg->cam->r.z = -RAD2DEG(atan2f(-v.x, v.y));
}

/*
================
CALG_SetFocus

Sets the zoom; 1.3 makes up for the shape of the picture
================
*/
void CALG_SetFocus(Calg *calg, float val)
{
    calg->focus_x = val;
    calg->focus_y = calg->focus_x * 1.3f;
    CAM_SetFocusXY(calg->cam, calg->focus_x, calg->focus_y);
}

/*
================
CALG_SetDefaultFocus
================
*/
void CALG_SetDefaultFocus(Calg *calg)
{
    CALG_SetFocus(calg, 4.5f);
}
