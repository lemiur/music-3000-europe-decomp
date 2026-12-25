// vibuf.c -- the video decoder's input: a ring buffer that the DMA controller feeds to the image processor (IPU)
// 
// The data is a ring of n blocks of 2,048 bytes. For each block there is a DMA tag, and one more tag at the end leads back to
// the first. Channel 4 walks the tags from block dmaStart on, for dmaN blocks. The last tag of what is there has the id that
// ends the transfer. The bytes after the last full block are in readBytes. Each picture's time stamps go with the place of its
// data in the ring, in the ring ts with n_ts entries.

#include "common.h"

// the registers of the DMA controller and the IPU, with the names of Sony's manual
#define D3_CHCR    ((volatile u_int *) 0x1000B000)
#define D3_MADR    ((volatile u_int *) 0x1000B010)
#define D3_QWC     ((volatile u_int *) 0x1000B020)
#define D4_CHCR    ((volatile u_int *) 0x1000B400)
#define D4_MADR    ((volatile u_int *) 0x1000B410)
#define D4_QWC     ((volatile u_int *) 0x1000B420)
#define D4_TADR    ((volatile u_int *) 0x1000B430)
#define D_ENABLER  ((volatile u_int *) 0x1000F520)
#define D_ENABLEW  ((volatile u_int *) 0x1000F590)
#define IPU_CMD    ((volatile u_int *) 0x10002000)
#define IPU_CTRL   ((volatile u_int *) 0x10002010)
#define IPU_BP     ((volatile u_int *) 0x10002020)

/*
================
IsPtsInRegion

Tells whether tgt is one of the len bytes from pos on, in a ring of size bytes
================
*/
inline int IsPtsInRegion(int tgt, int pos, int len, int size)
{
    int tgt1 = (tgt + size - pos) % size;

    return tgt1 < len;
}

/*
================
getFIFOindex

Returns the number of the block that addr is in. After the last tag the channel's address is the end of the tags: that is
block 0
================
*/
int getFIFOindex(ViBuf *f, void *addr)
{
    if (addr == DmaAddr(&f->tag[f->n + 1])) {
        return 0;
    } else {
        return ((u_int) addr - (u_int) f->data) / 2048;
    }
}

/*
================
setD3_CHCR

Sets the control register of channel 3, which takes the IPU's output, while all channels are held
================
*/
void setD3_CHCR(u_int val)
{
    DI2();
    *D_ENABLEW = *D_ENABLER | 0x10000;
    *D3_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~0x10000;
    EI2();
}

/*
================
setD4_CHCR

The same for channel 4, which feeds the IPU
================
*/
void setD4_CHCR(u_int val)
{
    DI2();
    *D_ENABLEW = *D_ENABLER | 0x10000;
    *D4_CHCR = val;
    *D_ENABLEW = *D_ENABLER & ~0x10000;
    EI2();
}

/*
================
scTag2

Writes a DMA tag: qwc units of 16 bytes at addr. The ids used here are 3 (go on with the tag after this one), 2 (go on
with the tag at addr) and 0 (the end)
================
*/
void scTag2(QWORD *q, void *addr, u_int id, u_int qwc)
{
    q->l[0] = (u_long) (u_int) addr << 32 | (u_long) id << 28 | qwc;
}

/*
================
viBufCreate

Sets the buffer up: size blocks at data, their tags and n_ts time stamps
================
*/
int viBufCreate(ViBuf *f, u_long128 *data, u_long128 *tag, int size, TimeStamp *ts, int n_ts)
{
    struct SemaParam param;

    f->data = data;
    f->tag = UncAddr(tag);
    f->n = size;
    f->buffSize = size * 2048;

    f->ts = ts;
    f->n_ts = n_ts;

    param.initCount = 1;
    param.maxCount = 1;
    f->sema = CreateSema(&param);

    viBufReset(f);

    f->totalBytes = 0;

    return 1;
}

