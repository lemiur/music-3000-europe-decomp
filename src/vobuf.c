// vobuf.c -- the queue of decoded frames, each with a tag, on their way to the screen
// 
// A tag's status is 2 while neither field of its frame was shown, 1 after the first field and 0 after both.

#include "common.h"

/*
================
voBufCreate

Sets the queue up with room for size frames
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

Nothing to do
================
*/
void voBufDelete(VoBuf *f)
{
}

/*
================
voBufReset

Empties the queue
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
    DI2();
    f->tag[f->write].status = 2;
    f->count++;
    f->write = (f->write + 1) % f->size;

    EI2();
}

/*
================
voBufGetData

Returns the frame to fill next, or NULL when the queue is full
================
*/
VoData *voBufGetData(VoBuf *f)
{
    return voBufIsFull(f) ? NULL : &f->data[f->write];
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
    return voBufIsEmpty(f) ? NULL : &f->tag[(f->write - f->count + f->size) % f->size];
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
