// vibuf.c -- the video decoder's input: a ring buffer that the DMA controller feeds to the image processor (IPU)
//
// movie->viBufData is a ring of 128 blocks of 2,048 bytes. For each block there is a DMA tag in movie->viBufTagUnc, and
// one more tag at the end leads back to the first. Channel 4 walks the tags from block dmaStart on, for dmaN blocks. The
// last tag of what is there has the id that ends the transfer. The bytes after the last full block are in readBytes.
// Each picture's time stamps go with the place of its data in the ring, in the ring movie->timeStamp with 640 entries.

#include "common.h"
#include "movie_in.h"

// the registers of the DMA controller and the IPU, with the names of Sony's manual
#define D3_CHCR    ((volatile u_int *) 0x1000B000)
#define D3_MADR    ((volatile u_int *) 0x1000B010)
#define D3_QWC     ((volatile u_int *) 0x1000B020)
#define D4_CHCR    ((volatile u_int *) 0x1000B400)
#define D4_MADR    ((volatile u_int *) 0x1000B410)
#define D4_QWC     ((volatile u_int *) 0x1000B420)
#define D4_TADR    ((volatile u_int *) 0x1000B430)
#define D_ENABLER  ((volatile u_int *) 0x1000F520)
#define D_ENABLEW  ((volatile u_int *) 0x1000F590)
#define IPU_CMD    ((volatile u_int *) 0x10002000)
#define IPU_CTRL   ((volatile u_int *) 0x10002010)
#define IPU_BP     ((volatile u_int *) 0x10002020)

/*
================
IsPtsInRegion

Tells whether tgt is one of the len bytes from pos on, in a ring of size bytes
================
*/
static inline int IsPtsInRegion(int tgt, int pos, int len, int size)
{
    int tgt1 = (tgt + size - pos) % size;

    return tgt1 < len;
}

/*
================
getFIFOindex

Returns the number of the block that addr is in. After the last tag the channel's address is the end of the tags: that is
block 0
================
*/
static int getFIFOindex(void *addr)
{
    if (addr == DmaAddr(movie->viBufTagUnc + 129)) {
        return 0;
    } else {
        return ((u_int) addr - (u_int) movie->viBufData) / 2048;
    }
}

/*
================
setD3_CHCR

Sets the control register of channel 3, which takes the IPU's output, while all channels are held
================
*/
static void setD3_CHCR(u_int val)
{
    *D_ENABLEW = *D_ENABLER | 0x10000;
    *D3_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~0x10000;
}

/*
================
setD4_CHCR

The same for channel 4, which feeds the IPU
================
*/
static void setD4_CHCR(u_int val)
{
    *D_ENABLEW = *D_ENABLER | 0x10000;
    *D4_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~0x10000;
}

/*
================
scTag2

Writes a DMA tag: qwc units of 16 bytes at addr. The ids used here are 3 (go on with the tag after this one), 2 (go on
with the tag at addr) and 0 (the end)
================
*/
static void scTag2(QWORD *q, void *addr, u_int id, u_int qwc)
{
    q->l[0] = (u_long) (u_int) addr << 32 | (long) id << 28 | qwc;
}

/*
================
viBufCreate
================
*/
int viBufCreate(ViBuf *f)
{
    int i;
    struct SemaParam param;

    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->isActive = 1;
    f->totalBytes = 0;

    f->count_ts = 0;
    f->wt_ts = 0;
    for (i = 0; i < 640; i++) {
        movie->timeStamp[i].pts = -1;
        movie->timeStamp[i].dts = -1;
        movie->timeStamp[i].pos = 0;
        movie->timeStamp[i].len = 0;
    }

    param.initCount = 1;
    param.maxCount = 1;
    f->sema = CreateSema(&param);

    for (i = 0; i < 128; i++) {
        scTag2((QWORD *) &movie->viBufTagUnc[i], &movie->viBufData[i * 128], 3, 128);
    }
    scTag2((QWORD *) (movie->viBufTagUnc + i), DmaAddr(movie->viBufTagUnc), 2, 0);

    *D4_QWC = 0;
    *D4_MADR = (u_int) DmaAddr(movie->viBufData);
    *D4_TADR = (u_int) DmaAddr(movie->viBufTagUnc);
    setD4_CHCR(5);

    return 1;
}

