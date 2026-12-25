// texture.c -- pictures in Sony's TIM2 format: loading them, their places in the GS memory, and selecting one to draw
// with The places are a list in the order of the addresses. An address counts blocks of 256 bytes; the part for
// textures begins at 0x1E00. GsTex0 and the two registers for smaller copies are plain numbers in the file's header.
// The code uses their bit fields through Sony's types for the registers.

#include "common.h"

static const int TIM2_Modes[] = { 2, 1, 0, 20, 19 };
VRAM_ALLOCATION *vram_allocation;

/*
================
allocate_vram

Finds the first gap that is large enough. type 1 is a picture that is only needed in the GS memory, 2 one that stays in
the main memory too. Returns the address, or -1
================
*/
int allocate_vram(VRAM_ALLOCATION *new_alloc, int type, int size)
{
    int address = 0x1E00;
    VRAM_ALLOCATION *vram_alloc;
    char found;

    found = 0;

    if (type != 1 && type != 2) {
        scePrintf("ALLOCATE VRAM CALLED WITH TYPE NOT ACCEPTED\n");
        return -1;
    }

    if (new_alloc->vram_addr) {
        scePrintf("ALLOCATE VRAM ALREADY ALLOCATED\n");
        return -1;
    }

    vram_alloc = vram_allocation;

    if (!vram_alloc) {
        vram_allocation = new_alloc;
    } else if (size <= vram_alloc->vram_addr - address) {
        vram_allocation->last_alloc = new_alloc;
        new_alloc->next_alloc = vram_allocation;

        vram_allocation = new_alloc;
    } else {
        while (vram_alloc->next_alloc) {
            if (size <= vram_alloc->next_alloc->vram_addr - (vram_alloc->vram_addr + vram_alloc->size)) {
                address = vram_alloc->vram_addr + size;

                new_alloc->last_alloc = vram_alloc;
                new_alloc->next_alloc = vram_alloc->next_alloc;

                vram_alloc->next_alloc->last_alloc = new_alloc;
                vram_alloc->next_alloc = new_alloc;

                found = 1;
                break;
            }

            vram_alloc = vram_alloc->next_alloc;
        }
        if (found == 0) {
            vram_alloc->next_alloc = new_alloc;
            new_alloc->last_alloc = vram_alloc;
            address = MAX(0x1E00, vram_alloc->vram_addr + vram_alloc->size);
        }
    }
    new_alloc->vram_addr = address;

    if (address + size >= 13825) {
        address = -1;
    }
    return address;
}

/*
================
free_vram_allocation
================
*/
int free_vram_allocation(VRAM_ALLOCATION *free_alloc)
{
    if (!free_alloc) {
        scePrintf("ALLOCATION POINTER IS BIG FAT NULL (HOW DID YOU DO THAT YOU TIT!)\n");
        return -1;
    }

    CloseTIM2(&free_alloc->TIM2);

    Release_image(free_alloc);

    return 1;
}

/*
================
Release_image

Takes a picture out of the list
================
*/
int Release_image(VRAM_ALLOCATION *free_alloc)
{
    if (free_alloc->vram_addr == 0) {
        scePrintf("ALLOCATION ALREADY FREED\n");
        return 0;
    }

    if (!free_alloc->next_alloc && !free_alloc->last_alloc) {
        vram_allocation = NULL;
    }
    if (free_alloc->next_alloc) {
        free_alloc->next_alloc->last_alloc = free_alloc->last_alloc;
    }
    if (free_alloc->last_alloc) {
        free_alloc->last_alloc->next_alloc = free_alloc->next_alloc;
    }
    memset(free_alloc, 0, sizeof(*free_alloc));

    return 1;
}

/*
================
free_main_ram
================
*/
int free_main_ram(VRAM_ALLOCATION *free_alloc)
{
    CloseTIM2(&free_alloc->TIM2);
    memset(free_alloc, 0, sizeof(*free_alloc));

    return 1;
}

