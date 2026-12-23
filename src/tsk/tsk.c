// tsk.c -- tasks: a table of functions that TSK_Exec calls, one type at a time
//
// stat starts at 0 and is the function's own, except for two values: -1 is the last call, in which the function cleans up,
// and -2 means that it has been asked to end by itself.

#include "common.h"

static Tsk tsk_buf[64];

/*
================
TSK_InitMdul
================
*/
void TSK_InitMdul(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        tsk_buf[i].func = NULL;
    }
}

/*
================
TSK_TermMdul
================
*/
void TSK_TermMdul(void)
{
    TSK_DelAll();
}

/*
================
TSK_Set

Puts a task in the first free slot. Returns NULL if there is none
================
*/
Tsk *TSK_Set(int type, TskFunc *func)
{
    Tsk *tsk;
    int i;

    tsk = tsk_buf;
    for (i = 0; i < 64; i++, tsk++) {
        if (!tsk->func) {
            break;
        }
    }
    if (i >= 64) {
        return NULL;
    }
    tsk->type = type;
    tsk->func = func;
    tsk->stat = 0;
    tsk->timer = 0;
    tsk->ptr = NULL;
    for (i = 0; i < 8; i++) {
        tsk->work[i] = 0.0f;
    }
    return tsk;
}

/*
================
TSK_DelSelf

Frees the task's slot without the last call: for use by the task's own function
================
*/
void TSK_DelSelf(Tsk *tsk)
{
    tsk->func = NULL;
}

/*
================
TSK_DelAll
================
*/
void TSK_DelAll(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        TSK_Del(&tsk_buf[i]);
    }
}

/*
================
TSK_Del

Calls the function a last time with stat -1 and frees the slot
================
*/
void TSK_Del(Tsk *tsk)
{
    if (tsk) {
        if (tsk->func) {
            if (tsk->stat != -1) {
                tsk->stat = -1;
                tsk->func(tsk);
            }
            tsk->func = NULL;
        }
    }
}

/*
================
TSK_TypeSearch

Returns the task of that type with number cnt, counted from 0, or NULL
================
*/
Tsk *TSK_TypeSearch(int type, int cnt)
{
    int num;
    int i;

    num = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].type == type) {
            if (num == cnt) {
                return &tsk_buf[i];
            }
            num++;
        }
    }
    return NULL;
}

/*
================
TSK_FuncSearch

Returns the task of that function with number cnt, counted from 0, or NULL
================
*/
Tsk *TSK_FuncSearch(TskFunc *func, int cnt)
{
    int num;
    int i;

    num = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].func == func) {
            if (num == cnt) {
                return &tsk_buf[i];
            }
            num++;
        }
    }
    return NULL;
}

/*
================
TSK_TypeDel

Returns how many tasks it deleted
================
*/
int TSK_TypeDel(int type)
{
    int delnum;
    int i;

    delnum = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].type == type) {
            TSK_Del(&tsk_buf[i]);
            delnum++;
        }
    }
    return delnum;
}

/*
================
TSK_FuncDel

Returns how many tasks it deleted
================
*/
int TSK_FuncDel(TskFunc *func)
{
    int delnum;
    int i;

    delnum = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].func == func) {
            TSK_Del(&tsk_buf[i]);
            delnum++;
        }
    }
    return delnum;
}

/*
================
TSK_TypeExit

Asks the tasks of that type to end. Returns how many there are
================
*/
int TSK_TypeExit(int type)
{
    int exitnum;
    int i;

    exitnum = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].type == type) {
            tsk_buf[i].stat = -2;
            exitnum++;
        }
    }
    return exitnum;
}

/*
================
TSK_FuncExit

Asks the tasks of that function to end. Returns how many there are
================
*/
int TSK_FuncExit(TskFunc *func)
{
    int exitnum;
    int i;

    exitnum = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].func == func) {
            tsk_buf[i].stat = -2;
            exitnum++;
        }
    }
    return exitnum;
}

/*
================
TSK_GetNumByType
================
*/
int TSK_GetNumByType(int type)
{
    int num;
    int i;

    num = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].type == type) {
            num++;
        }
    }
    return num;
}

/*
================
TSK_GetNumByFunc
================
*/
int TSK_GetNumByFunc(TskFunc *func)
{
    int num;
    int i;

    num = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].func == func) {
            num++;
        }
    }
    return num;
}

/*
================
TSK_Exec

Calls the tasks of one type and moves their timers on. Returns how many it called
================
*/
int TSK_Exec(int type, int add_time_val)
{
    int num;
    int i;

    num = 0;
    for (i = 0; i < 64; i++) {
        if (tsk_buf[i].func && tsk_buf[i].type == type) {
            tsk_buf[i].func(&tsk_buf[i]);
            if (tsk_buf[i].timer < 0x7FFFFFFF) {
                tsk_buf[i].timer += add_time_val;
            }
            num++;
        }
    }
    return num;
}
