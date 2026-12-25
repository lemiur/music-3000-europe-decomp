// readbuf.c -- the ring buffer between the disc and the movie player's demultiplexer

#include "common.h"

/*
================
readBufCreate

Empties the buffer
================
*/
void readBufCreate(ReadBuf *b)
{
    b->put = b->count = 0;
    b->size = sizeof(b->data);
}

/*
================
readBufDelete

Nothing to do
================
*/
void readBufDelete(ReadBuf *b)
{
}

/*
================
readBufBeginPut

Stores where the next data goes and returns how many bytes are free. They can go past the end of the ring
================
*/
int readBufBeginPut(ReadBuf *b, u_char **ptr)
{
    int size = b->size - b->count;

    if (size) {
        *ptr = &b->data[b->put];
    }
    return size;
}

/*
================
readBufEndPut

Adds the size bytes that were just stored. Returns how many of them had room
================
*/
int readBufEndPut(ReadBuf *b, int size)
{
    int size_ok = MIN(size, b->size - b->count);

    b->put = (b->put + size_ok) % b->size;
    b->count += size_ok;

    return size_ok;
}

/*
================
readBufBeginGet

Stores where the oldest data is and returns how many bytes there are
================
*/
int readBufBeginGet(ReadBuf *b, u_char **ptr)
{
    if (b->count) {
        *ptr = &b->data[(b->put - b->count + b->size) % b->size];
    }
    return b->count;
}

/*
================
readBufEndGet

Takes out size bytes. Returns how many of them there were
================
*/
int readBufEndGet(ReadBuf *b, int size)
{
    int size_ok = MIN(size, b->count);

    b->count -= size_ok;

    return size_ok;
}
