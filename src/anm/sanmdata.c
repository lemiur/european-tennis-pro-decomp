// sanmdata.c -- the buffer with all compressed skin animations

#include "common.h"

SKINANIMBUFF *skinanimbuff;

/*
================
SkinAnimSetBuff

Takes over a buffer of animations. Its pointers are stored as if it was at 0xA0020000, so they are moved to where it is
================
*/
void SkinAnimSetBuff(void *addr)
{
    int i;

    skinanimbuff = addr;

    for (i = 0; skinanimbuff[i].anim; i++) {
        skinanimbuff[i].anim = (SKINANIMDATA *) ((RwChar *) skinanimbuff[i].anim + ((int) skinanimbuff - 0xA0020000));
        skinanimbuff[i].name += (int) skinanimbuff - 0xA0020000;
    }
}

/*
================
SkinAnimDataInit

Points every animation at its frames, which follow its header
================
*/
RwBool SkinAnimDataInit(void)
{
    RwInt32 i;
    void **work;

    for (i = 0; skinanimbuff[i].anim; i++) {
        work = (void **) &skinanimbuff[i].anim->frame;
        *work = skinanimbuff[i].anim + 1;
    }

    return TRUE;
}

/*
================
SkinAnimGet

Returns the animation of that name, or NULL
================
*/
SKINANIMDATA *SkinAnimGet(RwChar *animname)
{
    RwInt32 i;

    for (i = 0; i < 320; i++) {
        if (!strcmp(skinanimbuff[i].name, animname)) {
            return skinanimbuff[i].anim;
        }
    }

    return NULL;
}
