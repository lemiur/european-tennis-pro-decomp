// movmain.c -- the movie player: memory, threads and state
//
// One thread reads the file and splits it into picture and sound data, another one decodes the pictures. The caller calls
// MovieUpdate in each frame, which lets them run and then copies a decoded picture into the raster. movie->status:
// 0 stopped, 1 filling the buffers, 2 playing, 3 told to stop, 4 all of the file is read, 5 finished.
// movie->movieInfo.flags: 1 start again at the end, 2 the movie has sound.
//
// Where a member is reached as (&movie->x)->y, the original had macros that took the structure's address: the code computes
// that address first. Their names aren't recorded.

#include "common.h"
#include "movie_in.h"

// registers of the DMA controller, with the names of Sony's manual
#define D_CTRL ((volatile u_int *) 0x1000E000)
#define D_STAT ((volatile u_int *) 0x1000E010)

static void fileReadMain(void);

MovieWork *movie = NULL;
void *movieAddress;

/*
================
MovieOpen

Gets the memory, creates the threads and opens the file. Returns FALSE when one of the buffers or the file can't be had.
Each block of memory is 60 bytes too large, and what is in it starts at the next multiple of 64
================
*/
RwBool MovieOpen(RwChar *bsfilename, RwUInt32 width, RwUInt32 height, RwUInt32 flags)
{
    char name[256];
    RwUInt32 mpegWorkSize;
    RwUInt32 voDataSize;
    RwUInt32 audioBuffSize = 0;
    RwUInt32 i;
    RwUInt32 tw;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    RwUInt32 th;    // unused as well
    RwRect rect;    // unused as well
    struct ThreadParam th_param;

    if (movie) {
        MovieClose();
    }
    printf("Movie Open...\n");
    printf("[%s]\n", bsfilename);
    printf("[WIDTH=%d:HEIGHT:%d]\n", width, height);

    strcpy(name, bsfilename);

    movieAddress = calloc(sizeof(MovieWork) + 60, 1);
    if (!movieAddress) {
        return FALSE;
    }
    movie = (MovieWork *) (((u_int) movieAddress + 63) / 64 * 64);

    // BUG: here and below, "%s:%s" is printed as it is. It was meant as the format for the two texts after it
    movie->vbd_addr = malloc(0x40000 + 60);
    if (!movie->vbd_addr) {
        printf("%s %s %s\n", "%s:%s", "MovieOpen", "cannot create vi buffer");
        free(movieAddress);
        movie = NULL;
        movieAddress = NULL;
        return FALSE;
    }
    movie->viBufData = (u_long128 *) (((u_int) movie->vbd_addr + 63) / 64 * 64);

    movie->vbt_addr = malloc(2112 + 60);    // 129 tags of 16 bytes, rounded up to 64
    if (!movie->vbt_addr) {
        printf("%s %s %s\n", "%s:%s", "MovieOpen", "cannot create vi tag  buffer");
        free(movie->vbd_addr);
        free(movieAddress);
        movie = NULL;
        movieAddress = NULL;
        return FALSE;
    }
    movie->viBufTag = (u_long128 *) (((u_int) movie->vbt_addr + 63) / 64 * 64);
    movie->viBufTagUnc = UncAddr(movie->viBufTag);

    mpegWorkSize = width * height * 9 / 2 + 5992;
    movie->mpegWork_addr = malloc(mpegWorkSize + 60);
    if (!movie->mpegWork_addr) {
        printf("%s %s %s\n", "%s:%s", "MovieOpen", "cannot create mpeg work buffer");
        free(movie->vbt_addr);
        free(movie->vbd_addr);
        free(movieAddress);
        movie = NULL;
        movieAddress = NULL;
        return FALSE;
    }
    movie->mpegWork = (u_char *) (((u_int) movie->mpegWork_addr + 63) / 64 * 64);
    movie->mpegWorkSize = mpegWorkSize;

    voDataSize = width * height * 4;
    for (i = 0; i < 5; i++) {
        movie->voData_addr[i] = malloc(voDataSize + 60);
        if (!movie->voData_addr[i]) {
            printf("%s %s %s\n", "%s:%s", "MovieOpen", "cannot create vo buffer");
            // BUG: when i is 0 it wraps round, and this frees what lies before the array, almost without end
            do {
                i--;
                free(movie->voData_addr[i]);
            } while (i);
            free(movie->mpegWork_addr);
            free(movie->vbt_addr);
            free(movie->vbd_addr);
            free(movieAddress);
            movie = NULL;
            movieAddress = NULL;
            return FALSE;
        }
        movie->voData[i] = (u_char *) (((u_int) movie->voData_addr[i] + 63) / 64 * 64);
    }

    if (flags & 2) {
        audioBuffSize = 0xC000;
        movie->audioBuff_addr = malloc(audioBuffSize + 60);
        if (!movie->audioBuff_addr) {
            printf("%s %s %s\n", "%s:%s", "MovieOpen", "cannot create auido buffer");
            for (i = 0; i < 5; i++) {
                free(movie->voData_addr[i]);
            }
            free(movie->mpegWork_addr);
            free(movie->vbt_addr);
            free(movie->vbd_addr);
            free(movieAddress);
            movie = NULL;
            movieAddress = NULL;
            return FALSE;
        }
        movie->audioBuff = (u_char *) (((u_int) movie->audioBuff_addr + 63) / 64 * 64);
    } else {
        movie->audioBuff = NULL;
    }

    movie->movieInfo.flags = flags;
    movie->movieInfo.frames = 0;

    movie->movieInfo.rect.x = 0;
    movie->movieInfo.rect.y = 0;
    movie->movieInfo.rect.w = width;
    movie->movieInfo.rect.h = height;
    movie->movieInfo.texture = NULL;

    movie->movieInfo.raster = NULL;

    *D_CTRL |= 3;    // turns the DMA controller on
    *D_STAT = 4;     // clears the interrupt flag of channel 2, which goes to the graphics chip

    dispCreate(&movie->display, width, height);

    th_param.entry = fileReadMain;
    th_param.stack = movie->fileReadStack;
    th_param.stackSize = 16384;
    th_param.initPriority = 1;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    movie->fileReadTh = CreateThread(&th_param);

    th_param.entry = videoDecMain;
    th_param.stack = movie->videoDecStack;
    th_param.stackSize = 16384;
    th_param.initPriority = 1;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    movie->videoDecTh = CreateThread(&th_param);

    if (!strFileOpen(&movie->strf, name)) {
        MovieClose();
        return FALSE;
    }
    movie->status = 0;
    return TRUE;
}

