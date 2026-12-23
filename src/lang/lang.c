// lang.c -- the language setting

#include "common.h"

static int lang;

/*
================
LANG_Set

Returns the language that was set before
================
*/
int LANG_Set(int no)
{
    int old = lang;

    lang = no;
    return old;
}

/*
================
LANG_Get
================
*/
int LANG_Get(void)
{
    return lang;
}
