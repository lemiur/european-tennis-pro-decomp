// panm.c -- player animation: playing, blending and moving the player along

#include "common.h"

static void *panm_file_buf;
static void *panm_buf;

/*
================
PANM_SetPlayInfo
================
*/
void PANM_SetPlayInfo(PANM *panm, float start, float end, float speed, float weight, int loop, int wait)
{
    panm->play.start = start;
    panm->play.end = end;
    panm->play.speed = speed;
    panm->play.weight = weight;
    panm->play.loop = loop;
    panm->play.wait = wait;
}

/*
================
PANM_LoadDataStart

Loads the packed animations. Hangs when that fails
================
*/
void PANM_LoadDataStart(void)
{
    panm_buf = Mem_Alloc(0x850000);
    panm_file_buf = Mem_Alloc(0x850000);
    if (Cdrom_LoadFile("cdrom0:/skacompd.arc", panm_file_buf, 0) <= 0) {
        for (;;) {
        }
    }
}

/*
================
PANM_LoadDataEnd

Unpacks the animations that PANM_LoadDataStart loaded, and hands them to SkinAnimSetBuff
================
*/
void PANM_LoadDataEnd(void)
{
    Compress_DecodeData(panm_buf, panm_file_buf);
    Mem_Free(panm_file_buf);
    SkinAnimSetBuff(panm_buf);
}

/*
================
PANM_Init
================
*/
void PANM_Init(PANM *panm, PLYR *plyr, BALL *ball, ScoreInfo *score)
{
    panm->plyr = plyr;
    panm->ball = ball;
    panm->score = score;
    PANM_ReInit(panm);
}

