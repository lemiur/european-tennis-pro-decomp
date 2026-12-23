// magmtx.c -- matrices: RenderWare's matrix functions with angles in degrees

#include "common.h"

static const MagVec xAxis = { 1.0f, 0.0f, 0.0f };
static const MagVec yAxis = { 0.0f, 1.0f, 0.0f };
static const MagVec zAxis = { 0.0f, 0.0f, 1.0f };

/*
================
Magmtx_InitMatrix
================
*/
void Magmtx_InitMatrix(MagMtx *mtx)
{
    RwMatrixSetIdentity(mtx);
}

/*
================
Magmtx_RotateX

The functions of this group put their operation before what matrix already does
================
*/
void Magmtx_RotateX(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &xAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_RotateY
================
*/
void Magmtx_RotateY(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &yAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_RotateZ
================
*/
void Magmtx_RotateZ(MagMtx *matrix, float angle)
{
    RwMatrixRotate(matrix, &zAxis, angle, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_RotateZXY

A point is turned around z first, then x, then y
================
*/
void Magmtx_RotateZXY(MagMtx *matrix, MagVec *r)
{
    RwMatrixRotate(matrix, &yAxis, r->y, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &xAxis, r->x, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &zAxis, r->z, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_Rotate
================
*/
void Magmtx_Rotate(MagMtx *matrix, MagVec *axis, float angle)
{
    RwMatrixRotate(matrix, axis, angle, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_Translate
================
*/
void Magmtx_Translate(MagMtx *matrix, MagVec *v)
{
    RwMatrixTranslate(matrix, v, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_ScaleV
================
*/
void Magmtx_ScaleV(MagMtx *matrix, MagVec *v)
{
    RwMatrixScale(matrix, v, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_Scale
================
*/
void Magmtx_Scale(MagMtx *matrix, float k)
{
    MagVec v;

    SET_VECTOR(&v, k, k, k);
    RwMatrixScale(matrix, &v, rwCOMBINEPRECONCAT);
}

/*
================
Magmtx_Multiply
================
*/
void Magmtx_Multiply(MagMtx *dst, MagMtx *src1, MagMtx *src2)
{
    MagMtx tmp_mtx;

    RwMatrixMultiply(&tmp_mtx, src1, src2);
    *dst = tmp_mtx;
}

/*
================
Magmtx_GetTranslate
================
*/
void Magmtx_GetTranslate(MagMtx *mtx, MagVec *dst)
{
    *dst = *RwMatrixGetPos(mtx);
}

/*
================
Magmtx_Transform
================
*/
void Magmtx_Transform(MagMtx *mtx, MagVec *dst, MagVec *src)
{
    if (dst != src) {
        *dst = *src;
    }
    RwV3dTransformPoints(dst, dst, 1, mtx);
}

/*
================
Magmtx_TransformRot

Magmtx_Transform without the translation
================
*/
void Magmtx_TransformRot(MagMtx *mtx, MagVec *dst, MagVec *src)
{
    if (dst != src) {
        *dst = *src;
    }
    RwV3dTransformVectors(dst, dst, 1, mtx);
}

/*
================
Magmtx_GetMatrixAngle

Sets dst to the angles with which Magmtx_RotateZXY gives the rotation of mtx, in degrees
================
*/
void Magmtx_GetMatrixAngle(MagMtx *mtx, MagVec *dst)
{
    MagVec *p0;
    MagVec *p1;
    MagVec *p2;
    MagVec otr;
    RwReal xz;
    MagMtx mtx2;
    float inr;

    p0 = &mtx->at;
    xz = Magvec_GetSizeVectorXZ(p0);
    dst->x = -RAD2DEG(atan2f(p0->y, xz));
    dst->y = RAD2DEG(atan2f(p0->x, p0->z));
    p1 = &mtx->up;
    Magmtx_InitMatrix(&mtx2);
    Magmtx_RotateY(&mtx2, dst->y);
    Magmtx_RotateX(&mtx2, dst->x);
    p2 = &mtx2.up;
    inr = RwV3dDotProduct(p1, p2) / (Magvec_GetSizeVector(p1) * Magvec_GetSizeVector(p2));
    RwV3dCrossProduct(&otr, p1, p2);
    dst->z = -RAD2DEG(acosf(inr));
    if (RwV3dDotProduct(p0, &otr) < 0.0f) {
        dst->z *= -1.0f;
    }
}

/*
================
Magmtx_GetMatrixAngleYZX

The same for a point that is turned around y first, then z, then x
================
*/
void Magmtx_GetMatrixAngleYZX(MagMtx *mtx, MagVec *dst)
{
    MagVec *p0;
    MagVec *p1;
    MagVec *p2;
    MagVec otr;
    RwReal yz;
    MagMtx mtx2;
    float inr;

    p0 = &mtx->up;
    yz = sqrtf(p0->y * p0->y + p0->z * p0->z);
    dst->z = -RAD2DEG(atan2f(p0->x, yz));
    dst->x = RAD2DEG(atan2f(p0->z, p0->y));
    p1 = &mtx->right;
    Magmtx_InitMatrix(&mtx2);
    Magmtx_RotateX(&mtx2, dst->x);
    Magmtx_RotateZ(&mtx2, dst->z);
    p2 = &mtx2.right;
    inr = RwV3dDotProduct(p1, p2) / (Magvec_GetSizeVector(p1) * Magvec_GetSizeVector(p2));
    RwV3dCrossProduct(&otr, p1, p2);
    dst->y = -RAD2DEG(acosf(inr));
    if (RwV3dDotProduct(p0, &otr) < 0.0f) {
        dst->y *= -1.0f;
    }
}

/*
================
Magmtx_TurnVMatrix

Turns mtx so that its z axis points against v
================
*/
void Magmtx_TurnVMatrix(MagMtx *mtx, MagVec *v)
{
    RwReal xz;
    RwReal ang;

    ang = RAD2DEG(atan2f(-v->x, -v->z));
    Magmtx_RotateY(mtx, ang);
    xz = Magvec_GetSizeVectorXZ(v);
    ang = RAD2DEG(atan2f(v->y, xz));
    Magmtx_RotateX(mtx, ang);
}

/*
================
Magmtx_TurnDMatrix

Turns mtx so that it takes the direction v to the z axis
================
*/
void Magmtx_TurnDMatrix(MagMtx *mtx, MagVec *v)
{
    RwReal xz;
    RwReal ang;

    xz = Magvec_GetSizeVectorXZ(v);
    ang = RAD2DEG(atan2f(v->y, xz));
    Magmtx_RotateX(mtx, ang);
    ang = RAD2DEG(atan2f(v->x, v->z));
    Magmtx_RotateY(mtx, -ang);
}
