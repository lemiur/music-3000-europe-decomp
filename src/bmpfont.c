// bmpfont.c -- text and icons: letters in three sizes, and the pictures of all buttons, as textured sprites Text is
// printed anew in each frame. Icons stay until they are removed: the number that BF_IconPrint returns stands for them
// (g_nIconMap: table, sprite, icon), as their sprites move when others are removed. Colours are red | green << 8 | blue
// << 16 | alpha << 24.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define SCE_GS_ALPHA_1      0x42

enum {
    ICONMAP_TABLE,
    ICONMAP_SPRITE,
    ICONMAP_ICON,
    ICONMAP_SIZE
};

static int _BF_FntPrint(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale, int bDoDraw,
        int nKerning);
static int _BF_FntPrintWordWrap(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale,
        int bDoDraw, int wrapWidth, int bCentre);
static inline void SetCharToSpriteXYZUV(FONTHEADER *pHead, int nX, int nY, int nZ, int nScale, unsigned char nChar,
        PACKET_SPRITE_TEX *pSpr, int bNtscFix);
static inline void SetCharToSpriteRGBA(unsigned int nColour, PACKET_SPRITE_TEX *pSpr);
static inline void EditSprite(FONTHEADER *pHead, unsigned char nChar, PACKET_SPRITE_TEX *pSpr);

static const eIconTypes g_MisSized[][2] = {
    { ICON_VOX, 13 },
    { ICON_VAUTOG, 13 },
    { ICON_UNDOREDO, 13 },
    { ICON_PALETTE, 13 },
    { ICON_OPTIMISE, 13 },
    { ICON_LAYERS, 17 },
    { ICON_RIFFSCALEARROW_UP, 14 },
    { ICON_RIFFSCALEARROW_DOWN, 14 },
    { ICON_BACKWARD, 21 },
    { ICON_FORWARD, 21 },
    { ICON_ONCE, 21 },
    { ICON_PING_PONG, 21 },
    { ICON_LOOP, 21 },
    { ICON_ALPHA_UNLIT, 21 },
    { ICON_RIFF_BLOCK_BLANK, 15 },
    { ICON_SLIDE_MARKER, 13 },
    { ICON_RIFF_BLOCK_FILLED, 15 },
    { ICON_FX_SLIDER_LEFT, 19 },
    { ICON_FX_SLIDER_BLOB, 19 },
    { ICON_FX_SLIDER_RIGHT, 19 },
    { ICON_FX_RAMPUP_OFF, 16 },
    { ICON_FX_RAMPTOP_OFF, 16 },
    { ICON_FX_UNKNOWN2, 10 },
    { ICON_FX_UNKNOWN3, 13 },
    { ICON_FX_UNKNOWN4, 13 },
    { ICON_HUM_TOPARROW, 38 },
    { ICON_HUM_FX3OFF, 28 },
    { ICON_HUM_FX4OFF, 28 },
    { ICON_HUM_SCROLLARROWLEFT, 18 },
    { ICON_HUM_SCROLLBAR, 18 },
    { ICON_HUM_SCROLLARROWRIGHT, 18 },
    { ICON_SAMPLE_PREV_OFF, 24 },
    { ICON_SAMPLE_REW_OFF, 24 },
    { ICON_SAMPLE_STOP_OFF, 24 },
    { ICON_SAMPLE_PLAY_OFF, 24 },
    { ICON_SAMPLE_FFWD_OFF, 24 },
    { ICON_SAMPLE_UNKNOWN1, 12 },
    { ICON_SAMPLE_UNKNOWN2, 12 },
    { ICON_SAMPLE_CDTRACK1, 10 },
    { ICON_SAMPLE_CDTRACK2, 10 },
    { ICON_SAMPLE_ARROWR, 10 },
    { ICON_SAMPLE_ARROWL, 10 },
    { ICON_VIDFX_BLOB, 10 },
    { ICON_BPMRAMP1_ON, 32 },
    { ICON_BPMRAMP1_OFF, 32 },
    { ICON_BPMRAMP1_ON, 26 },
    { ICON_BPMRAMP1_OFF, 26 },
    { ICON_NOTEP_MUTE_ON, 26 },
    { ICON_NOTEP_MUTE_OFF, 26 },
    { ICON_OPT_LARGE_SKIN_ARROW, 39 },
    { ICON_VUMODEMID, 13 },
    { ICON_VUMODETOP, 13 },
    { ICON_VUMODEBOTTOM, 13 },
    { ICON_OPTIONS_SESSSAVE_OFF, 35 },
    { ICON_OPTIONS_SESSSAVE_ON, 35 }
};
static const eIconTypes g_nResize[] = {
    ICON_OPT_BOARDER_L_1, ICON_OPT_BOARDER_L_2, ICON_OPT_BOARDER_L_3, ICON_OPT_BOARDER_R_1, ICON_OPT_BOARDER_R_2,
    ICON_OPT_BOARDER_R_3, ICON_OPT_BOARDER_BIG_V_LINE, ICON_OPT_BOARDER_CORNER_TL, ICON_OPT_BOARDER_CORNER_TR,
    ICON_OPT_BOARDER_CORNER_BR, ICON_OPT_BOARDER_CORNER_BL, ICON_OPT_BOARDER_SMALL_V_LINE, ICON_HUM_TEXTBAR,
    ICON_HUM_TEXTBAR1, ICON_HUM_TEXTBAR2, ICON_HUM_TEXTBAR3, ICON_HUM_TEXTBAR4, ICON_HUM_TEXTBAR5,
    ICON_HUM_TEXTBAR6, ICON_HUM_TEXTBAR7, ICON_VIDED_BORDER_TOP, ICON_VIDED_BORDER_BOTTOM, ICON_CONFIRM_TOPLEFT,
    ICON_CONFIRM_TOPLEFT2, ICON_CONFIRM_TOP, ICON_CONFIRM_TOP2, ICON_CONFIRM_TOPRIGHT, ICON_CONFIRM_TOPRIGHT2,
    ICON_CONFIRM_LEFT, ICON_CONFIRM_MIDDLE, ICON_CONFIRM_RIGHT, ICON_CONFIRM_RIGHT2, ICON_CONFIRM_BOTTOMLEFT,
    ICON_CONFIRM_BOTTOMLEFT2, ICON_CONFIRM_BOTTOM, ICON_CONFIRM_BOTTOM2, ICON_CONFIRM_BOTTOMRIGHT,
    ICON_CONFIRM_BOTTOMRIGHT2, ICON_INST_TOPGRAPHHEAD, ICON_INST_MIDDLEGRAPHHEAD, ICON_INST_BOTTOMGRAPHHEAD,
    ICON_INST_TOPGRAPH, ICON_INST_MIDDLEGRAPH, ICON_INST_BOTTOMGRAPH, ICON_MIXER_POD_VU_BOTTOM,
    ICON_MIXER_POD_VU_MIDDLE, ICON_MIXER_POD_VU_TOP, ICON_MIXER_CENTRAL1, ICON_MIXER_CENTRAL2, ICON_MIXER_CENTRAL3,
    ICON_MIXER_TOPSIDELIGHT, ICON_MIXER_PODSIDELIGHT, ICON_MIXER_JUNCTION_SMALL, ICON_MIXER_JUNCTION_BIG,
    ICON_STACK_BORDER_TOP, ICON_STACK_BORDER_MID, ICON_STACK_BORDER_BOT, ICON_MIXER_SPINNER, ICON_MIXER_PODICONBOX,
    ICON_BPM0, ICON_BPM1, ICON_BPM2, ICON_BPM3, ICON_BPM4, ICON_BPM5, ICON_BPM6
};
static const RGBAQ g_nIconColours[13][2] = {
    {
        { 112, 207, 178, 0, 0 },
        { 27, 92, 72, 0, 0 }
    },
    {
        { 40, 223, 0, 0, 0 },
        { 24, 135, 0, 0, 0 }
    },
    {
        { 195, 211, 113, 0, 0 },
        { 100, 109, 58, 0, 0 }
    },
    {
        { 26, 176, 135, 0, 0 },
        { 16, 105, 81, 0, 0 }
    },
    {
        { 115, 185, 185, 0, 0 },
        { 34, 61, 61, 0, 0 }
    },
    {
        { 254, 35, 235, 0, 0 },
        { 144, 20, 140, 0, 0 }
    },
    {
        { 40, 223, 255, 0, 0 },
        { 24, 135, 147, 0, 0 }
    },
    {
        { 190, 192, 87, 0, 0 },
        { 98, 99, 48, 0, 0 }
    },
    {
        { 211, 141, 76, 0, 0 },
        { 108, 74, 39, 0, 0 }
    },
    {
        { 40, 223, 255, 0, 0 },
        { 24, 135, 147, 0, 0 }
    },
    {
        { 94, 170, 186, 0, 0 },
        { 32, 119, 138, 0, 0 }
    },
    {
        { 222, 142, 66, 0, 0 },
        { 126, 76, 38, 0, 0 }
    },
    {
        { 218, 199, 91, 0, 0 },
        { 57, 106, 91, 0, 0 }
    }
};
RGBAQ *g_pCurIconCol = g_nIconColours[6];
SPRITE_LIST_TEX *g_pFontSprCurrent = NULL;
int g_bIgnorneCR = 1;
static int g_nIconPtr = 1;
static int g_nIconMap[400][3];

