// ipt.c -- the pads, through Sony's pad and multitap libraries
//
// With a multitap in port 0 there are four pads in the slots of that port, without one there are two in slot 0 of the ports.
// The meanings given for the libraries' numbers come from knowledge of the libraries, not from a header.

#include "common.h"

static void ipt_InitPad(void);
static void ipt_ClosePad(void);
static int ipt_WaitReady(int port);
static int ipt_PadInfoMode(int port, int term, int offs);
static int ipt_PadGetState(int port);

Ipt IPT_pad[4];           // what the game reads
Ipt IPT_pre_pad[4];       // the same one call earlier
Ipt IPT_pad_buf[4][8];    // the last eight readings of each pad, the newest first
Ipt *IPT_menu_pad;
Ipt *IPT_dbg_pad;
Ipt *IPT_dbg_pad2;
unsigned char ipt_scepad[32];
unsigned char ipt_id[4];
unsigned char ipt_enable[4];
unsigned char ipt_discon[4];
unsigned char ipt_act_direct[4][6];
unsigned char ipt_act_align[4][6];
unsigned char ipt_pad_buf_chk[4][8];    // 1: IPT_Exec has used that reading
long ipt_alignment_padding[8];          // not used. In Hard Hitter 2 it stands before ipt_pad_dma_buf. guess: to put that on a cache line
static int ipt_vblank_call;
static int ipt_exec;
static int ipt_mtap;
static u_long128 ipt_pad_dma_buf[4][16];

/*
================
IPT_InitMdul

With vblank_call the pads are read by IPT_VBlankExec at every vertical blank, otherwise by IPT_Exec
================
*/
void IPT_InitMdul(int vblank_call)
{
    int port;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;    // unused as well
    int j;    // unused as well

    ipt_mtap = 0;

    while (sceMtapInit() != 1) {
    }

    while (sceMtapPortOpen(0) != 1) {
    }

    if (sceMtapGetConnection(0) == 1) {
        ipt_mtap = 1;
    }

    while (scePadInit(0) != 1) {
    }

    ipt_InitPad();
    IPT_menu_pad = IPT_pad;
    IPT_dbg_pad = IPT_pad;
    IPT_dbg_pad2 = &IPT_pad[1];
    ipt_vblank_call = vblank_call;
    ipt_exec = 0;
}

/*
================
ipt_InitPad

Opens the ports, with ten tries for each
================
*/
static void ipt_InitPad(void)
{
    int port;
    int i;
    int j;

    if (ipt_mtap) {
        if (sceMtapGetConnection(0) != 1) {
            ipt_mtap = 0;
        } else {
            for (i = 0; i < 4; i++) {
                for (j = 0; j < 10; j++) {
                    if (scePadPortOpen(0, i, ipt_pad_dma_buf[i]) == 1) {
                        break;
                    }
                }
            }
        }
    }

    if (!ipt_mtap) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                if (scePadPortOpen(i, 0, ipt_pad_dma_buf[i]) == 1) {
                    break;
                }
            }
        }
    }
    for (port = 0; port < 4; port++) {
        ipt_discon[port] = 1;
        IPT_pad[port].sys_timer = IPT_pad[port].sys_timer2 = 0;
        for (i = 0; i < 8; i++) {
            ipt_pad_buf_chk[port][i] = 0;
        }
    }
}

/*
================
ipt_ClosePad
================
*/
static void ipt_ClosePad(void)
{
    int tmp_port;
    int tmp_slot;
    int ipt_max;
    int port;

    ipt_max = ipt_mtap ? 4 : 2;
    for (port = 0; port < ipt_max; port++) {
        if (ipt_mtap) {
            tmp_port = 0;
            tmp_slot = port;
        } else {
            tmp_port = port;
            tmp_slot = 0;
        }
        scePadPortClose(tmp_port, tmp_slot);
    }
}

/*
================
IPT_InitTerm
================
*/
void IPT_InitTerm(void)
{
    ipt_ClosePad();

    while (sceMtapPortClose(0) != 1) {
    }
}

