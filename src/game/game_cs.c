// game_cs.c -- the effects between two scenes
//
// The last picture of the old scene is captured (cap_raster, and cap_spr as a sprite), and an effect takes it away from above
// the new one. Each effect gets k, which falls from 1 to 0.

// RULE-EXCEPTION: R25, the original called Magmtx_RotateY, UTL_GetCamScale and UTL_Adj180 without a prototype: in
// game_SprCSAlgRotateY360 and game_SprCSAlgRotateY90 floats go to them as doubles, and the results of the last two are taken
// for ints. functions.h has prototypes, so the functions get another name while the headers are read
#define Magmtx_RotateY Magmtx_RotateY_with_prototype
#define UTL_GetCamScale UTL_GetCamScale_with_prototype
#define UTL_Adj180 UTL_Adj180_with_prototype
#include "common.h"
#undef Magmtx_RotateY
#undef UTL_GetCamScale
#undef UTL_Adj180

/*
================
game_SprCSAlgRotateWiper

A hand that turns once round the middle of the screen wipes the old picture away. The alpha of the frame buffer says where the
old picture is still drawn: 255 in the fan of triangles, 0 elsewhere
================
*/
void game_SprCSAlgRotateWiper(Game *game, Tsk *tsk, float k)
{
    RwIm2DVertex v2d[7];
    float ang;
    float x;
    float y;
    int i;
    int s;
    static float base_pos[7][2] = {
        { 320.0f, 256.0f },
        { 320.0f, 0.0f },
        { 640.0f, 0.0f },
        { 640.0f, 512.0f },
        { 0.0f, 512.0f },
        { 0.0f, 0.0f },
        { 320.0f, 0.0f }
    };

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 0);
    for (i = 0; i < 7; i++) {
        SET_VECTOR(&v2d[i].u.els.scrVertex, base_pos[i][0], base_pos[i][1], 0.0f);
    }
    k = 1.0f - k;
    ang = k * 360.0f + 90.0f;
    x = cosf(DEG2RAD(ang)) * 320.0f;
    y = -(sinf(DEG2RAD(ang)) * 256.0f);
    if (ang < 125.0f) {
        s = 6;
    } else if (ang < 215.0f) {
        y *= -320.0f / x;
        x = -320.0f;
        s = 5;
    } else if (ang < 305.0f) {
        x *= 256.0f / y;
        y = 256.0f;
        s = 4;
    } else if (ang < 395.0f) {
        y *= 320.0f / x;
        x = 320.0f;
        s = 3;
    } else {
        x *= -256.0f / y;
        y = -256.0f;
        s = 2;
    }
    SET_VECTOR(&v2d[s].u.els.scrVertex, x + 320.0f, y + 256.0f, 0.0f);
    Spr_SetBoxCol(v2d, 0, 0, 0, 255, s + 1);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, s + 1);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
}

/*
================
game_SprCSAlgExpandRect

The new picture appears in a rectangle that grows from the middle
================
*/
void game_SprCSAlgExpandRect(Game *game, Tsk *tsk, float k)
{
    float w;
    float h;

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 255);
    k = 1.0f - k;
    w = k * 320.0f;
    h = k * 256.0f;
    Spr_DrawBoxFill(320.0f - w, 256.0f - h, 0.0f, w * 2.0f, h * 2.0f, 0, 0, 0, 0);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
}

/*
================
game_SprCSAlgSlide8Rect

Eight upright strips of the old picture leave to the left, one after the other
================
*/
void game_SprCSAlgSlide8Rect(Game *game, Tsk *tsk, float k)
{
    static SprInfo spr[8];
    float x;
    float d;
    float ik;
    int i;

    if (tsk->stat == 0) {
        for (i = 0; i < 8; i++) {
            spr[i] = *game->cap_spr;
            spr[i].u = i * 64;
            spr[i].v = 0.0f;
            spr[i].w = 64.0f;
            spr[i].h = 512.0f;
        }
        tsk->stat++;
    }
    Spr_SetDefaultRenderState();
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);
    ik = 1.0f - k;
    for (i = 0; i < 8; i++) {
        x = i * 80;
        d = MAX(0.0f, ik - i / 16.0f);
        x -= d * 2.0f * 640.0f;
        Spr_ScaleSpr(&spr[i], x, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
    }
}

