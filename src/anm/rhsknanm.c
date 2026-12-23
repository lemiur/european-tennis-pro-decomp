// rhsknanm.c -- playing, blending and ending the animations of a skin
//
// flag of an animation: 1 it repeats, 2 it moves the atomic along, 4 it is being blended in, 8 its first bone is kept
// at x = z = 0 (nothing sets that), 0x80000000 it has just come to its end

#include "common.h"

static RpSkinSkeleton *rhSkinAnimSkeletonFrameCopy(RpSkinSkeleton *skeletondst, RpSkinSkeleton *skeletonsrc);
static RhSkinAnimSkin *rhSkinAnimAddTimeNormal(RhSkinAnimSkin *animskin, RwReal dtime);
static RpSkinSkeleton *rhSkinAnimSkeletonFrameBlend(RpSkinSkeleton *skeletondst, RpSkinSkeleton *skeletonsrc1,
    RpSkinSkeleton *skeletonsrc2, RwReal alpha);
static void V3dBlend(RwV3d *out, RwV3d *in1, RwV3d *in2, RwReal alpha);
static RwBool rhAtomicGo(RpAtomic *atomic, RwV3d *vector);

RhSkinAnimSkin rhSkinAnimSkin[20];
RHSKINANIMDATA rhSkinAnimData[20];

/*
================
RhSkinAnimFrameInitialize

Attaches a frame to every bone. Returns 0 when that failed for one of them
================
*/
int RhSkinAnimFrameInitialize(RhSkinAnimSkin *skin, RwFrame **frame_ptr_ary)
{
    RwInt32 i;
    RwInt32 n;
    int res;

    res = 1;
    n = skin->skin->numBones;
    for (i = 0; i < n; i++) {
        res &= RpSkinAttachFrameToBone(skin->skin, i, frame_ptr_ary[i]);
    }
    return res;
}

/*
================
RaAtomicGetPos
================
*/
RwV3d *RaAtomicGetPos(RpAtomic *atomic)
{
    return &RwFrameGetLTM(RpAtomicGetFrame(atomic))->pos;
}

/*
================
RhSkinAnimSkinLoad

Returns NULL when the file is not found
================
*/
RhSkinAnimSkin *RhSkinAnimSkinLoad(RwChar *filename)
{
    RpClump *clump;

    clump = SkinClumpLoad(filename);
    if (!clump) {
        return NULL;
    }

    return RhSkinAnimSkinInitialize(clump);
}

/*
================
RhSkinAnimSkinDestroy
================
*/
RhSkinAnimSkin *RhSkinAnimSkinDestroy(RhSkinAnimSkin *animskin)
{
    RpClump *skinclump;

    RhSkinAnimStopAllAnims(animskin);

    skinclump = RhSkinAnimSkinRemove(animskin);

    SkinClumpDestroy(skinclump);

    return animskin;
}

/*
================
RhSkinAnimLoad

Does nothing. PANM_LoadDataStart loads all animations at once
================
*/
RwBool RhSkinAnimLoad(RwChar *filename)
{
    return FALSE;
}

/*
================
RhSkinAnimDestroy

Does nothing
================
*/
RwBool RhSkinAnimDestroy(RwChar *animname)
{
    return FALSE;
}

/*
================
RhSkinAnimPluginAttach

Attaches RenderWare's skin plug-in and marks all entries of both tables as free
================
*/
RwBool RhSkinAnimPluginAttach(void)
{
    RwBool ret;
    RwInt32 i;

    ret = RpSkinPluginAttach();
    if (ret) {
        for (i = 0; i < 20; i++) {
            rhSkinAnimSkin[i].skin = NULL;
        }
        for (i = 0; i < 20; i++) {
            rhSkinAnimData[i].skeleton = NULL;
        }
    }

    return ret;
}

