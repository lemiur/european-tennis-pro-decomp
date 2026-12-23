// vag.c -- voice clips: read from the disc to the IOP, sent on to SPU memory and played one after the other
//
// The file has the clips end to end. For each clip, the map has the number of bytes from its start to the end of the
// file, so map[0] - map[i] is where clip i starts and map[i] - map[i + 1] is its size. The map ends with 0.
//
// A clip goes through three queues: que[0] to be read, que[1] to be sent, que[2] to be played. In an entry, no is the
// clip; -9999 ends the queue, and any other negative number is counted up to 0 before the queue goes on. SPU memory
// from spu_base_addr on is a ring: spu_cur_addr is where the next clip goes, spu_prev_addr the clip that is playing.
//
// Bits of status: 1 a clip may be read, 2 one waits in IOP memory to be sent, 4 the next may be played, 8 nothing has
// been requested, 0x10 everything is stopped.

#include "common.h"

SoundVag sound_vag;

/*
================
Sound_SetVagParam

The voice that plays the clips, its pitch (4096 for 48 kHz) and its volume
================
*/
void Sound_SetVagParam(int core, int chan, int freq, int voll, int volr)
{
    sound_vag.param.core = core;
    sound_vag.param.chan = chan;
    sound_vag.param.freq = freq;
    sound_vag.param.voll = voll;
    sound_vag.param.volr = volr;
}

/*
================
Sound_SetVagWaitTime

Frames to wait between two clips. Nobody calls it in this release
================
*/
void Sound_SetVagWaitTime(int frame)
{
    sound_vag.wait_frame = frame;
}

/*
================
sound_InitVag

Finds the file of the clips and allocates IOP memory for the longest one
================
*/
void sound_InitVag(char *name, u_int *map, u_int *spu_addr)
{
    int i;
    int ret;
    int k;
    int start_sector;
    int end_sector;
    int num_sector;
    int max_sector;
    int error_cnt;
    sceCdlFILE fp;

    error_cnt = 0;

    do {
        do {
            ret = sceCdDiskReady(0);
            for (k = 0; k < 10000; k++) {
            }
        } while (ret != 2);
        ret = sceCdSearchFile(&fp, name);
    } while (!ret);

    sound_vag.map = map;

    // NOTE: the original stops before the last clip, so the buffer is too small if that is the longest
    max_sector = 0;
    for (i = 0; sound_vag.map[i + 1]; i++) {
        start_sector = sound_vag.base_pos + (sound_vag.map[0] - sound_vag.map[i]) / 2048;
        end_sector = sound_vag.base_pos + (sound_vag.map[0] - sound_vag.map[i + 1]) / 2048;
        num_sector = end_sector - start_sector + 1;
        if (max_sector < num_sector) {
            max_sector = num_sector;
        }
    }

    sound_vag.status |= 1;
    sound_vag.status &= ~2;
    sound_vag.status |= 4;
    sound_vag.status |= 8;
    sound_vag.status &= ~0x10;

    if (sound_vag.iop_addr) {
        sceSifFreeIopHeap(sound_vag.iop_addr);
        sound_vag.iop_addr = NULL;
    }
    sound_vag.dma = 0;
    sound_vag.wait_frame = 1;
    sound_vag.wait_cur_frame = 0;
    sound_vag.cd_cur_wait_cnt = 0;
    sound_vag.iop_addr = sceSifAllocIopHeap(max_sector * 2048);
    sound_vag.base_pos = fp.lsn;

    sound_vag.spu_base_addr = spu_addr;
    sound_vag.spu_prev_addr = sound_vag.spu_cur_addr = sound_vag.spu_base_addr;

    sound_vag.que[0][0].no = -9999;
    sound_vag.que[1][0].no = -9999;
    sound_vag.que[2][0].no = -9999;

    Sound_SetVagParam(1, 21, 2128, 8702, 13055);
}

