// disp.c -- puts the movie's decoded frames into a raster

#include "common.h"
#include "movie_in.h"

/*
================
movie_Size2Exp

Returns the smallest power of two that is not less than n
================
*/
int movie_Size2Exp(int n)
{
    int mask;

    mask = 0x40000000;
    n--;
    while (mask) {
        if (n & mask) {
            break;
        }
        mask >>= 1;
    }
    return mask << 1;
}

/*
================
dispCreate

Creates the raster, large enough for the image and with powers of two for its size
================
*/
void dispCreate(Display *d, RwInt32 image_w, RwInt32 image_h)
{
    d->image_w = image_w;
    d->image_h = image_h;

    d->BgRaster = RwRasterCreate(movie_Size2Exp(image_w), movie_Size2Exp(image_h), 32, rwRASTERTYPETEXTURE);
    return;
}

/*
================
dispDelete
================
*/
void dispDelete(Display *d)
{
    RwRasterDestroy(d->BgRaster);
    return;
}

/*
================
loadImage

Copies frame idx into the raster and takes it off the queue. A frame is stored as columns 16 pixels wide, from the left
to the right
================
*/
static inline void loadImage(Display *d, int idx)
{
    RwInt32 stride;
    RwUInt8 *dp;
    RwUInt8 *dp2;
    RwUInt8 *sp;
    RwInt32 i;
    RwInt32 j;

    sp = movie->voData[idx];
    dp = RwRasterLock(d->BgRaster, 0, rwRASTERLOCKWRITE);
    stride = RwRasterGetStride(d->BgRaster);

    for (i = 0; i < d->image_w / 16; i++) {
        dp2 = dp;
        for (j = 0; j < d->image_h; j++) {
            memcpy(dp, sp, 16 * 4);
            dp += stride;
            sp += 16 * 4;
        }
        dp = dp2;
        dp += 16 * 4;
    }
    RwRasterUnlock(d->BgRaster);
    voBufDecCount(&movie->voBuf);
    return;
}

/*
================
MovieToRaster

Moves the next decoded frame, if there is one, into the raster. Does so only while the movie's status is 2 to 4
================
*/
void MovieToRaster(void)
{
    int voidx;

    if (movie->status >= 2 && movie->status < 5) {
        voidx = voBufGetTag(&movie->voBuf);
        if (voidx >= 0) {
            loadImage(&movie->display, voidx);
        }
    }
    return;
}