/*
================
rhSkinAnimSkinGet

Returns an entry that is not in use, or NULL
================
*/
static RhSkinAnimSkin *rhSkinAnimSkinGet(void)
{
    RwInt32 i;

    for (i = 0; i < 20; i++) {
        if (!rhSkinAnimSkin[i].skin) {
            return &rhSkinAnimSkin[i];
        }
    }

    return NULL;
}

/*
================
rhSkinAnimSkinCreate
================
*/
static RhSkinAnimSkin *rhSkinAnimSkinCreate(void)
{
    RhSkinAnimSkin *animskin;

    animskin = rhSkinAnimSkinGet();
    assert_line(animskin, 145);

    animskin->skin = NULL;
    animskin->skinanimdata = NULL;

    return animskin;
}

/*
================
rhSkinAnimSkinDestroy
================
*/
static RhSkinAnimSkin *rhSkinAnimSkinDestroy(RhSkinAnimSkin *animskin)
{
    animskin->skin = NULL;

    return animskin;
}

/*
================
rhSkinAnimSkeletonLoopCallBack

RenderWare calls this at the end of an animation and at animCallBackTime
================
*/
static RpSkinSkeleton *rhSkinAnimSkeletonLoopCallBack(RpSkinSkeleton *skeleton, void *data)
{
    RHSKINANIMDATA *animdata = data;

    animdata->flag |= 0x80000000;

    return skeleton;
}

/*
================
rhSkinAnimDataGet

Returns an entry that is not in use, or NULL
================
*/
static RHSKINANIMDATA *rhSkinAnimDataGet(void)
{
    RwInt32 i;

    for (i = 0; i < 20; i++) {
        if (!rhSkinAnimData[i].skeleton) {
            return &rhSkinAnimData[i];
        }
    }

    return NULL;
}

/*
================
rhSkinAnimDataCrate

Returns NULL when all entries are in use
================
*/
RHSKINANIMDATA *rhSkinAnimDataCrate(RhSkinAnimSkin *animskin)
{
    RHSKINANIMDATA *skinanimdata;

    skinanimdata = rhSkinAnimDataGet();
    if (!skinanimdata) {
        return skinanimdata;
    }
    assert_line(skinanimdata, 189);

    skinanimdata->name = NULL;
    skinanimdata->skeleton = RpSkinSkeletonCreate(animskin->skin);
    skinanimdata->skeleton->pAnimLoopCallBack = rhSkinAnimSkeletonLoopCallBack;
    skinanimdata->skeleton->pAnimLoopCallBackData = skinanimdata;
    skinanimdata->skeleton->pAnimCallBack = rhSkinAnimSkeletonLoopCallBack;
    skinanimdata->skeleton->pAnimCallBackData = skinanimdata;
    skinanimdata->prev = NULL;
    skinanimdata->next = NULL;
    skinanimdata->speed = 0.0f;
    skinanimdata->weight = 0.0f;
    skinanimdata->flag = 0;
    skinanimdata->callback = NULL;

    return skinanimdata;
}

/*
================
RhSkinAnimDataDestroy

Ends an animation and takes it out of the skin's list
================
*/
RHSKINANIMDATA *RhSkinAnimDataDestroy(RHSKINANIMDATA *skinanimdata, RhSkinAnimSkin *animskin)
{
    RwInt32 i;

    assert_line(skinanimdata, 210);
    assert_line(animskin, 211);

    for (i = 0; i < 20; i++) {
        if (&rhSkinAnimData[i] == skinanimdata) {
            SkinSkeletonAnimRemove(skinanimdata->skeleton);
            RpSkeletonDestroy(skinanimdata->skeleton);

            skinanimdata->skeleton = NULL;

            if (skinanimdata->prev) {
                skinanimdata->prev->next = skinanimdata->next;
            } else {
                assert_line(animskin->skinanimdata == skinanimdata, 223);
                animskin->skinanimdata = skinanimdata->next;
            }
            if (skinanimdata->next) {
                skinanimdata->next->prev = skinanimdata->prev;
            }

            return skinanimdata;
        }
    }

    assert_line(0, 234);
    return NULL;
}