/*
================
viBufReset

Empties the buffer
================
*/
int viBufReset(ViBuf *f)
{
    int i;

    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->isActive = 1;

    f->count_ts = 0;
    f->wt_ts = 0;
    for (i = 0; i < f->n_ts; i++) {
        f->ts[i].pts = -1;
        f->ts[i].dts = -1;
        f->ts[i].pos = 0;
        f->ts[i].len = 0;
    }

    for (i = 0; i < f->n; i++) {
        scTag2((QWORD *) &f->tag[i], DmaAddr(&f->data[i * 128]), 3, 128);
    }

    scTag2((QWORD *) &f->tag[i], DmaAddr(f->tag), 2, 0);

    *D4_QWC = 0;
    *D4_MADR = (int) DmaAddr(f->data);
    *D4_TADR = (int) DmaAddr(f->tag);
    setD4_CHCR(5);

    return 1;
}

/*
================
viBufBeginPut

Stores the two areas where the next data goes, the second for what goes past the end of the ring. 2 blocks stay free
================
*/
void viBufBeginPut(ViBuf *f, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int es;
    int en;
    int fs;
    int fn;

    WaitSema(f->sema);

    fs = (f->dmaStart + f->dmaN) * 2048;
    fn = (f->n - 2 - f->dmaN) * 2048;

    es = (fs + f->readBytes) % f->buffSize;
    en = fn - f->readBytes;

    if (f->buffSize - es >= en) {
        *ptr0 = (u_char *) f->data + es;
        *len0 = en;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = (u_char *) f->data + es;
        *len0 = f->buffSize - es;
        *ptr1 = (u_char *) f->data;
        *len1 = en - (f->buffSize - es);
    }

    SignalSema(f->sema);
}

/*
================
viBufEndPut

Adds the size bytes that were just stored where viBufBeginPut said
================
*/
void viBufEndPut(ViBuf *f, int size)
{
    WaitSema(f->sema);

    f->readBytes += size;
    f->totalBytes += size;

    SignalSema(f->sema);
}

