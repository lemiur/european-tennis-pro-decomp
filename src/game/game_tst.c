// game_tst.c -- what is left of a test of the players' arms: this data, and nothing uses it

#include "common.h"

typedef struct {
    int sel;                                        // 0x0
    int index;                                      // 0x4
    float arm1_ang_z;                               // 0x8
    float arm2_ang_z;                               // 0xC
} LOCALWORK;    // 0x10 bytes

static LOCALWORK localwork = { 0, 72, 0.0f, 0.0f };    // 72 is a forehand stroke
static LOCALWORK *lw = &localwork;