/*
================
MovieStart

Starts from the beginning and returns when the movie begins to play. A movie that already plays goes on
================
*/
void MovieStart(void)
{
    printf("Movie Start...\n");
    if (!movie) {
        return;
    }
    if (movie->status == 1 || movie->status == 2) {
        return;
    }
    if (movie->status) {
        MovieStop();
    }

    strFileRewind(&movie->strf);

    (&movie->readBuf)->put = (&movie->readBuf)->count = 0;

    sceMpegInit();
    videoDecCreate(&movie->videoDec, movie->mpegWork, movie->mpegWorkSize);

    if (movie->movieInfo.flags & 2) {
        audioDecCreate(&movie->audioDec);
    }

    sceMpegAddStrCallback(&movie->videoDec.mpeg, sceMpegStrM2V, 0, videoCallback, movie->readBufData);
    sceMpegAddStrCallback(&movie->videoDec.mpeg, sceMpegStrPCM, 0, pcmCallback, movie->readBufData);

    voBufCreate(&movie->voBuf);

    if (StartThread(movie->fileReadTh, NULL) != movie->fileReadTh) {
        for (;;) {
        }
    }
    if (StartThread(movie->videoDecTh, &movie->videoDec) != movie->videoDecTh) {
        for (;;) {
        }
    }
    movie->status = 1;
    printf("start thread\n");

    do {
        switchThread(1);
        MovieToRaster();
    } while (movie->status != 2);
    return;
}

/*
================
switchThread

Lets the next thread of priority 1 run. n says who calls, and isn't used: 0 the decoder, 1 the game, 2 the reader
================
*/
void switchThread(int n)
{
    RotateThreadReadyQueue(1);
}

/*
================
MovieStop

Tells the threads to stop, waits until they have, and ends them
================
*/
void MovieStop(void)
{
    printf("Movie Stop...\n");
    if (!movie) {
        return;
    }
    if (movie->status == 0) {
        return;
    }
    while (movie->status != 5) {
        if (movie->status == 2) {
            movie->status = 3;
        }
        switchThread(1);
        MovieToRaster();
    }

    voBufDelete(&movie->voBuf);

    TerminateThread(movie->videoDecTh);
    TerminateThread(movie->fileReadTh);

    viBufDelete(&movie->videoDec.vibuf);
    sceMpegDelete(&movie->videoDec.mpeg);
    if (movie->movieInfo.flags & 2) {
        sceSifFreeIopHeap((void *) (&movie->audioDec)->iopBuff);
    }

    movie->status = 0;
    return;
}