/*
================
PANM_ReInit
================
*/
void PANM_ReInit(PANM *panm)
{
    PANM_SetPlayInfo(panm, 0.0f, 10000.0f, 1.0f, 1.0f, 1, 0);
    panm->status = 0;
    panm->index = -1;
    panm->prev_index = -1;
    panm->blend_index = -1;
    panm->blend.prev_index = -1;
    panm->init_mtx = 1;
    panm->model_type = 0;
    panm->correct_pos = panm->plyr->p;
    panm->reset_correct_pos = FALSE;

    panm->shot.funbari_stat = 0;
    panm->shot.index = -1;
    panm->shot.pickup = panm->shot.approach = panm->shot.special = panm->shot.change_volley = 0;
    panm->shot.watch = 0;

    panm->move.step = 0;
    panm->move.type = -1;
    panm->move.kick_stat = 0;

    panm->wait.step = 0;

    PANM_ResetRotation(panm);

    panm->hair_ang[0] = 0.0f;
    panm->hair_ang[1] = 0.0f;
    SET_VECTOR(&panm->hair_p, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(&panm->hair_pp, 0.0f, 0.0f, 0.0f);
    panm->face_ang = 0.0f;
}

/*
================
PANM_GetWaitStep

Sets wait.step to 0 when panm->status is set, else to 1, and returns it. The status parameter is not used
================
*/
int PANM_GetWaitStep(PANM *panm, int status)
{
    int step;

    if (panm->status) {
        step = 0;
    } else {
        step = 1;
    }

    panm->wait.step = step;

    return step;
}

/*
================
PANM_GetMoveStep

Returns the step that follows move.step: 3 or 4 when a player in status 1 or 2 goes to status 0, else 0 to 2
================
*/
int PANM_GetMoveStep(PANM *panm, int status)
{
    int step;

    if (status == 0 && (panm->status == 1 || panm->status == 2)) {
        switch (panm->move.step) {
        case 0:
            if (panm->prev_index == 49) {
                step = 4;
            } else {
                step = 3;
            }
            break;
        case 2:
            step = 4;
            break;
        case 1:
            step = 3;
            break;
        default:
            step = 3;
            break;
        }
    } else {
        if (panm->status != 1 && panm->status != 2) {
            step = 0;
        } else {
            switch (panm->move.step) {
            case 0:
                if (panm->prev_index == 49) {
                    step = 1;
                } else {
                    step = 2;
                }
                break;
            case 1:
                step = 2;
                break;
            case 2:
                step = 1;
                break;
            case 3:
            case 4:
                step = 0;
                break;
            default:
                step = 1;
            }
        }
    }

    return step;
}

/*
================
PANM_CheckDirectReverse

Returns 1 when direct is the opposite of move.direct: 0 and 1 are opposites, and so are 2 and 3
================
*/
int PANM_CheckDirectReverse(PANM *panm, int direct)
{
    int value = 0;

    switch (direct) {
    case 0:
        if (panm->move.direct == 1) {
            value = 1;
        }
        break;
    case 1:
        if (panm->move.direct == 0) {
            value = 1;
        }
        break;
    case 2:
        if (panm->move.direct == 3) {
            value = 1;
        }
        break;
    case 3:
        if (panm->move.direct == 2) {
            value = 1;
        }
        break;
    }

    return value;
}

/*
================
PANM_ResetTrans
================
*/
void PANM_ResetTrans(PANM *panm)
{
    panm->trans.end = panm->trans.cur = panm->plyr->p;
    panm->trans.total_frame = panm->trans.cur_frame = 0;
    SET_VECTOR(&panm->trans.delta, 0.0f, 0.0f, 0.0f);
    panm->trans.sw = 0;
    panm->trans.wait_frame = 0;
}

/*
================
PANM_SetTrans

Starts a movement to trans that takes the given number of frames. The distance is divided by the model's scale, which
PANM_ReflectRotation sets
================
*/
void PANM_SetTrans(PANM *panm, MagVec trans, int frame, int ptn)
{
    MagVec delta;

    panm->trans.end = trans;
    panm->trans.cur = panm->plyr->p;
    RwV3dSub(&delta, &panm->trans.end, &panm->trans.cur);
    RwV3dScale(&delta, &delta, 1.85f / (panm->plyr->save.height * 1.15f));

    panm->trans.total_frame = frame;
    panm->trans.cur_frame = 0;

    panm->trans.delta.x = delta.x / frame;
    panm->trans.delta.y = delta.y / frame;
    panm->trans.delta.z = delta.z / frame;
    panm->trans.sw = ptn;
    panm->trans.wait_frame = 0;
}

/*
================
PANM_ExecTrans

Moves mtx by one frame's part of the movement
================
*/
void PANM_ExecTrans(PANM *panm, MagMtx *mtx)
{
    MagVec v;
    MagVec *cur;
    MagVec delta;
    MagVec tmp;

    if (panm->trans.wait_frame > 0) {
        panm->trans.wait_frame--;
        return;
    }

    if (panm->trans.sw == 1) {
        tmp = PANM_GetCurPosition(panm);
        cur = &tmp;
    } else {
        cur = &panm->trans.cur;
        RwV3dAdd(cur, cur, &panm->trans.delta);
    }

    if (panm->trans.cur_frame >= panm->trans.total_frame) {
        SET_VECTOR(&panm->trans.delta, 0.0f, 0.0f, 0.0f);
        return;
    } else if (panm->trans.sw && panm->trans.cur_frame + 1 >= panm->trans.total_frame) {
        RwV3dSub(&delta, &panm->trans.end, &panm->trans.cur);
        RwV3dAdd(&delta, &delta, &panm->trans.delta);
        SET_VECTOR(&panm->trans.delta, 0.0f, 0.0f, 0.0f);

        panm->trans.cur_frame++;
    } else if (panm->trans.delta.z != 0.0f || panm->trans.delta.x != 0.0f || panm->trans.delta.y != 0.0f) {
        delta = panm->trans.delta;
        if (panm->trans.sw) {
            if ((panm->trans.delta.z > 0.0f && cur->z >= panm->trans.end.z) ||
                (panm->trans.delta.z < 0.0f && cur->z <= panm->trans.end.z)) {
                delta.z += panm->trans.end.z - panm->trans.cur.z;
                panm->trans.delta.z = 0.0f;
            }

            if ((panm->trans.delta.x > 0.0f && cur->x >= panm->trans.end.x) ||
                (panm->trans.delta.x < 0.0f && cur->x <= panm->trans.end.x)) {
                delta.x += panm->trans.end.x - panm->trans.cur.x;
                panm->trans.delta.x = 0.0f;
            }

            if ((panm->trans.delta.y > 0.0f && cur->y >= panm->trans.end.y) ||
                (panm->trans.delta.y < 0.0f && cur->y <= panm->trans.end.y)) {
                delta.y += panm->trans.end.y - panm->trans.cur.y;
                panm->trans.delta.y = 0.0f;
            }
        }
        panm->trans.cur_frame++;
    } else {
        SET_VECTOR(&panm->trans.delta, 0.0f, 0.0f, 0.0f);
        delta = panm->trans.delta;
        panm->trans.cur_frame = panm->trans.total_frame;
    }

    if (Magvec_GetSizeVectorXZ(&delta) < 0.0001f) {
        panm->trans.cur_frame = panm->trans.total_frame;
        SET_VECTOR(&panm->trans.delta, 0.0f, 0.0f, 0.0f);
        return;
    }

    if (panm->plyr->save.lefty) {
        delta.x = -delta.x;
    }
    if (panm->plyr->end == 0) {
        Magvec_RotateY(&v, &delta, 180.0f);
    } else {
        v = delta;
    }
    Magvec_RotateY(&v, &v, -panm->rot.cur * HAND_SIGN(panm->plyr));
    v.y = 0.0f;
    Magmtx_Translate(mtx, &v);
}

/*
================
PANM_ResetRotation
================
*/
void PANM_ResetRotation(PANM *panm)
{
    panm->rot.cur = panm->rot.end = panm->rot.delta = 0.0f;
    panm->rot.total_frame = panm->rot.cur_frame = 0;
}

/*
================
PANM_SetRotation

Starts a turn to rot, in degrees, that takes the given number of frames. Which way round a half turn goes depends on the
player's end, on rot, and on where the player or the ball is
================
*/
void PANM_SetRotation(PANM *panm, float rot, int frame)
{
    float delta;
    float dx;
    float sgn;

    panm->rot.end = UTL_Adj180(rot);
    sgn = END_SIGN(panm->plyr);

    delta = UTL_Adj180(panm->rot.end - panm->rot.cur);
    if (fabsf(delta) > 179.0f) {
        if (fabsf(panm->rot.end - 90.0f) < 1.0f) {
            // nothing under this test in the release; 2001, line 414: the same
        } else if (fabsf(panm->rot.end - -90.0f) < 1.0f) {
            sgn *= -1.0f;
        } else {
            dx = panm->plyr->p.x;
            if (panm->plyr->lock) {
                dx = panm->plyr->hit_p.x - dx;
            } else if (panm->plyr->is_turn) {
                dx = panm->plyr->ball->drop_p.x - dx;
            }
            if (dx <= 0.0f) {
                sgn *= -1.0f;
            }
        }
        delta = fabsf(delta) * sgn;
    }
    panm->rot.total_frame = frame;
    if (frame <= 0) {
        frame = 1;
    }
    panm->rot.cur_frame = 0;
    panm->rot.delta = delta / frame;
}

/*
================
PANM_ExecRotate

Turns mtx by one frame's part of the turn
================
*/
void PANM_ExecRotate(PANM *panm, MagMtx *mtx)
{
    float end;
    float rot2;

    if (panm->rot.cur != panm->rot.end) {
        rot2 = panm->rot.cur + panm->rot.delta;
        end = panm->rot.end;
        if (panm->rot.cur * end < 0.0f) {
            end += SIGN(panm->rot.cur) * 360.0f;
        }
        if (panm->rot.cur_frame == panm->rot.total_frame) {
            panm->rot.cur = panm->rot.end;
            panm->rot.delta = 0.0f;
        } else if ((end - panm->rot.cur) * (end - rot2) <= 0.0f) {
            panm->rot.cur = panm->rot.end;
            panm->rot.delta = 0.0f;
        } else {
            panm->rot.cur = UTL_Adj180(rot2);
            Magmtx_RotateY(mtx, panm->rot.delta * HAND_SIGN(panm->plyr));
        }

        panm->reset_correct_pos = TRUE;
        panm->rot.cur_frame++;
    } else {
        panm->rot.delta = 0.0f;
    }
}

/*
================
PANM_SetModelType
================
*/
void PANM_SetModelType(PANM *panm, int type)
{
    panm->model_type = type;
}

/*
================
PANM_AddTime

Advances the animations by time
================
*/
void PANM_AddTime(PANM *panm, float time)
{
    RhSkinAnimSkin *res;
    int i;
    int cur;
    int total;
    int i_time;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    total = panm->total;    // total, res and cur are set and never used
    for (i = 0; i < panm->model_type + 1; i++) {
        panm->cur = RhSkinAnimGetCurrentAnimFrame(panm->skin[i]);
        cur = panm->cur;

        res = RhSkinAnimAddTime(panm->skin[i], time);
        panm->cur = RhSkinAnimGetCurrentAnimFrame(panm->skin[i]);
        cur = panm->cur;
    }
}

/*
================
PANM_GetCurPosition

Returns the model's position, relative to the origin of the RenderWare world
================
*/
MagVec PANM_GetCurPosition(PANM *panm)
{
    MagVec *cur;
    MagVec tmp;

    cur = RaAtomicGetPos(panm->skin[0]->atomic);
    Rwutl_LocalTransform(&tmp, cur);

    return tmp;
}

/*
================
PANM_CheckMtxFlg

Returns 1 and clears the flag if init_mtx is set for this lod, else 0
================
*/
int PANM_CheckMtxFlg(PANM *panm, int lod)
{
    int mask;

    mask = 1 << lod;

    if (panm->init_mtx & mask) {
        panm->init_mtx ^= mask;
        return 1;
    } else {
        return 0;
    }
}

/*
================
PANM_SetBlendTime
================
*/
void PANM_SetBlendTime(PANM *panm, int start, int end, int trans)
{
    panm->blend.time[0] = start;
    panm->blend.time[1] = end;
    panm->blend.time[2] = trans;
}

/*
================
PANM_CheckBlendTime

Sets blend.type. Returns 1 at the start of the animation, 2 when no more than blend.time[1] is left of it, else 0
================
*/
int PANM_CheckBlendTime(PANM *panm)
{
    int value = 0;

    if (panm->blend_index < 0) {
        if (panm->blend.time[2] > 0) {
            panm->blend.type = 2;
            value = 0;
        } else {
            if (panm->cur == 0.0f) {
                panm->blend.type = 0;
                value = panm->blend.type + 1;
            }

            if (panm->total - panm->cur <= panm->blend.time[1]) {
                panm->blend.type = 1;
                value = panm->blend.type + 1;
            }
        }
    }

    return value;
}

/*
================
PANM_SetPosition

Sets both flags that PANM_CheckMtxFlg looks at
================
*/
void PANM_SetPosition(PANM *panm)
{
    MagVec tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    panm->init_mtx = 3;
}

/*
================
PANM_UpDataPosition

Moves the player to the model's position and sets the player's v to the difference
================
*/
void PANM_UpDataPosition(PANM *panm)
{
    MagVec tmp;

    tmp = PANM_GetCurPosition(panm);
    panm->plyr->pp = panm->plyr->p;
    panm->plyr->p = tmp;
    RwV3dSub(&panm->plyr->v, &panm->plyr->p, &panm->plyr->pp);
}

/*
================
PANM_DispDebugInfo

Works out the positions and directions of some bones. The release does nothing with them. That of December 2001 printed them
as a row of game_anm_shot_data (game_dat.c). id is its swing_frame
================
*/
void PANM_DispDebugInfo(PANM *panm, int id)
{
    float dist;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float z;
    float k;    // unused as well
    MagVec tmp1;
    MagVec tmp2;
    MagVec tmp3;
    MagVec v;
    MagVec p;
    MagVec vvv = { 0.0f, 0.0f, 1.0f };
    MagVec vvl = { 0.0f, 0.0f, 1.0f };
    MagVec vsr = { 0.0f, 0.0f, 1.0f };
    MagVec vsl = { 0.0f, 0.0f, 1.0f };
    RwFrame *frame;
    RwMatrix *mtx;
    RwMatrix mtx3;
    RwMatrix mtx2;

    z = -10.0f;    // not used

    frame = RhSkinFrameGetFrame(panm->skin[0], 8);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        SET_VECTOR(&tmp3, 0.465582f, 0.0f, 0.0f);
        RwV3dTransformPoints(&tmp3, &tmp3, 1, mtx);
        Rwutl_LocalTransform(&tmp1, &tmp3);
    }

    frame = RhSkinFrameGetFrame(panm->skin[0], 7);
    if (frame) {
        p = RwFrameGetMatrix(frame)->pos;
    }

    frame = RhSkinFrameGetFrame(panm->skin[0], 5);
    mtx3 = *RwFrameGetMatrix(frame);
    RwMatrixInvert(&mtx2, &mtx3);
    SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
    Magmtx_TransformRot(&mtx2, &vvv, &v);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        Rwutl_LocalTransform(&tmp2, &mtx->pos);
    }

    frame = RhSkinFrameGetFrame(panm->skin[0], 13);
    mtx3 = *RwFrameGetMatrix(frame);
    RwMatrixInvert(&mtx2, &mtx3);
    SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
    Magmtx_TransformRot(&mtx2, &vvl, &v);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        Rwutl_LocalTransform(&tmp3, &mtx->pos);
    }

    frame = RhSkinFrameGetFrame(panm->skin[0], 11);
    mtx3 = *RwFrameGetMatrix(frame);
    RwMatrixInvert(&mtx2, &mtx3);
    SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
    Magmtx_TransformRot(&mtx2, &vsr, &v);

    frame = RhSkinFrameGetFrame(panm->skin[0], 19);
    mtx3 = *RwFrameGetMatrix(frame);
    RwMatrixInvert(&mtx2, &mtx3);
    SET_VECTOR(&v, 0.0f, 0.0f, 1.0f);
    Magmtx_TransformRot(&mtx2, &vsl, &v);
    PANM_GetAnimName(panm->index);    // for the comment behind the printed row
}