/*
================
NeedsNtscFix
================
*/
static int NeedsNtscFix(int nTable, eIconTypes nIndex)
{
    return 0;
}

/*
================
SetCharToSprite
================
*/
static void SetCharToSprite(FONTHEADER *pHead, int nX, int nY, int nZ, unsigned int nColour, int nScale,
        unsigned char nChar, PACKET_SPRITE_TEX *pSpr, int bNtscFix)
{
    SetCharToSpriteXYZUV(pHead, nX, nY, nZ, nScale, nChar, pSpr, bNtscFix);
    SetCharToSpriteRGBA(nColour, pSpr);
}

/*
================
LoadFile

Loads a table of letters or icons, and with pImage its texture. nExtra is a number to add to the file name, or -1
================
*/
static int LoadFile(char *pBase, int nExtra, FONTHEADER *pChars, VRAM_ALLOCATION *pImage,
        SPRITE_LIST_TEX **ppSprite, int nSize)
{
    LOADFONTHEADER LoadHead;
    int i;
    char Buffer[256];

    strcpy(Buffer, pBase);
    strcat(Buffer, ".tm2");

    if (!WadPositionFile(0, Buffer)) {
        return 0;
    }

    if (pImage && ppSprite) {
        load_image(pImage, Buffer, 2, FONT_PREP);
        *ppSprite = create_sprite_list_tex(&pImage->TIM2, nSize);
    }

    strcpy(Buffer, pBase);

    if (nExtra > -1) {
        char Buffer2[8];

        sprintf(Buffer2, "%d", nExtra);
        strcat(Buffer, Buffer2);
    }

    strcat(Buffer, ".dat");

    WadPositionFile(0, Buffer);
    WadReadFile(0, (char *) &i, 4);
    WadReadFile(0, LoadHead.FontName, sizeof(LOADFONTHEADER));

    pChars->nr_chars = LoadHead.FontFinish - LoadHead.FontStart;

    for (i = LoadHead.FontStart; i < LoadHead.FontFinish; i++) {
        LOADFONTDETAIL Loaded;

        WadReadFile(0, (char *) &Loaded, sizeof(LOADFONTDETAIL));

        pChars->pChars[i].x = Loaded.x;
        pChars->pChars[i].y = Loaded.y;
        pChars->pChars[i].w = Loaded.w;
        pChars->pChars[i].h = Loaded.h;
        pChars->pChars[i].fontw = Loaded.fontw;
        pChars->pChars[i].XOff = Loaded.XOff;
        pChars->pChars[i].YOff = Loaded.YOff;

        pChars->pChars[i].w++;
        pChars->pChars[i].h++;
    }

    return 1;
}

