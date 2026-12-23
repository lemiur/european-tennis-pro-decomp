// rnd.c -- random numbers

#include "common.h"

static unsigned long rnd_seed[3];

/*
================
RND_Init

Seeds genrand() with a number from genrand() itself, which the caller's seed does not influence
================
*/
void RND_Init(int type, unsigned long seed)
{
    int i;

    rnd_seed[type] = seed;
    for (i = 0; i < 100; i++) {
        RND_Generate(type);
    }
    sgenrand(RND_Generate(type));
}

/*
================
RND_Generate

Returns 31 random bits from genrand(). The types share it, so type only chooses where the last number is kept
================
*/
int RND_Generate(int type)
{
    unsigned long hi;
    unsigned long lo;
    int ret;

    // NOTE: the original doesn't use the results of these three lines. guess: what is left of an earlier generator
    hi = rnd_seed[type] * 23 + 0x1234567;
    lo = (hi >> 32) & 0xFFFFFFFF;
    hi = (hi << 32) & 0xFFFFFFFF00000000;

    rnd_seed[type] = (unsigned int) genrand();
    ret = rnd_seed[type] & 0x7FFFFFFF;

    return ret;
}
