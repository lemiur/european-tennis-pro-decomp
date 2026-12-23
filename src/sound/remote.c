// remote.c -- the sound hardware (SPU2), reached from here through the IOP's sound library
//
// The arguments of sceSdRemote are 1, a function, a register and a value. Functions: 0x8000 start the library, 0x8010
// set a parameter, 0x8030 set switches, 0x8050 set an address, 0x8070 set a core attribute, 0x80D0 start a transfer,
// 0x80F0 ask for its state, 0x8130 set an effect. A register has the core (0 or 1) in bit 0 and the voice above it.

#include "common.h"

/*
================
sound_RsdInit

Starts the library and puts each core's effect work area at the end of SPU memory. The mode parameter is not used
================
*/
void sound_RsdInit(int mode)
{
    int i;

    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);

    for (i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8050, i | 0x1D00, 0x1FFFFF - 0x20000 * i);
    }
}

/*
================
sound_RsdTransData

Starts a transfer from IOP to SPU memory on the given DMA channel
================
*/
void sound_RsdTransData(u_int *iop_addr, u_int *spu_addr, u_int size, int dma)
{
    sceSdRemote(1, 0x80D0, dma, 0, iop_addr, spu_addr, size);
}

/*
================
sound_RsdCheckTrans
================
*/
int sound_RsdCheckTrans(int dma)
{
    int value;

    value = sceSdRemote(1, 0x80F0, dma, 0);

    return value;
}

/*
================
sound_RsdSetMasterVolume

Sets the volume of both cores
================
*/
void sound_RsdSetMasterVolume(int volume_l, int volume_r)
{
    int i;

    for (i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8010, i | 0x980, volume_l);
        sceSdRemote(1, 0x8010, i | 0xA80, volume_r);
    }
}

/*
================
sound_SetEffectParam

Chooses a core's effect and turns it on
================
*/
void sound_SetEffectParam(int core, int type, int depthl, int depthr, int delay, int feedback)
{
    sceSdEffectAttr r_attr;

    r_attr.mode = type | 0x100;
    r_attr.depth_L = depthl;
    r_attr.depth_R = depthr;
    r_attr.delay = delay;
    r_attr.feedback = feedback;

    sceSdRemote(1, 0x8130, core, &r_attr);
    sceSdRemote(1, 0x8070, core | 2, 1);
}

/*
================
sound_SetEffectReturn
================
*/
void sound_SetEffectReturn(int core, int retl, int retr)
{
    sceSdRemote(1, 0x8010, core | 0xB80, retl);
    sceSdRemote(1, 0x8010, core | 0xB80, retr);    // BUG: the left register again, so retr replaces retl
}

/*
================
sound_SwitchEffectChannel

Turns a voice on or off, left and right, in a core's effect mix (mode 1) or direct mix (mode 0). "Off" toggles the
bit, so doing it twice turns the voice on again. The switches are not kept per core
================
*/
void sound_SwitchEffectChannel(int core, int chan, int mode, int swtl, int swtr)
{
    static u_int vmix_switch_l[2] = { 0xFFFFFF, 0xFFFFFF };
    static u_int vmix_switch_r[2] = { 0xFFFFFF, 0xFFFFFF };
    int vmixl;
    int vmixr;
    int lmode;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int rmode;    // unused as well

    if (mode == 1) {
        vmixl = 0x1900;
        vmixr = 0x1B00;
    } else {
        vmixl = 0x1800;
        vmixr = 0x1A00;
    }

    if (swtl == 1) {
        vmix_switch_l[mode] |= 1 << chan;
    } else {
        vmix_switch_l[mode] ^= 1 << chan;
    }
    if (swtr == 1) {
        vmix_switch_r[mode] |= 1 << chan;
    } else {
        vmix_switch_r[mode] ^= 1 << chan;
    }

    sceSdRemote(1, 0x8030, core | vmixl, vmix_switch_l[mode]);
    sceSdRemote(1, 0x8030, core | vmixr, vmix_switch_r[mode]);
    return;
}

/*
================
sound_SwitchEffectOutput

Sets which of the core's inputs go into its output
================
*/
void sound_SwitchEffectOutput(int core, int value)
{
    sceSdRemote(1, 0x8010, core | 0x800, value);
}

/*
================
sound_RsdSetVoiceParam
================
*/
void sound_RsdSetVoiceParam(int core, int chan, int voll, int volr, int pitch)
{
    sceSdRemote(1, 0x8010, (chan << 1) | core, voll);
    sceSdRemote(1, 0x8010, (chan << 1) | core | 0x100, volr);
    sceSdRemote(1, 0x8010, (chan << 1) | core | 0x200, pitch);
}

/*
================
sound_RsdTrigger

Starts a voice at address saddr
================
*/
void sound_RsdTrigger(int core, int chan, u_int saddr)
{
    sceSdRemote(1, 0x8050, (chan << 1) | core | 0x2040, saddr);
    sceSdRemote(1, 0x8030, core | 0x1500, 1 << chan);
}

/*
================
sound_RsdQuit

Stops all 24 voices of core 0
================
*/
void sound_RsdQuit(void)
{
    sceSdRemote(1, 0x8030, 0x1600, 0xFFFFFF);
}
