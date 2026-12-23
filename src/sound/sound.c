// sound.c -- sound data, sound effects, sequences and streams, through the drivers on the IOP
//
// All of it goes through sound_Rpc(device, command, data). Device 0 plays effects and sequences, device 1 streams. In a
// command, 0x1000 says that data is the address of a block to send, and 0x8000 that the driver answers with a value.

#include "common.h"

static SoundData sound_data;
static Sound sound;
static SoundTriggerInfo sound_trigger_info;
static SoundJamSetInfo sound_set_up_info;
static SoundSqSetInfo sound_sq_set_info;
static SoundStreamInitInfo sound_stream_init_info;
static SoundVoiceInfo sound_voice_info;
static SoundStreamInfo sound_stream_info;
static SoundChangeInfo sound_change_info;

/*
================
Sound_Init

Starts the drivers, the sound hardware and its effects. Loads no sound data
================
*/
void Sound_Init(void)
{
    sound.mode = 1;

    sound.hds_addr = NULL;
    sound.sqs_addr = NULL;
    sound.bds_addr = NULL;

    sound.setted_stream_index = -1;

    sound_InitDevice(0);
    sound_InitDevice(1);

    sound_RsdInit(1);
    sound_RsdSetMasterVolume(0x3FFF, 0x3FFF);

    sound_Rpc(0, 0, 16384);
    sound_Rpc(1, 0, 0);

    sound_Rpc(0, 0x110, 1);
    sound_Rpc(1, 0xA0, 1);

    sound_InitDelay();

    sound_SetEffectParam(0, 7, 0x3FFF, 0x3FFF, 15, 55);
    sound_SetEffectParam(1, 7, 0x3FFF, 0x5FFF, 32, 60);
    sound_SwitchEffectOutput(0, 0xFCC);
    sound_SwitchEffectOutput(1, 0xFCC);
    sound_SwitchEffectChannel(1, 21, 1, 0, 0);
    sound_SwitchEffectChannel(1, 22, 1, 0, 0);
    sound_SwitchEffectChannel(1, 23, 1, 0, 0);
}

/*
================
Sound_ChangeMode

Tells both drivers the mode. Always returns 0
================
*/
int Sound_ChangeMode(int mode)
{
    sound.mode = mode;

    sound_Rpc(0, 0x110, mode);
    sound_Rpc(1, 0xA0, mode);

    return 0;
}

/*
================
Sound_ChangeMasterVolume
================
*/
void Sound_ChangeMasterVolume(int volume_l, int volume_r)
{
    sound_RsdSetMasterVolume(volume_l, volume_r);
}

/*
================
sound_InitStream

Sets up the stream driver on voices 22 and 23 and takes its buffer from SPU memory
================
*/
void sound_InitStream(SoundData *sd)
{
    sound_stream_init_info.adpcm.core = 1;
    sound_stream_init_info.adpcm.spu_addr = sound.spu_addr;
    sound_stream_init_info.adpcm.spu_voice_l = 22;
    sound_stream_init_info.adpcm.spu_voice_r = 23;
    sound_stream_init_info.adpcm.pitch = 0x1000;

    sound_stream_init_info.alloc_size = sd->stream_alloc_size;
    sound_stream_init_info.stream_size = sd->stream_size;

    sound.spu_addr += sound_Rpc(1, 0x9080, (int) &sound_stream_init_info);
}

/*
================
sound_InitSqs

Loads the sequences into IOP memory and hands them to the driver
================
*/
void sound_InitSqs(SoundData *sd)
{
    sound.sqs_addr = sound_LoadDataToIop(sd->sqs_name, sd->sqs_size[0]);

    sound_sq_set_info.sqs_addr = (u_int) sound.sqs_addr;
    memcpy(sound_sq_set_info.sqs_size, sd->sqs_size, sizeof(sound_sq_set_info.sqs_size));

    sound_Rpc(0, 0x1040, (int) &sound_sq_set_info);
}

