// utl_si.c -- reads a picture back from the graphics memory
//
// Works like the image store functions of Sony's libgraph, but in the background: GsExecStoreImage sends the request,
// an interrupt handler turns the bus round when the graphics synthesizer has it, and GsSyncStoreImage waits for the
// end.

#include "common.h"

// the registers, with the names of Sony's manual
#define VIF1_STAT  ((volatile u_int *) 0x10003C00)
#define VIF1_FBRST ((volatile u_int *) 0x10003C10)
#define VIF1_FIFO  ((volatile u_long128 *) 0x10005000)
#define GIF_CTRL   ((volatile u_int *) 0x10003000)
#define D1_CHCR    ((volatile u_int *) 0x10009000)
#define D1_MADR    ((volatile u_int *) 0x10009010)
#define D1_QWC     ((volatile u_int *) 0x10009020)
#define GS_CSR     ((volatile u_long *) 0x12001000)
#define GS_BUSDIR  ((volatile u_long *) 0x12001040)

static int IntGsStoreImageHandler(void);
static void GsStoreImageError(int no);

static int IntcGsId;

// The transfer. DMA takes the first dmasizeq quadwords. The program reads remq more, then one of which only remb bytes
// belong to the picture, then rsizeq that don't. status is 1 until the interrupt
static GsStoreImage ip;

/*
================
GsSetDefStoreImage

Prepares the request for w * h pixels at x, y of the buffer sbp. Returns its size in quadwords
================
*/
int GsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h)
{
    sp->vifcode[0] = 0;             // NOP
    sp->vifcode[1] = 0x06008000;    // MSKPATH3: stop the transfers that go to the GIF directly
    sp->vifcode[2] = 0x13000000;    // FLUSHA
    sp->vifcode[3] = 0x50000006;    // DIRECT, 6 quadwords

    *(u_long128 *) &sp->giftag = 0;
    sp->giftag.NLOOP = 5;
    sp->giftag.EOP = 1;
    sp->giftag.NREG = 1;
    sp->giftag.REGS0 = 0xE;         // each quadword is a register's value and its address

    *(u_long *) &sp->bitbltbuf = (u_long) sbp | ((u_long) sbw << 16) | ((u_long) spsm << 24);
    sp->bitbltbufaddr = 0x50;
    *(u_long *) &sp->trxpos = (u_long) x | ((u_long) y << 16);
    sp->trxposaddr = 0x51;
    *(u_long *) &sp->trxreg = (u_long) w | ((u_long) h << 32);
    sp->trxregaddr = 0x52;
    *(u_long *) &sp->finish = 0;
    sp->finishaddr = 0x61;
    *(u_long *) &sp->trxdir = 1;    // from the graphics memory
    sp->trxdiraddr = 0x53;

    ip.h = sp->trxreg.RRH;          // GsExecStoreImage may change the one in the request

    return 7;
}

