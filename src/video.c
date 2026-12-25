// video.c -- the movies of the video editor. A movie is a row of still pictures for the image processor (IPU), one
// MPEG-2 intra frame each, with a table of their offsets; a second movie of the same length can hold the transparency.
// A video riff plays a stretch of a movie. The IPU writes each frame into RGBcscBuf or ALPcscBuf, and a chain of DMA
// tags (RGBpath, ALPpath) loads that into the GS as a texture.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define D2_CHCR     ((volatile u_int *) 0x1000A000)
#define D2_QWC      ((volatile u_int *) 0x1000A020)
#define D2_TADR     ((volatile u_int *) 0x1000A030)
#define D3_CHCR     ((volatile u_int *) 0x1000B000)
#define D3_MADR     ((volatile u_int *) 0x1000B010)
#define D3_QWC      ((volatile u_int *) 0x1000B020)
#define D4_CHCR     ((volatile u_int *) 0x1000B400)
#define D4_QWC      ((volatile u_int *) 0x1000B420)
#define D4_TADR     ((volatile u_int *) 0x1000B430)
#define IPU_CMD     ((volatile u_int *) 0x10002000)
#define IPU_CTRL    ((volatile u_int *) 0x10002010)

#define SCE_GS_PRIM          0x00
#define SCE_GS_RGBAQ         0x01
#define SCE_GS_UV            0x03
#define SCE_GS_XYZ2          0x05
#define SCE_GS_TEX0_1        0x06
#define SCE_GS_TEX0_2        0x07
#define SCE_GS_TEX1_2        0x15
#define SCE_GS_XYOFFSET_2    0x19
#define SCE_GS_PRMODECONT    0x1A
#define SCE_GS_TEXA          0x3B
#define SCE_GS_TEXFLUSH      0x3F
#define SCE_GS_SCISSOR_2     0x41
#define SCE_GS_ALPHA_1       0x42
#define SCE_GS_PABE          0x49
#define SCE_GS_FBA_1         0x4A
#define SCE_GS_TEST_1        0x47
#define SCE_GS_TEST_2        0x48
#define SCE_GS_FRAME_2       0x4D
#define SCE_GS_ZBUF_2        0x4F
#define SCE_GS_BITBLTBUF     0x50
#define SCE_GS_TRXPOS        0x51
#define SCE_GS_TRXREG        0x52
#define SCE_GS_TRXDIR        0x53

int processing_riff = 0;
char process_alpha = 0;
int preview_x = 203;
int preview_y = 402;
int loaded_video_count = 0;
static u_long g_ThisHadBetterWork[10] = {
    0x8400000000008001, 0x53531160, 470, 0x2000000624017100, 0x3F80000080808080, 0x3F80000080808080, 0, 0x2070006C00, 0x0F001400, 0x2090009400
};
static u_long g_FillRGB[10][2] = {
    { 0x1000000000008009, 0x0E },
    { 0xFF00000000050160, SCE_GS_FRAME_2 },
    { 0x100000000, SCE_GS_ZBUF_2 },
    { 0x00EF0000013F0000, SCE_GS_SCISSOR_2 },
    { 0x30003, SCE_GS_TEST_2 },
    { 0, SCE_GS_XYOFFSET_2 },
    { 0x3C6, SCE_GS_PRIM },
    { 0x3F80000080808080, SCE_GS_RGBAQ },
    { 0, SCE_GS_XYZ2 },
    { 0x0F001400, SCE_GS_XYZ2 }
};
int g_video_addr = 0;
MOVIES *movies[1000];
PALETTE *Video_riff_palette;
sceIpuRGB32 RGBcscBuf[300];
sceIpuRGB32 ALPcscBuf[300];
u_int RGBpath[7296];
u_int ALPpath[7296];
int IPUhandlerID;
sceDmaTag g_p_GSDmaBuffer[256];
int video_riff_to_delete;
int riff_palette_ind;
static u_int newtag[44];

/*
================
IPUDmaAddr
================
*/
inline void *IPUDmaAddr(void *val)
{
    FlushCache(0);
    return (void *) ((u_int) val & 0x0FFFFFFF);
}

/*
================
scTag

Writes a DMA tag: address, kind (id) and number of quadwords
================
*/
inline void scTag(u_int *p, void *addr, u_int id, u_int qwc)
{
    *(u_long *) p = ((u_long) (u_int) addr << 32) | ((u_long) id << 28) | (u_long) qwc;
}

/*
================
Video_frame_sprite

Draws a texture of the video memory as a sprite
================
*/
void Video_frame_sprite(int texbp, int x, int y, int w, int h, int Zval)
{
    sceGifPacket gif_pkt_spr;

    SYNC_PATH("video.c", 132);
    sceGifPkInit(&gif_pkt_spr, g_pGifPacket);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0x41341360);
    sceGifPkAddGsData(&gif_pkt_spr, 470);
    sceGifPkAddGsData(&gif_pkt_spr, texbp | 0x24014000 | 0x2000000600000000L);

    sceGifPkAddGsData(&gif_pkt_spr, 0);
    sceGifPkAddGsData(&gif_pkt_spr, 0x3F80000080808080L);
    sceGifPkAddGsData(&gif_pkt_spr, ((x << 4) + 27648) | ((long) ((y << 4) + 28672) << 16) | ((long) Zval << 32));
    sceGifPkAddGsData(&gif_pkt_spr, 0x0F001400);
    sceGifPkAddGsData(&gif_pkt_spr, 0x3F80000080808080L);
    sceGifPkAddGsData(&gif_pkt_spr, (((x + w) << 4) + 27648) | ((long) (((y + h) << 4) + 28672) << 16)
            | ((long) Zval << 32));
    sceGifPkTerminate(&gif_pkt_spr);

    sceGifPkTerminate(&gif_pkt_spr);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr),
            152, "video.c");
}

/*
================
GrabVRAM_VIDEO

For debugging: writes the part of the video memory that has the movie's texture to test.raw
================
*/
void GrabVRAM_VIDEO(void)
{
    sceGsStoreImage pTex;
    int file;
    u_long128 *pic;

    pic = memalign(16, 0x50000);
    memset(pic, 0, 0x50000);

    FlushCache(0);
    sceGsSetDefStoreImage(&pTex, 0x3100, 5, 0, 0, 0, 320, 256);
    FlushCache(0);
    sceGsExecStoreImage(&pTex, pic);
    SYNC_PATH("video.c", 173);
    FlushCache(0);

    file = FileOpenWrite("test.raw");
    FileWrite(file, (char *) pic, 0x50000);
    FileClose(file);
    FlushCache(0);

    free(pic);
}

