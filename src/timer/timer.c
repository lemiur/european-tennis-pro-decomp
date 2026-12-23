// timer.c -- stopwatches on hardware timer 0, in units of 1/256 millisecond

#include "common.h"

// timer 0's registers, with the names of Sony's manual
#define T0_COUNT ((volatile unsigned int *) 0x10000000)
#define T0_MODE  ((volatile unsigned int *) 0x10000010)
#define T0_COMP  ((volatile unsigned int *) 0x10000020)
#define T0_HOLD  ((volatile unsigned int *) 0x10000030)

struct {
    int start;
    int end;
    int time;
} timer_buf[32];
static int timer_handler_hid = -1;
static unsigned long main_sweHighCount;

/*
================
Timer_Handler

Interrupt handler: counts the overflows of the 16-bit counter
================
*/
int Timer_Handler(int ca)
{
    if (ca == 9 && (*T0_MODE & 0x800)) {
        *T0_MODE |= 0x800;    // writing the overflow flag clears it
        main_sweHighCount += 0x10000;
    }
    return 0;
}

/*
================
Timer_Init

Starts the counter. 9 is the interrupt of timer 0
================
*/
void Timer_Init(void)
{
    timer_handler_hid = AddIntcHandler(9, Timer_Handler, 0);

    main_sweHighCount = 0;
    *T0_COUNT = 0;
    *T0_COMP = 0;
    *T0_HOLD = 0;
    *T0_MODE = 0x281;    // count the bus clock / 16, with an interrupt on overflow
    EnableIntc(9);
}

/*
================
Timer_Term
================
*/
void Timer_Term(void)
{
    DisableIntc(9);
    RemoveIntcHandler(9, timer_handler_hid);
}

/*
================
timer_get

The time now. If the counter overflowed between the two readings, the second one is used.
The counter runs at 9.216 MHz, so a 36th of that is 256 units in a millisecond
================
*/
static unsigned int timer_get(void)
{
    unsigned long high0;
    unsigned long low0;
    unsigned long high1;
    unsigned long low1;

    high0 = main_sweHighCount;
    low0 = *T0_COUNT;
    high1 = main_sweHighCount;
    low1 = *T0_COUNT;

    if (high0 == high1) {
        return ((low0 & 0xFFFF) | high0) / 36;
    } else {
        return ((low1 & 0xFFFF) | high1) / 36;
    }
}

/*
================
Timer_Start
================
*/
void Timer_Start(int no)
{
    if (no >= 32) {
        return;
    }
    timer_buf[no].start = timer_get();
}

/*
================
Timer_End

Stores the time since Timer_Start
================
*/
void Timer_End(int no)
{
    int time;

    if (no >= 32) {
        return;
    }
    timer_buf[no].end = timer_get();
    time = timer_buf[no].end - timer_buf[no].start;
    if (time < 0) {
        time = 0;
    }
    timer_buf[no].time = time;
}

/*
================
Timer_Get

Returns the time that Timer_End stored
================
*/
int Timer_Get(int no)
{
    if (no >= 32) {
        return 0;
    }
    return timer_buf[no].time;
}
