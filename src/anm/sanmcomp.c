// sanmcomp.c -- compressed skin animations: packing, unpacking, and a cache of the unpacked ones
//
// A compressed frame takes 16 bytes instead of 36. Rotations are 16-bit numbers in 1/32767, positions in 1/1000, and
// the time is counted in frames of 1/30 second.

#include "common.h"

static SkinAnimCompCacheInfo expand_cache[12];    // the animations that are unpacked now

/*
================
SkinAnimCompCacheInit
================
*/
int SkinAnimCompCacheInit(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        expand_cache[i].skinanim = NULL;
        expand_cache[i].skinanimcompdata = NULL;
        expand_cache[i].ref_cnt = 0;
    }
    return i;
}

/*
================
SkinAnimCompCacheDecRefCnt

Returns how many users the animation has left, or -1 when it is not in the cache
================
*/
static int SkinAnimCompCacheDecRefCnt(RpSkinAnim *skinanim)
{
    int i;

    for (i = 0; i < 12; i++) {
        if (expand_cache[i].skinanim == skinanim) {
            if (--expand_cache[i].ref_cnt < 0) {
                expand_cache[i].ref_cnt = 0;
            }
            break;
        }
    }

    if (i < 12) {
        return expand_cache[i].ref_cnt;
    } else {
        return -1;
    }
}

/*
================
SkinAnimCompCacheRegist

Puts an unpacked animation into the cache, if need be in place of one without a user, which is freed. Returns its index, or
-1 when all of them are in use
================
*/
static int SkinAnimCompCacheRegist(RpSkinAnim *skinanim, SKINANIMCOMPDATA *skinanimcompdata)
{
    RwMemoryFunctions *mf;
    int i;

    for (i = 0; i < 12; i++) {
        if (!expand_cache[i].skinanim) {
            expand_cache[i].skinanim = skinanim;
            expand_cache[i].skinanimcompdata = skinanimcompdata;
            expand_cache[i].ref_cnt++;
            return i;
        }
    }

    for (i = 11; i >= 0; i--) {
        if (expand_cache[i].ref_cnt <= 0) {
            mf = RwOsGetMemoryInterface();
            mf->rwfree(expand_cache[i].skinanim);
            expand_cache[i].skinanim = skinanim;
            expand_cache[i].skinanimcompdata = skinanimcompdata;
            expand_cache[i].ref_cnt = 1;
            return i;
        }
    }
    return -1;
}

/*
================
SkinAnimCompCacheSearch

Returns the unpacked form of an animation and counts one more user, or NULL when it is not in the cache
================
*/
static RpSkinAnim *SkinAnimCompCacheSearch(SKINANIMCOMPDATA *skinanimcompdata)
{
    int i;

    for (i = 0; i < 12; i++) {
        if (expand_cache[i].skinanimcompdata == skinanimcompdata) {
            expand_cache[i].ref_cnt++;
            return expand_cache[i].skinanim;
        }
    }
    return NULL;
}

/*
================
SkinAnimCompCacheTerm

Frees everything in the cache and returns how many that were
================
*/
int SkinAnimCompCacheTerm(void)
{
    RwMemoryFunctions *mf;
    int i;
    int n;

    mf = RwOsGetMemoryInterface();
    for (i = n = 0; i < 12; i++) {
        if (expand_cache[i].skinanim) {
            mf->rwfree(expand_cache[i].skinanim);
            n++;
        }
        expand_cache[i].skinanimcompdata = NULL;
        expand_cache[i].ref_cnt = 0;
    }
    return n;
}

/*
================
SkinAnimCompCompressLimitMax

Limits num to -max ... max
================
*/
static RwInt32 SkinAnimCompCompressLimitMax(RwInt32 num, RwInt32 max)
{
    if (max < 0) {
        max *= -1;
    }

    if (num > max) {
        return max;
    } else if (-max > num) {
        return -max;
    }

    return num;
}