/*
================
RhSkinAnimSkinInitialize
================
*/
RhSkinAnimSkin *RhSkinAnimSkinInitialize(RpClump *clump)
{
    RhSkinAnimSkin *animskin;

    animskin = rhSkinAnimSkinCreate();

    animskin->atomic = SkinAtomicSet(clump);
    animskin->skin = RpSkinAtomicGetSkin(animskin->atomic);

    animskin->skinanimdata = NULL;
    animskin->lod = NULL;

    return animskin;
}

/*
================
RhSkinAnimSkinGet

Returns the entry that belongs to a clump
================
*/
RhSkinAnimSkin *RhSkinAnimSkinGet(RpClump *clump)
{
    RwInt32 i;
    RpSkin *skin;

    skin = SkinGetFromClump(clump);
    assert_line(skin, 265);
    if (!skin) {
        return NULL;
    }
    for (i = 0; i < 20; i++) {
        if (rhSkinAnimSkin[i].skin == skin) {
            return &rhSkinAnimSkin[i];
        }
    }
    assert_line(0, 272);
    return NULL;
}

/*
================
RhSkinAnimSkinRemove

Undoes RhSkinAnimSkinInitialize and returns the clump
================
*/
RpClump *RhSkinAnimSkinRemove(RhSkinAnimSkin *animskin)
{
    RpClump *clump;

    clump = SkinAtomicRemove(animskin->atomic);

    rhSkinAnimSkinDestroy(animskin);

    return clump;
}

/*
================
rhSkinAnimSet

Puts an animation at the end of the skin's list
================
*/
RhSkinAnimSkin *rhSkinAnimSet(RhSkinAnimSkin *animskin, RHSKINANIMDATA *animdata)
{
    RHSKINANIMDATA *data;

    assert_line(animdata, 294);

    if (!animskin->skinanimdata) {
        animskin->skinanimdata = animdata;
        return animskin;
    }

    data = animskin->skinanimdata;

    for (; data->next;) {
        data = data->next;
    }

    data->next = animdata;
    animdata->prev = data;
    animdata->next = NULL;

    return animskin;
}

/*
================
rhSkinAnimStartAnimProt

Starts an animation beside those that are playing, unless one is being blended in. With endtime before starttime it
plays backwards. Returns NULL when there is no animation of that name

BUG: in that case the entry from rhSkinAnimDataCrate stays in use for ever
================
*/
static RhSkinAnimSkin *rhSkinAnimStartAnimProt(RhSkinAnimSkin *animskin, RwChar *name, RwReal starttime, RwReal endtime,
    RwReal speed, RwReal weight, RwInt32 loop, RwBool move)
{
    RHSKINANIMDATA *animdata;
    SKINANIMDATA *skinanim;

    if (animskin->skinanimdata) {
        if (animskin->skinanimdata->flag & 4) {
            return animskin;
        }
    }

    animdata = rhSkinAnimDataCrate(animskin);
    assert_line(animdata, 335);
    animdata->name = name;

    skinanim = SkinAnimGet(name);
    if (!skinanim) {
        return NULL;
    }
    SkinSkeletonAnimSet(animdata->skeleton, skinanim);

    animdata->speed = speed;
    if (endtime >= 0.0f) {
        if (starttime > endtime) {
            animdata->speed *= -1.0f;
        }
    }
    animdata->weight = weight;
    RpSkinSkeletonSetCurrentAnimTime(animdata->skeleton, starttime);

    animdata->skeleton->animCallBackTime = -1.0f;
    animdata->endtime = endtime;

    if (loop) {
        animdata->flag |= 1;
    }
    if (move) {
        animdata->flag |= 2;
    }

    rhSkinAnimSet(animskin, animdata);
    assert_line(animskin->skinanimdata, 364);

    return animskin;
}