/*
================
FX_MoveRG2BA

Copies the red and green of one 16-bit texture into the blue and alpha of another, in strips of 8 pixels. That turns the
transparency movie, a grey picture, into the alpha of the movie
================
*/
int FX_MoveRG2BA(int iDstFBP, int iSrcFBP)
{
    int iU0;
    int iU1;
    int iX0;
    int iX;
    int iU;
    int i;
    int iStripWidth;
    // The locals from here on are our names: they leave no record, but the original's instructions only come out with
    // them
    int iTBW = 5;    // our name
    int iTW = 9;    // our name
    int iTH = 9;    // our name
    int iV0;    // our name
    int iV1;    // our name
    int iX1;    // our name
    int iY0;    // our name
    int iY1;    // our name
    int iNumStrips;    // our name
    sceGifTag GifTag;
    sceDmaTag *g_p_GSDmaPacket;
    int nSize;    // our name

    iStripWidth = 8;
    g_p_GSDmaPacket = g_p_GSDmaBuffer;
    g_p_GSDmaPacket += 2;

    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEXFLUSH;
    *((u_long *) g_p_GSDmaPacket)++ = (u_long) (iDstFBP >> 5) | ((u_long) iTBW << 16) | ((u_long) 2 << 24)
            | ((u_long) 0x3FFF << 32);
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_FRAME_2;

    *((u_long *) g_p_GSDmaPacket)++ = 0x130000000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_ZBUF_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYOFFSET_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0x01FF0000013F0000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_SCISSOR_2;

    *((u_long *) g_p_GSDmaPacket)++ = 0x8000000000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEXA;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEX1_2;
    *((u_long *) g_p_GSDmaPacket)++ = (u_long) iSrcFBP | ((u_long) iTBW << 14) | ((u_long) 2 << 20)
            | ((u_long) iTW << 26) | ((u_long) iTH << 30) | ((u_long) 1 << 34) | ((u_long) 1 << 35);
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEX0_2;

    *((u_long *) g_p_GSDmaPacket)++ = 1;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_PRMODECONT;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEST_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0x316;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_PRIM;

    *((u_long *) g_p_GSDmaPacket)++ = 0x3F80000040808080L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_RGBAQ;

    iNumStrips = 320 / iStripWidth;

    iX = iStripWidth;
    iU = 0;
    iV0 = 8;
    iV1 = 8200;
    iY0 = 0;
    iY1 = 8192;

    for (i = 0; i < iNumStrips; i += 2) {
        iU1 = iU + iStripWidth;
        iU0 = iU << 4;
        iU1 <<= 4;
        iU0 += 8;
        iU1 += 8;
        iX0 = iX << 4;
        iX1 = (iX + iStripWidth) << 4;

        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iU0 | ((u_long) iV0 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_UV;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iX0 | ((u_long) iY0 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYZ2;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iU1 | ((u_long) iV1 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_UV;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iX1 | ((u_long) iY1 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYZ2;
        iU += 2 * iStripWidth;
        iX += 2 * iStripWidth;
    }

    nSize = g_p_GSDmaPacket - g_p_GSDmaBuffer;

    g_p_GSDmaBuffer[0].id = 0x10;
    g_p_GSDmaBuffer[0].next = NULL;
    g_p_GSDmaBuffer[0].qwc = nSize - 1;
    g_p_GSDmaBuffer[0].mark = 0;
    g_p_GSDmaPacket = &g_p_GSDmaBuffer[1];

    memset(&GifTag, 0, sizeof(GifTag));
    GifTag.NLOOP = nSize - 2;
    GifTag.EOP = 1;
    GifTag.PRE = 0;
    GifTag.FLG = 0;
    GifTag.NREG = 1;
    GifTag.REGS0 = 14;
    *(sceGifTag *) g_p_GSDmaPacket = GifTag;

    DBGsceDmaSend2(dmaGIF, g_p_GSDmaBuffer, 311, "video.c");
    SYNC_PATH("video.c", 312);

    return 0;
}

/*
================
FX_FillRGB

Fills the buffer that FX_MoveRG2BA reads
================
*/
void FX_FillRGB(void)
{
    DBGsceDmaSendN2(dmaGIF, g_FillRGB, 10, 323, "video.c");
    SYNC_PATH("video.c", 324);
}

/*
================
setToIPUtags

Makes a chain of DMA tags for the data of a movie. A tag can have 0xFFFF quadwords at most
================
*/
static void setToIPUtags(u_int *tag, u_char *p, int size)
{
    int chunksize;
    u_int *unctag;
    u_char *dmap;

    unctag = (u_int *) ((u_int) tag | 0x20000000);    // the same memory, but not through the cache
    dmap = IPUDmaAddr(p);

    while (size > 0) {
        chunksize = size > 0xFFFF0 ? 0xFFFF0 : size;
        size -= chunksize;
        scTag(unctag, dmap, size ? 3 : 0, (chunksize + 15) / 16);
        dmap += chunksize;
        unctag += 4;
    }
}

/*
================
setDMAtoIPU
================
*/
static void setDMAtoIPU(u_int *tag)
{
    FlushCache(0);
    *D4_TADR = (u_int) IPUDmaAddr(tag);
    *D4_QWC = 0;
    *D4_CHCR = 0x105;
}

/*
================
setDMAfromIPU
================
*/
static void setDMAfromIPU(sceIpuRGB32 *rgb32, int count)
{
    FlushCache(0);
    *D3_MADR = (u_int) IPUDmaAddr(rgb32);
    *D3_QWC = count * sizeof(sceIpuRGB32) / 16;
    *D3_CHCR = 0x100;
}

/*
================
getFlags

The first byte of a movie has the IPU's flags: the FDEC command reads it
================
*/
u_int getFlags(void)
{
    u_int ret;

    *IPU_CMD = 0x40000000;

    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    ret = *IPU_CMD;

    sceIpuSync(0, 0);

    *IPU_CMD = 0x40000008;

    ret >>= 24;
    sceIpuSync(0, 0);

    return ret;
}

/*
================
load_IPU_Image

Sends the last picture to the GS
================
*/
void load_IPU_Image(u_int *tags)
{
    FlushCache(0);
    *D2_TADR = (u_int) IPUDmaAddr(tags);
    *D2_QWC = 0;
    *D2_CHCR = 0x105;
}

/*
================
setGIFad

Writes a GS register and its value
================
*/
static void setGIFad(u_int *p, u_int reg, u_long value)
{
    p[0] = value & 0xFFFFFFFF;
    p[1] = value >> 32;
    p[2] = reg;
    p[3] = 0;
}

/*
================
setTRXPOS
================
*/
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay)
{
    u_long value = ((u_long) dir << 59) | ((u_long) dsay << 48) | ((u_long) dsax << 32);    // our name

    setGIFad(p, SCE_GS_TRXPOS, value);
}

/*
================
setTRXREG
================
*/
static void setTRXREG(u_int *p, u_int rrw, u_int rrh)
{
    u_long value = ((u_long) rrh << 32) | (u_long) rrw;    // our name

    setGIFad(p, SCE_GS_TRXREG, value);
}

/*
================
setTRXDIR
================
*/
static void setTRXDIR(u_int *p, u_int xdir)
{
    setGIFad(p, SCE_GS_TRXDIR, xdir);
}

/*
================
setBITBLTBUF
================
*/
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm)
{
    u_long value = ((u_long) dpsm << 56) | ((u_long) dbw << 48) | ((u_long) dbp << 32);    // our name

    setGIFad(p, SCE_GS_BITBLTBUF, value);
}

/*
================
setDMAscTag
================
*/
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc)
{
    *(u_long *) p = ((u_long) spr << 63) | ((u_long) ((u_int) addr & 0xFFFFFFF0) << 32) | ((u_long) irq << 31)
            | ((u_long) id << 28) | ((u_long) pce << 26) | (u_long) qwc;
}

/*
================
setGIFtag
================
*/
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop)
{
    p[0] = (eop << 15) | nloop;
    p[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    p[2] = regs & 0xFFFFFFFF;
    p[3] = regs >> 32;
}

/*
================
setLoadImageTagsGeneral

The chain that loads a picture of 20 by 15 blocks into the GS, a block of 16 by 16 pixels at a time
================
*/
static void setLoadImageTagsGeneral(u_int *tags, void *image, int skip, int texbp)
{
    u_int *p;
    int i;
    int j;
    // The picture's size in blocks. These two leave no record: the original's order shows them
    int mbx = 20;    // our name
    int mby = 15;    // our name

    p = (u_int *) ((u_int) tags | 0x20000000);

    setDMAscTag(p, 0, 0, 0, 1, 0, 3);
    p += 4;
    setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
    p += 4;
    setBITBLTBUF(p, texbp, 5, 0);
    p += 4;
    setTRXREG(p, 16, 16);
    p += 4;

    for (j = 0; j < mby; j++) {
        for (i = 0; i < mbx; i++, image += skip) {
            int eop = j == mby - 1 && i == mbx - 1 ? 1 : 0;

            setDMAscTag(p, 0, 0, 0, 1, 0, 4);
            p += 4;
            setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
            p += 4;
            setTRXPOS(p, 0, i * 16, j * 16);
            p += 4;
            setTRXDIR(p, 0);
            p += 4;
            setGIFtag(p, 0, 0, 2, 0, 0, eop, 64);
            p += 4;
            setDMAscTag(p, 0, IPUDmaAddr(image), 0, 3, 0, 64);
            p += 4;
        }
    }
    setDMAscTag(p, 0, 0, 0, 7, 0, 0);
    p += 4;    // nobody reads it, but without it the compiler leaves the function by a jump to setDMAscTag
}

/*
================
setLoadImageTags
================
*/
void setLoadImageTags(u_int *tags, void *image, int texbp)
{
    setLoadImageTagsGeneral(tags, image, sizeof(sceIpuRGB32), texbp);
}

/*
================
Fixup_Stray_Riffs

Frees the movies whose data are gone
================
*/
void Fixup_Stray_Riffs(void)
{
    int i;

    for (i = 0; i < 1000; i++) {
        if (movies[i]) {
            if (movies[i]->video.ezData == NULL) {
                NMF_free(movies[i]);
                movies[i] = NULL;
            }
        }
    }
}

/*
================
Rebuild_Tags

Makes all tags again after the memory manager has moved something
================
*/
void Rebuild_Tags(void)
{
    int i;

    for (i = 0; i < 1000; i++) {
        if (movies[i]) {
            if (movies[i]->video.ezData) {
                memset(movies[i]->video.ezTag, 0, sizeof(movies[i]->video.ezTag));
                FlushCache(0);
                setToIPUtags(movies[i]->video.ezTag, (u_char *) movies[i]->video.ezData
                        + movies[i]->video.frame_offsets[0], movies[i]->video.datasize);
                sceIpuSync(0, 0);
                FlushCache(0);

                if (movies[i]->Alpha_video.ezData) {
                    memset(movies[i]->Alpha_video.ezTag, 0, sizeof(movies[i]->Alpha_video.ezTag));
                    FlushCache(0);
                    setToIPUtags(movies[i]->Alpha_video.ezTag,
                            (u_char *) movies[i]->Alpha_video.ezData + movies[i]->Alpha_video.frame_offsets[0],
                            movies[i]->Alpha_video.datasize);
                    sceIpuSync(0, 0);
                    FlushCache(0);
                }
            }
        }
    }
    NMF_clear_moved_status();
    FlushCache(0);
}

/*
================
wait_for_decode
================
*/
int wait_for_decode(void)
{
    return sceIpuSync(1, 0);
}

int break_on_too_big = 0;

/*
================
DecodeMovieToMem

Decodes one picture of a movie: mode 0 the riff's current one, which first is turned round or set back at the end of the
stretch, else frame_nr
================
*/
void DecodeMovieToMem(VIDEO_RIFF *video_riff, MOVIE_DATA *video, char mode, int frame_nr, char alpha)
{
    int i;
    int x;
    int y;
    u_int flag;
    u_int addr;
    u_int addr128;
    u_int diff;
    u_int bp;
    u_int ipubp;
    u_int current_tag;

    current_tag = 0;
    if (NMF_get_moved_status()) {
        Rebuild_Tags();
    }

    if (mode == 0) {
        if (video_riff->curr_play_method == 0) {
            if ((int) video_riff->cur_frame >= video_riff->nr_frames - 1
                    || (int) video_riff->cur_frame > video_riff->finish_frame) {
                switch (video_riff->play_style) {
                case 3:
                    video_riff->cur_frame = video_riff->start_frame;
                    video_riff->curr_play_method = 2;
                    break;
                case 4:
                    video_riff->cur_frame = video_riff->finish_frame - 1;
                    video_riff->curr_play_method = 1;
                    break;
                case 5:
                    video_riff->cur_frame = video_riff->start_frame;
                    video_riff->curr_play_method = 0;
                    break;
                }
            }
        } else if (video_riff->curr_play_method == 1) {
            if ((int) video_riff->cur_frame < 0 || (int) video_riff->cur_frame < video_riff->start_frame) {
                switch (video_riff->play_style) {
                case 3:
                    video_riff->cur_frame = video_riff->finish_frame;
                    video_riff->curr_play_method = 2;
                    break;
                case 4:
                    video_riff->cur_frame = video_riff->start_frame + 1;
                    video_riff->curr_play_method = 0;
                    break;
                case 5:
                    video_riff->cur_frame = video_riff->finish_frame;
                    video_riff->curr_play_method = 1;
                    break;
                }
            }
        }
        video_riff->decoded = 1;
    }

    if (break_on_too_big) {
        if ((int) video_riff->cur_frame > 0) {
            if (video->frame_offsets[(int) video_riff->cur_frame]
                    - video->frame_offsets[(int) video_riff->cur_frame - 1] > 10240U) {
                BREAK();
            }
            if (video->frame_offsets[(int) video_riff->cur_frame]
                    - video->frame_offsets[(int) video_riff->cur_frame - 1] > 10240U) {
                BREAK();
            }
        } else {
            if (video->frame_offsets[(int) video_riff->cur_frame + 1]
                    - video->frame_offsets[(int) video_riff->cur_frame] < 1024U) {
                BREAK();
            }
            if (video->frame_offsets[(int) video_riff->cur_frame + 1]
                    - video->frame_offsets[(int) video_riff->cur_frame] < 1024U) {
                BREAK();
            }
        }
    }

    if (mode == 0) {
        addr = (u_int) video->ezData + video->frame_offsets[(int) video_riff->cur_frame];
    } else {
        addr = (u_int) video->ezData + video->frame_offsets[frame_nr];
    }
    g_video_addr = addr;

    addr128 = (addr + 15) & 0xFFFFFFF0;
    diff = addr128 - addr;
    diff += 127;
    diff &= 0xFFFFFFF0;

    bp = (16 - (addr128 - addr)) * 8;
    addr = addr128 + 128;
    ipubp = (diff << 4) | (bp | 0x10000);

    for (i = 1; i < 44; i += 4) {
        if (video->ezTag[i]) {
            if (video->ezTag[i] <= addr128 + 128) {
                current_tag = i - 1;
            }
        }
    }

    x = video->ezTag[current_tag] & 0x0FFFFFFF;
    y = addr - video->ezTag[current_tag + 1];
    y = y / 16;
    x -= y;

    newtag[0] = x;
    newtag[1] = addr - 128;

    FlushCache(0);

    *IPU_CTRL = 0x40000000;
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    *IPU_CMD = 0;
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    setDMAtoIPU(newtag);
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    *IPU_CTRL = 0;
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    sceIpuStopDMA(&video->env);
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    video->env.d4madr = addr;
    video->env.ipubp = ipubp;
    video->env.d4qwc = 0xFFF0;

    sceIpuRestartDMA(&video->env);
    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    if (alpha == 1) {
        setDMAfromIPU(ALPcscBuf, video->mbx * video->mby);
    } else if (alpha == 0) {
        setDMAfromIPU(RGBcscBuf, video->mbx * video->mby);
    }

    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }

    flag = getFlags();

    *IPU_CTRL = (flag & 0xFFFFFFFB) << 16;

    *IPU_CMD = (((flag >> 2) & 1) << 24) | 0x10010000;

    set_ctrl_sleep_function(wait_for_decode);
    WakeupThread(ControlThreadID);
    set_ctrl_sleep_function(NULL);

    while (sceIpuSync(1, 0)) {
        if (*IPU_CTRL & 0x4000) {
            scePrintf("IPU error @ %s, %d\n", "video.c", 903);
            *IPU_CTRL = 0x40000000;
            sceIpuSync(0, 0);
        }
    }
}