/*
================
PANM_SetCorrectPosition

Stores the coordinates that PANM_CorrectPosition gives back to the player. Which ones depends on the animation
================
*/
void PANM_SetCorrectPosition(PANM *panm)
{
    float z;
    MagVec tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    z = 10.0f;    // not used

    switch (panm->index) {
    case 0:
        panm->correct_pos.x = panm->plyr->p.x;
        panm->correct_pos.y = panm->plyr->p.y;
        panm->correct_pos.z = panm->plyr->p.z;
        break;
    case 1:
    case 2:
    case 3:
        panm->correct_pos.x = panm->plyr->p.x;
        panm->correct_pos.y = panm->plyr->p.y;
        panm->correct_pos.z = panm->plyr->p.z;
        break;
    case 67:
    case 68:
        if (panm->plyr->stat != 2 || panm->plyr->lock) {
            break;
        }
        // fall through
    case 14:
    case 15:
    case 24:
    case 25:
    case 26:
    case 27:
    case 41:
    case 42:
    case 43:
    case 44:
    case 260:
    case 289:
        panm->correct_pos.z = panm->plyr->p.z;
        break;
    case 49:
        if (fabsf(panm->plyr->p.z) < 2.0f && panm->plyr->stat == 2) {
            panm->correct_pos.z = panm->plyr->p.z;
        }
        if (panm->plyr->stat != 2 || panm->move.direct != 2 || panm->plyr->lock) {
            break;
        }
        // fall through
    case 16:
    case 17:
    case 18:
    case 19:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
        panm->correct_pos.x = panm->plyr->p.x;
        break;
    }
}