/*
================
viBufReset

Empties the buffer
================
*/
int viBufReset(ViBuf *f)
{
    int i;

    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->isActive = 1;
    f->totalBytes = 0;

    f->env.d4madr = 0;
    f->env.d4tadr = 0;
    f->env.d4qwc = 0;
    f->env.d4chcr = 0;

    for (i = 0; i < 128; i++) {
        scTag2((QWORD *) (movie->viBufTagUnc + i), movie->viBufData + i * 128, 3, 128);
    }
    scTag2((QWORD *) (movie->viBufTagUnc + i), DmaAddr(movie->viBufTagUnc), 2, 0);

    *D4_QWC = 0;
    *D4_MADR = (u_int) DmaAddr(movie->viBufData);
    *D4_TADR = (u_int) DmaAddr(movie->viBufTagUnc);
    setD4_CHCR(5);

    return 1;
}

/*
================
viBufBeginPut

Stores the two areas where the next data goes, the second for what goes past the end of the ring. 2 blocks stay free
================
*/
void viBufBeginPut(ViBuf *f, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int es;
    int en;
    int fs;
    int fn;

    WaitSema(f->sema);

    fs = (f->dmaStart + f->dmaN) * 2048;
    fn = (128 - 2 - f->dmaN) * 2048;

    es = (fs + f->readBytes) % 0x40000;
    en = fn - f->readBytes;

    if (0x40000 - es >= en) {
        *ptr0 = (u_char *) movie->viBufData + es;
        *len0 = en;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = (u_char *) movie->viBufData + es;
        *len0 = 0x40000 - es;
        *ptr1 = (u_char *) movie->viBufData;
        *len1 = en - (0x40000 - es);
    }

    SignalSema(f->sema);
    return;
}

/*
================
viBufEndPut

Adds the size bytes that were just stored where viBufBeginPut said
================
*/
void viBufEndPut(ViBuf *f, int size)
{
    WaitSema(f->sema);

    f->readBytes += size;
    f->totalBytes += size;

    SignalSema(f->sema);
    return;
}