/*
================
GsExecStoreImage

Sends the request. The picture goes to dstaddr. If it doesn't end with a full quadword, more lines are requested, so
that the transfer does. Returns -1 if an earlier transfer doesn't end
================
*/
int GsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr)
{
    u_int vcnt = 0;
    int w;
    int h;
    int allsizeq;
    int ah = 0;
    int sizeb = 0;

    ip.dmasizeq = 0;
    ip.rsizeq = 0;
    ip.remq = 0;
    ip.remb = 0;
    ip.dstaddr = dstaddr;

    w = sp->trxreg.RRW;
    h = sp->trxreg.RRH = ip.h;

    switch (sp->bitbltbuf.SPSM) {
    case 0x00:    // PSMCT32
    case 0x30:    // PSMZ32
        sizeb = (w * h) << 2;
        ip.remb = sizeb & 0xF;
        ip.remq = (sizeb >> 4) & 7;
        ip.dmasizeq = (sizeb >> 4) & ~7;
        if (ip.remb == 0) {
            ip.rsizeq = 0;
            ah = h;
        } else {
            ah = (h + 3) & ~3;
            allsizeq = (w * ah) >> 2;
            ip.rsizeq = allsizeq - ip.dmasizeq - ip.remq - 1;
        }
        break;
    case 0x01:    // PSMCT24
    case 0x31:    // PSMZ24
        sizeb = w * h * 3;
        ip.remb = sizeb & 0xF;
        ip.remq = (sizeb >> 4) & 7;
        ip.dmasizeq = (sizeb >> 4) & ~7;
        if (ip.remb == 0) {
            ip.rsizeq = 0;
            ah = h;
        } else {
            ah = (h + 15) & ~15;
            allsizeq = (w * ah * 3) >> 4;
            ip.rsizeq = allsizeq - ip.dmasizeq - ip.remq - 1;
        }
        break;
    case 0x02:    // PSMCT16
    case 0x0A:    // PSMCT16S
    case 0x32:    // PSMZ16
    case 0x3A:    // PSMZ16S
        sizeb = (w * h) << 1;
        ip.remb = sizeb & 0xF;
        ip.remq = (sizeb >> 4) & 7;
        ip.dmasizeq = (sizeb >> 4) & ~7;
        if (ip.remb == 0) {
            ip.rsizeq = 0;
            ah = h;
        } else {
            ah = (h + 7) & ~7;
            allsizeq = (w * ah) >> 3;
            ip.rsizeq = allsizeq - ip.dmasizeq - ip.remq - 1;
        }
        break;
    case 0x13:    // PSMT8
    case 0x1B:    // PSMT8H
        sizeb = w * h;
        ip.remb = sizeb & 0xF;
        ip.remq = (sizeb >> 4) & 7;
        ip.dmasizeq = (sizeb >> 4) & ~7;
        if (ip.remb == 0) {
            ip.rsizeq = 0;
            ah = h;
        } else {
            ah = (h + 7) & ~7;
            allsizeq = (w * ah) >> 4;
            ip.rsizeq = allsizeq - ip.dmasizeq - ip.remq - 1;
        }
        break;
    }

    if (ip.remb) {
        *(u_long *) &sp->trxreg = (u_long) sp->trxreg.RRW | ((u_long) ah << 32);
    }

    while (*D1_CHCR & 0x100) {
        if (vcnt++ > 1000000) {
            printf("GsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }

    IntcGsId = AddIntcHandler(0, IntGsStoreImageHandler, 0);    // 0 is the interrupt of the graphics synthesizer

    *GS_CSR = 2;          // clear the FINISH event
    ip.oldIMR = GsGetIMR();
    GsPutIMR(~0x200);     // and have it, and nothing else, cause an interrupt
    EnableIntc(0);
    ip.status = 1;

    FlushCache(0);
    *D1_QWC = 7;
    if (((u_int) sp & 0x70000000) == 0x70000000) {    // in the scratchpad
        *D1_MADR = ((u_int) sp & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D1_MADR = (u_int) sp & 0x0FFFFFFF;
    }
    *D1_CHCR = (*D1_CHCR & 0x40) | 0x101;

    return 0;
}

/*
================
IntGsStoreImageHandler

Interrupt handler: the graphics synthesizer has the request. Turns the bus round and starts the DMA to memory
================
*/
static int IntGsStoreImageHandler(void)
{
    ip.status = 0;
    *VIF1_STAT = 0x800000;    // from the graphics synthesizer to memory
    *GS_BUSDIR = 1;
    __asm__ volatile("sync.l");    // wait until that is written
    *D1_QWC = ip.dmasizeq;

    if (((u_int) ip.dstaddr & 0x70000000) == 0x70000000) {    // in the scratchpad
        *D1_MADR = ((u_int) ip.dstaddr & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D1_MADR = (u_int) ip.dstaddr & 0x0FFFFFFF;
    }
    iDisableIntc(0);

    if (ip.dmasizeq == 0) {
        ExitHandler();
        return 0;
    }
    *D1_CHCR = (*D1_CHCR & 0x40) | 0x100;

    ExitHandler();
    return 0;
}

/*
================
GsStoreImageError

Resets everything after a transfer that doesn't end. no says which wait was too long
================
*/
static void GsStoreImageError(int no)
{
    DisableIntc(0);
    RemoveIntcHandler(0, IntcGsId);
    *GS_CSR = 0x100;
    *GS_BUSDIR = 0;
    *GIF_CTRL = 1;
    *VIF1_FBRST = 1;
    sceGsPutIMR(ip.oldIMR);
    printf("Error!(%d)\n", no);
}

/*
================
GsSyncStoreImage

Waits for the end of the transfer and reads what the DMA didn't take. With mode 1 it returns 1 if the interrupt hasn't
come yet. Returns 0 when the picture is there, -1 if it takes too long
================
*/
int GsSyncStoreImage(int mode)
{
    u_int count = 0;
    int i;
    u_char tmpbuf[16];
    static u_int init_mp3[4] = { 0x06000000, 0, 0, 0 };    // MSKPATH3: allow the transfers to the GIF again

    if (ip.status) {
        if (mode == 1) {
            return 1;
        }
    }

    while (ip.status) {
        if (count++ > 1000000) {
            GsStoreImageError(0);
            return -1;
        }
    }

    while (*D1_CHCR & 0x100) {
        if (count++ > 1000000) {
            GsStoreImageError(1);
            return -1;
        }
    }

    for (i = 0; i < ip.remq; i++) {
        while (!(*VIF1_STAT & 0x1F000000)) {    // the number of quadwords in the FIFO
            if (count++ > 1000000) {
                GsStoreImageError(2);
                return -1;
            }
        }
        ip.dstaddr[ip.dmasizeq + i] = *VIF1_FIFO;
    }

    if (ip.remb) {
        while (!(*VIF1_STAT & 0x1F000000)) {
            if (count++ > 1000000) {
                GsStoreImageError(3);
                return -1;
            }
        }
        *(u_long128 *) tmpbuf = *VIF1_FIFO;
        for (i = 0; i < ip.remb; i++) {
            ((u_char *) &ip.dstaddr[ip.dmasizeq + ip.remq])[i] = tmpbuf[i];
        }

        for (i = 0; i < ip.rsizeq; i++) {
            while (!(*VIF1_STAT & 0x1F000000)) {
                if (count++ > 1000000) {
                    GsStoreImageError(4);
                    return -1;
                }
            }
            *(u_long128 *) tmpbuf = *VIF1_FIFO;    // not needed
        }
    }

    *VIF1_STAT = 0;
    *GS_BUSDIR = 0;
    sceGsPutIMR(ip.oldIMR);
    *VIF1_FIFO = *(u_long128 *) init_mp3;
    RemoveIntcHandler(0, IntcGsId);

    return 0;
}