/*
================
BF_Init
================
*/
void BF_Init(void)
{
    int i;
    int nFontDetail = 0;

    g_FontDat.pChars = &g_FontDetail[nFontDetail];
    LoadFile("ee/font/font", 0, &g_FontDat, &g_FontImage, &g_pFontSpr, 400);
    nFontDetail += g_FontDat.nr_chars;

    g_SFontDat.pChars = &g_FontDetail[nFontDetail];
    LoadFile("ee/font/font", 1, &g_SFontDat, NULL, NULL, 0);
    nFontDetail += g_SFontDat.nr_chars;

    g_SSFontDat.pChars = &g_FontDetail[nFontDetail];
    LoadFile("ee/font/font", 2, &g_SSFontDat, NULL, NULL, 0);
    nFontDetail += g_SSFontDat.nr_chars;

    for (i = 0; i < 30; i++) {
        int j;
        char FileName[64];

        sprintf(FileName, "%s%X", "ee/font/icons", i);

        g_IconDat[i].pChars = &g_FontDetail[nFontDetail];
        if (!LoadFile(FileName, -1, &g_IconDat[i], &g_IconImage[i], &g_pIconSpr[i], 400)) {
            memset(&g_IconDat[i], 0, sizeof(g_IconDat[i]));
            memset(&g_IconImage[i], 0, sizeof(g_IconImage[i]));
            memset(&g_pIconSpr[i], 0, 4);
        } else {
            nFontDetail += g_IconDat[i].nr_chars;
            for (j = 0; j < g_pIconSpr[i]->max_sprites; j++) {
                g_pIconSpr[i]->sprite_set->sprite_list[j].xyz1.x = 0;
                g_pIconSpr[i]->sprite_set->sprite_list[j].xyz1.y = 0;

                g_pIconSpr[i]->sprite_set->sprite_list[j].xyz2.x = 0;
                g_pIconSpr[i]->sprite_set->sprite_list[j].xyz2.y = 0;
            }

            g_pIconSpr[i]->nr_sprites = 0;
        }
    }
    g_pFontSprCached = create_sprite_list_tex(&g_FontImage.TIM2, 350);

    g_pFontSpr->nr_sprites = 0;
    g_pFontSprCached->nr_sprites = 0;

    g_pFontSprCurrent = g_pFontSpr;

    memset(g_nIconMap, 255, sizeof(g_nIconMap));

    scePrintf("Icon dead space = %d\n", 1220 - nFontDetail);
}

/*
================
BF_Exit
================
*/
void BF_Exit(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        free_sprite_list_tex(g_pIconSpr[i]);
        free_vram_allocation(&g_IconImage[i]);
    }

    free_sprite_list_tex(g_pFontSpr);
    free_sprite_list_tex(g_pFontSprCached);

    free_vram_allocation(&g_FontImage);
}

/*
================
BF_FntPrint

Prints text and returns its width
================
*/
int BF_FntPrint(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale)
{
    return _BF_FntPrint(pString, nX, nY, nZ, nColour, nScale, 1, 1);
}

/*
================
BF_FntPrintWide
================
*/
int BF_FntPrintWide(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale)
{
    return _BF_FntPrint(pString, nX, nY, nZ, nColour, nScale, 1, 2);
}

/*
================
BF_FntPrintWordWrap
================
*/
void BF_FntPrintWordWrap(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale, int wrapWidth)
{
    _BF_FntPrintWordWrap(pString, nX, nY, nZ, nColour, nScale, 1, wrapWidth, 0);
}

/*
================
BF_FntPrintWordWrapCentre
================
*/
void BF_FntPrintWordWrapCentre(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale,
        int wrapWidth)
{
    _BF_FntPrintWordWrap(pString, nX, nY, nZ, nColour, nScale, 1, wrapWidth, 1);
}

/*
================
BF_FntWidth
================
*/
int BF_FntWidth(char *pString, eFontSizes nScale, int nKerning)
{
    return _BF_FntPrint(pString, 0, 0, 0, 0, nScale, 0, nKerning);
}

/*
================
BF_FntPrintRight
================
*/
int BF_FntPrintRight(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale)
{
    int nWidth = BF_FntWidth(pString, nScale, 1);

    BF_FntPrint(pString, nX - nWidth, nY, nZ, nColour, nScale);

    return nWidth;
}