/*
================
load_image

Loads a picture and copies it to the GS. nPrep makes the alpha from the colours: for pictures, black becomes
transparent. For a font, the brightness becomes the alpha of white. Type 3 has the address 0 and isn't copied
================
*/
int load_image(VRAM_ALLOCATION *new_alloc, char *tim2FileName, int type, eTransPrep nPrep)
{
    int i;
    int address;

    LoadTIM2(tim2FileName, &new_alloc->TIM2);

    new_alloc->last_alloc = NULL;
    new_alloc->allocation_type = type;
    new_alloc->size = (new_alloc->TIM2.PictureHeader->ImageSize >> 8) + (new_alloc->TIM2.PictureHeader->ClutSize >> 8);
    new_alloc->next_alloc = NULL;
    new_alloc->vram_addr = 0;

    if (nPrep) {
        switch (new_alloc->TIM2.PictureHeader->ImageType) {
        case 3:
            {
                unsigned int *p;
                int nrpix;

                nrpix = new_alloc->TIM2.PictureHeader->ImageSize >> 2;

                p = (unsigned int *) *new_alloc->TIM2.PictureData;
                for (i = nrpix; i; i--) {
                    if (!(*p & 0xFFFFFF)) {
                        *p &= 0xFFFFFF;
                    } else {
                        *p |= 0x80000000;
                    }
                    p++;
                }
            }
            break;
        case 1:
            {
                short *p;
                int nrpix;

                nrpix = new_alloc->TIM2.PictureHeader->ImageSize >> 1;

                p = (short *) *new_alloc->TIM2.PictureData;
                for (i = nrpix; i; i--) {
                    if ((short) (*p & 0x7FFF) == 0) {
                        *p &= 0x7FFF;
                    } else {
                        *p |= ~0x7FFF;
                    }
                    p++;
                }
            }
            break;
        case 4:
        case 5:
            {
                u_int *p;
                int nrpix;

                nrpix = new_alloc->TIM2.PictureHeader->ImageType == 4 ? 16 : 256;

                p = (u_int *) *new_alloc->TIM2.ClutData;

                if (nPrep == NORM_PREP) {
                    for (i = nrpix; i; i--, p++) {
                        u_char c = (*p >> 24) | (*p >> 16) | (*p >> 8);

                        *p = (*p & 0xFFFFFF) | ((c & 0x7F) << 24);
                    }
                } else if (nPrep == FONT_PREP) {
                    for (i = nrpix; i; i--, p++) {
                        u_char a = *p;

                        *p = (a << 24) | 0xFFFFFF;
                    }
                }
            }
            break;
        }
    }
    if (type == 3) {
        address = 0;
        SetupRegisters(&new_alloc->TIM2, &address, 0, 0, 1);
        return 1;
    } else {
        address = allocate_vram(new_alloc, type, (new_alloc->TIM2.PictureHeader->ImageSize >> 8)
                + (new_alloc->TIM2.PictureHeader->ClutSize >> 8));

        if (address == -1) {
            scePrintf("FAILED TO ALLOCATE VRAM\n");
            return -1;
        }
        if (type == 1) {
            SendTIM2toVRAM(&new_alloc->TIM2, (u_int *) &address, 0, 0, 0, 1);

            free(*new_alloc->TIM2.PictureData);
            free(*new_alloc->TIM2.ClutData);
            free(new_alloc->TIM2.PictureData);
            new_alloc->TIM2.PictureData = NULL;
            free(new_alloc->TIM2.ClutData);
            new_alloc->TIM2.ClutData = NULL;
        }

        if (type == 2) {
            SendTIM2toVRAM(&new_alloc->TIM2, (u_int *) &address, 0, 0, 0, 1);
        }
    }

    return 1;
}