/*
================
PANM_CorrectPosition

Gives the player the stored coordinates back, or takes the model's position when reset_correct_pos is set. Without the
reset, also keeps the player at least 0.5 away from z = 0
================
*/
void PANM_CorrectPosition(PANM *panm)
{
    MagVec tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int time;    // unused as well

    if (panm->reset_correct_pos) {
        PANM_UpDataPosition(panm);
        PANM_SetCorrectPosition(panm);
        panm->reset_correct_pos = FALSE;
    } else {
        switch (panm->index) {
        case 0:
            panm->plyr->p.x = panm->correct_pos.x;
            panm->plyr->p.y = panm->correct_pos.y;
            panm->plyr->p.z = panm->correct_pos.z;
            break;
        case 1:
        case 2:
        case 3:
            panm->plyr->p.x = panm->correct_pos.x;
            panm->plyr->p.y = panm->correct_pos.y;
            panm->plyr->p.z = panm->correct_pos.z;
            break;
        case 67:
        case 68:
            if (panm->plyr->stat != 2 || panm->plyr->lock) {
                break;
            }
            // fall through
        case 14:
        case 15:
        case 24:
        case 25:
        case 26:
        case 27:
        case 41:
        case 42:
        case 43:
        case 44:
        case 260:
        case 289:
            panm->plyr->p.z = panm->correct_pos.z;
            break;
        case 49:
            if (fabsf(panm->plyr->p.z) < 2.0f && fabsf(panm->correct_pos.z) < 2.0f && panm->plyr->stat == 2) {
                panm->plyr->p.z = panm->correct_pos.z;
            }
            if (panm->plyr->stat != 2 || panm->move.direct != 2 || panm->plyr->lock) {
                break;
            }
            // fall through
        case 16:
        case 17:
        case 18:
        case 19:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
            panm->plyr->p.x = panm->correct_pos.x;
            break;
        }

        if (fabsf(panm->plyr->p.z) < 0.5f) {
            panm->plyr->p.z = 0.5f * END_SIGN(panm->plyr);
        }
    }
}