/*
================
SkinAnimCompCompressQuat
================
*/
static void SkinAnimCompCompressQuat(SKINANIMCOMPQUAT *skinanimcompquat, RtQuat *quat)
{
    RwInt32 ix;
    RwInt32 iy;
    RwInt32 iz;
    RwInt32 r;

    ix = quat->imag.x / (1.0f / 32767.0f);
    iy = quat->imag.y / (1.0f / 32767.0f);
    iz = quat->imag.z / (1.0f / 32767.0f);
    r = quat->real / (1.0f / 32767.0f);

    ix = SkinAnimCompCompressLimitMax(ix, 32767);
    iy = SkinAnimCompCompressLimitMax(iy, 32767);
    iz = SkinAnimCompCompressLimitMax(iz, 32767);
    r = SkinAnimCompCompressLimitMax(r, 32767);

    skinanimcompquat->ix = ix;
    skinanimcompquat->iy = iy;
    skinanimcompquat->iz = iz;
    skinanimcompquat->r = r;
}

/*
================
SkinAnimCompCompressVector
================
*/
static void SkinAnimCompCompressVector(SKINANIMCOMPVECTOR *skinanimcompvector, RwV3d *vector)
{
    RwInt32 x;
    RwInt32 y;
    RwInt32 z;

    x = vector->x / 0.001f;
    y = vector->y / 0.001f;
    z = vector->z / 0.001f;

    x = SkinAnimCompCompressLimitMax(x, 32767);
    y = SkinAnimCompCompressLimitMax(y, 32767);
    z = SkinAnimCompCompressLimitMax(z, 32767);

    skinanimcompvector->x = x;
    skinanimcompvector->y = y;
    skinanimcompvector->z = z;
}

/*
================
SkinAnimCompCompressTime

Rounds to the nearest frame
================
*/
static RwUInt32 SkinAnimCompCompressTime(RwReal time)
{
    time += 1.0f / 30.0f / 2.0f;

    time /= 1.0f / 30.0f;

    return time;
}

/*
================
SkinAnimCompCompressFrame
================
*/
static void SkinAnimCompCompressFrame(SKINANIMCOMPFRAME *skinanimcompframe, RpSkinFrame *skinframe)
{
    SkinAnimCompCompressQuat(&skinanimcompframe->q, &skinframe->q);
    SkinAnimCompCompressVector(&skinanimcompframe->t, &skinframe->t);
    skinanimcompframe->t.u = SkinAnimCompCompressTime(skinframe->time);
}

#define SKINANIMCOMPFRAMEMAXNUM 262144    // the name is in the text of the asserts

/*
================
SkinAnimCompCompress
================
*/
void SkinAnimCompCompress(SKINANIMCOMPDATA *skinanimcompdata, RpSkinAnim *skinanim)
{
    RwInt32 i;

    assert_line(skinanim->numFrames <= SKINANIMCOMPFRAMEMAXNUM, 253);

    skinanimcompdata->framenum = skinanim->numFrames;
    skinanimcompdata->flag = skinanim->flags;
    skinanimcompdata->duration = skinanim->duration;

    for (i = 0; i < skinanimcompdata->framenum; i++) {
        SkinAnimCompCompressFrame(&skinanimcompdata->frame[i], &skinanim->pFrames[i]);
    }
}

/*
================
SkinAnimCompExpandQuat
================
*/
static void SkinAnimCompExpandQuat(RtQuat *quat, SKINANIMCOMPQUAT *skinanimcompquat)
{
    RwReal ix;
    RwReal iy;
    RwReal iz;
    RwReal r;

    ix = skinanimcompquat->ix * (1.0f / 32767.0f);
    iy = skinanimcompquat->iy * (1.0f / 32767.0f);
    iz = skinanimcompquat->iz * (1.0f / 32767.0f);
    r = skinanimcompquat->r * (1.0f / 32767.0f);

    quat->imag.x = ix;
    quat->imag.y = iy;
    quat->imag.z = iz;
    quat->real = r;
}

/*
================
SkinAnimCompExpandVector
================
*/
static void SkinAnimCompExpandVector(RwV3d *vector, SKINANIMCOMPVECTOR *skinanimcompvector)
{
    RwReal x;
    RwReal y;
    RwReal z;

    x = skinanimcompvector->x * 0.001f;
    y = skinanimcompvector->y * 0.001f;
    z = skinanimcompvector->z * 0.001f;

    vector->x = x;
    vector->y = y;
    vector->z = z;
}

/*
================
SkinAnimCompExpandTime
================
*/
static RwReal SkinAnimCompExpandTime(RwInt32 time)
{
    return time * (1.0f / 30.0f);
}

