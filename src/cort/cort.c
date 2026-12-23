// cort.c -- the court: its size, surface and walls, and whether a ball is out. Lengths are in metres

#include "common.h"

// by surface: what a bounce leaves of the vertical and the horizontal speed, and the sliding speed from which the ball slips
static float bound_yk[] = { -0.73f, -0.65f, -0.6f, -0.69f, -0.63f };
static float bound_xzk[] = { 0.82f, 0.77f, 0.86f, 0.9f, 0.8f };
static float slip_limit[] = { 0.4f, 0.5f, 0.3f, 0.2f, 0.5f };

// by court: distance of the side walls from the middle, their height, distance of the end walls
static MagVec wall_tbl[] = {
    { 11.0f, 3.0f, 20.0f },
    { 12.0f, 3.0f, 21.0f },
    { 12.0f, 3.0f, 20.0f },
    { 11.0f, 2.5f, 21.0f },
    { 12.0f, 3.0f, 20.0f },
    { 12.0f, 1.8f, 20.0f },
    { 12.0f, 2.0f, 21.0f },
    { 10.0f, 2.2f, 20.0f },
    { 11.0f, 3.0f, 21.0f },
    { 14.0f, 3.0f, 20.0f },
    { 12.0f, 1.8f, 20.0f },
    { 12.0f, 1.8f, 20.0f },
    { 12.0f, 1.8f, 20.0f }
};

static int cort_type;
static int cort_surface;
static int cort_mode;
static float cort_width;
static float cort_length;

/*
================
CORT_Init
================
*/
void CORT_Init(Cort *cort, int type, int is_singles)
{
    cort->type = type;
    cort->surface = CORT_GetSurface(type);
    cort->is_singles = is_singles;
    cort->is_outdoor = CORT_IsOutdoor(type);
    cort->time = CORT_GetCortTime(type);
    cort->width = is_singles ? 8.23f : 8.23f + 1.37f * 2.0f;    // guess: 10.97 as a sum; 10.97f itself has other bits
    cort->length = 23.77f;
    cort->half_width = cort->width * 0.5f;
    cort->bound_yk = bound_yk[cort->surface];
    cort->bound_xzk = bound_xzk[cort->surface];
    cort->slip_limit = slip_limit[cort->surface];
    cort->wall = wall_tbl[type];

    cort_type = type;
    cort_surface = CORT_GetSurface(type);
    cort_mode = !is_singles;
    cort_width = is_singles ? 8.23f : 8.23f + 1.37f * 2.0f;
    cort_length = 23.77f;
}

/*
================
CORT_GetNetHeight

The height of the net at x: 0.91 in the middle, 1.067 at the posts, and 0 beyond them
================
*/
float CORT_GetNetHeight(Cort *cort, float x)
{
    float y;
    float w;

    x = x >= 0.0f ? x : -x;
    w = cort->half_width + 0.91f;
    if (x > w + 0.05f) {
        return 0.0f;
    } else if (x > w) {
        return 1.067f;
    }

    y = 0.91f + x / w * (1.067f - 0.91f);
    return y;
}

/*
================
CORT_IsOut

Returns 1 for a ball beyond a side line, 2 for one beyond the net or the base line, both added, and 0 for one that is in.
z counts from the net towards the half where the ball should come down
================
*/
int CORT_IsOut(float x, float z)
{
    int res;

    res = 0;
    if ((x >= 0.0f ? x : -x) > cort_width / 2.0f + 0.01f) {
        res |= 1;
    }
    if (z < 0.0f || z > cort_length / 2.0f + 0.01f) {
        res |= 2;
    }
    return res;
}

/*
================
CORT_IsGiriGiriIn

"Only just in": returns 1 for a ball that is in but within dist of a side line, 2 for the base line, both added, or 0.
BUG: the original uses x where the length is tested, here and in the call, and z nowhere
================
*/
int CORT_IsGiriGiriIn(float x, float z, float dist)
{
    int res;

    res = CORT_IsOut(x, x >= 0.0f ? x : -x);

    if (res) {
        return 0;
    }

    if ((x >= 0.0f ? x : -x) > cort_width / 2.0f - 0.01f - dist) {
        res |= 1;
    }
    if ((x >= 0.0f ? x : -x) > cort_length / 2.0f - 0.01f - dist) {
        res |= 2;
    }

    return res;
}

/*
================
CORT_IsFault

CORT_IsOut for a service. x counts from the centre line towards the side where the ball should come down. The box is
4.115 by 6.4, and the ball may be 5 cm beyond the centre line and 3 cm beyond the others
================
*/
int CORT_IsFault(float x, float z)
{
    int res;

    res = 0;
    if (x < -0.05f || x > 4.115f + 0.03f) {
        res |= 1;
    }
    if (z < 0.0f || z > 6.4f + 0.03f) {
        res |= 2;
    }
    return res;
}

/*
================
CORT_GetSurface
================
*/
int CORT_GetSurface(int type)
{
    static int tbl[13] = { 0, 1, 2, 3, 0, 0, 1, 2, 3, 4, 2, 0, 0 };

    return tbl[type];
}

/*
================
CORT_IsOutdoor
================
*/
int CORT_IsOutdoor(int type)
{
    static int tbl[13] = { 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1 };

    return tbl[type];
}

/*
================
CORT_GetCortTime
================
*/
int CORT_GetCortTime(int type)
{
    static int tbl[13] = { 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0 };

    return tbl[type];
}