/*
================
IPUhandler

The IPU has finished a picture: stops its input
================
*/
int IPUhandler(int riff_nr)
{
    *IPU_CMD = 0x40000020;
    sceIpuSync(0, 0);

    if (vid_riff_ptr[processing_riff]) {
        if (movies[vid_riff_ptr[processing_riff]->video_index]) {
            if (process_alpha == 0) {
                sceIpuStopDMA(&movies[vid_riff_ptr[processing_riff]->video_index]->video.env);
            } else {
                sceIpuStopDMA(&movies[vid_riff_ptr[processing_riff]->video_index]->Alpha_video.env);
            }
        }
    }
    SYNC();
    EI2();
    return 0;
}

/*
================
VideoSetAlphaBlend
================
*/
void VideoSetAlphaBlend(void)
{
    sceGifPacket a_pkt;

    SYNC_PATH("video.c", 946);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008005L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, 40);
    sceGifPkAddGsData(&a_pkt, SCE_GS_ALPHA_1);

    sceGifPkAddGsData(&a_pkt, 0);
    sceGifPkAddGsData(&a_pkt, SCE_GS_PABE);

    sceGifPkAddGsData(&a_pkt, 1);
    sceGifPkAddGsData(&a_pkt, SCE_GS_FBA_1);

    sceGifPkAddGsData(&a_pkt, 0x7F00008000L);
    sceGifPkAddGsData(&a_pkt, SCE_GS_TEXA);

    sceGifPkAddGsData(&a_pkt, 0x5001D);
    sceGifPkAddGsData(&a_pkt, SCE_GS_TEST_1);

    sceGifPkTerminate(&a_pkt);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&a_pkt), 975, "video.c");
}

