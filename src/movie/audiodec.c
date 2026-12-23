// audiodec.c -- the movie's sound: from a ring buffer here to one in the IOP's memory, which the sound hardware plays
//
// movie->audioBuff has 0xC000 bytes, the IOP's buffer 0x6000. Data goes to the IOP in units of 512 bytes. The state is 0
// while the 40-byte header comes in, 1 while the IOP's buffer is filled for the first time, and 2 while it plays.
// The arguments of sceSdRemote are explained in sound/remote.c. 0x80E0 starts or stops playing a buffer, 0x8100 asks for
// the position in it. Registers 0xF80 and 0x1080 are the left and right volume of that sound.

#include "common.h"

/*
================
iopGetArea

Finds the free part of the IOP's buffer, up to 512 bytes before pos, where the sound hardware reads. It is in two areas
when it goes past the end of the buffer
================
*/
static inline void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + 0x6000 - ad->iopLastPos - 512) % 0x6000;

    len = len / 512 * 512;

    if (0x6000 - ad->iopLastPos >= len) {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = len;
        *pd1 = 0;
        *d1 = 0;
    } else {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = 0x6000 - ad->iopLastPos;
        *pd1 = ad->iopBuff;
        *d1 = len - (0x6000 - ad->iopLastPos);
    }
}

/*
================
sendToIOP

Copies size bytes to the address dst in the IOP's memory and waits for the end. Returns the number of bytes
================
*/
static int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = (u_int) src;
    transData.addr = dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}

/*
================
sendToIOP2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. What doesn't fit is left out at the end.
Returns the number of bytes copied
================
*/
static inline int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = s0 + s1 - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, ps0 + d0, s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, d0 - s0);
            sendToIOP(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, s1);
        }
    }
    return s0 + s1;
}

/*
================
audioDecCreate

Returns 0 when there is no memory for the IOP's buffer, else 1
================
*/
int audioDecCreate(AudioDec *ad)
{
    ad->state = 0;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopLastPos = 0;

    ad->iopBuff = (int) sceSifAllocIopHeap(0x6000);
    if (ad->iopBuff < 0) {
        return 0;
    }

    return 1;
}

/*
================
audioDecReset

Stops the sound
================
*/
void audioDecReset(AudioDec *ad)
{
    sceSdRemote(1, 0x80E0, 0, 2, 0, 0);
    sceSdRemote(1, 0x8010, 0xF80, 0);
    sceSdRemote(1, 0x8010, 0x1080, 0);

    ad->state = 0;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    return;
}

/*
================
audioDecBeginPut

Stores the two areas where the next data goes: the rest of the header and the start of the buffer while the header isn't
complete, else the free part of the buffer
================
*/
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == 0) {
        *ptr0 = (u_char *) &ad->sshd + ad->hdrCount;
        *len0 = 40 - ad->hdrCount;
        *ptr1 = movie->audioBuff;
        *len1 = 0xC000;
        return;
    }

    len = 0xC000 - ad->count;

    if (0xC000 - ad->put >= len) {
        *ptr0 = movie->audioBuff + ad->put;
        *len0 = len;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = movie->audioBuff + ad->put;
        *len0 = 0xC000 - ad->put;
        *ptr1 = movie->audioBuff;
        *len1 = len - (0xC000 - ad->put);
    }
}

/*
================
audioDecEndPut

Adds the size bytes that were just stored where audioDecBeginPut said
================
*/
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == 0) {
        int hdr_add = MIN(size, 40 - ad->hdrCount);

        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= 40) {
            ad->state = 1;

            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\n"
                   "header size:                            %d\n"
                   "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                   "sampling rate:                          %dHz\n"
                   "channels:                               %d\n"
                   "interleave size:                        %d\n"
                   "interleave start block address:         %d\n"
                   "interleave end block address:           %d\n",
                   ad->sshd.id[0], ad->sshd.id[1], ad->sshd.id[2], ad->sshd.id[3], ad->sshd.size, ad->sshd.type,
                   ad->sshd.rate, ad->sshd.ch, ad->sshd.interSize, ad->sshd.loopStart, ad->sshd.loopEnd);
            printf("[%c%c%c%c]\n"
                   "data size:                              %d\n",
                   ad->ssbd.id[0], ad->ssbd.id[1], ad->ssbd.id[2], ad->ssbd.id[3], ad->ssbd.size);
        }

        size -= hdr_add;
    }
    ad->put = (ad->put + size) % 0xC000;
    ad->count += size;
    ad->totalBytes += size;
    return;
}

/*
================
audioDecStart

Plays the IOP's buffer over and over, at full volume
================
*/
void audioDecStart(AudioDec *ad)
{
    sceSdRemote(1, 0x80E0, 0, 0x13, ad->iopBuff, 0x6000, ad->iopBuff);

    sceSdRemote(1, 0x8010, 0xF80, 0x7FFF);
    sceSdRemote(1, 0x8010, 0x1080, 0x7FFF);

    ad->state = 2;
}

/*
================
audioDecSendToIOP

Fills the IOP's buffer up from ours, once 512 bytes are there and have room
================
*/
void audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int pd1;
    int d0;
    int d1;
    u_char *ps0;
    u_char *ps1;
    int s0;
    int s1;
    int count_sent = 0;
    int countAdj;
    int pos;

    switch (ad->state) {
    case 0:
        return;

    case 1:
        pd0 = ad->iopBuff + ad->totalBytesSent % 0x6000;
        d0 = 0x6000 - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;

    case 2:
        pos = (sceSdRemote(1, 0x8100, 0) & 0xFFFFFF) - ad->iopBuff;
        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;
    }

    ps0 = movie->audioBuff + (ad->put - ad->count + 0xC000) % 0xC000;
    ps1 = movie->audioBuff;

    countAdj = ad->count / 512 * 512;

    s0 = MIN(movie->audioBuff + 0xC000 - ps0, countAdj);
    s1 = countAdj - s0;

    if (d0 + d1 >= 512 && s0 + s1 >= 512) {
        count_sent = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= count_sent;

    ad->totalBytesSent += count_sent;
    ad->iopLastPos = (ad->iopLastPos + count_sent) % 0x6000;
    return;
}
