// rhsknfrm.c -- the bones of a skin as frames

#include "common.h"

RwFrame RhSkinFrameGetFrameFrame;    // what RhSkinFrameGetFrame returns

/*
================
RhSkinFrameGetFrame

Returns a copy of the frame of bone id, moved to where the atomic is. The next call overwrites it. For an id that the skin
does not have, returns the frame of the atomic
================
*/
RwFrame *RhSkinFrameGetFrame(RhSkinAnimSkin *animskin, RwInt32 id)
{
    RwMatrix *matrix;
    RpSkin *skin;
    RwFrame *frame;

    skin = animskin->skin;

    frame = RpAtomicGetFrame(animskin->atomic);

    if (id >= RhSkinFrameGetNumFrames(animskin)) {
        return frame;
    }
    RwFrameGetLTM(skin->pBoneInfo[id].pFrame);
    RhSkinFrameGetFrameFrame = *skin->pBoneInfo[id].pFrame;

    matrix = RwFrameGetLTM(frame);

    RwFrameTransform(&RhSkinFrameGetFrameFrame, matrix, rwCOMBINEPOSTCONCAT);

    RwMatrixTransform(RwFrameGetLTM(&RhSkinFrameGetFrameFrame), RwFrameGetLTM(frame), rwCOMBINEPOSTCONCAT);
    RwFrameGetLTM(&RhSkinFrameGetFrameFrame);

    return &RhSkinFrameGetFrameFrame;
}

/*
================
RhSkinFrameGetNumFrames
================
*/
RwInt32 RhSkinFrameGetNumFrames(RhSkinAnimSkin *animskin)
{
    return animskin->skin->numBones;
}

/*
================
RhSkinFrameInitialize

Gives every bone a frame
================
*/
RhSkinAnimSkin *RhSkinFrameInitialize(RhSkinAnimSkin *animskin)
{
    RwInt32 i;
    RwInt32 n;
    RwInt32 index;
    RwFrame *frame;

    n = animskin->skin->numBones;

    for (i = 0; i < n; i++) {
        index = RpSkinBoneTagToBoneIndex(animskin->skin, i);
        frame = RwFrameCreate();
        RpSkinAttachFrameToBone(animskin->skin, index, frame);
    }

    return animskin;
}

/*
================
RhSkinFrameCopyFrames

Copies the current pose of one skin to another with the same bones
================
*/
RwBool RhSkinFrameCopyFrames(RhSkinAnimSkin *animskindst, RhSkinAnimSkin *animskinsrc)
{
    RwInt32 i;
    RwInt32 num;
    RpSkinFrame *skinframedst;
    RpSkinFrame *skinframesrc;
    RpSkin *skindst;
    RpSkin *skinsrc;

    skindst = animskindst->skin;
    skinsrc = animskinsrc->skin;

    num = RhSkinFrameGetNumFrames(animskindst);
    // the spaces are part of the text that assert prints
    assert_line(RhSkinFrameGetNumFrames( animskindst ) == RhSkinFrameGetNumFrames( animskinsrc ), 111);
    skinframedst = (RpSkinFrame *) (skindst->pCurrentSkeleton + 1);
    skinframesrc = (RpSkinFrame *) (skinsrc->pCurrentSkeleton + 1);

    for (i = 0; i < num; i++) {
        skinframedst[i] = skinframesrc[i];
    }

    return TRUE;
}