/*
================
RhSkinAnimDirectStartAnim
================
*/
RhSkinAnimSkin *RhSkinAnimDirectStartAnim(RhSkinAnimSkin *animskin, RwChar *name, RwReal starttime, RwReal endtime,
    RwReal speed, RwReal weight, RwInt32 loop, RwBool move)
{
    return rhSkinAnimStartAnimProt(animskin, name, starttime, endtime, speed, weight, loop, move);
}

/*
================
RhSkinAnimStartAnim

Starts an animation in place of all others, and blends it with the current pose for blendTime seconds.

The pose is a second animation in the skin's list, behind the new one. There weight is the time that has passed, and
speed is blendTime
================
*/
RhSkinAnimSkin *RhSkinAnimStartAnim(RhSkinAnimSkin *animskin, RwChar *name, RwReal starttime, RwReal endtime,
    RwReal speed, RwReal weight, RwInt32 loop, RwBool move, RwReal blendTime)
{
    RHSKINANIMDATA *animdata;

    RhSkinAnimStopAllAnims(animskin);
    rhSkinAnimStartAnimProt(animskin, name, starttime, endtime, speed, weight, loop, move);
    if (!animskin->skinanimdata) {
        return NULL;
    }
    assert_line(animskin->skinanimdata, 402);
    animskin->skinanimdata->flag |= 4;

    animdata = rhSkinAnimDataCrate(animskin);
    rhSkinAnimSet(animskin, animdata);

    rhSkinAnimSkeletonFrameCopy(animdata->skeleton, animskin->skin->pCurrentSkeleton);

    animdata->speed = blendTime;
    animdata->weight = 0.0f;

    return animskin;
}

/*
================
rhSkinAnimSkeletonFrameCopy
================
*/
static RpSkinSkeleton *rhSkinAnimSkeletonFrameCopy(RpSkinSkeleton *skeletondst, RpSkinSkeleton *skeletonsrc)
{
    RpSkinSkeletonBlend(skeletondst, skeletonsrc, skeletonsrc, 0.0f);

    return skeletondst;
}

/*
================
rhSkinAnimAddTimeSupplement

Goes on with the blending that RhSkinAnimStartAnim began. The new animation stands still until that is over
================
*/
static RhSkinAnimSkin *rhSkinAnimAddTimeSupplement(RhSkinAnimSkin *animskin, RwReal dtime)
{
    RHSKINANIMDATA *animdata = animskin->skinanimdata->next;
    RwReal time;

    animdata->weight += dtime;
    time = animdata->weight - animdata->speed;

    if (time >= 0.0f) {
        RhSkinAnimDataDestroy(animdata, animskin);
        animskin->skinanimdata->flag &= ~4;
        rhSkinAnimAddTimeNormal(animskin, time);
    } else {
        rhSkinAnimSkeletonFrameBlend(animskin->skin->pCurrentSkeleton, animskin->skinanimdata->skeleton,
            animdata->skeleton, 1.0f - animdata->weight / animdata->speed);
    }

    return animskin;
}

/*
================
RhSkinSkeletonAddAnimTime

Moves an animation on by dtime, or back when dtime is negative. Calls the callback when that passes endtime
================
*/
static RwBool RhSkinSkeletonAddAnimTime(RHSKINANIMDATA *animdata, RwReal dtime)
{
    RpSkinFrame *frame;
    RwReal t0;
    RwReal t1;
    RwReal endtime = animdata->endtime;
    RpSkinSkeleton *skeleton = animdata->skeleton;

    frame = (RpSkinFrame *) (skeleton + 1);
    t0 = frame->time;
    t1 = t0 + dtime;
    if ((endtime >= t0 && endtime <= t1) || (endtime >= t1 && endtime <= t0)) {
        animdata->skeleton->pAnimCallBack(animdata->skeleton, animdata->skeleton->pAnimCallBackData);
    }

    if (t1 >= t0) {
        RpSkinSkeletonAddAnimTime(skeleton, dtime);
    } else {
        RpSkinSkeletonSubAnimTime(skeleton, -dtime);
    }

    return TRUE;
}