/*
================
BF_FntPrintCentre
================
*/
int BF_FntPrintCentre(char *pString, int nMinX, int nMaxX, int nY, int nZ, unsigned int nColour, eFontSizes nScale)
{
    int nWidth = BF_FntWidth(pString, nScale, 1);
    int nX = nMinX + ((nMaxX - nMinX - nWidth) >> 1);

    BF_FntPrint(pString, nX, nY, nZ, nColour, nScale);

    return nWidth;
}

/*
================
BF_IconGetTableInfo

The icons of all tables have one numbering, with a gap of one between tables. Finds the table, and the icon's place in
it
================
*/
static void BF_IconGetTableInfo(eIconTypes *pIcon, int *pTable)
{
    if (0) {
        *pTable = -1;
    } else if (*pIcon < ICON_TERMINATOR0) {
        *pTable = 0;
        *pIcon -= ICON_FIRST_ICON;
    } else if (*pIcon < ICON_TERMINATOR1) {
        *pTable = 1;
        *pIcon -= ICON_TERMINATOR0 + 1;
    } else if (*pIcon < ICON_TERMINATOR2) {
        *pTable = 2;
        *pIcon -= ICON_TERMINATOR1 + 1;
    } else if (*pIcon < ICON_TERMINATOR3) {
        *pTable = 3;
        *pIcon -= ICON_TERMINATOR2 + 1;
    } else if (*pIcon < ICON_TERMINATOR4) {
        *pTable = 4;
        *pIcon -= ICON_TERMINATOR3 + 1;
    } else if (*pIcon < ICON_TERMINATOR5) {
        *pTable = 5;
        *pIcon -= ICON_TERMINATOR4 + 1;
    } else if (*pIcon < ICON_TERMINATOR6) {
        *pTable = 6;
        *pIcon -= ICON_TERMINATOR5 + 1;
    } else if (*pIcon < ICON_TERMINATOR7) {
        *pTable = 7;
        *pIcon -= ICON_TERMINATOR6 + 1;
    } else if (*pIcon < ICON_TERMINATOR8) {
        *pTable = 8;
        *pIcon -= ICON_TERMINATOR7 + 1;
    } else if (*pIcon < ICON_TERMINATOR9) {
        *pTable = 9;
        *pIcon -= ICON_TERMINATOR8 + 1;
    } else if (*pIcon < ICON_TERMINATOR10) {
        *pTable = 10;
        *pIcon -= ICON_TERMINATOR9 + 1;
    } else if (*pIcon < ICON_TERMINATOR11) {
        *pTable = 11;
        *pIcon -= ICON_TERMINATOR10 + 1;
    } else if (*pIcon < ICON_TERMINATOR12) {
        *pTable = 12;
        *pIcon -= ICON_TERMINATOR11 + 1;
    } else if (*pIcon < ICON_TERMINATOR13) {
        *pTable = 13;
        *pIcon -= ICON_TERMINATOR12 + 1;
    } else if (*pIcon < ICON_TERMINATOR14) {
        *pTable = 14;
        *pIcon -= ICON_TERMINATOR13 + 1;
    } else if (*pIcon < ICON_TERMINATOR15) {
        *pTable = 15;
        *pIcon -= ICON_TERMINATOR14 + 1;
    } else if (*pIcon < ICON_TERMINATOR16) {
        *pTable = 16;
        *pIcon -= ICON_TERMINATOR15 + 1;
    } else if (*pIcon < ICON_TERMINATOR17) {
        *pTable = 17;
        *pIcon -= ICON_TERMINATOR16 + 1;
    } else if (*pIcon < ICON_TERMINATOR18) {
        *pTable = 18;
        *pIcon -= ICON_TERMINATOR17 + 1;
    } else if (*pIcon < ICON_TERMINATOR19) {
        *pTable = 19;
        *pIcon -= ICON_TERMINATOR18 + 1;
    } else if (*pIcon < ICON_TERMINATOR20) {
        *pTable = 20;
        *pIcon -= ICON_TERMINATOR19 + 1;
    } else if (*pIcon < ICON_TERMINATOR21) {
        *pTable = 21;
        *pIcon -= ICON_TERMINATOR20 + 1;
    } else if (*pIcon < ICON_TERMINATOR22) {
        *pTable = 22;
        *pIcon -= ICON_TERMINATOR21 + 1;
    } else if (*pIcon < ICON_TERMINATOR23) {
        *pTable = 23;
        *pIcon -= ICON_TERMINATOR22 + 1;
    } else if (*pIcon < ICON_TERMINATOR24) {
        *pTable = 24;
        *pIcon -= ICON_TERMINATOR23 + 1;
    } else if (*pIcon < ICON_TERMINATOR25) {
        *pTable = 25;
        *pIcon -= ICON_TERMINATOR24 + 1;
    } else if (*pIcon < ICON_TERMINATOR26) {
        *pTable = 26;
        *pIcon -= ICON_TERMINATOR25 + 1;
    } else if (*pIcon < ICON_TERMINATOR27) {
        *pTable = 27;
        *pIcon -= ICON_TERMINATOR26 + 1;
    } else if (*pIcon < ICON_TERMINATOR28) {
        *pTable = 28;
        *pIcon -= ICON_TERMINATOR27 + 1;
    } else if (*pIcon < ICON_TERMINATOR29) {
        *pTable = 29;
        *pIcon -= ICON_TERMINATOR28 + 1;
    } else {
        *pTable = -1;
        scePrintf("Invalid table @ %s, %d\n", "bmpfont.c", 617);
    }

    if (*pTable >= 0 && !g_pIconSpr[*pTable]) {
        scePrintf("Icon file %x not loaded\n", *pTable);
        *pTable = -1;
    }
}

