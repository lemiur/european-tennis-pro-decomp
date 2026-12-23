// lgt.c -- lights: a table of RenderWare lights with their positions, directions and colours
//
// The functions that need a light in use stop the game in an endless loop if it isn't.

// RULE-EXCEPTION: R25, the original called Magmtx_RotateY without a prototype (see LGT_SetDirPos). functions.h has one, so
// the function gets another name while the headers are read
#define Magmtx_RotateY Magmtx_RotateY_with_prototype
#include "common.h"
#undef Magmtx_RotateY

Lgt lgt_ary[64];

/*
================
LGT_InitMdul
================
*/
void LGT_InitMdul(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        lgt_ary[i].use = 0;
    }
}

/*
================
LGT_CreateAmbient

Returns NULL if there is no free slot or no light could be made. In the second case the slot stays taken
================
*/
Lgt *LGT_CreateAmbient(RpWorld *world)
{
    Lgt *lgt;

    lgt = LGT_GetLightBuf();
    if (lgt) {
        lgt->use = 1;
        lgt->rp_lgt = RpLightCreate(rpLIGHTAMBIENT);
        if (!lgt->rp_lgt) {
            return NULL;
        }
        lgt->frame = NULL;
        RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
        LGT_SetColor(lgt, 1.0f, 1.0f, 1.0f);
        if (world) {
            RpWorldAddLight(world, lgt->rp_lgt);
        }
    }
    return lgt;
}

/*
================
LGT_CreateDirectional

Makes a white light with the direction (0, -1, 0). Returns NULL if something could not be made
================
*/
Lgt *LGT_CreateDirectional(RpWorld *world)
{
    Lgt *lgt;

    lgt = LGT_GetLightBuf();
    if (!lgt) {
        return NULL;
    }
    lgt->rp_lgt = RpLightCreate(rpLIGHTDIRECTIONAL);
    if (!lgt->rp_lgt) {
        return NULL;
    }
    lgt->frame = RwFrameCreate();
    if (!lgt->frame) {
        RpLightDestroy(lgt->rp_lgt);
        return NULL;
    }
    lgt->use = 1;
    RwFrameSetIdentity(lgt->frame);
    RpLightSetFrame(lgt->rp_lgt, lgt->frame);
    RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
    LGT_SetColor(lgt, 1.0f, 1.0f, 1.0f);
    SET_VECTOR(&lgt->v, 0.0f, -1.0f, 0.0f);
    LGT_SetDirPos(lgt, &lgt->v, NULL);
    if (world) {
        RpWorldAddLight(world, lgt->rp_lgt);
    }

    return lgt;
}

/*
================
LGT_CreatePoint

Makes a white light one unit above the origin. Returns NULL if something could not be made
================
*/
Lgt *LGT_CreatePoint(RpWorld *world)
{
    Lgt *lgt;

    lgt = LGT_GetLightBuf();
    if (!lgt) {
        return NULL;
    }
    lgt->rp_lgt = RpLightCreate(rpLIGHTPOINT);
    if (!lgt->rp_lgt) {
        return NULL;
    }
    lgt->frame = RwFrameCreate();
    if (!lgt->frame) {
        RpLightDestroy(lgt->rp_lgt);
        return NULL;
    }
    lgt->use = 1;
    RwFrameSetIdentity(lgt->frame);
    RpLightSetFrame(lgt->rp_lgt, lgt->frame);
    RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
    LGT_SetColor(lgt, 1.0f, 1.0f, 1.0f);
    SET_VECTOR(&lgt->p, 0.0f, 1.0f, 0.0f);
    LGT_SetDirPos(lgt, NULL, &lgt->p);
    if (world) {
        RpWorldAddLight(world, lgt->rp_lgt);
    }

    return lgt;
}

/*
================
LGT_Destroy
================
*/
void LGT_Destroy(Lgt *lgt)
{
    if (lgt->use) {
        RpWorldRemoveLight(RpLightGetWorld(lgt->rp_lgt), lgt->rp_lgt);
        if (lgt->frame) {
            RwFrameDestroy(lgt->frame);
            lgt->frame = NULL;
        }
        RpLightDestroy(lgt->rp_lgt);
        lgt->rp_lgt = NULL;
        lgt->use = 0;
    }
}