/*
================
sound_InitJam

Loads the instrument headers and has the driver put the samples in SPU memory. If that fails, device 0 is locked
================
*/
void sound_InitJam(SoundData *sd)
{
    int spu_used_size;

    sound.hds_addr = sound_LoadDataToIop(sd->hds_name, sd->hds_size[0]);

    sound_set_up_info.spu_addr = sound.spu_addr;
    sound_set_up_info.hd_addr = (u_int) sound.hds_addr;
    strcpy(sound_set_up_info.bd_name, sd->bds_name);
    memcpy(sound_set_up_info.hd_size, sd->hds_size, sizeof(sound_set_up_info.hd_size));
    memcpy(sound_set_up_info.bd_size, sd->bds_size, sizeof(sound_set_up_info.bd_size));
    memcpy(sound_set_up_info.volume, sd->jam_vol, sizeof(sound_set_up_info.volume));

    spu_used_size = sound_Rpc(0, 0x9050, (int) &sound_set_up_info);
    if (spu_used_size == -1) {
        sound_LockRpc(0, 1);
    } else {
        sound.spu_addr += spu_used_size;
    }
}

/*
================
Sound_InitData

Replaces the loaded sound data by the set that sd describes. A name that is NULL is left out
================
*/
void Sound_InitData(SoundData *sd)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    sound_data = *sd;

    if (sound.hds_addr) {
        sceSifFreeIopHeap(sound.hds_addr);
        sound.hds_addr = NULL;
    }
    if (sound.sqs_addr) {
        sceSifFreeIopHeap(sound.sqs_addr);
        sound.sqs_addr = NULL;
    }
    if (sound.bds_addr) {
        sceSifFreeIopHeap(sound.bds_addr);
        sound.bds_addr = NULL;
    }

    sound.spu_addr = 0x5010;

    sound_InitStream(&sound_data);

    if (sound_data.hds_name && sound_data.bds_name) {
        sound_InitJam(&sound_data);
        Sound_SetVoice(0, 0xE00000);
    }
    if (sound_data.sqs_name) {
        sound_InitSqs(&sound_data);
    }
    if (sound_data.vgs_name) {
        sound_InitVag(sound_data.vgs_name, sound_data.vgs_map, (u_int *) sound.spu_addr);
    }
}

/*
================
Sound_SuspedIntr
================
*/
void Sound_SuspedIntr(void)
{
    sound_Rpc(0, 0x120, 0);
}

/*
================
Sound_ResumeIntr
================
*/
void Sound_ResumeIntr(void)
{
    sound_Rpc(0, 0x130, 0);
}

/*
================
Sound_SetVoice
================
*/
void Sound_SetVoice(int core_0, int core_1)
{
    sound_voice_info.core_0 = core_0;
    sound_voice_info.core_1 = core_1;

    sound_Rpc(0, 0x10F0, (int) &sound_voice_info);
}

/*
================
Sound_SetSynthVolume

Sends the volume in the note velocity's place
================
*/
void Sound_SetSynthVolume(int synth, int vol)
{
    sound_trigger_info.index = 0;
    sound_trigger_info.note = 0;
    sound_trigger_info.port = synth;
    sound_trigger_info.velo = vol;

    sound_Rpc(0, 0x10D0, (int) &sound_trigger_info);
}

/*
================
Sound_ChangeValue
================
*/
void Sound_ChangeValue(int index, int port, int cur, int end, int delta, int command)
{
    sound_change_info.index = index;
    sound_change_info.port = port;
    sound_change_info.cur = cur;
    sound_change_info.end = end;
    sound_change_info.delta = delta;
    sound_change_info.command = command;

    sound_Rpc(0, 0x1060, (int) &sound_change_info);
}

/*
================
Sound_PlaySeParam

Plays sound effect index % 1000 on port index / 1000. A negative index plays nothing
================
*/
void Sound_PlaySeParam(int index, int vel, int key, int pan)
{
    if (index < 0) {
        return;
    }

    sound_trigger_info.index = index % 1000;
    sound_trigger_info.port = index / 1000;
    sound_trigger_info.note = key;
    sound_trigger_info.velo = vel;
    sound_trigger_info.pan = pan;

    sound_Rpc(0, 0x10A0, (int) &sound_trigger_info);
}