/*
================
rhSkinAnimAddTimeNormal

Moves all animations of a skin on by dtime seconds and mixes them by their weights. The atomic takes over the first
bone's way over the ground. At last, calls the callbacks of the animations that have come to their end
================
*/
static RhSkinAnimSkin *rhSkinAnimAddTimeNormal(RhSkinAnimSkin *animskin, RwReal dtime)
{
    RwInt32 i;
    RwReal weightsum;
    RHSKINANIMDATA *animdata;
    RHSKINANIMDATA *animdatanext;
    RwV3d dv;
    RwV3d v[16];
    RwV3d cv;
    RwV3d work;
    static RwV3d v0 = { 0.0f, 0.0f, 0.0f };
    RpSkinFrame *frame[3];
    RwReal dt;
    RwReal ptime;
    RpSkinSkeleton *skeleton;
    RwReal currenttime;
    RwReal endtime;
    RwReal endtime2;
    RwInt32 callbacknum = 0;
    RhSkinAnimCallBack callback[16];
    void *callbackdata[16];
    RwV3d *tmpv;    // unused in the original as well: the debug info lists it

    animdata = animskin->skinanimdata;
    for (i = 0; animdata; i++) {
        v[i] = v0;
        dt = dtime * animdata->speed;
        animdatanext = animdata->next;
        skeleton = animdata->skeleton;
        frame[0] = (RpSkinFrame *) (skeleton + 1);
        frame[1] = (RpSkinFrame *) (skeleton + 1) + skeleton->numBones;
        frame[2] = (RpSkinFrame *) (skeleton + 1) + skeleton->numBones * 2;
        cv = frame[0]->t;
        if (animdata->flag & 8) {
            cv.x = cv.z = 0.0f;
        }
        currenttime = frame[0]->time;
        RhSkinSkeletonAddAnimTime(animdata, 5e-07f);
        work = frame[0]->t;
        if (dt >= 0.0f) {
            endtime = animdata->skeleton->pCurrentAnim->duration;
            endtime2 = animdata->skeleton->animCallBackTime;
            if (endtime2 > 0.0f && endtime2 < endtime) {
                endtime = endtime2;
            }
        } else {
            endtime = 0.0f;
            endtime2 = animdata->skeleton->animCallBackTime;
            if (endtime2 > 0.0f && endtime2 < currenttime) {
                endtime = endtime2;
            }
        }
        for (; (dt >= 0.0f ? dt : -dt) > 5e-07f;) {
            ptime = currenttime + dt;
            if (dt >= 0.0f) {
                if (ptime > endtime) {
                    ptime = endtime;
                }
                if (ptime - currenttime < 5e-07f) {
                    ptime = currenttime + 5e-07f;
                }
            } else {
                if (ptime < endtime) {
                    ptime = endtime;
                }
                if (currenttime - ptime < 5e-07f) {
                    ptime = currenttime - 5e-07f;
                }
            }
            dt -= ptime - currenttime;
            RhSkinSkeletonAddAnimTime(animdata, ptime - currenttime);
            RwV3dSubMacro(&dv, &frame[0]->t, &work);
            currenttime = frame[0]->time;
            work = frame[0]->t;
            if (animdata->flag & 0x80000000) {
                animdata->flag &= 0x7FFFFFFF;
                if (animdata->callback) {
                    callback[callbacknum] = animdata->callback;
                    callbackdata[callbacknum] = animdata->callbackdata;
                    callbacknum++;
                }
                if (!(animdata->flag & 1)) {
                    RhSkinAnimDataDestroy(animdata, animskin);
                    i--;
                    break;
                }
            } else {
                if (i == 0) {
                    RwV3dAddMacro(&v[i], &v[i], &dv);
                }
            }
        }

        // BUG: when the animation has just been destroyed, its skeleton and these frames are freed
        frame[0]->t.x = cv.x;
        frame[0]->t.z = cv.z;
        animdata = animdatanext;
    }

    animdata = animskin->skinanimdata;
    dv = v0;
    if (animdata) {
        rhSkinAnimSkeletonFrameCopy(animskin->skin->pCurrentSkeleton, animdata->skeleton);

        if (animdata->flag & 2) {
            RwV3dAddMacro(&dv, &dv, &v[0]);
        }

        if (animdata->weight == 0.0f) {
            animdata->weight = 1e-06f;
        }
        weightsum = animdata->weight;
        animdata = animdata->next;

        // guess: i should start at 1. As it is, the second animation counts with the movement of the first
        for (i = 0; animdata; i++) {
            if (animdata->weight == 0.0f) {
                animdata->weight = 1e-06f;
            }
            weightsum += animdata->weight;

            rhSkinAnimSkeletonFrameBlend(animskin->skin->pCurrentSkeleton, animskin->skin->pCurrentSkeleton,
                animdata->skeleton, animdata->weight / weightsum);

            V3dBlend(&dv, &dv, &v[i], animdata->weight / weightsum);

            animdata = animdata->next;
        }
        RwV3dTransformVectors(&dv, &dv, 1, RwFrameGetLTM(RpAtomicGetFrame(animskin->atomic)));
        dv.y = 0.0f;

        rhAtomicGo(animskin->atomic, &dv);
    }

    for (i = 0; i < callbacknum; i++) {
        callback[i](animskin, 0, callbackdata[i]);
    }

    return animskin;
}