/*
================
SkinAnimCompExpandFrame
================
*/
static void SkinAnimCompExpandFrame(RpSkinFrame *skinframe, SKINANIMCOMPFRAME *skinanimcompframe)
{
    SkinAnimCompExpandQuat(&skinframe->q, &skinanimcompframe->q);
    SkinAnimCompExpandVector(&skinframe->t, &skinanimcompframe->t);
    skinframe->time = SkinAnimCompExpandTime(skinanimcompframe->t.u);
    skinframe->prevFrame = NULL;
}

/*
================
SkinAnimCompExpand
================
*/
void SkinAnimCompExpand(RpSkinAnim *skinanim, SKINANIMCOMPDATA *skinanimcompdata)
{
    RwInt32 i;

    assert_line(skinanimcompdata->framenum <= SKINANIMCOMPFRAMEMAXNUM, 328);

    skinanim->numFrames = skinanimcompdata->framenum;
    skinanim->flags = skinanimcompdata->flag;
    skinanim->duration = skinanimcompdata->duration;

    for (i = 0; i < skinanimcompdata->framenum; i++) {
        SkinAnimCompExpandFrame(&skinanim->pFrames[i], &skinanimcompdata->frame[i]);
    }
}

/*
================
SkinAnimCompDataCreate

The frames are in the same block of memory, behind the structure
================
*/
SKINANIMCOMPDATA *SkinAnimCompDataCreate(RwInt32 n)
{
    RwMemoryFunctions *mf = RwOsGetMemoryInterface();
    SKINANIMCOMPDATA *skinanimcompdata;

    skinanimcompdata = mf->rwmalloc(sizeof(SKINANIMCOMPDATA) + n * sizeof(SKINANIMCOMPFRAME));
    skinanimcompdata->framenum = n;
    skinanimcompdata->frame = (SKINANIMCOMPFRAME *) (skinanimcompdata + 1);

    return skinanimcompdata;
}

/*
================
SkinAnimCompDataDestroy
================
*/
RwBool SkinAnimCompDataDestroy(SKINANIMCOMPDATA *skinanimcompdata)
{
    RwMemoryFunctions *mf = RwOsGetMemoryInterface();

    mf->rwfree(skinanimcompdata);

    return TRUE;
}

/*
================
SkinAnimCompCompressCreate
================
*/
SKINANIMCOMPDATA *SkinAnimCompCompressCreate(RpSkinAnim *skinanim)
{
    SKINANIMCOMPDATA *skinanimcompdata;

    skinanimcompdata = SkinAnimCompDataCreate(skinanim->numFrames);
    SkinAnimCompCompress(skinanimcompdata, skinanim);

    return skinanimcompdata;
}

/*
================
SkinAnimCompDataCreate2

The same for an unpacked animation
================
*/
RpSkinAnim *SkinAnimCompDataCreate2(RwInt32 n)
{
    RwMemoryFunctions *mf = RwOsGetMemoryInterface();
    RpSkinAnim *skinanim;

    skinanim = mf->rwmalloc(sizeof(RpSkinAnim) + n * sizeof(RpSkinFrame));
    skinanim->numFrames = n;
    skinanim->pFrames = (RpSkinFrame *) (skinanim + 1);

    return skinanim;
}

/*
================
SkinAnimCompDataDestroy2

The memory is only freed when the cache needs the place
================
*/
RwBool SkinAnimCompDataDestroy2(RpSkinAnim *skinanim)
{
    SkinAnimCompCacheDecRefCnt(skinanim);

    return TRUE;
}

/*
================
SkinAnimCompExpandCreate

Returns the unpacked form of an animation, from the cache when it is there

BUG: the result of SkinAnimCompCacheRegist is not checked. With 12 animations in use, a 13th is never freed
================
*/
RpSkinAnim *SkinAnimCompExpandCreate(SKINANIMCOMPDATA *skinanimcompdata)
{
    RpSkinAnim *skinanim;

    skinanim = SkinAnimCompCacheSearch(skinanimcompdata);
    if (!skinanim) {
        skinanim = SkinAnimCompDataCreate2(skinanimcompdata->framenum);
        SkinAnimCompExpand(skinanim, skinanimcompdata);
        SkinAnimCompCacheRegist(skinanim, skinanimcompdata);
    }

    return skinanim;
}