/*
================
Sound_PlaySe

Plays a sound effect at a fixed volume and pitch, from the centre
================
*/
void Sound_PlaySe(int index)
{
    Sound_PlaySeParam(index, 80, 60, 64);
}

/*
================
Sound_StopSe
================
*/
void Sound_StopSe(int index)
{
    if (index < 0) {
        return;
    }

    sound_trigger_info.index = index % 1000;
    sound_trigger_info.port = index / 1000;

    sound_Rpc(0, 0x10B0, (int) &sound_trigger_info);
}

/*
================
Sound_PlaySeq
================
*/
void Sound_PlaySeq(int index)
{
    if (index < 0) {
        return;
    }

    sound_trigger_info.index = index;
    sound_trigger_info.port = sound_data.jam_use[index];

    sound_Rpc(0, 0x1010, (int) &sound_trigger_info);
}

/*
================
Sound_StopSeq
================
*/
void Sound_StopSeq(int index)
{
    if (index < 0) {
        return;
    }

    sound_trigger_info.index = index;
    sound_trigger_info.port = sound_data.jam_use[index];

    sound_Rpc(0, 0x1020, (int) &sound_trigger_info);
}

/*
================
Sound_ReadyStream

Prepares a stream without starting it, after waiting a while for the disc
================
*/
void Sound_ReadyStream(int index, int loop)
{
    int i = 0;

    while (Sound_IsCdReading() && i < 10000) {
        i++;
    }

    strcpy(sound_stream_info.data_name, sound_data.str_data[index].name);
    sound_stream_info.loop = loop;
    sound_stream_info.data_type = sound_data.str_data[index].type;
    sound_stream_info.dma = 1;
    sound_Rpc(1, 0x9020, (int) &sound_stream_info);

    sound.setted_stream_index = index;
}

/*
================
Sound_PlayStreamContinue

Starts the stream that Sound_ReadyStream prepared, if there is one
================
*/
void Sound_PlayStreamContinue(void)
{
    if (sound.setted_stream_index != -1) {
        sound_Rpc(1, 0x30, 0);
    }
}

/*
================
Sound_PlayStream
================
*/
void Sound_PlayStream(int index, int loop)
{
    Sound_ReadyStream(index, loop);
    sound_Rpc(1, 0x30, 0);
}

/*
================
Sound_StopStream

Stops the stream that is playing, whatever index says
================
*/
void Sound_StopStream(int index)
{
    sound_Rpc(1, 0x40, 0);
}

/*
================
Sound_SetStreamVolume
================
*/
void Sound_SetStreamVolume(int vol)
{
    sound_Rpc(1, 0x60, vol);
}

/*
================
Sound_IsCdReading

Returns 1 while the stream driver reports that it is reading, 0 when it isn't, and -1 when the drive has an error or
isn't paused
================
*/
int Sound_IsCdReading(void)
{
    int status;
    int stat;
    int error;

    stat = sceCdStatus();
    error = sceCdGetError();
    if (error || stat != 10) {    // 10: the drive is paused
        return -1;
    }

    status = sound_Rpc(1, 0x8070, 0);
    if (status & 0x20) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
Sound_Exec

Keeps the voice clips and the delayed sounds going; to be called regularly
================
*/
void Sound_Exec(void)
{
    sound_ExecVag();
    sound_ExecDelay();
}

/*
================
Sound_Quit
================
*/
void Sound_Quit(void)
{
    sound_QuitVag();

    sound_Rpc(0, 0x100, 0);
    sound_Rpc(1, 0x10, 0);

    sound_RsdQuit();

    if (sound.hds_addr) {
        sceSifFreeIopHeap(sound.hds_addr);
        sound.hds_addr = NULL;
    }
    if (sound.sqs_addr) {
        sceSifFreeIopHeap(sound.sqs_addr);
        sound.sqs_addr = NULL;
    }
    if (sound.bds_addr) {
        sceSifFreeIopHeap(sound.bds_addr);
        sound.bds_addr = NULL;
    }
}