/*
================
rhSkinAnimSkeletonFrameBlend
================
*/
static RpSkinSkeleton *rhSkinAnimSkeletonFrameBlend(RpSkinSkeleton *skeletondst, RpSkinSkeleton *skeletonsrc1,
    RpSkinSkeleton *skeletonsrc2, RwReal alpha)
{
    RwInt32 i;
    RwReal alpha1 = 1.0f - alpha;    // not used
    RwInt32 num = skeletonsrc1->numBones;
    RpSkinFrame *framedst = (RpSkinFrame *) (skeletondst + 1);
    RpSkinFrame *framesrc1 = (RpSkinFrame *) (skeletonsrc1 + 1);
    RpSkinFrame *framesrc2 = (RpSkinFrame *) (skeletonsrc2 + 1);

    // the spaces are part of the text that assert prints
    assert_line(( num == skeletondst->numBones ) && ( num == skeletonsrc2->numBones ), 629);

    for (i = 0; i < num; i++) {
        RpSkinFrameBlend(&framedst[i], &framesrc1[i], &framesrc2[i], alpha);
    }

    return skeletondst;
}

/*
================
V3dBlend

out = in1 * (1 - alpha) + in2 * alpha
================
*/
static void V3dBlend(RwV3d *out, RwV3d *in1, RwV3d *in2, RwReal alpha)
{
    RwV3d work;

    RwV3dScaleMacro(out, in1, 1.0f - alpha);
    RwV3dScaleMacro(&work, in2, alpha);
    RwV3dAddMacro(out, out, &work);
}

/*
================
RhSkinAnimAddTime

Moves the animations of a skin on by dtime, in 1/1000 second. Returns NULL when none is playing
================
*/
RhSkinAnimSkin *RhSkinAnimAddTime(RhSkinAnimSkin *animskin, RwReal dtime)
{
    RwReal dt = dtime * 0.001f;
    RwV3d work = { 0 };    // not used

    if (!animskin->skinanimdata) {
        return NULL;
    }
    if (animskin->skinanimdata->flag & 4) {
        rhSkinAnimAddTimeSupplement(animskin, dt);
    } else {
        rhSkinAnimAddTimeNormal(animskin, dt);
    }

    RpSkinUpdateMatrices(animskin->skin);

    return animskin;
}