/*
================
DMAselectTIM2

Makes a picture the current texture, and loads its colour table if asked to
================
*/
void DMAselectTIM2(TIM2_FILE *tim2File, int _bUseSPR, int number, int loadClut, int clutOffset)
{
    sceGifTag giftag = { 1, 1, 0, 1, 0, 0, 0, 1, 14 };
    sceGifPacket gif_pkt;
    TexEnv *pTexEnv;
    sceDmaChan *dmaChan;
    u_int nLoop;
    u_int numRegs;

    nLoop = 4;
    numRegs = 1;

    SYNC_PATH("texture.c", 325);
    pTexEnv = (TexEnv *) g_pGifPacket;

    pTexEnv->size = sceGsSetDefTexEnv(&pTexEnv->gs_tex, 0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TH, 0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM, 1, 0);

    pTexEnv->gs_tex.tex01.TCC = 1;
    pTexEnv->gs_tex.tex01.CSM = 0;

    dmaChan = sceDmaGetChan(2);

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM == 1) {
        pTexEnv->gs_tex.tex01.CSM = 1;
        sceGifPkInit(&gif_pkt, &g_pGifPacket[256]);
        sceGifPkReset(&gif_pkt);
        sceGifPkAddGsData(&gif_pkt, *(unsigned long *) &giftag);
        sceGifPkAddGsData(&gif_pkt, 14);
        sceGifPkAddGsData(&gif_pkt, 1);
        sceGifPkAddGsData(&gif_pkt, 28);
        sceGifPkTerminate(&gif_pkt);

        DBGsceDmaSendN2(dmaChan, (void *) ((int) g_pGifPacket & 0xFFFFFFF), sceGifPkSize(&gif_pkt), 358, "texture.c");
    }

    pTexEnv->GIFtag.ul64[1] = 14;
    pTexEnv->GIFtag.ul64[0] = (unsigned int) (nLoop | 0x8000) | ((long) numRegs << 60);
    dmaChan->chcr.TTE = 0;

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 20) {
        pTexEnv->gs_tex.tex01.PSM = 19;
    }
    if (loadClut) {
        pTexEnv->gs_tex.tex01.CSA = 0;
        pTexEnv->gs_tex.tex01.CLD = 1;

        sceDmaSync(dmaChan, 0, 0);
        DBGsceDmaSendN2(dmaChan, (void *) ((int) pTexEnv & 0xFFFFFFF), 5, 374, "texture.c");

        pTexEnv->gs_tex.tex01.PSM = ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM;
    }

    if (clutOffset) {
        pTexEnv->gs_tex.tex01.CSA = clutOffset;
        pTexEnv->gs_tex.tex01.CLD = 0;

        sceDmaSync(dmaChan, 0, 0);
        DBGsceDmaSendN2(dmaChan, (void *) ((int) pTexEnv & 0xFFFFFFF), 5, 386, "texture.c");
    }

    pTexEnv->gs_tex.tex01.PSM = ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM;

    sceDmaSync(dmaChan, 0, 0);
    DBGsceDmaSendN2(dmaChan, (void *) ((int) pTexEnv & 0xFFFFFFF), 5, 392, "texture.c");
}