/*
================
game_SprCSAlgGridExpand

The new picture appears in seven rectangles that grow to the right, laid like bricks in three rows
================
*/
void game_SprCSAlgGridExpand(Game *game, Tsk *tsk, float k)
{
    float x;
    float y;
    float w;
    float h;
    int i;
    static float tbl[7][2] = {
        { 0.0f, 0.0f },
        { 320.0f, 0.0f },
        { -160.0f, 180.0f },
        { 160.0f, 180.0f },
        { 480.0f, 180.0f },
        { 0.0f, 360.0f },
        { 320.0f, 360.0f }
    };

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 255);
    k = 1.0f - k;
    h = 180.0f;
    for (i = 0; i < 7; i++) {
        x = tbl[i][0];
        y = tbl[i][1];
        w = k * 320.0f;
        if (x + w > 0.0f) {
            if (x < 0.0f) {
                w += x;
                x = 0.0f;
            }
            Spr_DrawBoxFill(x, y, 0.0f, w, h, 0, 0, 0, 0);
        }
    }
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
}

/*
================
game_SprCSAlgRotReductionGrid

The old picture falls into 4 x 3 tiles, which turn once and shrink
================
*/
void game_SprCSAlgRotReductionGrid(Game *game, Tsk *tsk, float k)
{
    static SprInfo spr[12];
    float x;
    float y;
    float d;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float ik;
    float ang;
    int i;

    if (tsk->stat == 0) {
        for (i = 0; i < 12; i++) {
            spr[i] = *game->cap_spr;
            spr[i].u = (i & 3) * 128;
            spr[i].v = i / 4 * 86;
            spr[i].w = 128.0f;
            spr[i].h = 86.0f;
        }
        tsk->stat++;
    }
    Spr_SetDefaultRenderState();
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);
    ik = 1.0f - k;
    ang = ik * 360.0f;
    for (i = 0; i < 12; i++) {
        x = (i & 3) * 160 + 80;
        y = i / 4 * 150 + 75;
        Spr_RotScaleSpr(&spr[i], x, y, 0.1f, 64.0f, 43.0f, k, k * 2.0f, 64.0f, 43.0f, ang, 0, 255);
    }
}