/*
================
IPT_SetVibMode

Tells a pad that has motors which bytes of ipt_act_direct drive them. Returns 0 if it has none
================
*/
int IPT_SetVibMode(int port)
{
    int vib_id;
    int tmp_port;
    int tmp_slot;

    ipt_WaitReady(port);
    vib_id = ipt_PadInfoMode(port, 2, 0);
    if (vib_id) {
        ipt_WaitReady(port);
        if (ipt_mtap) {
            tmp_port = 0;
            tmp_slot = port;
        } else {
            tmp_port = port;
            tmp_slot = 0;
        }
        while (scePadSetActAlign(tmp_port, tmp_slot, ipt_act_align[port]) != 1) {
            ipt_WaitReady(port);
        }
        return 1;
    } else {
        return 0;
    }
}

/*
================
IPT_CheckPad

Sets a pad up after it was connected: finds its analog mode, switches to it and locks it there, and turns the pressure
sensitive buttons on
================
*/
void IPT_CheckPad(int port)
{
    unsigned char ipt_tmp_id[8];
    int i;
    int j;
    int n;
    int res;
    int tmp_port;
    int tmp_slot;
    int ipt_mtap_new;

    if (sceMtapGetConnection(0) != 1) {
        ipt_mtap_new = 0;
    } else {
        ipt_mtap_new = 1;
    }
    if (ipt_mtap_new != ipt_mtap) {
        ipt_ClosePad();
        ipt_mtap = ipt_mtap_new;
        ipt_InitPad();
    }

    ipt_enable[port] = 1;
    ipt_discon[port] = 1;
    for (j = 0; j < 6; j++) {
        ipt_act_align[port][j] = j < 2 ? j : 0xFF;
    }
    memset(IPT_pad_buf[port], 0, sizeof(Ipt));
    IPT_pad_buf[port][0].rpt_wait = 30;
    IPT_pad_buf[port][0].rpt_interval = 10;
    IPT_pad[port] = IPT_pad_buf[port][0];
    memset(&IPT_pre_pad[port], 0, sizeof(Ipt));

    if (ipt_WaitReady(port) < 0) {
        return;
    }
    ipt_discon[port] = 0;
    n = ipt_PadInfoMode(port, 4, -1);
    for (j = 0; j < n; j++) {
        ipt_WaitReady(port);
        ipt_tmp_id[j] = ipt_PadInfoMode(port, 4, j);
    }

    // 5 is an analog controller, 7 a Dual Shock
    for (j = 0; j < n; j++) {
        if (ipt_tmp_id[j] == 5 || ipt_tmp_id[j] == 7) {
            break;
        }
    }

    if (j < n) {
        if (ipt_mtap) {
            tmp_port = 0;
            tmp_slot = port;
        } else {
            tmp_port = port;
            tmp_slot = 0;
        }
        for (i = 0; i < 10000; i++) {
            ipt_WaitReady(port);
            if (scePadSetMainMode(tmp_port, tmp_slot, j, 3) == 1) {
                break;
            }
        }
        for (i = 0; i < 10000; i++) {
            ipt_WaitReady(port);
            res = scePadInfoPressMode(tmp_port, tmp_slot);
            if (res == 1) {
                break;
            }
        }
        IPT_pad_buf[port][0].prssr_mode = 0;
        if (res == 1) {
            for (i = 0; i < 10000; i++) {
                ipt_WaitReady(port);
                if (scePadEnterPressMode(tmp_port, tmp_slot) == 1) {
                    break;
                }
            }
            for (i = 0; i < 10000; i++) {
                ipt_WaitReady(port);
                res = scePadGetReqState(tmp_port, tmp_slot);
                if (res != 2) {    // busy
                    break;
                }
            }
            if (res == 0) {
                IPT_pad_buf[port][0].prssr_mode = 1;
                printf("感圧モードにしました（%d:%d）\n", tmp_port, tmp_slot);
            } else {
                printf("感圧モードにできませんでした（%d:%d）\n", tmp_port, tmp_slot);
            }
        } else {
            printf("感圧モードに対応していませんでした（%d:%d）\n", tmp_port, tmp_slot);
        }
    }
}