/*
================
SetupRegisters

Fills in the picture's GsTex0 for an address. The colour table goes behind the picture unless it has an address. Returns
the number of pages
================
*/
int SetupRegisters(TIM2_FILE *tim2File, int *texAddr, int clutAddr, int number, int Auto)
{
    int offset[7];
    int tbw[7];
    int totalPages;
    int pageOffset = 0;

    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0 = *texAddr;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = tim2File->PictureHeader[number].ImageWidth >> 6;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM = TIM2_Modes[tim2File->PictureHeader[number].ImageType
            - 1];

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 19
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 20
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 27
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 36
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == 44) {
        if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW < 2) {
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = 2;
        }
    } else if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW <= 0) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = 1;
    }
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TW = GetLog(tim2File->PictureHeader[number].ImageWidth);
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TH = GetLog(tim2File->PictureHeader[number].ImageHeight);
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TFX = 0;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM = TIM2_Modes[(tim2File->PictureHeader[number].ClutType
            & 0x1F) - 1];

    if (!IsPowerOfTwo(tim2File->PictureHeader[number].ImageWidth)) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TW++;
    }
    if (!IsPowerOfTwo(tim2File->PictureHeader[number].ImageHeight)) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TH++;
    }
    if (!((tim2File->PictureHeader[number].ClutType >> 7) & 0xFF)) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM = 0;
    } else {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM = 1;
    }
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSA = 0;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CLD = 1;

    offset[0] = *texAddr;
    tbw[0] = (tim2File->PictureHeader[number].ImageWidth >> 6) & 0xFFFF;

    switch (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM) {
    case 2:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 2)
                >> 13;
        break;
    case 1:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 4)
                >> 13;
        break;
    case 0:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 4)
                >> 13;
        break;
    case 20:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight) >> 14;
        break;
    case 19:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight) >> 13;
        break;
    }

    if (pageOffset == 0) {
        pageOffset = 1;
    }
    totalPages = pageOffset;

    if (tim2File->PictureHeader[number].MipMapTextures >= 2) {
        ASSERT(0);
    }

    if (clutAddr) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP = clutAddr;
    } else {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP = totalPages * 32 + *texAddr;
        totalPages++;
    }
    return totalPages;
}

/*
================
SendTIM2toVRAM

Copies the picture, its colour table and its smaller copies to the GS. Returns the number of pages
================
*/
int SendTIM2toVRAM(TIM2_FILE *tim2File, u_int *texAddr, u_int clutAddr, int number, int useInternal, int Auto)
{
    int i;
    int byteoffset;
    sceGsLoadImage pTex;
    int height;
    int width;
    int pageUsed;

    pageUsed = 0;

    if (useInternal == 0) {
        pageUsed = SetupRegisters(tim2File, (int *) texAddr, clutAddr, number, Auto);
    }

    if (tim2File->PictureHeader[number].ClutType) {
        if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM == 0) {
            if (tim2File->PictureHeader[number].ClutColors == 16) {
                width = 8;
                height = 2;
            } else {
                width = 16;
                height = 16;
            }

            sceGsSetDefLoadImage(&pTex, (int) ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP, 1,
                    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM, 0, 0, (short) width, (short) height);
        } else {
            sceGsSetDefLoadImage(&pTex, (int) ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP, 1,
                    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM, 0, 0,
                    (short) tim2File->PictureHeader[number].ClutColors, 1);
        }

        FlushCache(0);
        sceGsExecLoadImage(&pTex, (u_long128 *) tim2File->ClutData[number]);
        SYNC_PATH("texture.c", 591);
    }
    sceGsSetDefLoadImage(&pTex, (int) ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM, 0, 0,
            (short) tim2File->PictureHeader[number].ImageWidth, (short) tim2File->PictureHeader[number].ImageHeight);

    FlushCache(0);
    sceGsExecLoadImage(&pTex, (u_long128 *) *tim2File->PictureData);
    SYNC_PATH("texture.c", 608);
    if (tim2File->PictureHeader[number].MipMapTextures >= 2) {
        byteoffset = tim2File->MipMapHeader[number]->MMImageSize[0];
        height = (tim2File->PictureHeader[number].ImageHeight >> 1) & 0xFFFF;
        width = (tim2File->PictureHeader[number].ImageWidth >> 1) & 0xFFFF;

        for (i = 1; tim2File->PictureHeader[number].MipMapTextures > i; i++) {
            int offset;
            int tbw;

            offset = 0;
            tbw = 0;

            switch (i) {
            case 1:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP1;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW1;
                break;
            case 2:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP2;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW2;
                break;
            case 3:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP3;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW3;
                break;
            case 4:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP4;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW4;
                break;
            case 5:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP5;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW5;
                break;
            case 6:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP6;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW6;
                break;
            }

            sceGsSetDefLoadImage(&pTex, (short) offset, (short) tbw,
                    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM, 0, 0, (short) width, (short) height);

            FlushCache(0);
            sceGsExecLoadImage(&pTex, (u_long128 *) &tim2File->PictureData[number][byteoffset]);
            height >>= 1;
            width >>= 1;

            SYNC_PATH("texture.c", 659);
            byteoffset += tim2File->MipMapHeader[number]->MMImageSize[i];
        }
    }

    return pageUsed;
}

