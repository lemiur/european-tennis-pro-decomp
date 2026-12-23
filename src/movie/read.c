// read.c -- callbacks of the MPEG demultiplexer: they copy the movie's streams to the decoders' buffers

#include "common.h"
#include "movie_in.h"

/*
================
copy2area

Copies the areas ps0 and ps1, of s0 and s1 bytes, one after the other into the areas pd0 and pd1, of d0 and d1 bytes.
Returns the number of bytes copied, or 0 when they don't fit
================
*/
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, d0 - s0);
            memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, s1);
        }
    }

    return s0 + s1;
}

/*
================
videoCallback

Gives the video decoder the bytes in str, which is in the ring of 0x60000 bytes at data
================
*/
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    u_char *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = rb;
    int s0 = MIN(rb + 0x60000 - str->data, (int) str->len);
    int s1 = str->len - s0;
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int d0;
    int d1;
    int len;

    viBufBeginPut(&movie->videoDec.vibuf, &pd0, &d0, &pd1, &d1);
    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = copy2area(pd0Unc, d0, pd1Unc, d1, ps0, s0, ps1, s1);

    if (len > 0) {
        videoDecPutTs(str->pts, str->dts, pd0, len);
    }

    viBufEndPut(&movie->videoDec.vibuf, len);

    return len > 0;
}

/*
================
pcmCallback

Gives the audio decoder the bytes in str, which is in the ring of 0x60000 bytes at data. The first 4 bytes are left out
================
*/
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    u_char *ps0;
    u_char *ps1;
    int s0;
    int s1;
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int len;

    ps0 = str->data + 4;
    if (ps0 >= (u_char *) data + 0x60000) {
        ps0 -= 0x60000;
    }
    len = str->len - 4;
    if (movie->movieInfo.flags & 2) {
        ps1 = data;
        s0 = MIN((u_char *) data + 0x60000 - ps0, len);
        s1 = len - s0;

        audioDecBeginPut(&movie->audioDec, &pd0, &d0, &pd1, &d1);
        len = copy2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);

        audioDecEndPut(&movie->audioDec, len);
    }

    return len > 0;
}