/*
================
TexturedVideoSprite

Draws the movie's texture with the effect of its layer, then the coloured sprite over it
================
*/
void TexturedVideoSprite(int riff_nr, int storeMode, int Video_texbp, int x, int y, int x1, int y1, int z, int r, int g,
        int b, int alpha, int u0, int v0, int u1, int v1, VID_DRAW_EFFECTS *draw_fx, char draw_sprite)
{
    if (current_mode == 18 || current_mode == 4) {
        DBGsceDmaSendN2(dmaGIF, (void *) ((int) g_ThisHadBetterWork & 0x0FFFFFFF), 5, 986, "video.c");
    } else {
        SYNC_PATH("video.c", 991);
        SetGsRegister(SCE_GS_TEX0_1, ((long) storeMode << 20) | 0x2000000624017100L);

        g_pVidFuncs[draw_fx->layer_fx_nr](x, y, x1, y1, draw_fx->divisions_x, draw_fx->divisions_y, u0, v0, u1, v1,
                draw_fx->tile_u, draw_fx->tile_v, r | (g << 8) | (b << 16) | (alpha << 24), draw_fx->z + z,
                draw_fx->rotate_z, draw_fx->layer_fx_param_1, draw_fx->layer_fx_param_2, 1);
        SYNC_PATH("video.c", 995);
    }

    if (draw_sprite) {
        g_pVidFuncs[draw_fx->layer_fx_nr](x, y, x1, y1, draw_fx->divisions_x, draw_fx->divisions_y, u0, v0, u1, v1, 1,
                1, draw_fx->fade_sprite.r | (draw_fx->fade_sprite.g << 8) | (draw_fx->fade_sprite.b << 16)
                | (draw_fx->fade_sprite.a << 24), draw_fx->fade_sprite.z + z, draw_fx->rotate_z,
                draw_fx->layer_fx_param_1, draw_fx->layer_fx_param_2, 0);
    }
}

/*
================
Draw_Video
================
*/
void Draw_Video(int riff_nr, int mode, VID_DRAW_EFFECTS *draw_fx, int x, int y, int w, int h, int base_z)
{
    int ratiox = 640 / w;
    int ratioy = 480 / h;

    if (vid_riff_ptr[riff_nr]->curr_play_method != 2) {
        TexturedVideoSprite(riff_nr, 0, movies[vid_riff_ptr[riff_nr]->video_index]->video.texbp,
                x + draw_fx->x1 / ratiox, y + draw_fx->y1 / ratioy, x + draw_fx->x2 / ratiox, y + draw_fx->y2 / ratioy,
                base_z, draw_fx->r, draw_fx->g, draw_fx->b, draw_fx->a, draw_fx->u0, draw_fx->v0, draw_fx->u1,
                draw_fx->v1, draw_fx, 1);
    }
}

/*
================
Play_Video_IPU

Decodes the current picture of a riff and moves on by frame_kick
================
*/
void Play_Video_IPU(VIDEO_RIFF *video, int riff_nr)
{
    float the_kick;

    the_kick = 0.0f;
    if (video->curr_play_method == 2) {
        return;
    }

    switch (video->frame_kick) {
    case 1:
        video->cur_frame = video->start_frame;
        the_kick = 0.0f;
        break;
    case 2:
        the_kick = 0.03125f;
        break;
    case 3:
        the_kick = 0.0625f;
        break;
    case 4:
        the_kick = 0.125f;
        break;
    case 5:
        the_kick = 0.25f;
        break;
    case 6:
        the_kick = 0.5f;
        break;
    case 7:
        the_kick = 1.0f;
        break;
    case 8:
        the_kick = 2.0f;
        break;
    case 9:
        the_kick = 4.0f;
        break;
    }

    process_alpha = 0;
    if (video->finish_frame > video->nr_frames - 1) {
        video->finish_frame = video->nr_frames - 1;
    }
    if (video->nr_frames == 1) {
        video->cur_frame = 0.0f;
    }

    DecodeMovieToMem(video, &movies[video->video_index]->video, 0, 0, 0);
    if (video->alpha_mapped) {
        process_alpha = 1;
        DecodeMovieToMem(video, &movies[video->video_index]->Alpha_video, 0, 0, 1);
    }

    if (video->curr_play_method == 0 && video->nr_frames > 1) {
        video->cur_frame += the_kick;
    } else if (video->curr_play_method == 1 && video->nr_frames > 1) {
        video->cur_frame -= the_kick;
    }

    load_IPU_Image(RGBpath);
    SYNC_PATH("video.c", 1083);
    if (video->alpha_mapped) {
        load_IPU_Image(ALPpath);
        SYNC_PATH("video.c", 1088);
    }
    if (video->alpha_mapped == 1) {
        FX_MoveRG2BA(0x3100, 0x2C00);
    }
}

