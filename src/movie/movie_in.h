// movie_in.h -- what the movie player's files share: address helpers, the read buffer and the queue of decoded frames
//
// The debug info names this file and gives the lines of its functions. Each source file gets its own copy of those it
// uses.

#ifndef MOVIE_IN_H
#define MOVIE_IN_H

#include "common.h"

/*
================
DmaAddr

Returns the physical address of val, which is what the DMA controller takes
================
*/
static inline void *DmaAddr(void *val)
{
    return (void *) ((int) val & 0x0FFFFFFF);
}

/*
================
UncAddr

Returns the uncached address of the memory at val
================
*/
static inline void *UncAddr(void *val)
{
    return (void *) (((int) val & 0x0FFFFFFF) | 0x20000000);
}

/*
================
readBufBeginPut

Stores where the next bytes from the disc go, and returns how many bytes are free. The buffer is a ring of 0x60000 bytes
================
*/
static inline int readBufBeginPut(ReadBuf *rb, u_char **ptr)
{
    int size = 0x60000 - rb->count;

    if (size) {
        *ptr = movie->readBufData + rb->put;
    }
    return size;
}

/*
================
readBufEndPut

Adds the size bytes that were just stored. Returns how many of them there was room for
================
*/
static inline int readBufEndPut(ReadBuf *rb, int size)
{
    int size_ok = MIN(0x60000 - rb->count, size);

    rb->put = (rb->put + size_ok) % 0x60000;
    rb->count += size_ok;
    return size_ok;
}

/*
================
readBufBeginGet

Stores where the oldest bytes are, and returns how many bytes the buffer holds
================
*/
static inline int readBufBeginGet(ReadBuf *rb, u_char **ptr)
{
    if (rb->count) {
        *ptr = movie->readBufData + (rb->put - rb->count + 0x60000) % 0x60000;
    }
    return rb->count;
}

/*
================
readBufEndGet

Takes the oldest size bytes out of the buffer
================
*/
static inline void readBufEndGet(ReadBuf *rb, int size)
{
    rb->count -= MIN(rb->count, size);
}

/*
================
videoDecSetState

Returns the state before
================
*/
static inline u_int videoDecSetState(VideoDec *vd, u_int state)
{
    u_int old = vd->state;

    vd->state = state;
    return old;
}

/*
================
voBufCreate
================
*/
static inline void voBufCreate(VoBuf *f)
{
    f->count = f->write = 0;
}

/*
================
voBufDelete
================
*/
static inline void voBufDelete(VoBuf *f)
{
}

/*
================
voBufReset
================
*/
static inline void voBufReset(VoBuf *f)
{
    f->count = f->write = 0;
}

/*
================
voBufIsFull

There are 5 frame buffers
================
*/
static inline int voBufIsFull(VoBuf *f)
{
    return f->count == 5;
}

/*
================
voBufGetData

Returns the frame buffer to fill next, or NULL when the queue is full
================
*/
static inline u_char *voBufGetData(VoBuf *f)
{
    return !voBufIsFull(f) ? movie->voData[f->write] : NULL;
}

/*
================
voBufIsEmpty
================
*/
static inline int voBufIsEmpty(VoBuf *f)
{
    return f->count == 0;
}

/*
================
voBufGetTag

Returns the index of the oldest frame in the queue, or -1 when it is empty
================
*/
static inline int voBufGetTag(VoBuf *f)
{
    return !voBufIsEmpty(f) ? (f->write - f->count + 5) % 5 : -1;
}

/*
================
voBufDecCount

Takes the oldest frame off the queue
================
*/
static inline void voBufDecCount(VoBuf *f)
{
    if (f->count > 0) {
        f->count--;
    }
}

#endif