/*
================
RhSkinAnimStopAllAnims

Always returns NULL
================
*/
RhSkinAnimSkin *RhSkinAnimStopAllAnims(RhSkinAnimSkin *animskin)
{
    for (; animskin->skinanimdata;) {
        RhSkinAnimDataDestroy(animskin->skinanimdata, animskin);
    }

    return NULL;
}

/*
================
RhSkinAnimIsPlaying
================
*/
RwBool RhSkinAnimIsPlaying(RhSkinAnimSkin *animskin)
{
    if (!animskin->skinanimdata) {
        return FALSE;
    }
    return TRUE;
}

/*
================
RhSkinAnimSetTerminateCallBack

Sets the function to call at the end of an animation
================
*/
RHSKINANIMDATA *RhSkinAnimSetTerminateCallBack(RHSKINANIMDATA *animdata, RhSkinAnimCallBack rhskinanimcallback,
    void *data)
{
    animdata->callback = rhskinanimcallback;
    animdata->callbackdata = data;
    return animdata;
}

/*
================
RhSkinAnimGetCurrentAnimFrame

Returns the time of the first animation in 1/50 second, or -1 when none is playing

guess: frame1 and frame2 are the first bone's key frames before and after that time; -1 as well when they are the same
================
*/
RwReal RhSkinAnimGetCurrentAnimFrame(RhSkinAnimSkin *animskin)
{
    RpSkinFrame *frame0;
    RpSkinFrame *frame1;
    RpSkinFrame *frame2;

    if (!animskin->skinanimdata) {
        return -1.0f;
    }

    frame0 = (RpSkinFrame *) (animskin->skinanimdata->skeleton + 1);
    frame1 = (RpSkinFrame *) (animskin->skinanimdata->skeleton + 1) + animskin->skinanimdata->skeleton->numBones;
    frame2 = (RpSkinFrame *) (animskin->skinanimdata->skeleton + 1) + animskin->skinanimdata->skeleton->numBones * 2;

    if (frame1->time == frame2->time) {
        return -1.0f;
    }
    return frame0->time * 50.0f;
}

/*
================
rhAtomicGo
================
*/
static RwBool rhAtomicGo(RpAtomic *atomic, RwV3d *vector)
{
    RwFrameTranslate(RpAtomicGetFrame(atomic), vector, rwCOMBINEPOSTCONCAT);
    return TRUE;
}

/*
================
RhSkinAnimGetTotalTime

Returns the length of the first animation in 1/50 second, or -1 when none is playing
================
*/
RwInt32 RhSkinAnimGetTotalTime(RhSkinAnimSkin *animskin)
{
    RwReal total_time;

    if (!animskin->skinanimdata) {
        return -1;
    }

    total_time = animskin->skinanimdata->skeleton->pCurrentAnim->duration;

    return total_time * 50.0f;
}

/*
================
RhSkinAnimGetAnimFrame

Returns the time of an animation in 1/1000 second

BUG: the result is undefined when it is not playing
================
*/
RwInt32 RhSkinAnimGetAnimFrame(RhSkinAnimSkin *animskin, RwChar *name)
{
    int i;
    int value;
    RHSKINANIMDATA *animdata;

    animdata = animskin->skinanimdata;

    for (i = 0; animdata; i++) {
        if (!strcmp(animdata->name, name)) {
            value = animdata->skeleton->currentTime / 0.001f;
            break;
        }

        animdata = animdata->next;
    }

    return value;
}

/*
================
rhSkinAnimChangeSpeed
================
*/
void rhSkinAnimChangeSpeed(RhSkinAnimSkin *animskin, RwChar *name, RwReal speed)
{
    int i;
    RHSKINANIMDATA *animdata;

    animdata = animskin->skinanimdata;

    if (animdata) {
        for (i = 0; animdata; i++) {
            if (!strcmp(animdata->name, name)) {
                animdata->speed = speed;
                break;
            }

            animdata = animdata->next;
        }
    }
}

