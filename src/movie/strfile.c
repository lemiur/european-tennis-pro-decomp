// strfile.c -- streams a movie file from the disc

#include "common.h"

/*
================
strFileOpen

Finds the file, trying up to 5 times, and starts streaming it. Returns 0 when it can't be found, else 1
================
*/
int strFileOpen(StrFile *file, char *filename)
{
    sceCdRMode mode;
    int j;
    int k;
    int ret;

    file->iopBuf = sceSifAllocIopHeap(80 * 2048 + 16);    // 80 sectors, and room to align them
    sceCdStInit(80, 5, ((u_int) file->iopBuf + 15) / 16 * 16);

    for (j = 0; j < 5; j++) {
        do {
            ret = sceCdDiskReady(0);
            for (k = 0; k < 10000; k++) {
            }
        } while (ret != 2);    // 2: the drive is ready
        ret = sceCdSearchFile(&file->fp, filename);
        if (ret) {
            break;
        }
    }
    if (ret == 0) {
        printf("file '%s' could not open in movie/strFileOpen.(ret=%d)\n", filename, ret);
        return 0;
    }

    file->size = file->fp.size;
    mode.trycount = 0;
    mode.spindlctrl = 0;
    mode.datapattern = 0;
    sceCdStStart(file->fp.lsn, &mode);

    return 1;
}

/*
================
strFileClose
================
*/
int strFileClose(StrFile *file)
{
    sceCdStStop();
    sceSifFreeIopHeap(file->iopBuf);

    return 1;
}

/*
================
strFileRead

Reads size bytes, rounded down to whole sectors of 2,048 bytes. Returns the number of bytes read
================
*/
int strFileRead(StrFile *file, void *buff, int size)
{
    int count;
    u_int err;

    count = sceCdStRead(size >> 11, buff, 1, &err);
    count <<= 11;

    return count;
}

/*
================
strFileRewind

Goes back to the start of the file, trying until it works
================
*/
void strFileRewind(StrFile *file)
{
    while (!sceCdStSeek(file->fp.lsn)) {
    }
    return;
}