/*
================
sound_LoadVagData

Starts reading the sectors that clip no lies in. Returns 0 if that failed
================
*/
int sound_LoadVagData(u_int *iop_addr, int no)
{
    int result;
    u_int start_sec;
    u_int end_sec;
    u_int num_sec;
    sceCdRMode rmode;

    rmode.trycount = 2;
    rmode.spindlctrl = 1;
    rmode.datapattern = 0;

    start_sec = sound_vag.base_pos + (sound_vag.map[0] - sound_vag.map[no]) / 2048;

    end_sec = sound_vag.base_pos + (sound_vag.map[0] - sound_vag.map[no + 1]) / 2048 + 1;

    num_sec = end_sec - start_sec;

    result = sceCdReadIOPm(start_sec, num_sec, iop_addr, &rmode);

    return result;
}

/*
================
sound_TransVagData

Starts sending a clip to SPU memory and returns where it goes
================
*/
u_int *sound_TransVagData(u_int *iop_addr, int size)
{
    u_int *spu_addr;

    spu_addr = sound_vag.spu_cur_addr;

    sound_RsdTransData(iop_addr, spu_addr, size, sound_vag.dma);
    sound_vag.spu_cur_addr = (u_int *) ((char *) sound_vag.spu_cur_addr + size);

    return spu_addr;
}

/*
================
Sound_RequestVagPlay

Returns -1 if the queue is full; the request then takes the place of the last one
================
*/
int Sound_RequestVagPlay(int no)
{
    int value;
    SoundVagQue que;

    sound_vag.status &= ~8;

    que.no = no;
    value = sound_PutQueVagDrive(que, 0);

    return value;
}

/*
================
sound_PutQueVagDrive

Puts an entry at the end of queue command. Returns -1 if it is full: the entry then replaces the last one
================
*/
int sound_PutQueVagDrive(SoundVagQue que, int command)
{
    int value = 0;
    int i;

    for (i = 0; i < 32; i++) {
        if (sound_vag.que[command][i].no == -9999) {
            break;
        }
    }

    if (i == 32) {
        value = -1;
        i--;
    }

    sound_vag.que[command][i] = que;

    if (i + 1 < 32) {
        sound_vag.que[command][i + 1].no = -9999;
    }

    return value;
}

/*
================
Sound_ClearVagRequest

Empties the queues and silences the voice
================
*/
void Sound_ClearVagRequest(void)
{
    int i;

    sound_vag.spu_prev_addr = sound_vag.spu_cur_addr = sound_vag.spu_base_addr;
    sound_vag.status |= 1;
    sound_vag.status &= ~2;
    sound_vag.status |= 4;
    sound_vag.status |= 8;

    for (i = 0; i < 32; i++) {
        sound_vag.que[0][i].no = -9999;
        sound_vag.que[1][i].no = -9999;
        sound_vag.que[2][i].no = -9999;
    }
    sound_RsdSetVoiceParam(sound_vag.param.core, sound_vag.param.chan, 0, 0, sound_vag.param.freq);
}