/*
================
game_SprCSAlgRotateY360

The old picture turns once about its upright axis and goes away from the camera. Not used

BUG: without prototypes, the float results of UTL_GetCamScale and UTL_Adj180 are read as ints from the wrong register, and
UTL_GetCamScale doesn't get its 1.0
================
*/
void game_SprCSAlgRotateY360(Game *game, Tsk *tsk, float k)
{
    static RwIm3DVertex v3d[4];
    static MagVec vert[2][4] = {
        {
            { 320.0f, 256.0f, 0.0f },
            { 320.0f, -256.0f, 0.0f },
            { -320.0f, 256.0f, 0.0f },
            { -320.0f, -256.0f, 0.0f }
        },
        {
            { 320.0f, 256.0f, 0.0f },
            { -320.0f, 256.0f, 0.0f },
            { 320.0f, -256.0f, 0.0f },
            { -320.0f, -256.0f, 0.0f }
        }
    };
    MagMtx mtx;
    MagVec p;
    MagVec v;
    Cam *cam;
    float ik;
    float ang;
    float z;
    float zk;
    int i;
    int j;

    cam = CAM_GetCurrent();
    ik = 1.0f - k;
    ang = ik * 355.0f;
    z = UTL_GetCamScale(1.0) / 100;

    Magmtx_InitMatrix(&mtx);
    p = *RpWorldGetOrigin(Rwutl_GetWorld());
    Magmtx_Translate(&mtx, &p);
    Magmtx_Translate(&mtx, &cam->p);
    Magmtx_RotateZXY(&mtx, &cam->r);
    if (k < 0.01f) {
        return;
    } else {
        SET_VECTOR(&p, 0.0f, 0.0f, z / k);
        Magmtx_Translate(&mtx, &p);
    }

    Magmtx_RotateY(&mtx, -ang);
    zk = 0.01f;
    SET_VECTOR(&v, zk, zk * 1.1f, zk);
    Magmtx_ScaleV(&mtx, &v);
    j = UTL_Adj180(ang + 90.0f) >= 0.0f ? 0 : 1;
    for (i = 0; i < 4; i++) {
        Magmtx_Transform(&mtx, &v, &vert[j][i]);
        RwIm3DVertexSetPos(&v3d[i], v.x, v.y, v.z);
        if (j == 0) {
            RwIm3DVertexSetU(&v3d[i], i < 2 ? 0.0f : 1.0f);
            RwIm3DVertexSetV(&v3d[i], i & 1 ? 1.0f : 0.0f);
        } else {
            RwIm3DVertexSetU(&v3d[i], i & 1 ? 1.0f : 0.0f);
            RwIm3DVertexSetV(&v3d[i], i < 2 ? 0.0f : 1.0f);
        }
        RwIm3DVertexSetRGBA(&v3d[i], 255, 255, 255, 255);
    }
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, game->cap_raster);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    if (RwIm3DTransform(v3d, 4, NULL, rwIM3D_VERTEXUV)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    }
    RwIm3DEnd();
}

/*
================
game_SprCSAlgRotateY90

The old picture turns by 90 degrees about its upright axis, until only its edge would be seen. Not used

BUG: UTL_GetCamScale is called without a prototype, as in game_SprCSAlgRotateY360
================
*/
void game_SprCSAlgRotateY90(Game *game, Tsk *tsk, float k)
{
    static RwIm3DVertex v3d[4];
    static MagVec vert[4] = {
        { 320.0f, 256.0f, 0.0f },
        { 320.0f, -256.0f, 0.0f },
        { -320.0f, 256.0f, 0.0f },
        { -320.0f, -256.0f, 0.0f }
    };
    MagMtx mtx;
    MagVec p;
    MagVec v;
    Cam *cam;
    float ik;
    float ang;
    float z;
    float zk;
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    cam = CAM_GetCurrent();
    ik = 1.0f - k;
    ang = ik * 90.0f;
    z = UTL_GetCamScale(1.0) / 100;

    Magmtx_InitMatrix(&mtx);
    p = *RpWorldGetOrigin(Rwutl_GetWorld());
    Magmtx_Translate(&mtx, &p);
    Magmtx_Translate(&mtx, &cam->p);
    Magmtx_RotateZXY(&mtx, &cam->r);
    SET_VECTOR(&p, 0.0f, 0.0f, z);
    Magmtx_Translate(&mtx, &p);
    Magmtx_RotateY(&mtx, -ang);
    zk = 0.01f;
    SET_VECTOR(&v, zk, zk * 1.1f, zk);
    Magmtx_ScaleV(&mtx, &v);
    for (i = 0; i < 4; i++) {
        Magmtx_Transform(&mtx, &v, &vert[i]);
        RwIm3DVertexSetPos(&v3d[i], v.x, v.y, v.z);
        RwIm3DVertexSetU(&v3d[i], i < 2 ? 0.0f : 1.0f);
        RwIm3DVertexSetV(&v3d[i], i & 1 ? 1.0f : 0.0f);
        RwIm3DVertexSetRGBA(&v3d[i], 255, 255, 255, 255);
    }
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *) rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *) FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, game->cap_raster);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) FALSE);
    if (RwIm3DTransform(v3d, 4, NULL, rwIM3D_VERTEXUV)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    }
    RwIm3DEnd();
}