/*
================
LoadTIM2

Loads a file into allocated memory. Returns the number of pictures
================
*/
int LoadTIM2(char *tim2FileName, TIM2_FILE *tim2File)
{
    int i;
    int headersize = 0;

    tim2File->PictureData = NULL;
    tim2File->ClutData = NULL;
    tim2File->PictureHeader = NULL;
    tim2File->MipMapHeader = NULL;
    tim2File->ExtendedHeader = NULL;

    if (!WadPositionFile(0, tim2FileName)) {
        while (1) {
        }
    }
    WadReadFile(0, (char *) tim2File, 16);

    tim2File->Pictures = tim2File->FileHeader.Pictures;

    if (tim2File->FileHeader.FormatId == 1) {
        // nothing under this test in the release
    }

    tim2File->PictureHeader = memalign(64, tim2File->Pictures * sizeof(TIM2_PICTUREHEADER));
    tim2File->PictureData = memalign(64, tim2File->Pictures * 4);

    tim2File->ClutData = memalign(64, tim2File->Pictures * 4);

    tim2File->MipMapHeader = memalign(64, tim2File->Pictures * 48);
    tim2File->ExtendedHeader = memalign(64, tim2File->Pictures * sizeof(TIM2_EXHEADER));

    for (i = 0; i < tim2File->Pictures; i++) {
        WadReadFile(0, (char *) &tim2File->PictureHeader[i], sizeof(TIM2_PICTUREHEADER));

        if (tim2File->PictureHeader[i].ClutSize < 256) {
            tim2File->PictureHeader[i].ClutSize = 256;
        }
        if (tim2File->PictureHeader[i].MipMapTextures >= 2) {
            if (tim2File->PictureHeader[i].MipMapTextures >= 5) {
                headersize = 48;
            } else {
                headersize = 32;
            }
            tim2File->MipMapHeader[i] = memalign(64, headersize);
            WadReadFile(0, (char *) tim2File->MipMapHeader[i], headersize);
        } else {
            tim2File->MipMapHeader[i] = NULL;
        }
        if (headersize + 48 != tim2File->PictureHeader[i].HeaderSize) {
            char test[256];

            scePrintf("User space detected! Read %d bytes\n", 0);
            WadReadFile(0, test, tim2File->PictureHeader[i].HeaderSize - (headersize + 48));
            scePrintf("Userspace data -> %s\n", test);
        }

        tim2File->PictureData[i] = memalign(64, tim2File->PictureHeader[i].ImageSize);
        WadReadFile(0, tim2File->PictureData[i], tim2File->PictureHeader[i].ImageSize);
        tim2File->ClutData[i] = memalign(64, tim2File->PictureHeader[i].ClutSize);
        WadReadFile(0, tim2File->ClutData[i], tim2File->PictureHeader[i].ClutSize);
    }
    return tim2File->Pictures;
}

/*
================
CloseTIM2
================
*/
void CloseTIM2(TIM2_FILE *tim2File)
{
    int i;

    for (i = 0; i < tim2File->Pictures; i++) {
        if (tim2File->ClutData) {
            free(tim2File->ClutData[i]);
        }
        if (tim2File->PictureData) {
            free(tim2File->PictureData[i]);
        }
        if (tim2File->MipMapHeader) {
            if (tim2File->MipMapHeader[i]) {
                // BUG: frees the place of the pointer, not what was allocated for it
                free(&tim2File->MipMapHeader[i]);
            }
        }
    }
    free(tim2File->ExtendedHeader);
    free(tim2File->MipMapHeader);
    free(tim2File->ClutData);
    free(tim2File->PictureData);
    free(tim2File->PictureHeader);
}