/*
================
rhSkinAnimChangeWeight
================
*/
void rhSkinAnimChangeWeight(RhSkinAnimSkin *animskin, RwChar *name, RwReal weight)
{
    int i;
    RHSKINANIMDATA *animdata;

    animdata = animskin->skinanimdata;

    if (animdata) {
        for (i = 0; animdata; i++) {
            if (!strcmp(animdata->name, name)) {
                animdata->weight = weight;
                break;
            }

            animdata = animdata->next;
        }
    }
}

/*
================
RhSkinAnimStopAnim
================
*/
void RhSkinAnimStopAnim(RhSkinAnimSkin *animskin, RwChar *name)
{
    int i;
    RHSKINANIMDATA *animdata;

    animdata = animskin->skinanimdata;

    for (i = 0; animdata; i++) {
        if (!strcmp(animdata->name, name)) {
            RhSkinAnimDataDestroy(animdata, animskin);
            break;
        }

        animdata = animdata->next;
    }
}

/*
================
RhSkinAnimIsAnimPlaying

Returns 1 when an animation is playing

BUG: the result is undefined when it is not. The test of animdata inside the loop can't fail; it belongs behind the loop
================
*/
RwBool RhSkinAnimIsAnimPlaying(RhSkinAnimSkin *animskin, RwChar *name)
{
    int i;
    int result;
    RHSKINANIMDATA *animdata;

    animdata = animskin->skinanimdata;

    for (i = 0; animdata; i++) {
        if (!strcmp(animdata->name, name)) {
            if (!animdata) {
                result = 0;
            } else {
                result = 1;
            }
            break;
        }

        animdata = animdata->next;
    }

    return result;
}

/*
================
rhSkinAnimTransAnim

The same as rhSkinAnimStartAnimProt, but puts the animation at the start of the list
================
*/
RhSkinAnimSkin *rhSkinAnimTransAnim(RhSkinAnimSkin *animskin, RwChar *name, RwReal starttime, RwReal endtime,
    RwReal speed, RwReal weight, RwInt32 loop, RwBool move)
{
    RHSKINANIMDATA *animdata;
    RHSKINANIMDATA *tmp;
    SKINANIMDATA *skinanim;

    if (animskin->skinanimdata) {
        if (animskin->skinanimdata->flag & 4) {
            return animskin;
        }
    }

    tmp = animskin->skinanimdata;

    animdata = rhSkinAnimDataCrate(animskin);
    assert_line(animdata, 888);
    animdata->name = name;

    skinanim = SkinAnimGet(name);
    if (!skinanim) {
        return NULL;
    }
    SkinSkeletonAnimSet(animdata->skeleton, skinanim);

    animdata->speed = speed;
    if (endtime >= 0.0f) {
        if (starttime > endtime) {
            animdata->speed *= -1.0f;
        }
    }
    animdata->weight = weight;
    RpSkinSkeletonSetCurrentAnimTime(animdata->skeleton, starttime);

    animdata->skeleton->animCallBackTime = -1.0f;
    animdata->endtime = endtime;

    if (loop) {
        animdata->flag |= 1;
    }
    if (move) {
        animdata->flag |= 2;
    }

    animskin->skinanimdata = animdata;

    if (tmp) {
        rhSkinAnimSet(animskin, tmp);
    } else {
        printf("ooooooooooooooooooooooooooooooooooo\n");
        printf("ooooooooooooooooooooooooooooooooooo\n");
        printf("ooooooooooooooooooooooooooooooooooo\n");
        printf("ooooooooooooooooooooooooooooooooooo\n");
        printf("ooooooooooooooooooooooooooooooooooo\n");
    }

    assert_line(animskin->skinanimdata, 928);

    return animskin;
}

/*
================
RSASSERT
================
*/
int RSASSERT(int value)
{
    assert_line(value, 935);
    return 0;
}