/*
================
PANM_StopAll
================
*/
void PANM_StopAll(PANM *panm)
{
    int i;

    PANM_CorrectPosition(panm);

    for (i = 0; i < panm->model_type + 1; i++) {
        if (RhSkinAnimIsPlaying(panm->skin[i])) {
            RhSkinAnimStopAllAnims(panm->skin[i]);
        }
    }

    panm->blend.prev_index = panm->blend_index;
    panm->prev_index = panm->index;
    panm->index = panm->blend_index = -1;
    panm->play.wait = 0;
}

/*
================
PANM_Stop
================
*/
void PANM_Stop(PANM *panm, int index)
{
    u_char *name;
    int i;

    PANM_CorrectPosition(panm);

    for (i = 0; i < panm->model_type + 1; i++) {
        name = PANM_GetAnimName(index);
        RhSkinAnimStopAnim(panm->skin[i], name);
        if (panm->index == index) {
            panm->prev_index = panm->index;
            panm->index = -1;
            panm->play.wait = 0;
        }
        if (panm->blend_index == index) {
            panm->blend.prev_index = panm->blend_index;
            panm->blend.prev_index = panm->blend_index;    // twice in the original as well
            panm->blend_index = -1;
        }
    }
}

/*
================
panm_CallBack

Called at the end of an animation; data is its PANM
================
*/
RhSkinAnimSkin *panm_CallBack(RhSkinAnimSkin *animskin, RHSKINANIMDATA *skinanim, void *data)
{
    PANM *panm;
    PANM tmp;

    panm = &tmp;    // replaced at once, in the original as well

    panm = data;

    PANM_StopAll(panm);

    return animskin;
}

