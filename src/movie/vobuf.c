// vobuf.c -- a queue of decoded frames, each with a tag
//
// The game doesn't call any of this. Its movie player has a queue of its own under the same names, in movie_in.h, whose
// VoBuf is another type. types.h has that one, so it is kept out of the way here.

#define VoBuf SharedVoBuf
#include "common.h"
#undef VoBuf
#include "defs.h"

typedef struct {
    VoData *data;                                   // size elements
    VoTag *tag;                                     // size elements
    int write;                                      // index of the next frame to fill
    int count;                                      // frames in the queue
    int size;
} VoBuf;

/*
================
voBufCreate
================
*/
void voBufCreate(VoBuf *f, VoData *data, VoTag *tag, int size)
{
    int i;

    f->data = data;
    f->tag = tag;
    f->size = size;
    f->count = 0;
    f->write = 0;

    for (i = 0; i < size; i++) {
        f->tag[i].status = 0;
    }
}

/*
================
voBufDelete
================
*/
void voBufDelete(VoBuf *f)
{
}

/*
================
voBufReset
================
*/
void voBufReset(VoBuf *f)
{
    f->count = 0;
    f->write = 0;
}

/*
================
voBufIsFull
================
*/
int voBufIsFull(VoBuf *f)
{
    return f->count == f->size;
}

/*
================
voBufIncCount

Puts the frame that was just filled into the queue
================
*/
void voBufIncCount(VoBuf *f)
{
    DIntr();

    f->tag[f->write].status = 2;
    f->count++;
    f->write = (f->write + 1) % f->size;

    EIntr();
}

/*
================
voBufGetData

Returns the frame to fill next, or NULL when the queue is full
================
*/
VoData *voBufGetData(VoBuf *f)
{
    return !voBufIsFull(f) ? &f->data[f->write] : NULL;
}

/*
================
voBufIsEmpty
================
*/
int voBufIsEmpty(VoBuf *f)
{
    return f->count == 0;
}

/*
================
voBufGetTag

Returns the tag of the oldest frame in the queue, or NULL when it is empty
================
*/
VoTag *voBufGetTag(VoBuf *f)
{
    return !voBufIsEmpty(f) ? &f->tag[(f->write - f->count + f->size) % f->size] : NULL;
}

/*
================
voBufDecCount

Takes the oldest frame off the queue
================
*/
void voBufDecCount(VoBuf *f)
{
    if (f->count > 0) {
        f->count--;
    }
}