/*
================
IPT_VBlankExec

Reads the pads into IPT_pad_buf. Beside the 16 buttons of the pad, btn has the sticks as buttons: 0x10000 to 0x80000 are up,
down, left and right of the left stick, 0x100000 to 0x800000 those of the right one. btn_e are the buttons that are newly
pressed; btn_r are those too, and repeats the directions while they are held
================
*/
void IPT_VBlankExec(void)
{
    unsigned long tmp;
    unsigned long tmp2;
    int id;
    int port;
    int len;
    int ipt_max;
    int i;
    int tmp_port;
    int tmp_slot;
    Ipt *ipt;

    if (ipt_exec) {
        return;
    }
    ipt_max = ipt_mtap ? 4 : 2;
    for (port = 0; port < ipt_max; port++) {
        if (!ipt_enable[port]) {
            continue;
        }
        if (ipt_mtap) {
            tmp_port = 0;
            tmp_slot = port;
        } else {
            tmp_port = port;
            tmp_slot = 0;
        }
        len = scePadRead(tmp_port, tmp_slot, ipt_scepad);
        if (len > 0) {
            for (i = 7; i > 0; i--) {
                IPT_pad_buf[port][i] = IPT_pad_buf[port][i - 1];
                ipt_pad_buf_chk[port][i] = ipt_pad_buf_chk[port][i - 1];
            }
            ipt_pad_buf_chk[port][0] = 0;
            ipt = IPT_pad_buf[port];

            ipt->btn = ipt->btn_e = ipt->btn_r = 0;
            ipt->ax = ipt->ay = ipt->az = ipt->ax2 = ipt->ay2 = ipt->az2 = 0;
            memset(ipt->prssr, 0, sizeof(ipt->prssr));
            if (!ipt_discon[port]) {
                tmp = ipt_scepad[3] | (ipt_scepad[2] << 8);
                tmp ^= 0xFFFF;

                id = ipt_id[port];
                if (id == 5 || id == 7) {
                    // the first ten readings of the sticks don't count
                    if (ipt->sys_timer < 10) {
                        ipt->sys_timer++;
                    } else {
                        ipt->ax = ipt_scepad[6] + 128;
                        ipt->ay = ipt_scepad[7] + 128;
                        ipt->ax2 = ipt_scepad[4] + 128;
                        ipt->ay2 = ipt_scepad[5] + 128;
                    }
                } else {
                    ipt->sys_timer = 0;
                }
                if (abs(ipt->ax) >= 64) {
                    tmp |= ipt->ax > 0 ? 0x80000 : 0x40000;
                }
                if (abs(ipt->ay) >= 64) {
                    tmp |= ipt->ay > 0 ? 0x20000 : 0x10000;
                }
                if (abs(ipt->ax2) >= 64) {
                    tmp |= ipt->ax2 > 0 ? 0x800000 : 0x400000;
                }
                if (abs(ipt->ay2) >= 64) {
                    tmp |= ipt->ay2 > 0 ? 0x200000 : 0x100000;
                }
                ipt->btn |= tmp;
                ipt->btn_e = ~IPT_pad_buf[port][1].btn & ipt->btn;
                memcpy(ipt->prssr, &ipt_scepad[8], sizeof(ipt->prssr));

                tmp &= 0xFF000;
                tmp2 = IPT_pad_buf[port][1].btn & 0xFF000;
                ipt->btn_r = ipt->btn_e;
                if (tmp == tmp2 && ipt->rpt_interval) {
                    if (++ipt->rpt_timer > ipt->rpt_wait) {
                        if ((ipt->rpt_timer - ipt->rpt_wait) % ipt->rpt_interval == 0) {
                            ipt->btn_r |= tmp;
                        }
                    }
                } else {
                    ipt->rpt_timer = 0;
                }
            }
        }
    }
}

/*
================
IPT_Exec

Puts together in IPT_pad what the pads did since the last call, and looks for new pads once in 60 calls
================
*/
void IPT_Exec(void)
{
    int port;
    int old;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ipt_max;
    int i;
    Ipt *ipt;

    ipt_exec = 1;
    ipt_max = ipt_mtap ? 4 : 2;
    for (port = 0; port < ipt_max; port++) {
        ipt = IPT_pad_buf[port];
        if (!ipt_PadGetState(port)) {
            ipt_discon[port] = 1;
        }
        if (ipt_discon[port]) {
            if (ipt->sys_timer < 60) {
                ipt->sys_timer++;
            } else {
                IPT_CheckPad(port);
                ipt->sys_timer = 0;
            }
        }
        if (!ipt_discon[port]) {
            ipt_id[port] = ipt_PadInfoMode(port, 1, 0);
        }
    }
    // BUG: port is past the last pad here
    if (!ipt_vblank_call || ipt_pad_buf_chk[port][0]) {
        ipt_exec = 0;
        IPT_VBlankExec();
        ipt_exec = 1;
    }
    for (port = 0; port < ipt_max; port++) {
        ipt = &IPT_pad[port];
        IPT_pre_pad[port] = *ipt;
        *ipt = IPT_pad_buf[port][0];
        ipt->btn = 0;
        ipt->btn_e = 0;
        ipt->btn_r = 0;

        for (i = 0; i < 8; i++) {
            if (ipt_pad_buf_chk[port][i]) {
                break;
            } else {
                ipt->btn |= IPT_pad_buf[port][i].btn;
                ipt->btn_e |= IPT_pad_buf[port][i].btn_e;
                ipt->btn_r |= IPT_pad_buf[port][i].btn_r;
                ipt_pad_buf_chk[port][i] = 1;
            }
        }
    }

    ipt_exec = 0;
}