/*
================
game_SprCSAlgSplit4Rect

The four quarters of the old picture shrink towards the corners of the screen
================
*/
void game_SprCSAlgSplit4Rect(Game *game, Tsk *tsk, float k)
{
    static SprInfo spr[4];
    float x;
    float y;
    float ik;
    int i;

    if (tsk->stat == 0) {
        for (i = 0; i < 4; i++) {
            spr[i] = *game->cap_spr;
            spr[i].u = i & 1 ? 256.0f : 0.0f;
            spr[i].v = i >= 2 ? 256.0f : 0.0f;
            spr[i].w = 256.0f;
            spr[i].h = 256.0f;
        }
        tsk->stat++;
    }
    Spr_SetDefaultRenderState();
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);
    ik = 1.0f - k;
    for (i = 0; i < 4; i++) {
        x = y = 0.0f;
        if (i & 1) {
            x = ik * 320.0f + 320.0f;
        }
        if (i >= 2) {
            y = ik * 256.0f + 256.0f;
        }
        Spr_ScaleSpr(&spr[i], x, y, 0.1f, 0.0f, 0.0f, k, k * 2.0f, 0, 255);
    }
}

/*
================
game_SprCSAlgAlphaDiagonal

The old picture fades out along the diagonal from the upper left to the lower right corner
================
*/
void game_SprCSAlgAlphaDiagonal(Game *game, Tsk *tsk, float k)
{
    RwIm2DVertex v2d[4];
    float alpha;
    int i;

    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *) TRUE);
    Spr_SetBoxVert(v2d, 0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 4);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            alpha = k * 2.0f - 1.0f;
        } else if (i == 2) {
            alpha = k * 2.0f;
        } else {
            alpha = k * 2.0f - 0.5f;
        }
        alpha = MIN(1.0f, MAX(0.0f, alpha)) * 255.0f;
        RwIm2DVertexSetIntRGBA(&v2d[i], 0, 0, 0, alpha);
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
}

/*
================
game_SprCSAlgRotateBorderLine

The old picture is cut off by a line that turns round the upper left corner, from the top edge to the left one
================
*/
void game_SprCSAlgRotateBorderLine(Game *game, Tsk *tsk, float k)
{
    RwIm2DVertex v2d[4];
    float ang;
    float x;
    float y;

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDZERO);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDONE);
    Spr_DrawBoxFill(0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 0, 0, 0, 0);
    k = 1.0f - k;
    ang = k * -90.0f;

    Spr_SetBoxVert(v2d, 0.0f, 0.0f, 0.0f, 640.0f, 512.0f, 4);
    x = cosf(DEG2RAD(ang)) * 640.0f;
    y = sinf(DEG2RAD(ang)) * -512.0f;
    if (ang > -35.0f) {
        y *= 640.0f / x;
        x = 640.0f;
    } else {
        x *= 512.0f / y;
        y = 512.0f;
        SET_VECTOR(&v2d[2].u.els.scrVertex, 0.0f, 512.0f, 0.0f);
    }
    SET_VECTOR(&v2d[1].u.els.scrVertex, x, y, 0.0f);
    Spr_SetBoxCol(v2d, 0, 0, 0, 255, 4);
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, v2d, 4);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *) rwBLENDDESTALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *) rwBLENDINVDESTALPHA);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 255);
}

/*
================
game_SprCSAlgCrossFade

The old picture fades out
================
*/
void game_SprCSAlgCrossFade(Game *game, Tsk *tsk, float k)
{
    int alpha;

    alpha = (int) (k * 255.0f);
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, alpha);
}