/*
================
BF_DoFlip

Mirrors a sprite: 1 upside down, 2 left and right
================
*/
static void BF_DoFlip(PACKET_SPRITE_TEX *pSpr, int nFlipType)
{
    short nTemp;

    if (nFlipType & 1) {
        nTemp = pSpr->uv1.v;
        pSpr->uv1.v = pSpr->uv2.v - 16;
        pSpr->uv2.v = nTemp + 16;

        if (pSpr->uv1.v >= 16) {
            pSpr->uv1.v -= 16;
        }
    }
    if (nFlipType & 2) {
        nTemp = pSpr->uv1.u;
        pSpr->uv1.u = pSpr->uv2.u - 16;
        pSpr->uv2.u = nTemp + 16;

        if (pSpr->uv2.u >= 16) {
            pSpr->uv2.u -= 16;
        }
        pSpr->xyz2.x += 16;
    }
}

/*
================
BF_IconChangeSkin

Changes the icons that have one of the skin's two colours. The sprites have half the brightness
================
*/
void BF_IconChangeSkin(int nNewSkin)
{
    int i;
    int j;
    RGBAQ *pDst;
    RGBAQ *pSrc;

    for (i = 1; g_nIconMap[i][1] != -1; i++) {
        pDst = &g_pIconSpr[g_nIconMap[i][0]]->sprite_set->sprite_list[g_nIconMap[i][1]].rgb;

        for (j = 0; j < 2; j++) {
            pSrc = &g_pCurIconCol[j];

            if (pDst->r == pSrc->r >> 1 && pDst->g == pSrc->g >> 1 && pDst->b == pSrc->b >> 1) {
                pDst->r = g_nIconColours[nNewSkin][j].r >> 1;
                pDst->g = g_nIconColours[nNewSkin][j].g >> 1;
                pDst->b = g_nIconColours[nNewSkin][j].b >> 1;
                break;
            }
        }
    }

    g_pCurIconCol = g_nIconColours[nNewSkin];
}

/*
================
BF_IconPrint

Shows an icon until it is removed. Returns its number, or -1
================
*/
int BF_IconPrint(eIconTypes nIcon, int nX, int nY, int nZ, unsigned int nColour, int nFlipType)
{
    int i = 0;
    PACKET_SPRITE_TEX *pBase;

    if ((int) nIcon < (int) ICON_FIRST_ICON) {
        return -1;
    }
    BF_IconGetTableInfo(&nIcon, &i);

    if (i < 0) {
        return -1;
    } else if (g_pIconSpr[i]->nr_sprites == g_pIconSpr[i]->max_sprites) {
        static int bDone = 0;

        if (bDone == 0) {
            scePrintf("Too many icons here - %s, %d\n", "bmpfont.c", ++bDone + 707);
        }
        return -1;
    }
    while (g_nIconMap[g_nIconPtr][1] != -1) {
        g_nIconPtr++;

        if (g_nIconPtr >= 400) {
            static int bDone = 0;

            if (bDone == 0) {
                scePrintf("Array overrun here - %s, %d\n", "bmpfont.c", ++bDone + 720);
            }
            g_nIconPtr--;
            return -1;
        }
    }

    g_nIconMap[g_nIconPtr][0] = i;
    g_nIconMap[g_nIconPtr][1] = g_pIconSpr[i]->nr_sprites;
    g_nIconMap[g_nIconPtr][2] = nIcon;

    pBase = &g_pIconSpr[i]->sprite_set->sprite_list[g_pIconSpr[i]->nr_sprites];

    nColour = (nColour & 0xFFFFFF) | ((nColour & ~0xFFFFFF) > 0x80000000 ? 0x80000000 : nColour & ~0xFFFFFF);

    SetCharToSprite(&g_IconDat[i], (nX << 4) + 27648, (nY << 4) + 28672, nZ, nColour, nFlipType & 4 ? 32 : 16,
            nIcon + 33, pBase, NeedsNtscFix(i, nIcon));

    if (nFlipType) {
        BF_DoFlip(pBase, nFlipType);
    }
    g_pIconSpr[i]->nr_sprites++;
    return g_nIconPtr++;
}

/*
================
BF_IconUnPrint

Removes an icon and sets its number to -1. The last sprite of the table takes the free place
================
*/
void BF_IconUnPrint(int *pId)
{
    int i;
    int *pLast;
    int nLast;
    PACKET_SPRITE_TEX *pSrc;
    PACKET_SPRITE_TEX *pDst;

    if (*pId == -1 || g_nIconMap[*pId][1] == -1) {
        return;
    }
    for (i = 0, pLast = NULL, nLast = -1; i < 400; i++) {
        if (i == *pId) {
            continue;
        }
        if (g_nIconMap[i][0] != g_nIconMap[*pId][0]) {
            continue;
        }
        if (g_nIconMap[*pId][1] == g_pIconSpr[g_nIconMap[i][0]]->nr_sprites - 1) {
            continue;
        }
        if (g_nIconMap[i][1] > nLast) {
            pLast = g_nIconMap[i];
            nLast = g_nIconMap[i][1];
        }
    }

    if (pLast) {
        pSrc = &g_pIconSpr[g_nIconMap[*pId][0]]->sprite_set->sprite_list[nLast];
        pDst = &g_pIconSpr[g_nIconMap[*pId][0]]->sprite_set->sprite_list[g_nIconMap[*pId][1]];

        memcpy(pDst, pSrc, sizeof(*pDst));

        pLast[1] = g_nIconMap[*pId][1];
    }

    g_pIconSpr[g_nIconMap[*pId][0]]->nr_sprites--;

    memset(g_nIconMap[*pId], 255, sizeof(g_nIconMap[*pId]));
    g_nIconPtr = 1;
    *pId = -1;
}

