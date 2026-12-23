// exanim.c -- sequences of skin animations that play one after the other

#include "common.h"

static ExAnimPlayData exanimplaydata[32];

/*
================
ExAnimSystemInit
================
*/
RwBool ExAnimSystemInit(void)
{
    RwInt32 i;

    for (i = 0; i < 32; i++) {
        exanimplaydata[i].exanimdata = NULL;
    }

    return TRUE;
}

/*
================
ExAnimPlayDataGet

Returns an entry that is not in use, or NULL
================
*/
static ExAnimPlayData *ExAnimPlayDataGet(void)
{
    RwInt32 i;

    for (i = 0; i < 32; i++) {
        if (!exanimplaydata[i].exanimdata) {
            return &exanimplaydata[i];
        }
    }

    return NULL;
}

/*
================
ExAnimPlayDataDel

BUG: the parameter hides the array of the same name, so the search is in what it points to and always ends at i = 0. The
right entry is freed all the same, but the assert never fails
================
*/
static ExAnimPlayData *ExAnimPlayDataDel(ExAnimPlayData *exanimplaydata)
{
    RwInt32 i;

    for (i = 0; i < 32; i++) {
        if (exanimplaydata == &exanimplaydata[i]) {
            exanimplaydata[i].exanimdata = NULL;
            return &exanimplaydata[i];
        }
    }

    assert_line(0, 55);
    return NULL;
}

/*
================
ExAnimCallBack

Called at the end of an animation: starts the next one of the sequence
================
*/
static RhSkinAnimSkin *ExAnimCallBack(RhSkinAnimSkin *animskin, RHSKINANIMDATA *skinanim, void *data)
{
    ExAnimPlayData *playdata = data;
    ExAnimUnit *anim;

    playdata->no++;

    if (playdata->no >= playdata->exanimdata->num) {
        if (playdata->flag & 1) {
            playdata->no = 0;
        } else {
            ExAnimPlayDataDel(playdata);
            return animskin;
        }
    }

    anim = playdata->exanimdata->unit[playdata->no];

    RhSkinAnimStartAnim(animskin, anim->skaname, anim->starttime, anim->endtime, anim->speed, 1.0f,
        playdata->flag & 1, playdata->flag & 2, playdata->exanimdata->blendtime[playdata->no]);
    RhSkinAnimSetTerminateCallBack(animskin->skinanimdata, ExAnimCallBack, data);

    return animskin;
}

/*
================
ExAnimStart

Starts a sequence with its first animation. blendtime is for that one, exanimdata->blendtime for the others

BUG: nothing clears playdata->flag, so an entry that was once used with loop or move keeps them
================
*/
RhSkinAnimSkin *ExAnimStart(RhSkinAnimSkin *animskin, ExAnimData *exanimdata, RwInt32 loop, RwBool move, RwReal blendtime)
{
    ExAnimPlayData *playdata = ExAnimPlayDataGet();
    ExAnimUnit *anim = exanimdata->unit[0];

    playdata->no = 0;
    playdata->exanimdata = exanimdata;
    if (loop) {
        playdata->flag |= 1;
    }
    if (move) {
        playdata->flag |= 2;
    }

    RhSkinAnimStartAnim(animskin, anim->skaname, anim->starttime, anim->endtime, anim->speed, 1.0f, loop, move, blendtime);
    RhSkinAnimSetTerminateCallBack(animskin->skinanimdata, ExAnimCallBack, playdata);

    return animskin;
}

/*
================
ExAnimDataCreate

The arrays for the units and their blend times are in the same block of memory, behind the structure
================
*/
ExAnimData *ExAnimDataCreate(RwInt32 exanimunitnum)
{
    RwMemoryFunctions *mf = RwOsGetMemoryInterface();
    RwUInt8 *data;

    data = mf->rwmalloc(sizeof(ExAnimData) + exanimunitnum * (sizeof(ExAnimUnit *) + sizeof(RwReal)));
    ((ExAnimData *) data)->num = exanimunitnum;
    ((ExAnimData *) data)->unit = (ExAnimUnit **) (data + sizeof(ExAnimData));
    ((ExAnimData *) data)->blendtime = (RwReal *) (data + sizeof(ExAnimData) + exanimunitnum * sizeof(ExAnimUnit *));

    return (ExAnimData *) data;
}

/*
================
ExAnimDataDestroy
================
*/
ExAnimData *ExAnimDataDestroy(ExAnimData *exanimdata)
{
    RwMemoryFunctions *mf = RwOsGetMemoryInterface();

    mf->rwfree(exanimdata);

    return NULL;
}

/*
================
ExAnimStop

Ends all animations of a skin and the sequences they belong to
================
*/
RwBool ExAnimStop(RhSkinAnimSkin *animskin)
{
    RwInt32 i;
    ExAnimPlayData *data;

    for (; animskin->skinanimdata;) {
        data = animskin->skinanimdata->callbackdata;
        for (i = 0; i < 32; i++) {
            if (&exanimplaydata[i] == data) {
                ExAnimPlayDataDel(data);
            }
        }
        RhSkinAnimDataDestroy(animskin->skinanimdata, animskin);
    }

    return TRUE;
}
