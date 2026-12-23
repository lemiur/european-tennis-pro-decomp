// delay.c -- sound effects that start some time later

#include "common.h"

SoundDelay sound_delay[16];    // func_id is -1 in a free entry

/*
================
sound_InitDelay

Frees all entries
================
*/
void sound_InitDelay(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        sound_delay[i].func = NULL;
        sound_delay[i].func_id = -1;
    }
}

/*
================
Sound_RequestDelay

Has a sound effect played after time calls of sound_ExecDelay. func is stored, but nothing ever calls it. With all 16
entries taken, the request is dropped
================
*/
void Sound_RequestDelay(void *func, int time, int index, int velo, int note, int pan)
{
    int i;
    SoundDelay delay;

    delay.func = func;
    delay.func_id = 1;
    delay.time = time;
    delay.index = index;
    delay.velo = velo;
    delay.note = note;
    delay.pan = pan;

    for (i = 0; i < 16; i++) {
        if (sound_delay[i].func_id == -1) {
            sound_delay[i] = delay;
            break;
        }
    }
}

/*
================
sound_ExecDelay

Counts the waiting entries down by one and plays those whose time is up
================
*/
void sound_ExecDelay(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (sound_delay[i].func_id >= 0) {
            if (--sound_delay[i].time <= 0) {
                Sound_PlaySeParam(sound_delay[i].index, sound_delay[i].velo, sound_delay[i].note, sound_delay[i].pan);
                sound_delay[i].func_id = -1;
            }
        }
    }
}
