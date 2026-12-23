// dbg.c -- error messages: none are left in the release, but a fatal error still stops the game

#include "common.h"

DbgErrCbFunc *dbg_err_cb_func;

/*
================
DBG_SetErrCbFunc

Sets the function that DBG_FatalErr calls before it stops the game
================
*/
void DBG_SetErrCbFunc(DbgErrCbFunc *err_cb_func)
{
    dbg_err_cb_func = err_cb_func;
}

/*
================
DBG_Err

Does nothing in the release. The arguments are those of printf
================
*/
void DBG_Err(char *str, void *var1, void *var2, void *var3)
{
    if (str) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }
}

/*
================
DBG_FatalErr

Never returns
================
*/
void DBG_FatalErr(char *str, void *var1, void *var2, void *var3)
{
    DBG_Err(str, var1, var2, var3);
    if (dbg_err_cb_func) {
        dbg_err_cb_func(str, var1, var2, var3);
    }
    for (;;) {
    }
}

/*
================
dbg

Nothing calls it
================
*/
int dbg(int v1, int v2, int v3, int v4)
{
    return 0;
}
