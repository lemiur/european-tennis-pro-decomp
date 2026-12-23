// videodec.c -- decodes the movie's pictures with Sony's MPEG library, in a thread of its own
//
// VideoDec.state: 0 decoding, 1 told to stop, 2 all data is in the input buffer, 3 the thread has finished.

#include "common.h"
#include "movie_in.h"

static int decBs0(VideoDec *vd);
static int mpegError(sceMpeg *mp, sceMpegCbDataError *cberror, void *anyData);
static int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf);
static int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf);
static int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf);
static int mpegTS(sceMpeg *mp, sceMpegCbDataTimeStamp *cbts, void *vibuf);
static int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

/*
================
videoDecReset
================
*/
inline void videoDecReset(VideoDec *vd)
{
    vd->state = 0;
}

/*
================
videoDecCreate

Sets up the MPEG library, with the functions that it calls while it decodes
================
*/
void videoDecCreate(VideoDec *vd, u_char *mpegWork, int mpegWorkSize)
{
    sceMpegCreate(&vd->mpeg, mpegWork, mpegWorkSize);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbError, mpegError, NULL);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbNodata, mpegNodata, &vd->vibuf);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbStopDMA, mpegStopDMA, &vd->vibuf);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbRestartDMA, mpegRestartDMA, &vd->vibuf);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbTimeStamp, mpegTS, &vd->vibuf);

    videoDecReset(vd);

    viBufCreate(&vd->vibuf);
    return;
}

/*
================
videoDecPutTs

Keeps the time stamps of the len bytes at start, which are in the input buffer. Returns 0 when there is no room, else 1
================
*/
int videoDecPutTs(long pts_val, long dts_val, u_char *start, int len)
{
    TimeStamp ts;

    ts.pts = pts_val;
    ts.dts = dts_val;
    ts.pos = start - (u_char *) movie->viBufData;
    ts.len = len;
    return viBufPutTs(&movie->videoDec.vibuf, &ts);
}

/*
================
videoDecFlush

Called when all data has come in: adds the code that ends a sequence of pictures. Returns 0 when there is no room yet, else 1
================
*/
int videoDecFlush(VideoDec *vd)
{
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    u_char seq_end_code[4] = { 0x00, 0x00, 0x01, 0xB7 };
    int d0;
    int d1;
    int len;

    viBufBeginPut(&vd->vibuf, &pd0, &d0, &pd1, &d1);

    if (d0 + d1 < 4) {
        return 0;
    }

    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = cpy2area(pd0Unc, d0, pd1Unc, d1, seq_end_code, 4, NULL, 0);

    viBufEndPut(&movie->videoDec.vibuf, len);

    viBufFlush(&vd->vibuf);

    if (vd->state == 0) {
        vd->state = 2;
    }

    return 1;
}

/*
================
videoDecMain

The thread that decodes. At the end it gives the game some time to show the pictures that are left
================
*/
void videoDecMain(VideoDec *vd)
{
    int i;

    printf("videoDecMain\n");
    viBufReset(&vd->vibuf);
    voBufReset(&movie->voBuf);

    decBs0(vd);

    for (i = 0; i < 100000; i++) {
        if (movie->voBuf.count) {
            switchThread(0);
        } else {
            break;
        }
    }

    videoDecSetState(vd, 3);
}

/*
================
decBs0

Decodes pictures into the frame buffers up to the end of the movie. Returns -1 when it was told to stop or when no frame
buffer became free in 100,000 turns, else 1
================
*/
static int decBs0(VideoDec *vd)
{
    u_char *voData;
    sceIpuRGB32 *rgb32;
    int ret;
    int i;
    int status = 1;
    sceMpeg *mp = &vd->mpeg;

    while (!sceMpegIsEnd(&vd->mpeg)) {
        if (vd->state == 1) {
            status = -1;
            break;
        }

        for (i = 0; i < 100000; i++) {
            if (!(voData = voBufGetData(&movie->voBuf))) {
                switchThread(0);
            } else {
                break;
            }
        }
        if (i >= 100000) {
            status = -1;
            break;
        }

        rgb32 = (sceIpuRGB32 *) voData;

        // the picture's size in blocks of 16 x 16 pixels
        ret = sceMpegGetPicture(mp, rgb32, (movie->display.image_w / 16) * (movie->display.image_h / 16));

        if (ret < 0) {
            printf("decBs0 : sceMpegGetPicture() decode error\n");
        }

        // the frame goes into the queue. One line in the original: a macro that took the address of voBuf
        (&movie->voBuf)->count++;
        (&movie->voBuf)->write = ((&movie->voBuf)->write + 1) % 5;

        switchThread(0);
    }

    sceMpegReset(mp);

    return status;
}

/*
================
mpegError
================
*/
static int mpegError(sceMpeg *mp, sceMpegCbDataError *cberror, void *anyData)
{
    printf("/ / / / mpegError(%s)\n", cberror->errMessage);

    return 1;
}

/*
================
mpegNodata

Called when the image processor needs data
================
*/
static int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf)
{
    switchThread(0);
    viBufAddDMA(vibuf);
    return 1;
}

/*
================
mpegStopDMA
================
*/
static int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf)
{
    viBufStopDMA(vibuf);
    return 1;
}

/*
================
mpegRestartDMA
================
*/
static int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *vibuf)
{
    viBufRestartDMA(vibuf);
    return 1;
}

/*
================
mpegTS

Called when the library wants a picture's time stamps
================
*/
static int mpegTS(sceMpeg *mp, sceMpegCbDataTimeStamp *cbts, void *vibuf)
{
    TimeStamp ts;

    viBufGetTs(vibuf, &ts);
    cbts->pts = ts.pts;
    cbts->dts = ts.dts;
    return 1;
}

/*
================
cpy2area

The same as copy2area in read.c
================
*/
static int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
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