/*
================
PANM_Play
================
*/
void PANM_Play(PANM *panm, int index)
{
    u_char *name;
    int loop;
    int i;
    float start;
    float end;
    float weight;
    float speed;

    for (i = 0; i < panm->model_type + 1; i++) {
        name = PANM_GetAnimName(index);
        start = panm->play.start;
        end = panm->play.end;
        speed = panm->play.speed;
        weight = panm->play.weight;
        loop = panm->play.loop;    // not passed on

        RhSkinAnimDirectStartAnim(panm->skin[i], name, start, end, speed, weight, 0, 1);

        RhSkinAnimSetTerminateCallBack(panm->skin[i]->skinanimdata, panm_CallBack, panm);

        panm->loop_cnt = 0;
        panm->init_mtx |= 1 << i;
        panm->index = index;
        panm->total = RhSkinAnimGetTotalTime(panm->skin[i]);
        if (panm->index == 234) {
            panm->total = 380;
        }

        PANM_SetCorrectPosition(panm);
    }
}

/*
================
PANM_PlayBlend

Starts an animation next to the current one, for PANM_ExecBlend to blend them
================
*/
void PANM_PlayBlend(PANM *panm, int index)
{
    RHSKINANIMDATA *animdata;
    RHSKINANIMDATA *next;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u_char *name;
    int loop;    // unused as well
    int i;
    int j;    // unused as well

    if (panm->index == index) {
        return;
    }

    for (i = 0; i <= panm->model_type; i++) {
        animdata = panm->skin[i]->skinanimdata;
        if (animdata) {
            while (animdata->next) {
                RhSkinAnimDataDestroy(animdata->next, panm->skin[i]);
            }
        }

        name = PANM_GetAnimName(index);
        RhSkinAnimDirectStartAnim(panm->skin[i], name, 0.0f, 10000.0f, 0.0f, 0.0f, 0, 0);
        switch (panm->blend.type) {
        case 0:
            panm->blend.weight[0] = 1.0f;
            panm->blend.weight[1] = 1.0f / panm->blend.time[panm->blend.type];
            break;
        case 1:
            panm->blend.weight[0] = 1.0f / panm->blend.time[panm->blend.type];
            panm->blend.weight[1] = 1.0f;
        }
        panm->blend_index = index;
    }
}

