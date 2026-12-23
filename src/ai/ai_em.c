// ai_em.c -- algorithms for emergencies: there is only the idle one

#include "common.h"

/*
================
ai_AlgEmIdle

As a candidate, returns a random score from 0 to 100. Once chosen, it does nothing
================
*/
int ai_AlgEmIdle(AI *ai)
{
    int s;

    if (ai->alg_no < 0) {
        s = RANDOM_TO(100);
        return s;
    } else {
        return 0;
    }
}