/*
================
viBufAddDMA

Gives the full blocks that came in to the DMA channel. Returns 0 while it is stopped, else 1
================
*/
int viBufAddDMA(ViBuf *f)
{
    int i;
    int index;
    int id;
    int last;
    u_int d4chcr;
    int isNewData = 0;
    int consume;
    int read_start;
    int read_n;

    WaitSema(f->sema);

    if (f->isActive == 0) {
        ErrMessage("DMA ADD not active\n");
        return 0;    // BUG: keeps the semaphore, so the next WaitSema(f->sema) never returns
    }

    setD4_CHCR(5);
    d4chcr = *D4_CHCR;

    // take the blocks off that were sent

    index = getFIFOindex(f, (void *) *D4_MADR);
    consume = (index + f->n - f->dmaStart) % f->n;
    f->dmaStart = (f->dmaStart + consume) % f->n;
    f->dmaN -= consume;

    read_start = (f->dmaStart + f->dmaN) % f->n;
    read_n = f->readBytes / 2048;
    f->readBytes %= 2048;

    // the transfer doesn't end at the last block any more
    if (read_n > 0) {
        last = (f->dmaStart + f->dmaN - 1 + f->n) % f->n;
        scTag2((QWORD *) &f->tag[last], &f->data[last * 128], 3, 128);

        isNewData = 1;
    }

    index = read_start;
    for (i = 0; i < read_n; i++) {
        id = i == read_n - 1 ? 0 : 3;
        scTag2((QWORD *) &f->tag[index], &f->data[index * 128], id, 128);

        index = (index + 1) % f->n;
    }

    f->dmaN += read_n;

    if (f->dmaN) {
        if (isNewData) {
            d4chcr = (d4chcr & 0x0FFFFFFF) | 3 << 28;    // the id of the tag it read last, which may have changed
        }
        setD4_CHCR(d4chcr | 0x100);
    }

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufStopDMA

Stops the channels to and from the IPU and keeps their registers for viBufRestartDMA
================
*/
int viBufStopDMA(ViBuf *f)
{
    WaitSema(f->sema);

    f->isActive = 0;

    setD4_CHCR(5);

    f->env.d4madr = *D4_MADR;
    f->env.d4tadr = *D4_TADR;
    f->env.d4qwc = *D4_QWC;
    f->env.d4chcr = *D4_CHCR;

    while (*IPU_CTRL & 0xF0) {    // the IPU's output isn't all taken
    }

    setD3_CHCR(0);
    f->env.d3madr = *D3_MADR;
    f->env.d3qwc = *D3_QWC;
    f->env.d3chcr = *D3_CHCR;

    f->env.ipubp = *IPU_BP;
    f->env.ipuctrl = *IPU_CTRL;

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufRestartDMA

Starts the channels again. The IPU's input queue is lost, so channel 4 goes back by what was in it
================
*/
int viBufRestartDMA(ViBuf *f)
{
    int bp = f->env.ipubp & 0x7F;
    int fp = f->env.ipubp >> 16 & 3;
    int ifc = f->env.ipubp >> 8 & 0xF;
    u_int d4madr_next = f->env.d4madr - ((fp + ifc) << 4);
    u_int d4qwc_next = f->env.d4qwc + (fp + ifc);
    u_int d4tadr_next = f->env.d4tadr;
    u_int d4chcr_next = f->env.d4chcr | 0x100;
    int index;
    int index_next;
    int id;

    WaitSema(f->sema);

    if (d4madr_next < (u_int) f->data) {
        // back past the start of the ring, into the last block
        d4qwc_next = ((u_int) f->data - d4madr_next) / 16;
        d4madr_next += f->n * 2048;
        d4tadr_next = (u_int) DmaAddr(f->tag);
        id = f->env.d4madr == (u_int) f->data || f->env.d4madr == (u_int) (f->data + f->n * 128) ? 0 : 3;

        d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;

        if ((f->n - f->dmaStart) % f->n < 0 || (f->n - f->dmaStart) % f->n >= f->dmaN) {
            f->dmaStart = f->n - 1;
            f->dmaN++;
        }
    } else if ((index = getFIFOindex(f, (void *) f->env.d4madr)) != (index_next = getFIFOindex(f, (void *) d4madr_next))) {
        // back into the block before
        d4tadr_next = (u_int) DmaAddr(f->tag + index);
        d4qwc_next = ((u_int) (f->data + index * 128) - d4madr_next) / 16;
        id = (u_int) f->data + (f->env.d4madr - (u_int) f->data) % (f->n * 2048)
            == (u_int) (f->data + (f->dmaStart + f->dmaN) % f->n * 128) ? 0 : 3;

        d4chcr_next = (f->env.d4chcr & 0x0FFFFFFF) | id << 28 | 0x100;

        if ((index_next + f->n - f->dmaStart) % f->n < 0 || (index_next + f->n - f->dmaStart) % f->n >= f->dmaN) {
            f->dmaStart = index_next;
            f->dmaN++;
        }
    }

    if (f->env.d3madr && f->env.d3qwc) {
        *D3_MADR = f->env.d3madr;
        *D3_QWC = f->env.d3qwc;
        setD3_CHCR(f->env.d3chcr | 0x100);
    }

    if (f->dmaN) {
        while ((int) *IPU_CTRL < 0) {    // bit 31: the IPU is busy
        }

        *IPU_CMD = bp;    // clears the input queue and skips the first bp bits
        while ((int) *IPU_CTRL < 0) {
        }
    }

    *D4_MADR = d4madr_next;
    *D4_TADR = d4tadr_next;
    *D4_QWC = d4qwc_next;
    if (f->dmaN) {
        setD4_CHCR(d4chcr_next);
    }

    *IPU_CTRL = f->env.ipuctrl;

    f->isActive = 1;

    SignalSema(f->sema);

    return 1;
}

/*
================
viBufDelete
================
*/
int viBufDelete(ViBuf *f)
{
    setD4_CHCR(5);
    *D4_QWC = 0;
    *D4_MADR = 0;
    *D4_TADR = 0;

    DeleteSema(f->sema);
    return 1;
}

/*
================
viBufIsActive
================
*/
int viBufIsActive(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->isActive;

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufCount

Returns the number of bytes in the buffer
================
*/
int viBufCount(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->dmaN * 2048 + f->readBytes;

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufFlush

Makes the last block a full one, so that viBufAddDMA sends it too
================
*/
void viBufFlush(ViBuf *f)
{
    WaitSema(f->sema);

    f->readBytes = (f->readBytes + 2047) / 2048 * 2048;

    SignalSema(f->sema);
}

/*
================
viBufModifyPts

Takes the oldest time stamps off, or shortens them, where the data of new_ts lies over theirs
================
*/
int viBufModifyPts(ViBuf *f, TimeStamp *new_ts)
{
    TimeStamp *ts;
    int rd = (f->wt_ts - f->count_ts + f->n_ts) % f->n_ts;
    int datasize = f->n * 2048;
    int loop = 1;
    int len;

    if (f->count_ts > 0) {
        while (loop) {
            ts = &f->ts[rd];

            if (ts->len == 0 || new_ts->len == 0) {
                break;
            }

            if (IsPtsInRegion(ts->pos, new_ts->pos, new_ts->len, datasize)) {
                len = MIN(ts->len, new_ts->pos + new_ts->len - ts->pos);

                ts->pos = (ts->pos + len) % datasize;
                ts->len -= len;

                if (ts->len == 0) {
                    if (ts->pts >= 0) {
                        ts->pts = -1;
                        ts->dts = -1;
                        ts->pos = 0;
                        ts->len = 0;
                    }
                    f->count_ts = MAX(0, f->count_ts - 1);
                }
            } else {
                loop = 0;
            }

            rd = (rd + 1) % f->n_ts;
        }
    }

    return 0;
}

/*
================
viBufPutTs

Adds the time stamps ts. Returns 0 when there is no room, else 1
================
*/
int viBufPutTs(ViBuf *f, TimeStamp *ts)
{
    int ret = 0;

    WaitSema(f->sema);

    if (f->count_ts < f->n_ts) {
        viBufModifyPts(f, ts);

        if (ts->pts >= 0 || ts->dts >= 0) {
            f->ts[f->wt_ts].pts = ts->pts;
            f->ts[f->wt_ts].dts = ts->dts;
            f->ts[f->wt_ts].pos = ts->pos;
            f->ts[f->wt_ts].len = ts->len;

            f->count_ts++;
            f->wt_ts = (f->wt_ts + 1) % f->n_ts;
        }
        ret = 1;
    }

    SignalSema(f->sema);

    return ret;
}

/*
================
viBufGetTs

Stores the time stamps of the picture that the IPU is at, or -1 when there are none
================
*/
int viBufGetTs(ViBuf *f, TimeStamp *ts)
{
    u_int d4madr = *D4_MADR;
    u_int ipubp = *IPU_BP;
    int bp = f->env.ipubp & 0x7F;    // guess: ipubp was meant. This is the value of the last viBufStopDMA
    int fp = ipubp >> 16 & 3;
    int ifc = ipubp >> 8 & 0xF;
    u_int d4madr_next = d4madr - ((fp + ifc) << 4);
    u_int stop;
    int datasize;
    int isEnd;
    int tscount;
    int wt;
    int i;
    int rd;

    datasize = f->n * 2048;
    isEnd = 0;

    WaitSema(f->sema);

    ts->pts = -1;
    ts->dts = -1;

    stop = (d4madr_next + (bp >> 3) + datasize - (u_int) f->data) % datasize;

    tscount = f->count_ts;
    wt = f->wt_ts;

    for (i = 0; i < tscount && !isEnd; i++) {
        rd = (wt - tscount + f->n_ts + i) % f->n_ts;

        if (IsPtsInRegion(stop, f->ts[rd].pos, f->ts[rd].len, datasize)) {
            ts->pts = f->ts[rd].pts;
            ts->dts = f->ts[rd].dts;
            f->ts[rd].pts = -1;
            f->ts[rd].dts = -1;

            isEnd = 1;
            f->count_ts -= MIN(1, f->count_ts);
        }
    }

    SignalSema(f->sema);

    return 1;
}
