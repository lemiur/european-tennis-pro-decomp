// rnd2.c -- the Mersenne Twister, a random number generator by Makoto Matsumoto and Takuji Nishimura
//
// The code follows their published C version of 1997 (mt19937int.c), so the constants have the names they have there.

#include "common.h"

#define N 624
#define M 397
#define MATRIX_A   0x9908B0DF
#define UPPER_MASK 0x80000000    // the highest bit
#define LOWER_MASK 0x7FFFFFFF    // the other 31
#define TEMPERING_MASK_B 0x9D2C5680
#define TEMPERING_MASK_C 0xEFC60000

static unsigned long mt[N];
static int mti = N + 1;    // the next word of mt to use; N + 1 until there is a seed

/*
================
sgenrand

Fills mt from a seed, which must not be 0
================
*/
void sgenrand(unsigned long seed)
{
    mt[0] = seed & 0xFFFFFFFF;
    for (mti = 1; mti < N; mti++) {
        mt[mti] = (69069 * mt[mti - 1]) & 0xFFFFFFFF;
    }
}

/*
================
genrand

Returns 32 random bits. Works out the next N words when all have been used
================
*/
unsigned long genrand(void)
{
    unsigned long y;
    static unsigned long mag01[2] = { 0, MATRIX_A };

    if (mti >= N) {
        int kk;

        if (mti == N + 1) {
            sgenrand(4357);
        }
        for (kk = 0; kk < N - M; kk++) {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + M] ^ (y >> 1) ^ mag01[y & 1];
        }
        for (; kk < N - 1; kk++) {
            y = (mt[kk] & UPPER_MASK) | (mt[kk + 1] & LOWER_MASK);
            mt[kk] = mt[kk + (M - N)] ^ (y >> 1) ^ mag01[y & 1];
        }
        y = (mt[N - 1] & UPPER_MASK) | (mt[0] & LOWER_MASK);
        mt[N - 1] = mt[M - 1] ^ (y >> 1) ^ mag01[y & 1];

        mti = 0;
    }

    y = mt[mti++];
    y ^= y >> 11;
    y ^= (y << 7) & TEMPERING_MASK_B;
    y ^= (y << 15) & TEMPERING_MASK_C;
    y ^= y >> 18;

    return y;
}