/*
================
Load_Video_to_mem

Loads a movie (mode 0) or its transparency and its table of offsets. The first number of the .IND file is the number of
offsets
================
*/
int Load_Video_to_mem(VIDEO_RIFF *video_riff, MOVIE_DATA *movie, char mode, char *filename)
{
    char s[128];
    char *ind_data;
    int i;
    int *ptr;
    int filesize;
    int index;

    if (mode == 0) {
        sprintf(s, "%s.IPU", filename);
    } else {
        sprintf(s, "%sA.IPU", filename);
    }
    memset(movie, 0, sizeof(MOVIE_DATA));

    filesize = WadPositionFile(1, s);
    movie->ezData = NMF_alloc(filesize, 2, &movie->ezData);
    if (movie->ezData == NULL) {
        scePrintf("OUT OF MEMORY %s %d\n", "video.c", 1124);
        return -1;
    }
    WadReadFile(1, movie->ezData, filesize);

    movie->width = ((u_short *) movie->ezData)[4];
    movie->height = ((u_short *) movie->ezData)[5];
    movie->mbx = movie->width / 16;
    movie->mby = movie->height / 16;
    movie->origin_x = (640 - movie->width) / 2;
    movie->origin_y = (480 - movie->height) / 2;
    movie->texbw = movie->width / 64;
    movie->datasize = WadPositionFile(1, s);
    movie->tw = 9;
    movie->th = 8;

    if (mode == 0) {
        sprintf(s, "%s.IND", filename);
    } else {
        sprintf(s, "%sA.IND", filename);
    }
    ind_data = WadReadAlloc(1, s);
    if (ind_data == NULL) {
        scePrintf("OUT OF MEMORY %s %d\n", "video.c", 1154);
        NMF_free(movie->ezData);
        return -1;
    }

    index = *(int *) ind_data;
    video_riff->nr_frames = index - 1 > 0 ? index - 1 : 1;
    video_riff->cur_frame = video_riff->nr_frames - 1;
    video_riff->finish_frame = video_riff->nr_frames - 1;
    video_riff->start_frame = 0;

    movie->frame_offsets = NMF_alloc(index * 4, 2, &movie->frame_offsets);
    if (movie->frame_offsets == NULL) {
        scePrintf("OUT OF MEMORY %s %d\n", "video.c", 1172);
        NMF_free(movie->ezData);
        return -1;
    }

    ptr = movie->frame_offsets;
    for (i = 0; i <= index; i++) {
        memcpy(ptr, &ind_data[4 + i * 4], 4);
        ptr++;
    }

    if (mode == 0) {
        movie->texbp = 0x3100;
    } else {
        movie->texbp = 0x2C00;
    }

    setToIPUtags(movie->ezTag, (u_char *) movie->ezData + 16, movie->datasize);
    sceIpuSync(0, 0);
    free(ind_data);

    sprintf(movies[video_riff->video_index]->file_name, "%s", filename);

    video_riff->decoded = 0;
    movie->nr_frames = video_riff->nr_frames;

    return 0;
}

int out_of_mem_riff = -1;
int Video_out_of_memory_Reason = -1;

/*
================
cleanup_riff_data
================
*/
void cleanup_riff_data(void)
{
    if (out_of_mem_riff != -1) {
        switch (Video_out_of_memory_Reason) {
        case 1:
            if (vid_riff_ptr[out_of_mem_riff]) {
                delete_video_riff(out_of_mem_riff, 0);
            }
            break;
        case 2:
            if (vid_riff_ptr[out_of_mem_riff]) {
                delete_video(vid_riff_ptr[out_of_mem_riff]->video_index, 0);
                delete_video_riff(out_of_mem_riff, 0);
            }
            break;
        case 3:
            if (vid_riff_ptr[out_of_mem_riff]) {
                delete_video(vid_riff_ptr[out_of_mem_riff]->video_index, 0);
                delete_video_riff(out_of_mem_riff, 0);
            }
            break;
        }
    }
}

/*
================
out_of_video_memory
================
*/
void out_of_video_memory(void)
{
    cleanup_riff_data();
}

/*
================
video_riff_palette_delete_cancel
================
*/
void video_riff_palette_delete_cancel(void)
{
    video_riff_to_delete = 0;
    *controller1.OFFcancel_btn = 0;
}

/*
================
video_riff_palette_delete_ok
================
*/
void video_riff_palette_delete_ok(void)
{
    int column;
    int row;
    int riff_nr;

    if (video_riff_to_delete) {
        for (column = 0; column < 5; column++) {
            for (row = 0; row < 999; row++) {
                riff_nr = video_data.Video_tracks[column].video_riff[row] & ~0xC000;
                if (riff_nr == video_riff_to_delete) {
                    delete_video_riff_from_track(row, column);
                }
            }
        }

        delete_video_riff(video_riff_to_delete, 0);
        remove_item_from_palette(Video_riff_palette, riff_palette_ind);
        *controller1.OFFaccept_btn = 0;
        init_video_play(-1);
        video_riff_to_delete = 0;
        video_paste_riff = 0;
        update_grid(song_grid);
        update_grid(video_grid);
        reset_undo_buffer();
    }
}

/*
================
video_riff_palette_delete
================
*/
int video_riff_palette_delete(char *name, PALETTE *palette, int palette_index)
{
    video_riff_to_delete = (int) palette->items[palette_index].data;
    riff_palette_ind = palette_index;

    Create_Message2(0, 20, 1, 1, 1, video_riff_palette_delete_ok, video_riff_palette_delete_cancel);
    return 0;
}