/*
================
game_SprCSAlgFrameBlur

Half of the last picture stays over the new one
================
*/
void game_SprCSAlgFrameBlur(Game *game, Tsk *tsk, float k)
{
    Spr_ScaleSpr(game->cap_spr, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 2.0f, 0, 128);
}

/*
================
game_SprCSTskChangeScene

Runs the effect work[0] for work[2] frames, at the speed work[1]
================
*/
void game_SprCSTskChangeScene(Tsk *tsk)
{
    Game *game;
    float k;
    int alpha;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int del_time;
    GameSprCSAlgFunc *func_tbl[] = {
        game_SprCSAlgRotateWiper, game_SprCSAlgExpandRect, game_SprCSAlgSlide8Rect, game_SprCSAlgGridExpand,
        game_SprCSAlgRotReductionGrid, game_SprCSAlgCrossFade, game_SprCSAlgCrossFade, game_SprCSAlgSplit4Rect,
        game_SprCSAlgAlphaDiagonal, game_SprCSAlgRotateBorderLine, game_SprCSAlgCrossFade, game_SprCSAlgFrameBlur
    };

    if (tsk->stat == -2 || tsk->stat == -1) {
        TSK_DelSelf(tsk);
        return;
    }

    if (tsk->work[2] == 0.0f) {
        tsk->work[2] = 60.0f;
    }
    del_time = (int) (tsk->work[2] / tsk->work[1]);
    if (tsk->timer > del_time) {
        TSK_DelSelf(tsk);
        return;
    }

    game = tsk->ptr;
    k = ((float) del_time - tsk->timer) / del_time;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *) rwFILTERLINEAR);
    func_tbl[(int) tsk->work[0]](game, tsk, k);
}

/*
================
game_SetChangeSceneTsk

Has this picture captured and starts the change from it to the next one. work[0] is the effect, work[2] its length in frames
at the speed work[1]
================
*/
void game_SetChangeSceneTsk(Game *game)
{
    Tsk *tsk;

    TSK_FuncDel(game_SprCSTskChangeScene);
    tsk = TSK_Set(4, game_SprCSTskChangeScene);
    if (!tsk) {
        return;
    }
    tsk->ptr = game;
    game->capture_timer = 1;

    if (game->next_phase == 33 || game->scene_change == 2) {
        tsk->work[0] = 9.0f;
        tsk->work[2] = 15.0f;
    } else if (game->next_phase == 32) {
        tsk->work[0] = 10.0f;
        tsk->work[2] = 15.0f;
    } else if (game->game_mode == 0) {
        tsk->work[0] = 10.0f;
        tsk->work[2] = 15.0f;
    } else if (game->phase == 30) {
        tsk->work[0] = 10.0f;
        tsk->work[2] = 30.0f;
    } else if (game->next_phase == 29) {
        tsk->work[0] = 8.0f;
        tsk->work[2] = 30.0f;
    } else if (game->next_phase < 0 || game->frame_blur_sw) {
        tsk->work[0] = 11.0f;
        tsk->work[2] = 10.0f;
        game->capture_timer = 9;
        game->frame_blur_sw = 0;
    } else {
        tsk->work[0] = game->cs_alg_no;
        tsk->work[2] = 30.0f;
        game->cs_alg_no = (game->cs_alg_no + 1) % 8;
    }
    tsk->work[1] = 1.0f;
}

/*
================
game_SprCSDelChangeSceneTsk
================
*/
void game_SprCSDelChangeSceneTsk(void)
{
    TSK_FuncDel(game_SprCSTskChangeScene);
}

/*
================
game_IsSkipSceneOk

Returns 1 if neither a change of scene nor the advice is on the screen, so that a scene may be skipped
================
*/
BOOL game_IsSkipSceneOk(void)
{
    if (TSK_FuncSearch(game_SprCSTskChangeScene, 0)) {
        return 0;
    } else if (TSK_FuncSearch(game_SprAdviceTsk, 0)) {
        return 0;
    } else {
        return 1;
    }
}