/*
================
viBufAddDMA

Gives the full blocks that came in to the DMA channel. Returns 0 while it is stopped, else 1
================
*/
int viBufAddDMA(ViBuf *f)
{
    int i;
    int index;
    int id;
    int last;
    u_int d4chcr;
    int isNewData = 0;
    int consume;
    int read_start;
    int read_n;

    WaitSema(f->sema);

    if (!f->isActive) {
        return 0;    // BUG: keeps the semaphore, so the next WaitSema(f->sema) never returns
    }

    setD4_CHCR(5);
    d4chcr = *D4_CHCR;

    // take the blocks off that were sent
    index = getFIFOindex((void *) *D4_MADR);
    consume = (index + 128 - f->dmaStart) % 128;
    f->dmaStart = (f->dmaStart + consume) % 128;
    f->dmaN -= consume;

    read_start = (f->dmaStart + f->dmaN) % 128;
    read_n = f->readBytes / 2048;
    f->readBytes %= 2048;

    // the transfer doesn't end at the last block any more
    if (read_n > 0) {
        last = (f->dmaStart + f->dmaN + 128 - 1) % 128;
        scTag2((QWORD *) (movie->viBufTagUnc + last), movie->viBufData + last * 128, 3, 128);

        isNewData = 1;
    }

    index = read_start;
    for (i = 0; i < read_n; i++) {
        id = i == read_n - 1 ? 0 : 3;
        scTag2((QWORD *) (movie->viBufTagUnc + index), movie->viBufData + index * 128, id, 128);

        index = (index + 1) % 128;
    }

    f->dmaN += read_n;

    if (f->dmaN) {
        if (isNewData) {
            d4chcr = (d4chcr & 0x0FFFFFFF) | 3 << 28;    // the id of the tag it read last, which may have changed
        }
        setD4_CHCR(d4chcr | 0x100);
    }

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufStopDMA

Stops the channels to and from the IPU and keeps their registers for viBufRestartDMA
================
*/
int viBufStopDMA(ViBuf *f)
{
    WaitSema(f->sema);

    f->isActive = 0;

    setD4_CHCR(5);

    f->env.d4madr = *D4_MADR;
    f->env.d4tadr = *D4_TADR;
    f->env.d4qwc = *D4_QWC;
    f->env.d4chcr = *D4_CHCR;

    while (*IPU_CTRL & 0xF0) {    // the IPU's output isn't all taken
    }

    setD3_CHCR(0);
    f->env.d3madr = *D3_MADR;
    f->env.d3qwc = *D3_QWC;
    f->env.d3chcr = *D3_CHCR;

    f->env.ipubp = *IPU_BP;
    f->env.ipuctrl = *IPU_CTRL;

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufRestartDMA

Starts the channels again. The IPU's input queue is lost, so channel 4 goes back by what was in it
================
*/
int viBufRestartDMA(ViBuf *f)
{
    int bp = f->env.ipubp & 0x7F;
    int fp = f->env.ipubp >> 16 & 3;
    int ifc = f->env.ipubp >> 8 & 0xF;
    u_int d4madr_next = f->env.d4madr - ((fp + ifc) << 4);
    u_int d4qwc_next = f->env.d4qwc + (fp + ifc);
    u_int d4tadr_next = f->env.d4tadr;
    u_int d4chcr_next = f->env.d4chcr | 0x100;
    int index;
    int index_next;
    int id;

    WaitSema(f->sema);

    if (d4madr_next < (u_int) movie->viBufData) {
        // back past the start of the ring, into the last block
        d4qwc_next = ((u_int) movie->viBufData - d4madr_next) / 16;
        d4madr_next += 0x40000;
        d4tadr_next = (u_int) DmaAddr(movie->viBufTagUnc);
        id = f->env.d4madr == (u_int) movie->viBufData || f->env.d4madr == (u_int) movie->viBufData + 0x40000 ? 0 : 3;

        d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;

        if ((128 - f->dmaStart) % 128 < 0 || (128 - f->dmaStart) % 128 >= f->dmaN) {
            f->dmaStart = 127;
            f->dmaN++;
        }
    } else if ((index = getFIFOindex((void *) f->env.d4madr)) != (index_next = getFIFOindex((void *) d4madr_next))) {
        // back into the block before
        d4tadr_next = (u_int) DmaAddr(movie->viBufTagUnc + index);
        d4qwc_next = ((u_int) (movie->viBufData + index * 128) - d4madr_next) / 16;
        id = (u_int) movie->viBufData + (f->env.d4madr - (u_int) movie->viBufData) % 0x40000
            == (u_int) (movie->viBufData + (f->dmaStart + f->dmaN) % 128 * 128) ? 0 : 3;

        d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;

        if ((index_next + 128 - f->dmaStart) % 128 < 0 || (index_next + 128 - f->dmaStart) % 128 >= f->dmaN) {
            f->dmaStart = index_next;
            f->dmaN++;
        }
    }

    if (f->env.d3madr && f->env.d3qwc) {
        *D3_MADR = f->env.d3madr;
        *D3_QWC = f->env.d3qwc;
        setD3_CHCR(f->env.d3chcr | 0x100);
    }

    if (f->dmaN) {
        while ((int) *IPU_CTRL < 0) {    // bit 31: the IPU is busy
        }

        *IPU_CMD = bp;    // clears the input queue and skips the first bp bits
        while ((int) *IPU_CTRL < 0) {
        }
    }

    *D4_MADR = d4madr_next;
    *D4_TADR = d4tadr_next;
    *D4_QWC = d4qwc_next;
    if (f->dmaN) {
        setD4_CHCR(d4chcr_next);
    }

    *IPU_CTRL = f->env.ipuctrl;

    f->isActive = 1;

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufDelete
================
*/
int viBufDelete(ViBuf *f)
{
    setD4_CHCR(5);
    *D4_QWC = 0;
    *D4_MADR = 0;
    *D4_TADR = 0;

    DeleteSema(f->sema);
    return 1;
}

/*
================
viBufIsActive
================
*/
int viBufIsActive(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->isActive;

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufCount

Returns the number of bytes in the buffer
================
*/
int viBufCount(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->dmaN * 2048 + f->readBytes;

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufFlush

Makes the last block a full one, so that viBufAddDMA sends it too
================
*/
void viBufFlush(ViBuf *f)
{
    WaitSema(f->sema);

    f->readBytes = (f->readBytes + 2047) / 2048 * 2048;

    SignalSema(f->sema);
    return;
}

/*
================
viBufCheckPts

Tells whether pos is in the data of one of the time stamps
================
*/
static int viBufCheckPts(ViBuf *f, int pos)
{
    int tscount;
    int wt;
    int isEnd = 0;
    int ret = 0;

    tscount = f->count_ts;
    wt = f->wt_ts;

    if (tscount > 0) {
        int i;

        for (i = 0; i < tscount && !isEnd; i++) {
            int rd = (wt - tscount + 640 + i) % 640;

            if (IsPtsInRegion(pos, movie->timeStamp[rd].pos, movie->timeStamp[rd].len, 0x40000)) {
                isEnd = 1;
                ret = 1;
            }
        }
    }
    return ret;
}

/*
================
viBufModifyPts

Takes the oldest time stamps off, or shortens them, where the data of new_ts lies over theirs
================
*/
static int viBufModifyPts(ViBuf *f, TimeStamp *new_ts)
{
    TimeStamp *ts;
    int rd = (f->wt_ts - f->count_ts + 640) % 640;
    int loop = 1;

    if (f->count_ts > 0) {
        while (loop) {
            ts = &movie->timeStamp[rd];

            if (ts->len == 0 || new_ts->len == 0) {
                break;
            }

            if (viBufCheckPts(f, new_ts->pos)) {
                if (ts->pts >= 0) {
                    ts->pts = -1;
                    ts->dts = -1;
                    ts->pos = 0;
                    ts->len = 0;
                }
                f->count_ts = MAX(f->count_ts - 1, 0);
            } else if (IsPtsInRegion(ts->pos, new_ts->pos, new_ts->len, 0x40000)) {
                int len = new_ts->pos + new_ts->len - ts->pos;

                ts->pos += len;
                ts->len -= len;
                if (ts->len == 0) {
                    if (ts->pts >= 0) {
                        ts->pts = -1;
                        ts->dts = -1;
                        ts->pos = 0;
                        ts->len = 0;
                    }
                    f->count_ts = MAX(f->count_ts - 1, 0);
                }
            } else {
                loop = 0;
            }

            rd = (rd + 1) % 640;
        }
    }

    return 0;
}

/*
================
viBufPutTs

Adds the time stamps ts. Returns 0 when there is no room, else 1
================
*/
int viBufPutTs(ViBuf *f, TimeStamp *ts)
{
    int ret = 0;

    WaitSema(f->sema);

    if (f->count_ts < 640) {
        viBufModifyPts(f, ts);

        movie->timeStamp[f->wt_ts].pts = ts->pts;
        movie->timeStamp[f->wt_ts].dts = ts->dts;
        movie->timeStamp[f->wt_ts].pos = ts->pos;
        movie->timeStamp[f->wt_ts].len = ts->len;

        f->count_ts++;
        f->wt_ts = (f->wt_ts + 1) % 640;
        ret = 1;
    }

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufGetTs

Stores the time stamps of the picture that the IPU is at, or -1 when there are none, and takes those before it off
================
*/
int viBufGetTs(ViBuf *f, TimeStamp *ts)
{
    u_int d4madr = *D4_MADR;
    u_int ipubp = *IPU_BP;
    int bp = f->env.ipubp & 0x7F;    // guess: ipubp was meant. This is the value of the last viBufStopDMA
    int fp = ipubp >> 16 & 3;
    int ifc = ipubp >> 8 & 0xF;
    u_int d4madr_next = d4madr - ((fp + ifc) << 4);
    u_int stop;
    int isEnd = 0;
    int tscount;
    int wt;
    int minusCount = 0;

    WaitSema(f->sema);

    ts->pts = -1;
    ts->dts = -1;

    stop = (d4madr_next + (bp >> 3) + 0x40000 - (u_int) movie->viBufData) % 0x40000;

    tscount = f->count_ts;
    wt = f->wt_ts;

    if (tscount > 0) {
        int i;

        for (i = 0; i < tscount && !isEnd; i++) {
            int rd = (wt - tscount + 640 + i) % 640;

            if (IsPtsInRegion(stop, movie->timeStamp[rd].pos, movie->timeStamp[rd].len, 0x40000)) {
                if (movie->timeStamp[rd].pts >= 0) {
                    ts->pts = movie->timeStamp[rd].pts;
                    ts->dts = movie->timeStamp[rd].dts;
                    movie->timeStamp[rd].pts = -1;
                    movie->timeStamp[rd].dts = -1;
                }
                isEnd = 1;
            } else {
                minusCount++;
            }
        }
        f->count_ts -= MIN(minusCount, f->count_ts);
    }

    SignalSema(f->sema);

    return 1;
}