/*
================
LGT_DestroyAll
================
*/
void LGT_DestroyAll(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        LGT_Destroy(&lgt_ary[i]);
    }
}

/*
================
LGT_TermMdul
================
*/
void LGT_TermMdul(void)
{
    LGT_DestroyAll();
}

/*
================
LGT_GetLightBuf

Returns the first free slot, or NULL. The caller marks it as used
================
*/
Lgt *LGT_GetLightBuf(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (!lgt_ary[i].use) {
            return &lgt_ary[i];
        }
    }
    return NULL;
}

/*
================
LGT_SetDirPos

Puts the light at pos, or at the origin if pos is NULL, and turns it to dir unless that is NULL
================
*/
void LGT_SetDirPos(Lgt *lgt, MagVec *dir, MagVec *pos)
{
    RwV3d v;
    RwMatrix *mtx;

    if (!lgt->use) {
        for (;;) {
        }
    }
    mtx = RwFrameGetMatrix(lgt->frame);
    if (mtx) {
        Magmtx_InitMatrix(mtx);
        if (pos) {
            v = *pos;
        } else {
            SET_VECTOR(&v, 0.0f, 0.0f, 0.0f);
        }
        Magmtx_Translate(mtx, &v);
        if (dir) {
            RwV3dScale(&v, dir, -1.0f);
            Magmtx_TurnVMatrix(mtx, &v);
            // BUG: without a prototype, 180 is passed as an int in $a1. Magmtx_RotateY expects a float in $f12 and turns
            // by whatever is there
            Magmtx_RotateY(mtx, 180);
        }
        RwMatrixUpdate(mtx);
        RwFrameUpdateObjects(lgt->frame);
    }
}

/*
================
LGT_SetDir

Turns the light to (x, y, z), which can have any length, and moves it to the origin
================
*/
void LGT_SetDir(Lgt *lgt, float x, float y, float z)
{
    MagVec v;

    if (!lgt->use) {
        for (;;) {
        }
    }
    SET_VECTOR(&v, x, y, z);
    Magvec_NormalVector(&v, &v);
    LGT_SetDirPos(lgt, &v, NULL);
}

/*
================
LGT_SetColor

The components go from 0 to 1. lgt->col keeps them as bytes
================
*/
void LGT_SetColor(Lgt *lgt, float r, float g, float b)
{
    RwRGBAReal col;

    if (!lgt->use) {
        for (;;) {
        }
    }
    col.red = r;
    col.green = g;
    col.blue = b;
    col.alpha = 1.0f;
    RpLightSetColor(lgt->rp_lgt, &col);
    lgt->col.alpha = 255;
    lgt->col.red = (int) (r * 255.0f);
    lgt->col.green = (int) (g * 255.0f);
    lgt->col.blue = (int) (b * 255.0f);
}

/*
================
LGT_ReflectColor

Gives the RenderWare light the colour in lgt->col
================
*/
void LGT_ReflectColor(Lgt *lgt)
{
    RwRGBAReal col;

    if (!lgt->use) {
        for (;;) {
        }
    }
    col.red = lgt->col.red / 255.0f;
    col.green = lgt->col.green / 255.0f;
    col.blue = lgt->col.blue / 255.0f;
    col.alpha = 1.0f;
    RpLightSetColor(lgt->rp_lgt, &col);
}

/*
================
LGT_Disable
================
*/
void LGT_Disable(Lgt *lgt)
{
    if (lgt->use) {
        if (lgt->rp_lgt) {
            RpLightSetFlags(lgt->rp_lgt, 0);
        }
    } else {
        for (;;) {
        }
    }
}

/*
================
LGT_Enable
================
*/
void LGT_Enable(Lgt *lgt)
{
    if (lgt->use) {
        if (lgt->rp_lgt) {
            RpLightSetFlags(lgt->rp_lgt, rpLIGHTLIGHTATOMICS);
        }
    } else {
        for (;;) {
        }
    }
}

/*
================
LGT_DisableAll
================
*/
void LGT_DisableAll(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (lgt_ary[i].use) {
            LGT_Disable(&lgt_ary[i]);
        }
    }
}