/*
================
VS_trim_video

Cuts off what no riff uses of a movie, before and behind, and corrects the riffs that share it. With mode 1 nothing is
done if others need both ends
================
*/
void VS_trim_video(int riff_nr, char mode)
{
    int frame_off_start;
    int frame_off_end;
    int i;
    int nr_frames;
    int nr_frames_inc;
    int trim_start;
    int trim_finish;
    int trim_start_frame;
    int trim_finish_frame;
    int orig_start;
    int old_nr_frames;    // our name

    trim_start = 1;
    trim_finish = 1;
    orig_start = 99999;

    if (vid_riff_ptr[riff_nr]->nr_frames == 1 || (vid_riff_ptr[riff_nr]->start_frame == 0
            && vid_riff_ptr[riff_nr]->finish_frame + 1 == vid_riff_ptr[riff_nr]->nr_frames)) {
        return;
    }
    if (vid_riff_ptr[riff_nr]->finish_frame > vid_riff_ptr[riff_nr]->nr_frames) {
        vid_riff_ptr[riff_nr]->finish_frame = vid_riff_ptr[riff_nr]->nr_frames - 1;
    }

    trim_start_frame = vid_riff_ptr[riff_nr]->start_frame;
    trim_finish_frame = vid_riff_ptr[riff_nr]->finish_frame;
    trim_finish_frame++;
    nr_frames = trim_finish_frame - trim_start_frame;
    nr_frames_inc = nr_frames + 1;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->video_index == vid_riff_ptr[riff_nr]->video_index && i != riff_nr) {
                if (vid_riff_ptr[i]->start_frame <= vid_riff_ptr[riff_nr]->start_frame) {
                    trim_start = 0;
                    trim_start_frame = vid_riff_ptr[i]->start_frame;
                }
                if (vid_riff_ptr[i]->finish_frame >= vid_riff_ptr[riff_nr]->finish_frame) {
                    trim_finish = 0;
                    trim_finish_frame = vid_riff_ptr[i]->finish_frame;
                }
                orig_start = orig_start < vid_riff_ptr[i]->orig_start_frame ? orig_start
                        : vid_riff_ptr[i]->orig_start_frame;
            }
        }
    }

    if (movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets[0] == 16) {
        vid_riff_ptr[riff_nr]->orig_start_frame = vid_riff_ptr[riff_nr]->start_frame;
        for (i = 0; i < 1023; i++) {
            if (vid_riff_ptr[i]) {
                if (vid_riff_ptr[i]->video_index == vid_riff_ptr[riff_nr]->video_index && i != riff_nr) {
                    vid_riff_ptr[i]->orig_start_frame = vid_riff_ptr[riff_nr]->orig_start_frame;
                }
            }
        }
    } else {
        orig_start += vid_riff_ptr[riff_nr]->start_frame;
        for (i = 0; i < 1023; i++) {
            if (vid_riff_ptr[i]) {
                if (vid_riff_ptr[i]->video_index == vid_riff_ptr[riff_nr]->video_index) {
                    // BUG: this should be vid_riff_ptr[i]
                    vid_riff_ptr[riff_nr]->orig_start_frame = orig_start;
                }
            }
        }
    }

    if (trim_start == 0 && trim_finish == 0 && mode == 1) {
        return;
    }

    old_nr_frames = vid_riff_ptr[riff_nr]->nr_frames;
    frame_off_start = movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets[trim_start_frame];
    frame_off_end = movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets[trim_finish_frame + 1
            < old_nr_frames ? trim_finish_frame + 1 : old_nr_frames];

    memmove(movies[vid_riff_ptr[riff_nr]->video_index]->video.ezData,
            movies[vid_riff_ptr[riff_nr]->video_index]->video.ezData + frame_off_start,
            frame_off_end - frame_off_start);
    NMF_resize_mem(movies[vid_riff_ptr[riff_nr]->video_index]->video.ezData, frame_off_end - frame_off_start);

    for (i = 0; i < nr_frames_inc; i++) {
        movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets[i + trim_start_frame] -= frame_off_start;
    }
    memmove(movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets,
            &movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets[trim_start_frame], nr_frames_inc * 4);
    NMF_resize_mem(movies[vid_riff_ptr[riff_nr]->video_index]->video.frame_offsets, nr_frames_inc * 4);
    movies[vid_riff_ptr[riff_nr]->video_index]->video.datasize = frame_off_end - frame_off_start;

    frame_off_start = movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets[trim_start_frame];
    frame_off_end = movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets[trim_finish_frame + 1
            < vid_riff_ptr[riff_nr]->nr_frames ? trim_finish_frame + 1 : vid_riff_ptr[riff_nr]->nr_frames];

    memmove(movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.ezData,
            movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.ezData + frame_off_start,
            frame_off_end - frame_off_start);
    NMF_resize_mem(movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.ezData, frame_off_end - frame_off_start);

    for (i = 0; i < nr_frames_inc; i++) {
        movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets[i + trim_start_frame] -= frame_off_start;
    }
    memmove(movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets,
            &movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets[trim_start_frame],
            nr_frames_inc * 4);
    NMF_resize_mem(movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.frame_offsets, nr_frames_inc * 4);
    movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.datasize = frame_off_end - frame_off_start;

    vid_riff_ptr[riff_nr]->nr_frames = nr_frames;

    vid_riff_ptr[riff_nr]->start_frame -= trim_start_frame;
    vid_riff_ptr[riff_nr]->finish_frame -= trim_start_frame;

    movies[vid_riff_ptr[riff_nr]->video_index]->video.nr_frames = nr_frames;
    movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video.nr_frames = nr_frames;

    for (i = 0; i < 1023; i++) {
        if (vid_riff_ptr[i]) {
            if (vid_riff_ptr[i]->video_index == vid_riff_ptr[riff_nr]->video_index && i != riff_nr) {
                vid_riff_ptr[i]->start_frame -= trim_start_frame;
                vid_riff_ptr[i]->finish_frame -= trim_start_frame;
                vid_riff_ptr[i]->nr_frames = nr_frames;
            }
            vid_riff_ptr[i]->cur_frame = 0.0f;
        }
    }

    Fixup_Stray_Riffs();
    Rebuild_Tags();
}