/*
================
BF_IconGetSprite
================
*/
PACKET_SPRITE_TEX *BF_IconGetSprite(int nId)
{
    PACKET_SPRITE_TEX *pBase;

    if (nId == -1 || g_nIconMap[nId][1] == -1) {
        return NULL;
    }
    pBase = &g_pIconSpr[g_nIconMap[nId][0]]->sprite_set->sprite_list[g_nIconMap[nId][1]];

    return pBase;
}

/*
================
BF_IconEdit
================
*/
void BF_IconEdit(int nId, int nX, int nY, int nZ, int nColour, int nFlipType)
{
    PACKET_SPRITE_TEX *pBase;

    if (nId == -1 || g_nIconMap[nId][1] == -1) {
        return;
    }
    pBase = &g_pIconSpr[g_nIconMap[nId][0]]->sprite_set->sprite_list[g_nIconMap[nId][1]];

    nColour = (nColour & 0xFFFFFF) | ((nColour & ~0xFFFFFF) > 0x80000000 ? 0x80000000 : nColour & ~0xFFFFFF);
    SetCharToSprite(&g_IconDat[g_nIconMap[nId][0]], (nX << 4) + 27648, (nY << 4) + 28672, nZ, nColour, 16,
            g_nIconMap[nId][2] + 33, pBase, NeedsNtscFix(g_nIconMap[nId][0], g_nIconMap[nId][2]));

    if (nFlipType) {
        BF_DoFlip(pBase, nFlipType);
    }
}

/*
================
BF_IconEditXYZ
================
*/
void BF_IconEditXYZ(int nId, int nX, int nY, int nZ, int nFlipType)
{
    PACKET_SPRITE_TEX *pBase;

    if (nId == -1 || g_nIconMap[nId][1] == -1) {
        return;
    }
    pBase = &g_pIconSpr[g_nIconMap[nId][0]]->sprite_set->sprite_list[g_nIconMap[nId][1]];

    SetCharToSpriteXYZUV(&g_IconDat[g_nIconMap[nId][0]], (nX << 4) + 27648, (nY << 4) + 28672, nZ, 16,
            g_nIconMap[nId][2] + 33, pBase, NeedsNtscFix(g_nIconMap[nId][0], g_nIconMap[nId][2]));

    if (nFlipType) {
        BF_DoFlip(pBase, nFlipType);
    }
}

/*
================
BF_IconEditRGBA
================
*/
void BF_IconEditRGBA(int nId, int nColour)
{
    PACKET_SPRITE_TEX *pBase;

    if (nId == -1 || g_nIconMap[nId][1] == -1) {
        return;
    }
    pBase = &g_pIconSpr[g_nIconMap[nId][0]]->sprite_set->sprite_list[g_nIconMap[nId][1]];

    nColour = (nColour & 0xFFFFFF) | ((nColour & ~0xFFFFFF) > 0x80000000 ? 0x80000000 : nColour & ~0xFFFFFF);
    SetCharToSpriteRGBA(nColour, pBase);
}

/*
================
BF_IconEditIcon

Shows another picture in the same place. If it is in another table, the icon is removed and made anew under the same
number
================
*/
void BF_IconEditIcon(int nId, eIconTypes nIcon)
{
    int nNewTable;
    PACKET_SPRITE_TEX *pBase;
    eIconTypes nOrigIcon = nIcon;

    if (nId == -1 || g_nIconMap[nId][1] == -1) {
        return;
    }
    BF_IconGetTableInfo(&nIcon, &nNewTable);

    if (nNewTable != g_nIconMap[nId][0]) {
        int nOldId = nId;
        int nOldX = (BF_IconGetSprite(nId)->xyz1.x - 27648) >> 4;
        int nOldY = (BF_IconGetSprite(nId)->xyz1.y - 28672) >> 4;
        int nOldZ = BF_IconGetSprite(nId)->xyz1.z;
        unsigned int nOldColour = *(unsigned int *) &BF_IconGetSprite(nId)->rgb;    // all four bytes at once

        BF_IconUnPrint(&nId);
        g_nIconPtr = nOldId;

        BF_IconPrint(nOrigIcon, nOldX, nOldY, nOldZ, nOldColour, 0);
        *(int *) &BF_IconGetSprite(nOldId)->rgb = nOldColour;
    } else {
        pBase = &g_pIconSpr[g_nIconMap[nId][0]]->sprite_set->sprite_list[g_nIconMap[nId][1]];
        g_nIconMap[nId][2] = nIcon;

        EditSprite(&g_IconDat[g_nIconMap[nId][0]], nIcon + 33, pBase);
    }
}