/*
================
GetLog

The logarithm to the base 2. What isn't a power of 2 gives 8
================
*/
int GetLog(int number)
{
    switch (number) {
    case 1024:
        return 10;
        break;
    case 512:
        return 9;
        break;
    case 256:
        return 8;
        break;
    case 128:
        return 7;
        break;
    case 64:
        return 6;
        break;
    case 32:
        return 5;
        break;
    case 16:
        return 4;
        break;
    case 8:
        return 3;
        break;
    default:
        return 8;
    }
}

/*
================
DebugPrint
================
*/
void DebugPrint(TIM2_FILE *tim2File)
{
    scePrintf("----- TIM2 FILEHEADER ----\n");
    scePrintf("File ID:%s\n", tim2File);
    scePrintf("FormatVersion:%d\n", tim2File->FileHeader.FormatVersion);
    scePrintf("FormatID:%d\n", tim2File->FileHeader.FormatId);
    scePrintf("Pictures:%d\n", tim2File->FileHeader.Pictures);
    scePrintf("File pad:%s\n", &tim2File->FileHeader.pad);
}

/*
================
DebugPrintMip
================
*/
void DebugPrintMip(TIM2_FILE *tim2File, int number)
{
    int i;

    scePrintf("----- MIPMAP HEADER ----\n");

    if (!tim2File->MipMapHeader[number]) {
        scePrintf("No MipMap info\n");
    } else {
        for (i = 0; i < 7; i++) {
            scePrintf("Size of MipMap no: %d is %d\n", i, tim2File->MipMapHeader[number]->MMImageSize[i]);
        }
        scePrintf("MIPTBP1 registers:0x%x\n", (int) tim2File->MipMapHeader[number]->GsMiptbp1);
        scePrintf("MIPTBP2 registers:0x%x\n", (int) tim2File->MipMapHeader[number]->GsMiptbp2);
    }
}

/*
================
DebugPrintPic
================
*/
void DebugPrintPic(TIM2_FILE *tim2File, int number)
{
    scePrintf("----- PICTURE HEADER ----\n");
    scePrintf("Size:%d\n", tim2File->PictureHeader[number].TotalSize);
    scePrintf("ClutSize:%d\n", tim2File->PictureHeader[number].ClutSize);
    scePrintf("ImageSize:%d\n", tim2File->PictureHeader[number].ImageSize);
    scePrintf("HeaderSize:%d\n", tim2File->PictureHeader[number].HeaderSize);
    scePrintf("ClutColours:%d\n", tim2File->PictureHeader[number].ClutColors);
    scePrintf("PictFormat:%d\n", tim2File->PictureHeader[number].PictFormat);
    scePrintf("MMTextures:%d\n", tim2File->PictureHeader[number].MipMapTextures);
    scePrintf("Cluttype:%d\n", tim2File->PictureHeader[number].ClutType);
    scePrintf("ImageType:%d\n", tim2File->PictureHeader[number].ImageType);
    scePrintf("ImageWidth:%d\n", tim2File->PictureHeader[number].ImageWidth);
    scePrintf("ImageHeight:%d\n", tim2File->PictureHeader[number].ImageHeight);
    scePrintf("GsTex0:0x%x\n", (int) tim2File->PictureHeader[number].GsTex0);
    scePrintf("GsTex1:0x%x\n", (int) tim2File->PictureHeader[number].GsTex1);
    scePrintf("GsTexaFbaPabe:%d\n", tim2File->PictureHeader[number].GsTexaFbaPabe);
    scePrintf("GsTexClut%d\n", tim2File->PictureHeader[number].GsTexClut);
}