/*
================
Load_Video_Library_Riff

Loads a riff of the library: type 0 a movie, 1 an effect. With index -1000 there is no message if the memory is full.
Returns the riff's number, or -1
================
*/
int Load_Video_Library_Riff(char *fullpath, char *name, int index)
{
    VID_SAVE_DATA vid_riff_save;
    char *buffer;
    int riff_nr;
    VID_LOAD_SORT vid_loader;
    EFFECT_SAVE_DATA vidfx_save;

    riff_nr = -1;

    buffer = WadReadAlloc(0, fullpath);
    if (buffer == NULL) {
        scePrintf("OUT OF MEMORY %s %d\n", "video.c", 1524);
        Video_out_of_memory_Reason = 1;
        out_of_mem_riff = riff_nr;
        if (index != -1000) {
            Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
        } else {
            cleanup_riff_data();
        }
        return -1;
    }

    memcpy(&vid_loader, buffer, sizeof(vid_loader));

    riff_nr = New_video_Riff(vid_loader.type);
    if (riff_nr == -1) {
        Video_out_of_memory_Reason = 1;
        out_of_mem_riff = riff_nr;
        scePrintf("FAILED TO ALLOCATE RIFF - VIDEO %s %d \n", "video.c", 1548);
        if (index != -1000) {
            Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
        } else {
            cleanup_riff_data();
        }
        return riff_nr;
    }

    if (vid_loader.type == 0) {
        memcpy(&vid_riff_save, buffer, sizeof(vid_riff_save));
        vid_riff_ptr[riff_nr]->video_index = New_Video_data(riff_nr);

        vid_riff_ptr[riff_nr]->track_id = riff_nr;
        vid_riff_ptr[riff_nr]->type = vid_riff_save.type;
        vid_riff_ptr[riff_nr]->colour_index = VR_colours++;
        VR_colours &= 7;
        vid_riff_ptr[riff_nr]->length = vid_riff_save.length;
        strcpy(vid_riff_ptr[riff_nr]->riff_name, vid_riff_save.riff_name);
        strcpy(vid_riff_ptr[riff_nr]->filename, vid_riff_save.filename);

        vid_riff_ptr[riff_nr]->alpha_mapped = vid_riff_save.alpha_mapped;
        vid_riff_ptr[riff_nr]->start_frame = vid_riff_save.start_frame;
        vid_riff_ptr[riff_nr]->finish_frame = vid_riff_save.finish_frame;
        vid_riff_ptr[riff_nr]->frame_kick = vid_riff_save.frame_kick;
        vid_riff_ptr[riff_nr]->play_style = vid_riff_save.play_style;
        vid_riff_ptr[riff_nr]->curr_play_method = vid_riff_save.curr_play_method;
        vid_riff_ptr[riff_nr]->nr_frames = vid_riff_save.nr_frames;
        vid_riff_ptr[riff_nr]->cur_frame = vid_riff_save.cur_frame;
        vid_riff_ptr[riff_nr]->play_kick = vid_riff_save.play_kick;
        vid_riff_ptr[riff_nr]->play_mode = vid_riff_save.play_mode;

        if (vid_riff_ptr[riff_nr]->video_index == -1) {
            Video_out_of_memory_Reason = 1;
            out_of_mem_riff = riff_nr;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }

        if (Load_Video_to_mem(vid_riff_ptr[riff_nr], &movies[vid_riff_ptr[riff_nr]->video_index]->video, 0,
                vid_riff_ptr[riff_nr]->filename) == -1) {
            Video_out_of_memory_Reason = 2;
            out_of_mem_riff = riff_nr;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }
        if (Load_Video_to_mem(vid_riff_ptr[riff_nr], &movies[vid_riff_ptr[riff_nr]->video_index]->Alpha_video, 1,
                vid_riff_ptr[riff_nr]->filename) == -1) {
            out_of_mem_riff = riff_nr;
            Video_out_of_memory_Reason = 3;
            if (index != -1000) {
                Create_Message2(0, 21, 1, 1, 0, out_of_video_memory, NULL);
            } else {
                cleanup_riff_data();
            }
            free(buffer);
            return -1;
        }

        vid_riff_ptr[riff_nr]->alpha_mapped = vid_riff_save.alpha_mapped;
        if (vid_riff_ptr[riff_nr]->nr_frames == 1) {
            vid_riff_ptr[riff_nr]->start_frame = 0;
            vid_riff_ptr[riff_nr]->finish_frame = 0;
        } else {
            vid_riff_ptr[riff_nr]->start_frame = vid_riff_save.start_frame;
            vid_riff_ptr[riff_nr]->finish_frame = vid_riff_save.finish_frame;
        }

        vid_riff_ptr[riff_nr]->frame_kick = vid_riff_save.frame_kick;
        vid_riff_ptr[riff_nr]->play_style = vid_riff_save.play_style;
        vid_riff_ptr[riff_nr]->curr_play_method = vid_riff_save.curr_play_method;
        vid_riff_ptr[riff_nr]->nr_frames = vid_riff_save.nr_frames;
        vid_riff_ptr[riff_nr]->play_kick = vid_riff_save.play_kick;
        vid_riff_ptr[riff_nr]->play_mode = vid_riff_save.play_mode;

        if (name) {
            strcpy(vid_riff_ptr[riff_nr]->name, name);
            add_item_to_palette(video_palette, vid_riff_ptr[riff_nr]->riff_name,
                    (void *) vid_riff_ptr[riff_nr]->video_index);
            VS_trim_video(riff_nr, 1);
        }
    } else if (vid_loader.type == 1) {
        memcpy(&vidfx_save, buffer, sizeof(vidfx_save));

        vid_riff_ptr[riff_nr]->track_id = riff_nr;
        vid_riff_ptr[riff_nr]->type = vidfx_save.type;
        vid_riff_ptr[riff_nr]->colour_index = vidfx_save.colour_index;
        vid_riff_ptr[riff_nr]->length = vidfx_save.length;

        strcpy(vid_riff_ptr[riff_nr]->riff_name, vidfx_save.riff_name);
        strcpy(vid_riff_ptr[riff_nr]->filename, vidfx_save.filename);
        *effects_ptr[vid_riff_ptr[riff_nr]->effects_nr] = vidfx_save.effects;
        strcpy(vid_riff_ptr[riff_nr]->name, name);
        add_item_to_palette(Video_riff_palette, vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);
    }

    if (name) {
        video_paste_riff = riff_nr;
        add_item_to_palette(Video_riff_palette, vid_riff_ptr[riff_nr]->riff_name, (void *) riff_nr);
    }
    free(buffer);
    return riff_nr;
}

/*
================
Load_Video_User_Riff
================
*/
void Load_Video_User_Riff(char *fullpath, char *name, int index)
{
    video_paste_riff = (int) Video_riff_palette->items[index].data;
}

/*
================
disable_video_system
================
*/
void disable_video_system(void)
{
    DisableDmac(3);
    RemoveDmacHandler(3, IPUhandlerID);
}

/*
================
enable_video_system
================
*/
void enable_video_system(void)
{
    IPUhandlerID = AddDmacHandler(3, IPUhandler, 0);
    EnableDmac(3);
}

/*
================
init_video_system
================
*/
void init_video_system(void)
{
    IPUhandlerID = AddDmacHandler(3, IPUhandler, 0);
    sceIpuInit();
    EnableDmac(3);

    scePrintf("INITIALISE VIDEO WAD\n");

    WadInit(1, "MG3DATA\\VIDEO.DAT", "MG3DATA\\VIDEO.IND");

    setLoadImageTags(RGBpath, RGBcscBuf, 0x3100);
    setLoadImageTags(ALPpath, ALPcscBuf, 0x2C00);
    vfx_init_proc_ptr();
}

