// defs.h -- address helper for vobuf.c
//
// The debug info names this file and gives the lines of UncAddr.

#ifndef DEFS_H
#define DEFS_H

/*
================
UncAddr

Returns the uncached address of the memory at val
================
*/
inline void *UncAddr(void *val)
{
    return (void *) (((int) val & 0x0FFFFFFF) | 0x20000000);
}

#endif
