// skinanim.c -- loading skinned models and setting and advancing their animations

#include "common.h"

RwBool SkinSystemInited = FALSE;

/*
================
SkinSystemInit

Sets up the skin pipeline on the first call, and the animation data on every later one
================
*/
RwBool SkinSystemInit(void)
{
    if (!SkinSystemInited) {
        SkinSystemInited = TRUE;
        return RpSkinInitPipeline();
    }

    SkinAnimDataInit();

    return TRUE;
}

/*
================
SkinClumpLoad

Returns NULL when the file is not found
================
*/
RpClump *SkinClumpLoad(RwChar *filename)
{
    RpClump *clump;
    RwStream *stream;

    stream = Cdrom_RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
    if (!stream) {
        return NULL;
    } else if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
        clump = RpClumpStreamRead(stream);
    } else {
        clump = NULL;
    }

    Cdrom_RwStreamClose(stream, NULL);

    assert_line(clump, 39);
    SkinSystemInit();
    return clump;
}

/*
================
SkinClumpDestroy
================
*/
RpClump *SkinClumpDestroy(RpClump *skinclump)
{
    RpClumpDestroy(skinclump);
    return skinclump;
}

/*
================
SkinAnimLoad

Loads an animation and compresses it. Repeats that until it succeeds
================
*/
SKINANIMDATA *SkinAnimLoad(RwChar *filename)
{
    SKINANIMDATA *ret;

    for (;;) {
        RpSkinAnim *skinanim;

        skinanim = RpSkinAnimRead(filename);
        ret = SkinAnimCompCompressCreate(skinanim);
        RpSkinAnimDestroy(skinanim);

        if (ret) {
            return ret;
        }
    }
}

/*
================
SkinAnimDestroy
================
*/
SKINANIMDATA *SkinAnimDestroy(SKINANIMDATA *skinanimdata)
{
    SkinAnimCompDataDestroy(skinanimdata);
    return skinanimdata;
}

/*
================
GetFirstAtomicCallback

For RpClumpForAllAtomics: stores the first atomic in *pData and stops
================
*/
static RwObject *GetFirstAtomicCallback(RwObject *pObject, void *pData)
{
    if (pObject->type == 1) {    // rpATOMIC
        *(RpAtomic **) pData = (RpAtomic *) pObject;
        return NULL;
    }

    return pObject;
}

/*
================
SkinAtomicSet

Gives the first atomic of a clump a frame and a skeleton, and returns it
================
*/
RpAtomic *SkinAtomicSet(RpClump *skinclump)
{
    RpAtomic *skinatomic = NULL;
    RpSkin *skin;
    RpSkinSkeleton *skeleton;
    RwFrame *frame;

    RpClumpForAllAtomics(skinclump, GetFirstAtomicCallback, &skinatomic);

    frame = RwFrameCreate();
    RpAtomicSetFrame(skinatomic, frame);

    skin = RpSkinAtomicGetSkin(skinatomic);

    skeleton = RpSkinSkeletonCreate(skin);
    skeleton->pCurrentAnim = (RpSkinAnim *) -1;    // SkinSkeletonAnimUpdate skips it

    RpSkinSetSkeleton(skin, skeleton);

    return skinatomic;
}

/*
================
SkinAtomicRemove

Undoes SkinAtomicSet and returns the clump
================
*/
RpClump *SkinAtomicRemove(RpAtomic *skinatomic)
{
    RpSkin *skin;
    RpClump *clump;

    clump = skinatomic->clump;
    skin = RpSkinAtomicGetSkin(skinatomic);
    RpSkinSkeletonDestroy(skin);
    RpSkinSetSkeleton(skin, NULL);
    RwFrameDestroy(RpAtomicGetFrame(skinatomic));
    RpAtomicSetFrame(skinatomic, NULL);

    return clump;
}