/*
================
MovieClose

Closes the file and gives everything back that MovieOpen took
================
*/
void MovieClose(void)
{
    RwUInt32 i;

    if (!movie) {
        return;
    }
    if (movie->status) {
        MovieStop();
    }
    strFileClose(&movie->strf);

    dispDelete(&movie->display);

    DeleteThread(movie->videoDecTh);
    DeleteThread(movie->fileReadTh);

    free(movie->audioBuff_addr);
    for (i = 0; i < 5; i++) {
        free(movie->voData_addr[i]);
    }
    free(movie->mpegWork_addr);
    free(movie->vbt_addr);
    free(movie->vbd_addr);

    free(movieAddress);
    movieAddress = NULL;
    movie = NULL;
    return;
}

/*
================
MovieUpdate

Called in each frame: lets the threads run and moves the next picture into the raster
================
*/
void MovieUpdate(void)
{
    if (!movie) {
        return;
    }
    if (movie->status == 0) {
        return;
    }
    if (movie->status == 5 && movie->movieInfo.flags & 1) {
        MovieStop();
        MovieStart();
    }
    switchThread(1);
    MovieToRaster();
    return;
}

/*
================
MovieSetRenderRect

Sets where on the screen MovieRender draws
================
*/
void MovieSetRenderRect(RwRect *rect)
{
    if (!movie) {
        return;
    }
    movie->movieInfo.rect.x = rect->x;
    movie->movieInfo.rect.y = rect->y;
    movie->movieInfo.rect.w = rect->w;
    movie->movieInfo.rect.h = rect->h;
}

/*
================
MovieRender
================
*/
void MovieRender(void)
{
    if (!movie) {
        return;
    }
    if (movie->status == 2 || movie->status == 3 || movie->status == 5) {
        RwRasterRenderScaled(movie->display.BgRaster, &movie->movieInfo.rect);
    }
    return;
}

/*
================
fileReadMain

The thread that reads the file. It sets the status to 2 once the buffers are full, and to 5 when all pictures are decoded
================
*/
static void fileReadMain(void)
{
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int readrest;
    int writerest;
    int count;
    int proceed;

    readrest = movie->strf.size;
    writerest = movie->strf.size - 4;

    printf("fileReadMain\n");
    while (movie->status != 4 && (&movie->videoDec)->state != 3) {
        if (movie->status == 3) {
            (&movie->videoDec)->state = 1;
        }

        // from the disc into the read buffer
        putsize = readBufBeginPut(&movie->readBuf, &put_ptr);
        if (readrest > 0 && putsize >= 0x10000) {
            count = strFileRead(&movie->strf, put_ptr, 0x10000);
            readBufEndPut(&movie->readBuf, count);
            readrest -= count;
        }
        switchThread(2);

        // from there to the decoders, through videoCallback and pcmCallback
        getsize = readBufBeginGet(&movie->readBuf, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&movie->videoDec.mpeg, get_ptr, getsize, movie->readBufData, 0x60000);

            readBufEndGet(&movie->readBuf, proceed);
            writerest -= proceed;
            if (writerest <= 0) {
                movie->status = 4;
            }
        }

        // play when there is sound for the whole IOP buffer, and all frame buffers are full
        if (movie->status == 1 && (!(movie->movieInfo.flags & 2) || (&movie->audioDec)->totalBytesSent >= 0x6000)
            && voBufIsFull(&movie->voBuf)) {
            if (movie->movieInfo.flags & 2) {
                audioDecStart(&movie->audioDec);
            }
            movie->status = 2;
        }
        if (movie->movieInfo.flags & 2) {
            audioDecSendToIOP(&movie->audioDec);
        }
    }

    while (!videoDecFlush(&movie->videoDec)) {
        switchThread(2);
    }
    strFileRewind(&movie->strf);

    while ((viBufCount(&movie->videoDec.vibuf) || !sceMpegIsRefBuffEmpty(&movie->videoDec.mpeg))
        && (&movie->videoDec)->state != 3) {
        switchThread(2);
    }
    if (movie->movieInfo.flags & 2) {
        audioDecReset(&movie->audioDec);
    }
    movie->status = 5;
    return;
}

/*
================
MovieGetMovieInfo
================
*/
RwBool MovieGetMovieInfo(MovieInfo **movi)
{
    if (!movie) {
        return FALSE;
    }
    *movi = &movie->movieInfo;
    return TRUE;
}

/*
================
MovieIsPlaying
================
*/
RwBool MovieIsPlaying(void)
{
    return movie && movie->status != 5 && movie->status != 0;
}

/*
================
MovieImageReady

Tells whether the raster has a picture
================
*/
RwBool MovieImageReady(void)
{
    return movie && movie->status != 0 && movie->status != 1;
}

/*
================
MovieGetRaster
================
*/
RwRaster *MovieGetRaster(void)
{
    if (movie) {
        return movie->display.BgRaster;
    } else {
        return NULL;
    }
}