/*
================
BF_IconGetSize

The icons in g_MisSized are taller than they look, so they have their height in the table
================
*/
void BF_IconGetSize(eIconTypes nIcon, int *pWidth, int *pHeight)
{
    int i;
    int nTable;
    int nTrueHeight;
    FONTDETAIL *pChar;

    if (nIcon < ICON_FIRST_ICON) {
        scePrintf("Icon idx (%d) used for GetSize\n", nIcon);
    }

    for (i = 0, nTrueHeight = -1; i < 55; i++) {
        if (nIcon == g_MisSized[i][0]) {
            nTrueHeight = g_MisSized[i][1];
            break;
        }
    }

    BF_IconGetTableInfo(&nIcon, &nTable);
    pChar = &g_IconDat[nTable].pChars[nIcon];

    if (pWidth) {
        *pWidth = pChar->w - pChar->XOff;
    }
    if (pHeight) {
        if (nTrueHeight < 0) {
            *pHeight = pChar->h - pChar->YOff;
        } else {
            *pHeight = nTrueHeight;
        }
    }
}

/*
================
BF_IconPrintUnManaged
================
*/
SPRITE_LIST_TEX *BF_IconPrintUnManaged(eIconTypes nIcon, int nX, int nY, int nZ, unsigned int nColour, int nFlipType)
{
    int nTable;
    SPRITE_LIST_TEX *pTemp;
    PACKET_SPRITE_TEX *pBase;

    BF_IconGetTableInfo(&nIcon, &nTable);

    if (nTable == -1) {
        return NULL;
    }
    pTemp = create_sprite_list_tex(&g_IconImage[nTable].TIM2, 1);
    pBase = pTemp->sprite_set->sprite_list;

    SetCharToSprite(&g_IconDat[nTable], (nX << 4) + 27648, (nY << 4) + 28672, nZ, nColour, 16, nIcon + 33, pBase,
            NeedsNtscFix(nTable, nIcon));

    if (nFlipType) {
        BF_DoFlip(pBase, nFlipType);
    }
    return pTemp;
}

/*
================
BF_PrintAll
================
*/
void BF_PrintAll(int bDoIcons)
{
    int i;

    SetGsRegister(SCE_GS_ALPHA_1, 0x8000000044L);

    if (current_mode) {
        if (bDoIcons) {
            for (i = 0; i < 30; i++) {
                if (g_pIconSpr[i]) {
                    render_sprite_list_tex(g_pIconSpr[i]);
                }
            }
        }
        render_sprite_list_tex(g_pFontSpr);
    }

    g_pFontSpr->nr_sprites = 0;
}

/*
================
BF_SetCachedPrint

Text goes to a second list from now on, which is only drawn by BF_PrintCached
================
*/
void BF_SetCachedPrint(void)
{
    g_pFontSprCurrent = g_pFontSprCached;
}

/*
================
BF_PrintCached
================
*/
void BF_PrintCached(void)
{
    SetGsRegister(SCE_GS_ALPHA_1, 0x8000000044L);

    render_sprite_list_tex(g_pFontSprCached);
    g_pFontSprCached->nr_sprites = 0;

    g_pFontSprCurrent = g_pFontSpr;
}

/*
================
_BF_FntPrint

nKerning is the space between letters. Without bDoDraw it only measures
================
*/
static int _BF_FntPrint(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale, int bDoDraw,
        int nKerning)
{
    static const int nSizes[4] = { 16, 16, 16, 24 };
    int i;
    int nNonPrint;
    int nCurX;
    int nOrigX;
    int nCurY;
    int nTrueScale;
    PACKET_SPRITE_TEX *pBase;
    FONTHEADER *pHeader;

    pBase = &g_pFontSprCurrent->sprite_set->sprite_list[g_pFontSprCurrent->nr_sprites];

    if (!pString) {
        scePrintf("Attempt to print a NULL string!!\n");
        return 0;
    }

    switch (nScale) {
    case FONT_SIZE_NORM:
        pHeader = &g_FontDat;
        nTrueScale = nSizes[0];
        break;
    case FONT_SIZE_SMALLER:
        pHeader = &g_SFontDat;
        nTrueScale = nSizes[1];
        break;
    case FONT_SIZE_SMALLEST:
        pHeader = &g_SSFontDat;
        nTrueScale = nSizes[2];
        break;
    case FONT_SIZE_LARGER:
        pHeader = &g_FontDat;
        nTrueScale = nSizes[3];
        break;
    default:
        scePrintf("Invalid font size requested\n");
        return 0;
    }
    nCurX = (nX << 4) + 27648;
    nCurY = (nY << 4) + 28672;
    nOrigX = nCurX;

    for (i = nNonPrint = 0; *pString && i + g_pFontSprCurrent->nr_sprites < g_pFontSprCurrent->max_sprites; pString++,
            i++) {
        int nCharIdx = (unsigned char) *pString - 33;

        if (*pString == ' ' || pHeader->nr_chars <= nCharIdx || nCharIdx < 0) {
            if (*pString == '\n' && g_bIgnorneCR == 0) {
                break;
            }
            nNonPrint++;
            nCurX += nTrueScale * 6;
            continue;
        } else if (i - nNonPrint + g_pFontSprCurrent->nr_sprites > g_pFontSprCurrent->max_sprites) {
            break;
        }
        if (*pString == 'l') {
            nCurX += 16;
        }
        if (*pString == 'i') {
            nCurX -= 16;
        }
        if (bDoDraw) {
            SetCharToSprite(pHeader, nCurX, nCurY, nZ, nColour, nTrueScale, (unsigned char) *pString,
                    &pBase[i - nNonPrint], 0);
        }

        nCurX += (pHeader->pChars[nCharIdx].fontw + nKerning) * nTrueScale;
    }
    if (bDoDraw) {
        g_pFontSprCurrent->nr_sprites += i - nNonPrint;
    }
    return (nCurX - nOrigX) >> 4;
}