/*
================
PANM_ExecBlend

Shifts the weights of the two animations by one step, and ends the blend when one of them has none left
================
*/
void PANM_ExecBlend(PANM *panm)
{
    int i;
    BOOL end_flag;

    for (i = 0; i <= panm->model_type; i++) {
        end_flag = FALSE;

        switch (panm->blend.type) {
        case 0:
        case 2:
            panm->blend.weight[0] -= 1.0f / panm->blend.time[panm->blend.type];
            panm->blend.weight[1] += 1.0f / panm->blend.time[panm->blend.type];
            break;
        case 1:
            panm->blend.weight[0] += 1.0f / panm->blend.time[panm->blend.type];
            panm->blend.weight[1] -= 1.0f / panm->blend.time[panm->blend.type];
            break;
        }
        if (panm->blend.weight[1] < 1.0f / panm->blend.time[panm->blend.type]) {
            panm->blend.weight[1] = 1.0f / panm->blend.time[panm->blend.type];
            end_flag = TRUE;
        }
        if (panm->blend.weight[0] < 1.0f / panm->blend.time[panm->blend.type]) {
            panm->blend.weight[0] = 1.0f / panm->blend.time[panm->blend.type];
            end_flag = TRUE;
        }

        if (panm->status == 4 && panm->shot.blend_index >= 0) {
            rhSkinAnimChangeWeight(panm->skin[i], PANM_GetAnimName(panm->shot.blend_index),
                                   panm->shot.weight * panm->blend.weight[1]);
        }
        rhSkinAnimChangeWeight(panm->skin[i], PANM_GetAnimName(panm->blend_index), panm->blend.weight[0]);
        rhSkinAnimChangeWeight(panm->skin[i], PANM_GetAnimName(panm->index), panm->blend.weight[1]);

        if (end_flag) {
            switch (panm->blend.type) {
            case 2:
                RhSkinAnimStopAnim(panm->skin[0], PANM_GetAnimName(panm->blend_index));
                panm->blend.time[2] = 0;
                panm->blend.prev_index = panm->blend_index;
                panm->blend_index = -1;
                break;
            case 0:
                PANM_Stop(panm, panm->blend_index);
                break;
            case 1:
                PANM_StopAll(panm);
                break;
            }
        }
    }
}