/*
================
sound_DriveVagQue

Does what the first entry of queue command asks for and moves it on to the next queue. Returns 1 if it did
================
*/
int sound_DriveVagQue(int command)
{
    int i;
    int size;
    u_int tmp_addr;

    if (sound_vag.status & 8) {
        if (sound_vag.que[command][0].no >= 0) {
            // nothing under this test in the release; 2001, line 278: "sound_vag > ! ! ! ERROR ! ! ! ..."
        }
        return 0;
    }

    if (sound_vag.que[command][0].no >= 0) {
        switch (command) {
        case 0:    // read
            if (Sound_IsCdReading()) {
                if (++sound_vag.cd_cur_wait_cnt > 100) {
                    Sound_ClearVagRequest();
                    sound_vag.cd_cur_wait_cnt = 0;
                    return 0;
                }
                return 0;
            }
            if (!sound_LoadVagData(sound_vag.iop_addr, sound_vag.que[command][0].no)) {
                if (++sound_vag.cd_cur_wait_cnt > 100) {
                    Sound_ClearVagRequest();
                    sound_vag.cd_cur_wait_cnt = 0;
                    return 0;
                }
                // BUG: goes on as if the clip had been read
            } else {
                sound_vag.cd_cur_wait_cnt = 0;
            }
            sound_PutQueVagDrive(sound_vag.que[command][0], 1);
            break;
        case 1:    // send
            size = sound_vag.map[sound_vag.que[command][0].no] - sound_vag.map[sound_vag.que[command][0].no + 1];

            // guess: the end of SPU memory, less the work area of an effect
            if ((int) sound_vag.spu_cur_addr + size >= 0x200000 - 0x6FE0) {
                Sound_ClearVagRequest();
                return 0;
            }

            // no room before the clip that is playing
            if ((int) sound_vag.spu_prev_addr - (int) sound_vag.spu_cur_addr < size &&
                (int) sound_vag.spu_cur_addr < (int) sound_vag.spu_prev_addr) {
                return 0;
            }

            if (!sound_RsdCheckTrans(sound_vag.dma)) {
                return 0;
            }

            // back to the start as soon as there is room
            if ((int) sound_vag.spu_prev_addr - (int) sound_vag.spu_base_addr > size &&
                (int) sound_vag.spu_cur_addr > (int) sound_vag.spu_prev_addr) {
                sound_vag.spu_cur_addr = sound_vag.spu_base_addr;
            }

            // reading started at a sector, the clip starts somewhere in it
            tmp_addr = (sound_vag.map[0] - sound_vag.map[sound_vag.que[command][0].no]) % 2048;

            sound_vag.que[command][0].spu_addr =
                sound_TransVagData((u_int *) ((char *) sound_vag.iop_addr + tmp_addr), size);

            sound_PutQueVagDrive(sound_vag.que[command][0], 2);
            break;
        case 2:    // play
            sound_RsdSetVoiceParam(sound_vag.param.core, sound_vag.param.chan,
                                   sound_vag.param.voll, sound_vag.param.volr, sound_vag.param.freq);
            sound_RsdTrigger(sound_vag.param.core, sound_vag.param.chan, (u_int) sound_vag.que[command][0].spu_addr);
            sound_vag.spu_prev_addr = sound_vag.que[command][0].spu_addr;
            break;
        }

        for (i = 0; i < 31; i++) {
            sound_vag.que[command][i] = sound_vag.que[command][i + 1];
        }
        sound_vag.que[command][31].no = -9999;

        return 1;
    } else if (sound_vag.que[command][0].no == -9999) {
        return 0;
    } else if (sound_vag.que[command][0].no < 0) {
        if (++sound_vag.que[command][0].no == 0) {
            for (i = 0; i < 31; i++) {
                sound_vag.que[command][i] = sound_vag.que[command][i + 1];
            }
            sound_vag.que[command][31].no = -9999;
        }
        return 0;
    }
    return 0;
}

/*
================
sound_TriggerVagAuto

Lets the next clip play once the voice has reached the end of the current one and wait_frame frames have passed
================
*/
void sound_TriggerVagAuto(void)
{
    int value;

    value = sceSdRemote(1, 0x8040, sound_vag.param.core | 0x1700);    // which voices have reached their end
    value &= 1 << sound_vag.param.chan;

    if (value == 0) {
        sound_vag.wait_cur_frame = sound_vag.wait_frame;
    } else if (sound_vag.wait_cur_frame > 0) {
        if (--sound_vag.wait_cur_frame == 0) {
            sound_vag.status |= 4;
        }
    }
}

/*
================
sound_ExecVag

Keeps the queues going; Sound_Exec calls it every frame
================
*/
void sound_ExecVag(void)
{
    int flg_cdsync;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (sound_vag.status & 0x10) {
        return;
    }

    sound_TriggerVagAuto();

    if ((sound_vag.status & 1) && !sceCdSync(1)) {
        if (sound_DriveVagQue(0)) {
            sound_vag.status &= ~1;
        }
    }

    if (!(sound_vag.status & 1) && !(sound_vag.status & 2)) {
        if ((sound_vag.status & 4) && !sceCdSync(1)) {
            sound_vag.status |= 2;
        }
    }

    if (sound_vag.status & 2) {
        if (sound_DriveVagQue(1)) {
            sound_vag.status &= ~2;
            sound_vag.status |= 1;
        }
    }

    if (sound_vag.status & 4) {
        if (sound_DriveVagQue(2)) {
            sound_vag.status &= ~4;
        }
    }
}

/*
================
sound_QuitVag
================
*/
void sound_QuitVag(void)
{
    if (sound_vag.iop_addr) {
        sceSifFreeIopHeap(sound_vag.iop_addr);
        sound_vag.iop_addr = NULL;
    }
}