/*
================
SkinAtomicSetSub

Gives the first atomic of a clump the frame and the skeleton of another atomic, and returns it
================
*/
RpAtomic *SkinAtomicSetSub(RpClump *skinclump, RpAtomic *atomicorigianl)
{
    RpAtomic *skinatomic = NULL;
    RpSkin *skin;
    RpSkin *skinoriginal;

    RpClumpForAllAtomics(skinclump, GetFirstAtomicCallback, &skinatomic);

    RpAtomicSetFrame(skinatomic, RpAtomicGetFrame(atomicorigianl));

    skin = RpSkinAtomicGetSkin(skinatomic);
    skinoriginal = RpSkinAtomicGetSkin(atomicorigianl);

    RpSkinSetSkeleton(skin, RpSkinGetSkeleton(skinoriginal));

    return skinatomic;
}

/*
================
SkinAtomicRemoveSub

Undoes SkinAtomicSetSub and returns the clump
================
*/
RpClump *SkinAtomicRemoveSub(RpAtomic *skinatomic)
{
    RpClump *clump;

    clump = skinatomic->clump;
    RpSkinSetSkeleton(RpSkinAtomicGetSkin(skinatomic), NULL);
    RpAtomicSetFrame(skinatomic, NULL);

    return clump;
}

/*
================
SkinGetAtomicFromClump
================
*/
RpAtomic *SkinGetAtomicFromClump(RpClump *skinclump)
{
    RpAtomic *skinatomic = NULL;

    RpClumpForAllAtomics(skinclump, GetFirstAtomicCallback, &skinatomic);
    assert_line(skinatomic, 160);

    return skinatomic;
}

/*
================
SkinGetFromClump
================
*/
RpSkin *SkinGetFromClump(RpClump *skinclump)
{
    RpAtomic *skinatomic;
    RpSkin *skin;

    skinatomic = SkinGetAtomicFromClump(skinclump);

    skin = RpSkinAtomicGetSkin(skinatomic);
    assert_line(skin, 172);

    return skin;
}

/*
================
SkinGetSkeletonFromClump
================
*/
RpSkinSkeleton *SkinGetSkeletonFromClump(RpClump *skinclump)
{
    RpSkin *skin;
    RpSkinSkeleton *skeleton;

    skin = SkinGetFromClump(skinclump);
    assert_line(skin, 182);
    skeleton = RpSkinGetSkeleton(skin);
    assert_line(skeleton, 184);

    return skeleton;
}

/*
================
SkinAnimSet
================
*/
RwBool SkinAnimSet(RpSkin *skin, SKINANIMDATA *skinanimdata)
{
    RpSkinSetCurrentAnim(skin, SkinAnimCompExpandCreate(skinanimdata));

    return TRUE;
}

/*
================
SkinSkeletonAnimSet
================
*/
RwBool SkinSkeletonAnimSet(RpSkinSkeleton *skeleton, SKINANIMDATA *skinanimcompdata)
{
    RpSkinSkeletonSetCurrentAnim(skeleton, SkinAnimCompExpandCreate(skinanimcompdata));

    return TRUE;
}

/*
================
SkinSkeletonAnimRemove
================
*/
RwBool SkinSkeletonAnimRemove(RpSkinSkeleton *skeleton)
{
    SkinAnimCompDataDestroy2(skeleton->pCurrentAnim);

    skeleton->pCurrentAnim = NULL;

    return TRUE;
}

/*
================
SkinAnimUpdate

Advances the animation by dtime, or turns it back when dtime is negative
================
*/
RwBool SkinAnimUpdate(RpSkin *skin, RwReal dtime)
{
    if (dtime >= 0.0f) {
        RpSkinAddAnimTime(skin, dtime);
    } else {
        RpSkinSubAnimTime(skin, -dtime);
    }

    return TRUE;
}

/*
================
SkinSkeletonAnimUpdate
================
*/
RwBool SkinSkeletonAnimUpdate(RpSkinSkeleton *skeleton, RwReal dtime)
{
    if (skeleton->pCurrentAnim) {
        if (skeleton->pCurrentAnim != (RpSkinAnim *) -1) {
            RpSkinSkeletonAddAnimTime(skeleton, dtime);
        }
    }

    return TRUE;
}