/*
================
PANM_Transform

Goes over to another animation, with the current one blending out
================
*/
void PANM_Transform(PANM *panm, int index)
{
    RHSKINANIMDATA *animdata;
    RHSKINANIMDATA *next;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RHSKINANIMDATA *tmp;    // unused as well
    RHSKINANIMDATA t;    // unused as well
    u_char *name;
    int loop;
    int i;
    float start;
    float end;
    float weight;
    float speed;

    if (panm->index == index || index < 0) {
        return;
    }

    PANM_CorrectPosition(panm);

    for (i = 0; i <= panm->model_type; i++) {
        animdata = panm->skin[i]->skinanimdata;
        if (animdata) {
            while (animdata->next) {
                RhSkinAnimDataDestroy(animdata->next, panm->skin[i]);
            }
        } else {
            PANM_Play(panm, index);
        }

        rhSkinAnimChangeSpeed(panm->skin[i], PANM_GetAnimName(panm->index), 0.0f);

        name = PANM_GetAnimName(index);
        start = panm->play.start;
        end = panm->play.end;
        speed = panm->play.speed;
        weight = panm->play.weight;
        loop = panm->play.loop;    // not passed on

        rhSkinAnimTransAnim(panm->skin[i], name, start, end, speed, weight, 0, 1);

        panm->loop_cnt = 0;
        panm->init_mtx |= 1 << i;
        panm->blend_index = panm->index;
        panm->index = index;
        panm->total = RhSkinAnimGetTotalTime(panm->skin[i]);
        if (panm->index == 234) {
            panm->total = 380;
        }

        RhSkinAnimSetTerminateCallBack(panm->skin[i]->skinanimdata, panm_CallBack, panm);

        panm->blend.type = 2;

        switch (panm->blend.type) {
        case 0:
        case 2:
            panm->blend.weight[0] = 1.0f;
            panm->blend.weight[1] = 0.0f;
            break;
        case 1:
            panm->blend.weight[0] = 1.0f / panm->blend.time[panm->blend.type];
            panm->blend.weight[1] = 0.0f;
        }
    }
    PANM_SetCorrectPosition(panm);
}

/*
================
PANM_ReflectRotation

Sets the model's matrix from the player's position, end, height and hand, and from the rotation
================
*/
void PANM_ReflectRotation(PANM *panm)
{
    PLYR *plyr;
    RhSkinAnimSkin *skin;
    RwFrame *frame;
    RwMatrix *mtx;
    MagVec v;
    float scale;

    plyr = panm->plyr;
    skin = panm->skin[0];
    frame = RpAtomicGetFrame(skin->atomic);
    if (frame) {
        mtx = RwFrameGetMatrix(frame);
        if (mtx) {
            Magmtx_InitMatrix(mtx);
            UTL_WorldTranslate(mtx);
            Magmtx_Translate(mtx, &plyr->p);
            if (plyr->end == 0) {
                Magmtx_RotateY(mtx, panm->rot.cur + 180.0f);
            } else {
                Magmtx_RotateY(mtx, panm->rot.cur);
            }
            scale = plyr->save.height / 1.85f * 1.15f;
            SET_VECTOR(&v, scale * HAND_SIGN(plyr), scale, scale);
            Magmtx_ScaleV(mtx, &v);
            RwMatrixUpdate(mtx);
            RwFrameUpdateObjects(frame);
        }
    }
}

/*
================
PANM_SetRotationImm

Turns the player to rot at once
================
*/
void PANM_SetRotationImm(PANM *panm, float rot)
{
    PANM_ResetRotation(panm);
    panm->rot.cur = panm->rot.end = rot;
    PANM_ReflectRotation(panm);
}
