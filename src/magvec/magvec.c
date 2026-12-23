// magvec.c -- vector arithmetic

#include "common.h"

/*
================
Magvec_GetSizeVector
================
*/
float Magvec_GetSizeVector(MagVec *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

/*
================
Magvec_NormalVector

Sets dst to src scaled to length 1, or to 0 when src has no length. Returns the length of src
================
*/
float Magvec_NormalVector(MagVec *dst, MagVec *src)
{
    double x;
    double y;
    double z;
    double d;

    x = src->x;
    y = src->y;
    z = src->z;
    d = sqrt(x * x + y * y + z * z);
    if (d == 0.0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        dst->x = x / d;
        dst->y = y / d;
        dst->z = z / d;
    }

    return d;
}

/*
================
Magvec_ResizeVector

Sets dst to src scaled to length len, or to 0 when src has no length. Returns the length src had
================
*/
float Magvec_ResizeVector(MagVec *dst, MagVec *src, float len)
{
    double x;
    double y;
    double z;
    double d;

    x = src->x;
    y = src->y;
    z = src->z;
    d = sqrt(x * x + y * y + z * z);
    if (d != 0.0) {
        dst->x = len * x / d;
        dst->y = len * y / d;
        dst->z = len * z / d;
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    }

    return d;
}

/*
================
Magvec_MoveVectorScl

Sets dst to src moved by len in the direction dir
================
*/
void Magvec_MoveVectorScl(MagVec *dst, MagVec *dir, MagVec *src, float len)
{
    double x;
    double y;
    double z;
    double d;
    MagVec tmpVec;

    x = dir->x;
    y = dir->y;
    z = dir->z;
    d = sqrt(x * x + y * y + z * z);
    if (d != 0.0) {
        tmpVec.x = len * x / d;
        tmpVec.y = len * y / d;
        tmpVec.z = len * z / d;
    } else {
        tmpVec.x = 0.0f;
        tmpVec.y = 0.0f;
        tmpVec.z = 0.0f;
    }

    RwV3dAdd(dst, &tmpVec, src);
}

/*
================
Magvec_MoveVectorSclXZ

Sets dst to src moved by len in the direction dir, without dir's y
================
*/
void Magvec_MoveVectorSclXZ(MagVec *dst, MagVec *dir, MagVec *src, float len)
{
    double x;
    double y;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    double z;
    double d;
    MagVec tmpVec;

    x = dir->x;
    z = dir->z;
    d = sqrt(x * x + z * z);
    if (d != 0.0) {
        tmpVec.x = len * x / d;
        tmpVec.y = 0.0f;
        tmpVec.z = len * z / d;
    } else {
        tmpVec.x = 0.0f;
        tmpVec.y = 0.0f;
        tmpVec.z = 0.0f;
    }

    RwV3dAdd(dst, &tmpVec, src);
}

/*
================
Magvec_GetDistance
================
*/
float Magvec_GetDistance(MagVec *Pos1, MagVec *Pos2)
{
    MagVec tmpv;

    RwV3dSub(&tmpv, Pos1, Pos2);
    return Magvec_GetSizeVector(&tmpv);
}

/*
================
Magvec_GetSizeVectorXZ
================
*/
float Magvec_GetSizeVectorXZ(MagVec *v)
{
    return sqrtf(v->x * v->x + v->z * v->z);
}

/*
================
Magvec_GetSizeVectorXY
================
*/
float Magvec_GetSizeVectorXY(MagVec *v)
{
    return sqrtf(v->x * v->x + v->y * v->y);
}

/*
================
Magvec_GetDistanceXZ
================
*/
float Magvec_GetDistanceXZ(MagVec *Pos1, MagVec *Pos2)
{
    MagVec tmpv;

    RwV3dSub(&tmpv, Pos1, Pos2);
    return Magvec_GetSizeVectorXZ(&tmpv);
}

/*
================
Magvec_GetDistanceXY
================
*/
float Magvec_GetDistanceXY(MagVec *Pos1, MagVec *Pos2)
{
    MagVec tmpv;

    RwV3dSub(&tmpv, Pos1, Pos2);
    return Magvec_GetSizeVectorXY(&tmpv);
}

/*
================
Magvec_ScaleVectorXZ

Sets x and z of v0 to those of v1 times q; v0 keeps its y
================
*/
void Magvec_ScaleVectorXZ(MagVec *v0, MagVec *v1, float q)
{
    float temp;

    temp = v0->y;
    RwV3dScale(v0, v1, q);
    v0->y = temp;
}

/*
================
Magvec_DivVectorXZ

Sets x and z of v0 to those of v1 divided by q; v0 keeps its y
================
*/
void Magvec_DivVectorXZ(MagVec *v0, MagVec *v1, float q)
{
    float temp;

    temp = v0->y;
    RwV3dScale(v0, v1, 1.0f / q);
    v0->y = temp;
}

/*
================
Magvec_AddVectorXZ

Sets x and z of v0 to the sums of v1 and v2; v0 keeps its y
================
*/
void Magvec_AddVectorXZ(MagVec *v0, MagVec *v1, MagVec *v2)
{
    float tempy;
    float tempw;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    tempy = v0->y;
    RwV3dAdd(v0, v1, v2);
    v0->y = tempy;
}

/*
================
Magvec_VectorRotateX

Sets dst to src turned around the x axis; theta is in degrees
================
*/
void Magvec_VectorRotateX(MagVec *dst, MagVec *src, float theta)
{
    float tmp;
    float tsin;
    float tcos;

    tsin = sinf(DEG2RAD(theta));
    tcos = cosf(DEG2RAD(theta));
    tmp = src->y * tcos - src->z * tsin;
    dst->z = src->y * tsin + src->z * tcos;
    dst->y = tmp;
    dst->x = src->x;
}

/*
================
Magvec_RotateY

Sets dst to src turned around the y axis; theta is in degrees
================
*/
void Magvec_RotateY(MagVec *dst, MagVec *src, float theta)
{
    float tmp;
    float tsin;
    float tcos;

    tsin = sinf(DEG2RAD(-theta));
    tcos = cosf(DEG2RAD(-theta));
    tmp = src->x * tcos - src->z * tsin;
    dst->z = src->x * tsin + src->z * tcos;
    dst->x = tmp;
    dst->y = src->y;
}

/*
================
Magvec_Blend

Sets dst to a mix of src1, with the share k, and src2 with the rest. A k from -1 to 0 counts as k + 1
================
*/
void Magvec_Blend(MagVec *dst, MagVec *src1, MagVec *src2, float k)
{
    float ik;

    if (k < 0.0f) {
        if (k < -1.0f) {
            k = -1.0f;
        }
        k += 1.0f;
    } else if (k > 1.0f) {
        k = 1.0f;
    }
    ik = 1.0f - k;
    dst->x = src1->x * k + src2->x * ik;
    dst->y = src1->y * k + src2->y * ik;
    dst->z = src1->z * k + src2->z * ik;
}

/*
================
Magvec_GetAngle

Returns the angle at p0 between pa and pb, in degrees
================
*/
float Magvec_GetAngle(MagVec *pa, MagVec *pb, MagVec *p0)
{
    MagVec v1;
    MagVec v2;

    RwV3dSub(&v1, pa, p0);
    RwV3dSub(&v2, pb, p0);
    Magvec_NormalVector(&v1, &v1);
    Magvec_NormalVector(&v2, &v2);

    return RAD2DEG(acosf(v1.x * v2.x + v1.y * v2.y + v1.z * v2.z));
}

/*
================
Magvec_GetAngleV

Returns the angle between v1 and v2, in degrees
================
*/
float Magvec_GetAngleV(MagVec *v1, MagVec *v2)
{
    MagVec tv1;
    MagVec tv2;

    Magvec_NormalVector(&tv1, v1);
    Magvec_NormalVector(&tv2, v2);

    return RAD2DEG(acosf(tv1.x * tv2.x + tv1.y * tv2.y + tv1.z * tv2.z));
}