/*
================
IPT_IsConnect
================
*/
int IPT_IsConnect(int port)
{
    if (!ipt_discon[port]) {
        return 1;
    }
    return 0;
}

/*
================
ipt_WaitReady

Asks ten times at most for a state in which the pad takes commands. Returns -1 if there is no pad or it stays busy
================
*/
static int ipt_WaitReady(int port)
{
    int m;
    int i;

    for (i = 0; i < 10; i++) {
        m = ipt_PadGetState(port);
        if (m == 2 || m == 6 || m == 0) {    // found without a mode table, stable, or not connected
            break;
        }
    }

    if (i < 10 && m) {
        return 0;
    } else {
        return -1;
    }
}

/*
================
ipt_PadInfoMode

Asks up to eleven times for something about the pad's modes: term 1 is the current one, 2 the extended one (with motors),
4 the table of all modes, where offs -1 asks how many there are
================
*/
static int ipt_PadInfoMode(int port, int term, int offs)
{
    int tmp_port;
    int tmp_slot;
    int n;
    int cnt;

    if (ipt_mtap) {
        tmp_port = 0;
        tmp_slot = port;
    } else {
        tmp_port = port;
        tmp_slot = 0;
    }
    cnt = 0;

    do {
        ipt_WaitReady(port);
        n = scePadInfoMode(tmp_port, tmp_slot, term, offs);
        if (cnt++ >= 10) {
            break;
        }
    } while (n == 0);
    return n;
}

/*
================
ipt_PadGetState
================
*/
static int ipt_PadGetState(int port)
{
    int slot;

    if (ipt_mtap) {
        slot = port;
        port = 0;
    } else {
        slot = 0;
    }

    return scePadGetState(port, slot);
}

/*
================
IPT_SetAct

Drives the motors: act0 switches the small one, act1 is the strength of the big one
================
*/
int IPT_SetAct(int port, unsigned char act0, unsigned char act1)
{
    int slot;

    ipt_act_direct[port][0] = act0;
    ipt_act_direct[port][1] = act1;
    if (ipt_mtap) {
        slot = port;
        port = 0;
    } else {
        slot = 0;
    }
    // BUG: with a multitap port is 0 now, so this sends the values of the first pad
    if (scePadSetActDirect(port, slot, ipt_act_direct[port]) == 1) {
        return 1;
    }
    return 0;
}

/*
================
IPT_SetPadEnable
================
*/
void IPT_SetPadEnable(int port, int enable_sw)
{
    ipt_enable[port] = enable_sw;
}

/*
================
IPT_GetAllPadBtn

The buttons of all enabled pads together: with edge the newly pressed ones
================
*/
int IPT_GetAllPadBtn(int edge)
{
    int port;
    int btn;

    btn = 0;
    for (port = 0; port < 4; port++) {
        if (ipt_enable[port]) {
            btn |= edge ? IPT_pad[port].btn_e : IPT_pad[port].btn;
        }
    }
    return btn;
}

/*
================
IPT_ClearPad

Clears one pad, or all of them if no is negative
================
*/
void IPT_ClearPad(int no)
{
    int st;
    int ed;
    int i;

    // BUG: tests i, which has no value yet, where no is meant
    if (no >= 0 && i < 4) {
        st = ed = no;
    } else if (no < 0) {
        st = 0;
        ed = 3;
    } else {
        return;
    }

    for (i = st; i <= ed; i++) {
        Ipt *ipt;

        ipt = &IPT_pad[i];
        ipt->btn = ipt->btn_e = ipt->btn_r = 0;
        ipt->ax = ipt->ay = ipt->az = ipt->ax2 = ipt->ay2 = ipt->az2 = 0;
        memset(ipt->prssr, 0, sizeof(ipt->prssr));
    }
}