/*
================
display_fullScreen_info

Position, time and the riffs of the five tracks over the full-screen video
================
*/
void display_fullScreen_info(int track_pos)
{
    char name[32];
    char s[32];
    int riff_nr;

    sprintf(s, "%s : %d", language[SONG_POSITION].string, track_pos + 1);
    BF_FntPrint(s, 40, 10, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 12, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    sprintf(s, "%s : %02d:%02d:%02d", language[PLAY_TIME].string, playtime_mm, playtime_ss, playtime_hh);
    BF_FntPrint(s, 40, 30, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 32, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    memset(name, 0, sizeof(name));
    riff_nr = video_data.Video_tracks[0].video_riff[track_pos] & ~0xC000;
    if (riff_nr > 0) {
        strcpy(name, vid_riff_ptr[riff_nr]->riff_name);
    }
    sprintf(s, "%s %02d : %s", language[THE_WORD_TRACK].string, 1, name);
    BF_FntPrint(s, 40, 50, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 52, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    memset(name, 0, sizeof(name));
    riff_nr = video_data.Video_tracks[1].video_riff[track_pos] & ~0xC000;
    if (riff_nr > 0) {
        strcpy(name, vid_riff_ptr[riff_nr]->riff_name);
    }
    sprintf(s, "%s %02d : %s", language[THE_WORD_TRACK].string, 2, name);
    BF_FntPrint(s, 40, 70, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 72, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    memset(name, 0, sizeof(name));
    riff_nr = video_data.Video_tracks[2].video_riff[track_pos] & ~0xC000;
    if (riff_nr > 0) {
        strcpy(name, vid_riff_ptr[riff_nr]->riff_name);
    }
    sprintf(s, "%s %02d : %s", language[THE_WORD_TRACK].string, 3, name);
    BF_FntPrint(s, 40, 90, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 92, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    memset(name, 0, sizeof(name));
    riff_nr = video_data.Video_tracks[3].video_riff[track_pos] & ~0xC000;
    if (riff_nr > 0) {
        strcpy(name, vid_riff_ptr[riff_nr]->riff_name);
    }
    sprintf(s, "%s %02d : %s", language[THE_WORD_TRACK].string, 4, name);
    BF_FntPrint(s, 40, 110, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 112, 0xFFFE, 0x80000000, FONT_SIZE_NORM);

    memset(name, 0, sizeof(name));
    riff_nr = video_data.Video_tracks[4].video_riff[track_pos] & ~0xC000;
    if (riff_nr > 0) {
        strcpy(name, vid_riff_ptr[riff_nr]->riff_name);
    }
    sprintf(s, "%s : %s", language[THE_WORD_FX_TRACK].string, name);
    BF_FntPrint(s, 40, 130, 0xFFFF, 0x80FFFFFF, FONT_SIZE_NORM);
    BF_FntPrint(s, 42, 132, 0xFFFE, 0x80000000, FONT_SIZE_NORM);
}

int last_play_pos = 0;

/*
================
VS_Play_Routine

Draws the video for a position in the song: the four tracks in the order of the effect riff, then the global effect
================
*/
int VS_Play_Routine(int track_pos, int x, int y, int w, int h, int base_z, int edit_column, char draw_second, int x_2,
        int y_2, int w_2, int h_2, int base_z_2)
{
    VID_DRAW_EFFECTS draw_effects[4];
    int i;
    int riff_nr;
    int track;
    int trackorder[4];
    int vfx_riff_nr;
    int fx_pos;

    fx_pos = video_data.Video_tracks[4].mute ? -1 : track_pos;

    vfx_riff_nr = video_data.Video_tracks[4].video_riff[track_pos] & 0x3FFF;
    if (vfx_riff_nr && last_play_pos != track_pos && vid_riff_ptr[vfx_riff_nr]->length == 1) {
        FX_reset_video_fx();
    }
    if (last_play_pos != track_pos && (video_data.Video_tracks[4].video_riff[track_pos] & 0xC000) == 0x8000) {
        FX_reset_video_fx();
    }

    for (i = 0; i < 4; i++) {
        FX_process_video_fx(i, fx_pos, &draw_effects[i]);
        trackorder[i] = i;
    }

    SetScissor(x, y, x + w, y + h);

    if (vfx_riff_nr > 0) {
        for (i = 0; i < 4; i++) {
            trackorder[i] = effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->precidence[i];
        }
        if (effects_ptr[vid_riff_ptr[vfx_riff_nr]->effects_nr]->global_fx.screen_ratio) {
            int h2;

            h2 = w * 0.5625f;
            h2 = (h - h2) / 2;

            SetScissor(x, y + h2, x + w, y + h - h2);
        }
    }

    for (i = 0; i < 4; i++) {
        track = trackorder[i];

        if (video_data.Video_tracks[track].mute == 0) {
            if (edit_column >= 0 && track == edit_column) {
                riff_nr = edit_riff;
            } else {
                riff_nr = video_data.Video_tracks[track].video_riff[track_pos] & 0x3FFF;
            }

            if (riff_nr) {
                if (vid_riff_ptr[riff_nr]->nr_frames || vid_riff_ptr[riff_nr]->type == 2) {
                    switch (vid_riff_ptr[riff_nr]->type) {
                    case 0:
                        if (last_play_pos != track_pos && (video_data.Video_tracks[track].video_riff[track_pos]
                                & 0xC000) == 0x8000) {
                            if (vid_riff_ptr[riff_nr]->play_mode == 1) {
                                vid_riff_ptr[riff_nr]->cur_frame = vid_riff_ptr[riff_nr]->finish_frame;
                                vid_riff_ptr[riff_nr]->curr_play_method = 1;
                            } else if (vid_riff_ptr[riff_nr]->play_mode == 2) {
                                vid_riff_ptr[riff_nr]->cur_frame = vid_riff_ptr[riff_nr]->start_frame;
                                vid_riff_ptr[riff_nr]->curr_play_method = 0;
                            }
                        }
                        Play_Video_IPU(vid_riff_ptr[riff_nr], riff_nr);
                        Draw_Video(riff_nr, 1, &draw_effects[track], x, y, w, h, base_z);
                        break;
                    case 2:
                        Process_Video_Text(riff_nr, x, y, w, h, base_z, &draw_effects[track], 45);
                        break;
                    }
                }
            }
        }
    }

    if (video_data.Video_tracks[4].mute == 0) {
        FX_process_global_fx(track_pos, x, y, w, h);
    }

    if (options.video_fullscreen_info && current_mode == 9) {
        g_pFSInfo = display_fullScreen_info;
        g_nTrackPos = track_pos;
    }

    SetScissor(0, 0, 640, 512);
    last_play_pos = track_pos;

    return 1;
}

int preview_video_riff = -1;
int library_mode = -1;

/*
================
VS_Preview_Stop
================
*/
void VS_Preview_Stop(void)
{
    if (library_mode == 0) {
        if (vid_riff_ptr[preview_video_riff]->type == 0) {
            delete_video(vid_riff_ptr[preview_video_riff]->video_index, 0);
        }
        delete_video_riff(preview_video_riff, 0);
    }
    preview_video_riff = -1;
    library_mode = -1;
}

/*
================
VS_Preview_Play
================
*/
void VS_Preview_Play(void)
{
    VID_DRAW_EFFECTS draw_effects;

    FX_process_video_fx(0, -1, &draw_effects);

    if (vid_riff_ptr[preview_video_riff]) {
        if (vid_riff_ptr[preview_video_riff]->type == 0) {
            processing_riff = preview_video_riff;
            Play_Video_IPU(vid_riff_ptr[preview_video_riff], preview_video_riff);
            if (vid_riff_ptr[preview_video_riff]->curr_play_method != 2) {
                TexturedVideoSprite(preview_video_riff, 0,
                        movies[vid_riff_ptr[preview_video_riff]->video_index]->video.texbp, 203, 402, 307, 470, 2900,
                        128, 128, 128, 128, 0, 0, 320, 240, &draw_effects, 0);
            }
        } else if (vid_riff_ptr[preview_video_riff]->type == 2) {
            Process_Video_Text(preview_video_riff, 203, 402, 104, 68, 2900, &draw_effects, 0);
        }
    }
}

/*
================
VS_Preview_Riff

Starts the preview of a riff: lib_mode 0 loads it from the library, else index is a riff that is there
================
*/
void VS_Preview_Riff(char *filename, int lib_mode, int index)
{
    preview_video_riff = -1;

    if (lib_mode == 0) {
        preview_video_riff = Load_Video_Library_Riff(filename, NULL, 0);
    } else {
        if (vid_riff_ptr[index]->type == 1) {
            return;
        }
        preview_video_riff = index;
    }
    library_mode = lib_mode;
    init_video_play(-1);
}