/*
================
_BF_FntPrintWordWrap
================
*/
static int _BF_FntPrintWordWrap(char *pString, int nX, int nY, int nZ, unsigned int nColour, eFontSizes nScale,
        int bDoDraw, int wrapWidth, int bCentre)
{
    int j = 0;
    int nPosY = nY;
    int nLineWidth = 0;
    char Line[512] = "";
    char Word[128];

    while (*pString) {
        Word[j++] = *pString++;
        if (pString[-1] == ' ' || *pString == '\0') {
            int nWordWidth;

            Word[j] = '\0';
            nWordWidth = BF_FntWidth(Word, nScale, 2);

            if (nLineWidth + nWordWidth > wrapWidth || *pString == '\0') {
                if (nLineWidth + nWordWidth > wrapWidth && *pString == '\0') {
                    if (bCentre) {
                        BF_FntPrintCentre(Line, nX, nX + wrapWidth, nPosY, nZ, nColour, nScale);
                        nPosY += nScale + 2;
                        BF_FntPrintCentre(Word, nX, nX + wrapWidth, nPosY, nZ, nColour, nScale);
                    } else {
                        _BF_FntPrint(Line, nX, nPosY, nZ, nColour, nScale, 1, 2);
                        nPosY += nScale + 2;
                        _BF_FntPrint(Word, nX, nPosY, nZ, nColour, nScale, 1, 2);
                    }
                } else {
                    if (*pString == '\0') {
                        strcat(Line, Word);
                    }
                    if (bCentre) {
                        BF_FntPrintCentre(Line, nX, nX + wrapWidth, nPosY, nZ, nColour, nScale);
                    } else {
                        _BF_FntPrint(Line, nX, nPosY, nZ, nColour, nScale, 1, 2);
                    }
                    nPosY += nScale + 2;
                    nLineWidth = nWordWidth;
                    Line[0] = '\0';

                    if (*pString) {
                        strcat(Line, Word);
                    }
                }
            } else {
                strcat(Line, Word);
                nLineWidth += nWordWidth;
            }

            j = 0;
        }
    }

    return 0;
}

FONTDETAIL g_FontDetail[1220];

VRAM_ALLOCATION g_FontImage;

VRAM_ALLOCATION g_IconImage[30];

FONTHEADER g_FontDat;

FONTHEADER g_SFontDat;

FONTHEADER g_SSFontDat;

FONTHEADER g_IconDat[30];

SPRITE_LIST_TEX *g_pFontSpr;

SPRITE_LIST_TEX *g_pIconSpr[30];

SPRITE_LIST_TEX *g_pFontSprCached;

/*
================
SetCharToSpriteXYZUV
================
*/
static inline void SetCharToSpriteXYZUV(FONTHEADER *pHead, int nX, int nY, int nZ, int nScale, unsigned char nChar,
        PACKET_SPRITE_TEX *pSpr, int bNtscFix)
{
    FONTDETAIL *pChar = &pHead->pChars[(nChar & 0xFF) - 33];
    int nOldY = nY;

    pSpr->xyz1.x = nX;
    pSpr->xyz1.y = nY;
    pSpr->xyz1.z = nZ;

    pSpr->xyz2.x = pSpr->xyz1.x + pChar->w * nScale;
    pSpr->xyz2.z = nZ;
    if (bNtscFix != 0) {
        pSpr->xyz2.y = nOldY + pChar->h * nScale;
    } else {
        pSpr->xyz2.y = pSpr->xyz1.y + pChar->h * nScale;
    }
    pSpr->uv1.u = pChar->x << 4;
    pSpr->uv1.v = pChar->y << 4;

    pSpr->uv2.u = (pChar->x + pChar->w + 1) << 4;
    pSpr->uv2.v = (pChar->y + pChar->h + 1) << 4;
}

/*
================
SetCharToSpriteRGBA

Icons ask for the colours of skin 6: they get those of the present one
================
*/
static inline void SetCharToSpriteRGBA(unsigned int nColour, PACKET_SPRITE_TEX *pSpr)
{
    int i;

    for (i = 0; i < 2; i++) {
        unsigned int nTestCol;

        nTestCol = *(unsigned int *) &g_nIconColours[6][i];
        if ((nColour & 0xFFFFFF) == (nTestCol & 0xFFFFFF)) {
            unsigned int nNewCol;

            nNewCol = *(unsigned int *) &g_pCurIconCol[i];
            nColour = (nNewCol & 0xFFFFFF) | (nColour & ~0xFFFFFF);
            break;
        }
    }

    *(unsigned int *) &pSpr->rgb = nColour;
    pSpr->rgb.r >>= 1;
    pSpr->rgb.g >>= 1;
    pSpr->rgb.b >>= 1;
}

/*
================
EditSprite
================
*/
static inline void EditSprite(FONTHEADER *pHead, unsigned char nChar, PACKET_SPRITE_TEX *pSpr)
{
    FONTDETAIL *pChar = &pHead->pChars[(nChar & 0xFF) - 33];

    pSpr->xyz2.x = pSpr->xyz1.x + (pChar->w << 4);
    pSpr->xyz2.y = pSpr->xyz1.y + (pChar->h << 4);

    pSpr->uv1.u = pChar->x << 4;
    pSpr->uv1.v = pChar->y << 4;

    pSpr->uv2.u = (pChar->x + pChar->w + 1) << 4;
    pSpr->uv2.v = (pChar->y + pChar->h + 1) << 4;
}
