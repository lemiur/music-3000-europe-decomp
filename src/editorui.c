// editorui.c -- draws the interface: models made of triangles, by a program on the VU1, with textures from the chosen
// skin Each part is one of 28 models (g_AllModels); the mixer, its six pods, the ring menu and the main menu have their
// own. A frame's packet for the VIF1 stays in memory. Textures that aren't kept in the GS memory are copied during the
// drawing: the packet has an interrupt in front of the model, and the handler starts the copy for the next one. The
// register tables are pairs of a GS register and its value.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T1_COUNT   ((volatile u_int *) 0x10000800)
#define GIF_MODE   ((volatile u_int *) 0x10003010)
#define VIF1_STAT  ((volatile u_int *) 0x10003C00)
#define VIF1_FBRST ((volatile u_int *) 0x10003C10)
#define D1_CHCR    ((volatile u_int *) 0x10009000)
#define D1_QWC     ((volatile u_int *) 0x10009020)
#define D1_TADR    ((volatile u_int *) 0x10009030)
#define D2_CHCR    ((volatile u_int *) 0x1000A000)
#define D2_QWC     ((volatile u_int *) 0x1000A020)
#define D2_TADR    ((volatile u_int *) 0x1000A030)
#define D_STAT     ((volatile u_int *) 0x1000E010)
#define D_PCR      ((volatile u_int *) 0x1000E020)
#define SCE_GS_TEXFLUSH     0x3F
#define SCE_GS_BITBLTBUF    0x50
#define SCE_GS_TRXPOS       0x51
#define SCE_GS_TRXREG       0x52
#define SCE_GS_TRXDIR       0x53

static void EUI_ShowMixer(long nBitField);
static void EUI_ShowIntro(void);

static sceGifPacket g_GPackets[9];
static VRAM_ALLOCATION g_Vram[2];
static sceVu0FMATRIX g_LocalScreen;
static sceVu0FMATRIX g_MixerLocalScreen;
static sceVu0FMATRIX g_LocalWorld;
static sceVu0FMATRIX g_LocalWorldS;
static sceVu0FMATRIX g_LocalWorldI;
static sceVu0FMATRIX g_NormalLight;
static sceVu0FMATRIX g_LightColour;
static u_long128 g_Vif1PacketBuffer[448];
static u_long128 g_GifPacketBuffers[9][384];
eSkinNames g_nWhichSkin = -1;
static const int g_bNoSkinSpec[13] = { 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1 };
static char *g_pMainTexRoots[13] = {
    "ee/Interface/Default/", "ee/Interface/Holografik/", "ee/Interface/Organix/", "ee/Interface/SciFi/",
    "ee/Interface/XRay/", "ee/Interface/Street/", "ee/Interface/Minimal/", "ee/Interface/Alloy/",
    "ee/Interface/Metal/", "ee/Interface/Alumetal/", "ee/Interface/Clinic/", "ee/Interface/Smoked/",
    "ee/Interface/Celtic/"
};
static modeldata_t g_AllModels[28] = {
    { NULL, NULL, 100, 0, 0, 1, 1 },
    { "EnvView", NULL, 2700, 1, 1, 1, 1 },
    { "Frame", NULL, 3000, 1, 0, 1, 1 },
    { "FrameBack", NULL, 2200, 0, 1, 1, 1 },
    { "HumARiff", NULL, 1700, 1, 0, 1, 1 },
    { "Tagbar", NULL, 2500, 0, 0, 1, 1 },
    { "Top", NULL, 2300, 1, 1, 1, 1 },
    { "VidPrev", NULL, 2900, 1, 1, 1, 1 },
    { "VidUnit", NULL, 2600, 1, 1, 1, 1 },
    { "VidMain", NULL, 1800, 1, 1, 1, 1 },
    { "VidFxMain", NULL, 1900, 1, 1, 1, 1 },
    { "VidFxUnit", NULL, 2800, 1, 1, 1, 1 },
    { "Layers", NULL, 1700, 1, 1, 1, 1 },
    { "Placehold", NULL, 1600, 1, 0, 1, 1 },
    { "Scaler", NULL, 1700, 1, 1, 1, 1 },
    { "Instr_Top", NULL, 1200, 1, 1, 1, 1 },
    { "Instr_Bot", NULL, 1300, 1, 1, 1, 1 },
    { "Confirm", NULL, 2050, 1, 0, 1, 1 },
    { "LoadBtm", NULL, 1100, 1, 1, 1, 1 },
    { "LoadTop", NULL, 1200, 1, 1, 1, 1 },
    { "Stack_Top", NULL, 3900, 1, 1, 0, 0 },
    { "Stack_MidA", NULL, 3800, 1, 1, 0, 0 },
    { "Stack_MidB", NULL, 3800, 1, 1, 0, 0 },
    { "Stack_Bot", NULL, 3900, 1, 1, 0, 0 },
    { "OptBtmA", NULL, 2700, 1, 1, 0, 0 },
    { "OptBtmB", NULL, 2700, 1, 1, 0, 0 },
    { "Patch", NULL, 90, 1, 1, 1, 1 },
    { "Instr_Vrt", NULL, 90, 1, 1, 1, 1 }
};
static modeldata_t g_MixerPodModels[6][3] = {
    {
        { "Pod0", NULL, 4000, 0, 0, 0, 0 },
        { "Disc0", NULL, 4000, 0, 0, 0, 0 },
        { "Win0", NULL, 4000, 0, 0, 0, 0 }
    },
    {
        { "Pod1", NULL, 4000, 0, 0, 0, 0 },
        { "Disc1", NULL, 4000, 0, 0, 0, 0 },
        { "Win1", NULL, 4000, 0, 0, 0, 0 }
    },
    {
        { "Pod2", NULL, 4000, 0, 0, 0, 0 },
        { "Disc2", NULL, 4000, 0, 0, 0, 0 },
        { "Win2", NULL, 4000, 0, 0, 0, 0 }
    },
    {
        { "Pod3", NULL, 4000, 0, 0, 0, 0 },
        { "Disc3", NULL, 4000, 0, 0, 0, 0 },
        { "Win3", NULL, 4000, 0, 0, 0, 0 }
    },
    {
        { "Pod4", NULL, 4000, 0, 0, 0, 0 },
        { "Disc4", NULL, 4000, 0, 0, 0, 0 },
        { "Win4", NULL, 4000, 0, 0, 0, 0 }
    },
    {
        { "Pod5", NULL, 4000, 0, 0, 0, 0 },
        { "Disc5", NULL, 4000, 0, 0, 0, 0 },
        { "Win5", NULL, 4000, 0, 0, 0, 0 }
    }
};
static modeldata_t g_MixerModels[6] = {
    { "SmInit", NULL, 4000, 0, 1, 0, 0 },
    { "SmInit_Win", NULL, 4000, 0, 1, 0, 0 },
    { "SmMain", NULL, 4000, 0, 1, 0, 0 },
    { "SmMain_Win", NULL, 4000, 0, 1, 0, 0 },
    { "Sm1p", NULL, 4000, 0, 1, 0, 0 },
    { "Sm2p", NULL, 4000, 0, 1, 0, 0 }
};
static modeldata_t g_DoughnutModels[2] = {
    { "Main", NULL, 63000, 0, 0, 0, 0 },
    { "Outer", NULL, 63000, 0, 0, 0, 0 }
};
static modeldata_t g_IntroModels[18] = {
    { "Unit_Gen", NULL, 0, 1, 0, 0, 0 },
    { "Unit_Mix", NULL, 0, 1, 0, 0, 0 },
    { "Unit_Cre", NULL, 0, 1, 0, 0, 0 },
    { "Unit_Sta", NULL, 0, 1, 0, 0, 0 },
    { "Unit_Set", NULL, 0, 1, 0, 0, 0 },
    { "Unit_Les", NULL, 0, 1, 0, 0, 0 },
    { "Text_Gen", NULL, 0, 0, 0, 0, 0 },
    { "Text_Mix", NULL, 0, 0, 0, 0, 0 },
    { "Text_Cre", NULL, 0, 0, 0, 0, 0 },
    { "Text_Sta", NULL, 0, 0, 0, 0, 0 },
    { "Text_Set", NULL, 0, 0, 0, 0, 0 },
    { "Text_Les", NULL, 0, 0, 0, 0, 0 },
    { "Win_Gen", NULL, 0, 1, 0, 0, 0 },
    { "Win_Mix", NULL, 0, 1, 0, 0, 0 },
    { "Win_Cre", NULL, 0, 1, 0, 0, 0 },
    { "Win_Sta", NULL, 0, 1, 0, 0, 0 },
    { "Win_Set", NULL, 0, 1, 0, 0, 0 },
    { "Win_Les", NULL, 0, 1, 0, 0, 0 }
};
static int g_nIntHandle = -1;
static int g_bFirstPacket = 1;
static int g_nCurGifBuffer = -1;
int g_nMixerMask = 28;
static const int g_nDoughnutColours[2][4] = {
    { 0, 0, 0, 64 },
    { 255, 255, 255, 64 }
};
static const u_long g_ZOn[4] __attribute__((aligned(16))) = { 0x1000000000008001L, 14, 0xA0001B0, 78 };
u_long128 *g_pGifPacket = g_GifPacketBuffers[0];
static sceVu0FVECTOR g_Light0 = { 1.0f, -1.0f, -1.0f };
static sceVu0FVECTOR g_Light1 = { -1.0f, 1.0f, -1.0f };
static sceVu0FVECTOR g_Light2 = { 1.0f, 0.0f, 1.0f };
static sceVu0FVECTOR g_Colour0 = { 0.17f, 0.2f, 0.8f };
static sceVu0FVECTOR g_Colour1 = { 1.0f, 0.8f, 0.7f };
static sceVu0FVECTOR g_Colour2 = { 1.0f, 1.0f, 1.0f };
static sceVu0FVECTOR g_Ambient = { 0.2f, 0.2f, 0.2f };
static sceVu0FVECTOR g_White = { 1.0f, 1.0f, 1.0f };
const int nSizes[9] = { 7168, 55296, 144, 640, 2880, 12800, 2688, 288, 576 };
int g_nMaxVif1 = 0;
int g_nMaxGif = 0;
int g_nMaxNumGif = 0;
int nWireFrame = 0;
float g_fCurOffset[28][2];
float g_fPodOffset[6][2];
float g_fDiscOffset[6][2];
float g_fMixerOffset[6][2];
float g_fDoughnutPos[2];
static texdata_t g_Images[200];
static texdata_t g_PodImages[10];
static texdata_t g_MixerImages[45];
static VRAM_ALLOCATION g_Flare;
static int g_nTex0Mapping[28][24];
static int g_nTex0PodMapping[3][24];
static int g_nTex0MixerMapping[6][24];

/*
================
BuildPackets

Adds a model to the packet: matrices, moved by the model's offset, colour, registers, textures and vertices
================
*/
static void BuildPackets(modeldata_t *pModels, int nWhich, sceVif1Packet *pPacket, float (*LocalScreen)[4])
{
    int i;
    sceVu0FVECTOR *pCur;

    ASSERT(pModels != g_IntroModels);
    sceVif1PkCnt(pPacket, 0);

    sceVif1PkAddCode(pPacket, 0x11000000);

    sceVif1PkOpenUpkCode(pPacket, 0, 108, 4, 4);

    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) LocalScreen, 4);
    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) g_LocalWorld, 3);

    pCur = (sceVu0FVECTOR *) (pPacket->pCurrent - 20);

    if (pModels == g_AllModels) {
        (*pCur)[0] += g_fCurOffset[nWhich][0];
        (*pCur)[1] += g_fCurOffset[nWhich][1];
    } else {
        if (pModels == g_DoughnutModels) {
            (*pCur)[0] += g_fDoughnutPos[0];
            (*pCur)[1] += g_fDoughnutPos[1];
        } else {
            if (pModels == g_MixerModels) {
                (*pCur)[0] += g_fMixerOffset[nWhich][0];
                (*pCur)[1] += g_fMixerOffset[nWhich][1];
            } else {
                int nWhich2;

                nWhich2 = (pModels - g_MixerPodModels[0]) / 3;

                if (*pModels[nWhich].pName != 'P') {
                    (*pCur)[0] += g_fDiscOffset[nWhich2][0];
                    (*pCur)[1] += g_fDiscOffset[nWhich2][1];
                } else {
                    (*pCur)[0] += g_fPodOffset[nWhich2][0];
                    (*pCur)[1] += g_fPodOffset[nWhich2][1];
                }
            }
        }
    }

    sceVif1PkAddUpkData64(pPacket, 0x1000000000000001L);
    sceVif1PkAddUpkData64(pPacket, 14);

    sceVif1PkAddUpkData64(pPacket, (pModels[nWhich].nZVal - 60)
            | (0x3000400000000000L | ((((long) nWireFrame << 7) | 0x25C) << 47)));

    sceVif1PkAddUpkData64(pPacket, ((long) (char) pModels[nWhich].bDoSpec << 32) | 0x512);

    if (pModels == g_DoughnutModels) {
        sceVif1PkAddUpkData128N(pPacket, (u_long128 *) &g_nDoughnutColours[nWhich], 1);
    } else {
        unsigned int nCol[4];

        for (i = 0; i < 4; i++) {
            nCol[i] = (pModels[nWhich].pModel->pObject->nColour >> (i * 8)) & 0xFF;
        }
        if (nCol[3] == 0) {
            nCol[3] = 128;
        }
        sceVif1PkAddUpkData32N(pPacket, nCol, 4);
    }

    if (g_bFirstPacket) {
        static const long nRegTable[11][2] = { { 77, 0xA0000 }, { 79, 0x3A0001B0 }, { 25, 0x700000006C00L },
                { 65, 0x1DF0000027F0000L }, { 21, 352 }, { 72, 327709 }, { 9, 5 }, { 20 }, { 67, 0x8000000048L },
                { 66, 68 }, { 63, 1 } };

        sceVif1PkAddUpkData64(pPacket, 0x100000000000800DL);
        sceVif1PkAddUpkData64(pPacket, 14);

        sceVif1PkAddUpkData64(pPacket, g_Flare.TIM2.PictureHeader->GsTex0);
        sceVif1PkAddUpkData64(pPacket, 7);

        sceVif1PkAddUpkData64(pPacket, 5);
        sceVif1PkAddUpkData64(pPacket, 8);

        for (i = 0; i < 11; i++) {
            sceVif1PkAddUpkData64(pPacket, nRegTable[i][1]);
            sceVif1PkAddUpkData64(pPacket, nRegTable[i][0]);
        }

        g_bFirstPacket = 0;
    } else {
        sceVif1PkAddUpkData64(pPacket, 0x1000000000008000L);
        sceVif1PkAddUpkData64(pPacket, 14);
    }

    sceVif1PkCloseUpkCode(pPacket);

    sceVif1PkOpenUpkCode(pPacket, 1000, 108, 4, 4);

    if (pModels == g_AllModels) {
        for (i = 0; g_nTex0Mapping[nWhich][i] >= 0; i++) {
            sceVif1PkAddUpkData64(pPacket, g_Images[g_nTex0Mapping[nWhich][i]].Alloc.TIM2.PictureHeader->GsTex0);
            sceVif1PkAddUpkData64(pPacket, 6);
        }
    } else {
        if (pModels == g_MixerModels) {
            for (i = 0; g_nTex0MixerMapping[nWhich][i] >= 0; i++) {
                sceVif1PkAddUpkData64(pPacket,
                        g_MixerImages[g_nTex0MixerMapping[nWhich][i]].Alloc.TIM2.PictureHeader->GsTex0);
                sceVif1PkAddUpkData64(pPacket, 6);
            }
        } else {
            if (pModels == g_DoughnutModels) {
                i = 0;
            } else {
                for (i = 0; g_nTex0PodMapping[nWhich][i] >= 0; i++) {
                    sceVif1PkAddUpkData64(pPacket,
                            g_PodImages[g_nTex0PodMapping[nWhich][i]].Alloc.TIM2.PictureHeader->GsTex0);
                    sceVif1PkAddUpkData64(pPacket, 6);
                }
            }
        }
    }
    if (i == 0) {
        sceVif1PkAddUpkData64(pPacket, g_Flare.TIM2.PictureHeader->GsTex0);
        sceVif1PkAddUpkData64(pPacket, 6);
    }

    sceVif1PkCloseUpkCode(pPacket);
    sceVif1PkRef(pPacket, pModels[nWhich].pModel->pObject->pData + 4, *pModels[nWhich].pModel->pObject->pData & 0xFFFF,
            0x14000000, 0x11000000, 0);
}

/*
================
BuildPackets2

The same for the main menu's models, which move and have three lights
================
*/
static void BuildPackets2(modeldata_t *pModel, sceVif1Packet *pPacket, float (*LocalScreen)[4])
{
    int i;

    sceVif1PkCnt(pPacket, 0);

    sceVif1PkAddCode(pPacket, 0x11000000);
    sceVif1PkOpenUpkCode(pPacket, 0, 108, 4, 4);

    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) LocalScreen, 4);
    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) g_LocalWorldS, 3);

    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) g_NormalLight, 3);
    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) g_LightColour, 4);

    sceVif1PkAddUpkData64(pPacket, 0x312E400000000000L);

    sceVif1PkAddUpkData64(pPacket, ((long) (char) pModel->bDoSpec << 32) | 0x512);
    {
        float *pArr = (float *) g_GifPacketBuffers;

        pArr[2] = -2062.0f;
        pArr[3] = -0.000492126f;

        sceVif1PkAddUpkData128N(pPacket, (u_long128 *) pArr, 1);
    }

    if (g_bFirstPacket) {
        static const long nRegTable2[10][2] = { { 77, 0xA0000 }, { 79, 0x3A0001B0 }, { 25, 0x700000006C00L },
                { 65, 0x1DF0000027F0000L }, { 21, 352 }, { 72, 327709 }, { 9, 5 }, { 67, 0x8000000048L },
                { 66, 68 }, { 63, 1 } };

        sceVif1PkAddUpkData64(pPacket, 0x100000000000800BL);
        sceVif1PkAddUpkData64(pPacket, 14);

        sceVif1PkAddUpkData64(pPacket, g_Flare.TIM2.PictureHeader->GsTex0);
        sceVif1PkAddUpkData64(pPacket, 7);

        for (i = 0; i < 10; i++) {
            sceVif1PkAddUpkData64(pPacket, nRegTable2[i][1]);
            sceVif1PkAddUpkData64(pPacket, nRegTable2[i][0]);
        }

        g_bFirstPacket = 0;
    } else {
        sceVif1PkAddUpkData64(pPacket, 0x1000000000008000L);
        sceVif1PkAddUpkData64(pPacket, 0);
    }

    sceVif1PkCloseUpkCode(pPacket);

    sceVif1PkRef(pPacket, pModel->pModel->pObject->pData + 4, *pModel->pModel->pObject->pData & 0xFFFF, 0x1400000E,
            0x11000000, 0);
}

/*
================
BuildScreenMat

The matrix from the model to the screen. nWhich: 0 the editors, 1 the mixer, 2 the main menu
================
*/
static void BuildScreenMat(float (*LocalScreen)[4], sceVu0FMATRIX *pAnim, int nWhich)
{
    static int bDone[3] = { 0 };
    static sceVu0FMATRIX WorldView;
    static sceVu0FMATRIX ViewScreen;
    sceVu0FMATRIX Temp;
    static const float fPlaneDist[3] = { 516.08f, 3544.37f, 442.08f };
    static const float fZDomain[3][2] = { { 300.0f, 450.0f }, { 2400.0f, 2450.0f }, { 200.0f, 730.0f } };
    static const float fZRange[3][2] = { { 10.0f, 60.0f }, { 10.0f, 510.0f }, { 30.0f, 4094.0f } };

    if (bDone[nWhich] == 0) {
        sceVu0FVECTOR camera_p = { 0.0f, 0.0f, 0.0f, 0.0f };
        sceVu0FVECTOR camera_zd = { 0.0f, 0.0f, 1.0f, 1.0f };
        sceVu0FVECTOR camera_yd = { 0.0f, -1.0f, 0.0f, 1.0f };

        sceVu0CameraMatrix(WorldView, camera_p, camera_zd, camera_yd);

        sceVu0ViewScreenMatrix(ViewScreen, fPlaneDist[nWhich], 1.032f, 1.032f, 2048.0f, 2032.0f, fZRange[nWhich][0],
                fZRange[nWhich][1], fZDomain[nWhich][0], fZDomain[nWhich][1]);

        bDone[nWhich] = 1;
    }

    if (pAnim) {
        sceVu0MulMatrix(Temp, WorldView, (float (*)[4]) pAnim);
        sceVu0MulMatrix(LocalScreen, ViewScreen, Temp);
    } else {
        sceVu0MulMatrix(LocalScreen, ViewScreen, WorldView);
    }
}

/*
================
MYsceGifPkRefLoadImage

Sony's function, except that it doesn't wait for the drawing to end
================
*/
static void MYsceGifPkRefLoadImage(sceGifPacket *pPacket, u_short bp, u_char psm, u_short bw, u_long128 *image,
        u_int size, u_int x, u_int y, u_int w, u_int h)
{
    static const u_long giftag[2] = { 0x1000000000000000L, 14 };

    sceGifPkCnt(pPacket, 0, 0, 0);
    sceGifPkOpenGifTag(pPacket, *(u_long128 *) giftag);
    sceGifPkAddGsAD(pPacket, SCE_GS_BITBLTBUF, ((long) bp << 32) | ((long) bw << 48) | ((long) psm << 56));
    sceGifPkAddGsAD(pPacket, SCE_GS_TRXPOS, ((long) x << 32) | ((long) y << 48));
    sceGifPkAddGsAD(pPacket, SCE_GS_TRXREG, w | ((long) h << 32));
    sceGifPkAddGsAD(pPacket, SCE_GS_TRXDIR, 0);
    sceGifPkCloseGifTag(pPacket);

    while (size) {
        u_int len;

        len = size > 0x7FFF ? 0x7FFF : size;
        sceGifPkCnt(pPacket, 0, 0, 0);
        {
            u_long *tag;

            tag = (u_long *) sceGifPkReserve(pPacket, 4);

            *tag = len | (2L << 58);
            tag[1] = 0;
        }

        sceGifPkRef(pPacket, image, len, 0, 0, 0);
        image = &image[len];
        size -= len;
    }
}

/*
================
IntFunc

The interrupt in the packet: starts copying the textures of the next model
================
*/
static int IntFunc(void)
{
    if (g_nCurGifBuffer > 0) {
        *D2_QWC = 0;
        *D2_TADR = (int) g_GPackets[g_nCurGifBuffer].pBase & 0xFFFFFFF;
        SYNC_ALL();
        *D2_CHCR = 5;
        SYNC_ALL();
        *D2_CHCR = 261;

        SYNC_ALL();

        g_nCurGifBuffer++;
    } else {
        scePrintf("INT error\n");
    }
    *VIF1_FBRST = 8;
    SYNC();
    ExitHandler();
    return 1;
}

/*
================
DoSizeProfile
================
*/
static void DoSizeProfile(sceVif1Packet *pPacket, int nNumGif)
{
    int i;

    g_nMaxVif1 = (unsigned int) ((int) pPacket->pCurrent - (int) pPacket->pBase) > g_nMaxVif1
            ? (int) pPacket->pCurrent - (int) pPacket->pBase : g_nMaxVif1;

    for (i = 0; i < nNumGif; i++) {
        g_nMaxGif = (unsigned int) ((int) g_GPackets[i].pCurrent - (int) g_GPackets[i].pBase) > g_nMaxGif
                ? (int) g_GPackets[i].pCurrent - (int) g_GPackets[i].pBase : g_nMaxGif;
    }
    g_nMaxNumGif = MAX(g_nMaxNumGif, nNumGif);
}

float g_fAngleConst = 0.0f;

/*
================
SetShinyMat

The matrix for the reflections. They turn slowly if the skin has them
================
*/
static void SetShinyMat(int bReset, int bDoSpec)
{
    static float fAngleZ = -1.55f;
    sceVu0FMATRIX MatZ;

    if (bReset) {
        fAngleZ = 0.0f;
    }

    if (bDoSpec) {
        if ((frame_cnt & 3) == 3) {
            fAngleZ += 0.05f;
        }
    } else {
        fAngleZ = g_fAngleConst;
    }
    if (fAngleZ < DEG2RAD(-180.0f)) {
        fAngleZ += DEG2RAD(360.0f);
    } else if (fAngleZ > DEG2RAD(180.0f)) {
        fAngleZ -= DEG2RAD(360.0f);
    }
    sceVu0UnitMatrix(g_LocalWorld);
    sceVu0RotMatrixZ(MatZ, g_LocalWorld, fAngleZ);
    sceVu0RotMatrixX(g_LocalWorld, MatZ, DEG2RAD(45.0f));
    sceVu0RotMatrixX(g_LocalWorldS, MatZ, DEG2RAD(-22.5f));

    sceVu0UnitMatrix(g_LocalWorldI);
    sceVu0RotMatrixZ(MatZ, g_LocalWorldI, fAngleZ);
    sceVu0RotMatrixX(g_LocalWorldI, MatZ, 0.0f);
}

/*
================
UnUseTexture

Frees a texture when nobody uses it any more
================
*/
static void UnUseTexture(texdata_t *pData)
{
    if (pData->nInstance > 0) {
        if (!--pData->nInstance) {
            if (pData->Alloc.vram_addr) {
                free_vram_allocation(&pData->Alloc);
            } else {
                free_main_ram(&pData->Alloc);
            }
            pData->pName = NULL;
            pData->pMapping = NULL;
        }
    }
}

/*
================
UseTexture
================
*/
static void UseTexture(texdata_t *pData)
{
    pData->nInstance++;
}

/*
================
LoadModel

Loads a model, in the user's language if it has text. Names that begin with "_" have no file
================
*/
static int LoadModel(jmlfile_t **ppModel, char *pBase, char *pName, int bPrependLang)
{
    int nSize;
    char Buffer[128];

    if (!pName) {
        return 0;
    } else {
        if (*pName == '_') {
            return 0;
        }
    }
    if (bPrependLang) {
        char *pPrep;

        switch (the_language) {
        case 1:
            pPrep = "e_";
            break;
        case 2:
            pPrep = "f_";
            break;
        case 3:
            pPrep = "g_";
            break;
        case 4:
            pPrep = "i_";
            break;
        case 5:
            pPrep = "s_";
            break;
        default:
            ASSERT(0);
        }
        sprintf(Buffer, "%s%s%s.jml", pBase, pPrep, pName);
    } else {
        sprintf(Buffer, "%s%s.jml", pBase, pName);
    }
    nSize = WadPositionFile(0, Buffer);
    if (nSize == 0) {
        return 0;
    } else {
        *ppModel = memalign(128, nSize);
        if (*ppModel) {
            WadReadFile(0, (char *) *ppModel, nSize);
            JML_FixupLoadFile(*ppModel, -(unsigned int) *ppModel);
        }

        return 1;
    }
}

/*
================
GetLoadBases

The folders for the textures and models of a group
================
*/
static void GetLoadBases(modeldata_t *pModels, int nWhich, char **ppTex, char **ppModel)
{
    if (pModels == g_AllModels) {
        if (ppModel) {
            *ppModel = "ee/Interface/";
        }
        if (ppTex) {
            if (pModels[nWhich].bGetFromSkin) {
                *ppTex = g_pMainTexRoots[g_nWhichSkin];
            } else {
                *ppTex = "ee/Interface/NoSkin/";
            }
        }
        return;
    }
    if (pModels == g_IntroModels) {
        if (ppModel) {
            *ppModel = "ee/Interface/Intro/";
        }
        if (ppTex) {
            *ppTex = NULL;
        }
        return;
    }

    if (ppModel) {
        *ppModel = "ee/Interface/Mixer/";
    }
    if (ppTex) {
        *ppTex = "ee/Interface/Mixer/Tex/";
    }
}

/*
================
LoadTexture
================
*/
static int LoadTexture(texdata_t *pData, int bTexDynamic, int *pMapping, char *pBase, char *pName)
{
    char Buffer[128];

    ASSERT(!pData->pName);
    UseTexture(pData);

    sprintf(Buffer, "%s%s.tm2", pBase, pName);
    load_image(&pData->Alloc, Buffer, bTexDynamic ? 3 : 1, NO_PREP);

    pData->pMapping = pMapping;
    pData->pName = pName;
    return 1;
}

/*
================
RenderPre

Reserves two places in the GS memory, which the textures that are copied during the drawing use in turn
================
*/
static void RenderPre(void)
{
    int i;

    memset(g_Vram, 0, sizeof(g_Vram));

    for (i = 0; i < 2; i++) {
        g_Vram[i].size = 864;
        g_Vram[i].allocation_type = 1;

        allocate_vram(&g_Vram[i], g_Vram[i].allocation_type, g_Vram[i].size);
    }
}

/*
================
EUI_NeedMainModel

Does a mode need the models of the editors?
================
*/
int EUI_NeedMainModel(int nNewMode)
{
    switch (nNewMode) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        return 1;
    case 4:
    case 17:
    case 18:
    case 19:
    case 20:
        return 0;
    }
    scePrintf("Badness here - (%s, %d)\n", "editorui.c", 997);
    return -1;
}

/*
================
EUI_InitWads

Loads the small WADs of the folders that a mode needs
================
*/
static void EUI_InitWads(int bNeedMainModel, int *pTex, int *pModel)
{
    char Buffer[128];
    char *pTexBase;
    char *pModelBase;

    if (bNeedMainModel) {
        GetLoadBases(g_AllModels, 1, &pTexBase, &pModelBase);

        if (*pModel == -1) {
            sprintf(Buffer, "%sfiles.wad", pModelBase);
            *pModel = WadMiniInit(Buffer);
        }

        if (*pTex == -1) {
            sprintf(Buffer, "%sfiles.wad", pTexBase);
            *pTex = WadMiniInit(Buffer);
        }
        return;
    }

    GetLoadBases(g_AllModels, 20, &pTexBase, &pModelBase);

    if (*pModel == -1) {
        sprintf(Buffer, "%sfiles.wad", pModelBase);
        *pModel = WadMiniInit(Buffer);
    }

    if (*pTex == -1) {
        sprintf(Buffer, "%sfiles.wad", pTexBase);
        *pTex = WadMiniInit(Buffer);
    }

    GetLoadBases(g_MixerPodModels[0], 0, &pTexBase, &pModelBase);
    if (pModel[1] == -1) {
        sprintf(Buffer, "%sfiles.wad", pModelBase);
        pModel[1] = WadMiniInit(Buffer);
    }

    if (pTex[1] == -1) {
        sprintf(Buffer, "%sfiles.wad", pTexBase);
        pTex[1] = WadMiniInit(Buffer);
    }

    GetLoadBases(g_IntroModels, 0, NULL, &pModelBase);
    if (pModel[2] == -1) {
        sprintf(Buffer, "%sfiles.wad", pModelBase);
        pModel[2] = WadMiniInit(Buffer);
    }

    GetLoadBases(g_AllModels, 1, NULL, &pModelBase);
    if (pModel[3] == -1) {
        sprintf(Buffer, "%sfiles.wad", pModelBase);
        pModel[3] = WadMiniInit(Buffer);
    }
}

/*
================
EUI_ModeChange

Frees the models and textures that the new mode doesn't need and loads those that are missing. A texture that is there
already is shared
================
*/
void EUI_ModeChange(int nNewMode)
{
    static modeldata_t *const pModels[9] = { g_AllModels, g_MixerModels, g_IntroModels, g_MixerPodModels[0],
            g_MixerPodModels[1], g_MixerPodModels[2], g_MixerPodModels[3], g_MixerPodModels[4], g_MixerPodModels[5] };
    static const int nModels[9] = { 28, 6, 18, 3, 3, 3, 3, 3, 3 };
    static texdata_t *const pTexData[9] = { g_Images, g_MixerImages, NULL, g_PodImages, g_PodImages, g_PodImages,
            g_PodImages, g_PodImages, g_PodImages };
    static const int nTexData[9] = { 200, 45, 0, 10, 10, 10, 10, 10, 10 };
    static int *const pMapping[9] = { g_nTex0Mapping[0], g_nTex0MixerMapping[0], NULL, g_nTex0PodMapping[0],
            g_nTex0PodMapping[0], g_nTex0PodMapping[0], g_nTex0PodMapping[0], g_nTex0PodMapping[0],
            g_nTex0PodMapping[0] };
    int i;
    int j;
    int k;
    int m;
    int bNeedMainModel;
    int nCurBase;
    int nNumModels;
    int nCurModels;
    int nModelWads[4];
    int nTexWads[2];

    bNeedMainModel = EUI_NeedMainModel(nNewMode);

    if (bNeedMainModel == 0) {
        BF_IconChangeSkin(0);
    } else {
        BF_IconChangeSkin(options.skin);
    }
    memset(nModelWads, -1, sizeof(nModelWads));
    memset(nTexWads, -1, sizeof(nTexWads));

    for (i = 0; i < 9; i++) {
        for (j = 0; j < nModels[i]; j++) {
            if (pModels[i][j].pModel) {
                if (pMapping[i] && (char) (pModels[i][j].bMain & 1) != bNeedMainModel) {
                    int *pMapBaseOut = &pMapping[i][j * 24];

                    for (k = 0; pMapBaseOut[k] >= 0; k++) {
                        UnUseTexture(pMapBaseOut[k] + pTexData[i]);
                    }
                    free(pModels[i][j].pModel);
                    pModels[i][j].pModel = NULL;
                }
            }
        }
    }

    for (i = nNumModels = 0; i < 9; i++) {
        for (j = 0; j < nModels[i]; j++) {
            if (!pModels[i][j].pModel && (char) (pModels[i][j].bMain & 1) == bNeedMainModel) {
                nNumModels++;
            }
        }
    }

    for (i = nCurModels = 0; i < 9; i++) {
        for (j = nCurBase = 0; j < nModels[i]; j++) {
            if (pTexData[i]) {
                nCurBase = -1;
                while (pTexData[i][++nCurBase].pName) {
                }
            }

            if (i == 0 && j == 0) {
                continue;
            }
            if (!pModels[i][j].pModel && (char) (pModels[i][j].bMain & 1) == bNeedMainModel) {
                char *pTexBase;
                char *pModelBase;
                int *pMapBaseIn;
                int bIntroText;

                pMapBaseIn = &pMapping[i][j * 24];
                bIntroText = pModels[i] == g_IntroModels && j >= 6 && j < 12;

                GetLoadBases(pModels[i], j, &pTexBase, &pModelBase);
                EUI_InitWads(bNeedMainModel, nTexWads, nModelWads);

                if (LoadModel(&pModels[i][j].pModel, pModelBase, pModels[i][j].pName, bIntroText)) {
                    for (k = 0; k < pModels[i][j].pModel->pTexList->nTextures; k++) {
                        for (m = 0; m < nTexData[i]; m++) {
                            if (pTexData[i][m].pName) {
                                if (!strcmp(pTexData[i][m].pName, pModels[i][j].pModel->pTexList->ppTextures[k])) {
                                    pMapBaseIn[k] = m;
                                    m = -1;
                                    break;
                                }
                            }
                        }

                        if (m < 0) {
                            continue;
                        }
                        if (LoadTexture(nCurBase + pTexData[i], (char) pModels[i][j].bTexDynamic, &pMapBaseIn[k],
                                pTexBase, pModels[i][j].pModel->pTexList->ppTextures[k])) {
                            pMapBaseIn[k] = nCurBase;
                            while (pTexData[i][++nCurBase].pName) {
                            }
                        }
                    }
                }

                update_progress_bar_sub_value(nCurModels++ * 100 / nNumModels);
            }
        }
    }

    for (i = 0; i < 4; i++) {
        WadMiniExit(&nModelWads[i]);
    }
    for (i = 0; i < 2; i++) {
        WadMiniExit(&nTexWads[i]);
    }
}

/*
================
EUI_Init
================
*/
void EUI_Init(void)
{
    int i;

    VU1_AddCode(&eui_micro, eVuEditor);
    VU1_AddCode((u_int *) &intro_micro, eVuIntro);

    *D_PCR = 2;

    g_nIntHandle = AddIntcHandler(5, IntFunc, -1);
    if (g_nIntHandle < 0) {
        scePrintf("Error adding VIF1 interrupt handler\n");
    } else {
        EnableIntc(5);
    }
    memset(&g_Flare, 0, sizeof(g_Flare));
    memset(g_Images, 0, sizeof(g_Images));
    memset(g_PodImages, 0, sizeof(g_PodImages));
    memset(g_MixerImages, 0, sizeof(g_MixerImages));

    memset(g_nTex0Mapping, 255, sizeof(g_nTex0Mapping));
    memset(g_nTex0PodMapping, 255, sizeof(g_nTex0PodMapping));
    memset(g_nTex0MixerMapping, 255, sizeof(g_nTex0MixerMapping));

    memset(g_fCurOffset, 0, sizeof(g_fCurOffset));
    memset(g_fPodOffset, 0, sizeof(g_fPodOffset));
    memset(g_fDiscOffset, 0, sizeof(g_fDiscOffset));

    g_fCurOffset[17][0] = -360.0f;
    SetShinyMat(1, 1);
    {
        char Buffer[128];

        g_nWhichSkin = options.skin;
        free_vram_allocation(&pointer_gfx);
        sprintf(Buffer, opt_interface_pointer_files[options.pointer], "");
        load_image(&pointer_gfx, Buffer, 2, NORM_PREP);
    }

    init_pointer_gfx();
    load_image(&g_Flare, "ee/Interface/BaseTex/Flare.tm2", 2, NO_PREP);

    for (i = 0; i < 2; i++) {
        LoadModel(&g_DoughnutModels[i].pModel, "ee/Interface/Doughnut/", g_DoughnutModels[i].pName, 0);
    }
    BuildScreenMat(g_LocalScreen, NULL, 0);
    BuildScreenMat(g_MixerLocalScreen, NULL, 1);
}

/*
================
AddDynamic

Adds a model whose textures are copied during the drawing. Returns where the interrupt is, for the last one doesn't need
it
================
*/
static unsigned int *AddDynamic(sceVif1Packet *pPacket, modeldata_t *pModels, int nWhich, int *pCurBuf,
        texdata_t *pData, int *pMapping)
{
    int j;
    int k;
    int nBase;
    unsigned int *pLastVifI;

    j = ++*pCurBuf & 1;

    if (*pCurBuf >= 9) {
        static int bOnce = 0;

        if (bOnce == 0) {
            scePrintf("Array overflow here (%s, %d)\n", "editorui.c", bOnce++ + 1299);
        }
        (*pCurBuf)--;
    }

    sceVif1PkCnt(pPacket, 0);
    sceVif1PkAddCode(pPacket, 0x13000000);

    sceVif1PkAddCode(pPacket, 0);
    sceVif1PkAddCode(pPacket, 0x80000000);
    sceVif1PkAddCode(pPacket, 0);
    pLastVifI = pPacket->pCurrent;

    sceGifPkInit(&g_GPackets[*pCurBuf], (u_long128 *) ((int) &g_GifPacketBuffers[*pCurBuf] | 0x20000000));
    sceGifPkReset(&g_GPackets[*pCurBuf]);

    for (k = nBase = 0; k < pModels[nWhich].pModel->pTexList->nTextures; k++) {
        VRAM_ALLOCATION *pAlloc;
        sceGsTex0 *pTex0;

        pAlloc = &pData[pMapping[k]].Alloc;
        pTex0 = (sceGsTex0 *) &pAlloc->TIM2.PictureHeader->GsTex0;

        pTex0->TBP0 = (unsigned int) (g_Vram[j].vram_addr + nBase);
        pTex0->CBP = (unsigned int) (pTex0->TBP0 + (pAlloc->TIM2.PictureHeader->ImageSize >> 8));

        MYsceGifPkRefLoadImage(&g_GPackets[*pCurBuf], pTex0->TBP0, pTex0->PSM,
                pAlloc->TIM2.PictureHeader->ImageWidth >> 6, (u_long128 *) *pAlloc->TIM2.PictureData,
                pAlloc->TIM2.PictureHeader->ImageSize >> 4, 0, 0, pAlloc->TIM2.PictureHeader->ImageWidth,
                pAlloc->TIM2.PictureHeader->ImageHeight);

        if (pAlloc->TIM2.ClutData) {
            int nWidth;
            int nHeight;

            if (pAlloc->TIM2.PictureHeader->ClutColors == 16) {
                nWidth = 8;
                nHeight = 2;
            } else {
                nWidth = 16;
                nHeight = 16;
            }

            MYsceGifPkRefLoadImage(&g_GPackets[*pCurBuf], pTex0->CBP, pTex0->CPSM, 1,
                    (u_long128 *) *pAlloc->TIM2.ClutData, pAlloc->TIM2.PictureHeader->ClutSize >> 4, 0, 0,
                    nWidth, nHeight);
        }

        nBase += (pAlloc->TIM2.PictureHeader->ImageSize + pAlloc->TIM2.PictureHeader->ClutSize) >> 8;

        ASSERT(nBase <= g_Vram[0].size);
    }
    {
        static const u_long nGifTag[2] __attribute__((aligned(16))) = { 0x1000000000008000L, 14 };

        sceGifPkCnt(&g_GPackets[*pCurBuf], 0, 0, 0);
        sceGifPkOpenGifTag(&g_GPackets[*pCurBuf], *(u_long128 *) nGifTag);
        sceGifPkAddGsAD(&g_GPackets[*pCurBuf], SCE_GS_TEXFLUSH, 1);
        sceGifPkCloseGifTag(&g_GPackets[*pCurBuf]);
    }

    sceGifPkEnd(&g_GPackets[*pCurBuf], 0, 0, 0);
    sceGifPkTerminate(&g_GPackets[*pCurBuf]);

    if (*pCurBuf >= 10) {
        scePrintf("Array overflow here (%s, %d)\n", "editorui.c", 1378);
    }
    ASSERT((int) g_GPackets[*pCurBuf].pCurrent - (int) g_GPackets[*pCurBuf].pBase < 6144U);
    if (pModels == g_AllModels) {
        BuildPackets(pModels, nWhich, pPacket, g_LocalScreen);
    } else {
        BuildPackets(pModels, nWhich, pPacket, g_MixerLocalScreen);
    }
    return pLastVifI;
}

/*
================
EUI_dma_wait
================
*/
int EUI_dma_wait(void)
{
    return (*D1_CHCR & 0x1000) || (*VIF1_STAT & 0xF);
}

/*
================
EUI_ShowInterface

Draws the models whose bits are set, and waits until the VU has done them. The sound thread runs meanwhile
================
*/
void EUI_ShowInterface(unsigned long nBitField)
{
    int i;
    int m;
    sceVif1Packet VPacket;
    unsigned int *pLastVifI;

    if (nBitField == 0) {
        return;
    } else if (nBitField & 0x20000000) {
        EUI_ShowMixer(nBitField);
        return;
    } else if (nBitField & 0x40000000) {
        EUI_ShowIntro();
        return;
    }
    SetShinyMat(0, current_mode && !(current_mode != 19 && g_bNoSkinSpec[g_nWhichSkin]));
    SYNC_PATH("editorui.c", 1421);
    g_bFirstPacket = 1;
    pLastVifI = NULL;

    RenderPre();

    sceVif1PkInit(&VPacket, (u_long128 *) ((int) g_Vif1PacketBuffer | 0x20000000));
    sceVif1PkReset(&VPacket);

    for (i = 0; i < 28; i++) {
        if (!g_AllModels[i].pModel || !((1L << i) & nBitField) || (char) g_AllModels[i].bTexDynamic != 0) {
            continue;
        }
        BuildPackets(g_AllModels, i, &VPacket, g_LocalScreen);
    }

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, 0x11000000);

    for (i = 0, m = -1; i < 28; i++) {
        if (!g_AllModels[i].pModel || !((1L << i) & nBitField) || (char) g_AllModels[i].bTexDynamic == 0) {
            continue;
        }
        pLastVifI = AddDynamic(&VPacket, g_AllModels, i, &m, g_Images, g_nTex0Mapping[i]);

        if (!pLastVifI) {
            break;
        }
    }

    if (pLastVifI) {
        pLastVifI[-2] = 0;
    }
    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    ASSERT((int) VPacket.pCurrent - (int) VPacket.pBase < 7168U);
    *GIF_MODE |= 4;

    if (m >= 0) {
        *D2_QWC = 0;
        *D2_TADR = (int) g_GPackets[0].pBase & 0xFFFFFFF;
        SYNC_ALL();
        *D2_CHCR = 261;

        SYNC_ALL();

        g_nCurGifBuffer = 1;
    }

    g_nTimes[1] = *T1_COUNT;

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;

    SYNC_ALL();

    set_ctrl_sleep_function(EUI_dma_wait);

    WakeupThread(ControlThreadID);
    set_ctrl_sleep_function(NULL);

    WAIT_COP0();

    g_nTimes[1] = *T1_COUNT - g_nTimes[1];

    SYNC_PATH("editorui.c", 1512);
    DoSizeProfile(&VPacket, m + 1);
    g_nCurGifBuffer = -1;

    Release_image(g_Vram);
    Release_image(&g_Vram[1]);

    *GIF_MODE &= ~4;
}

/*
================
EUI_ShowMixer
================
*/
static void EUI_ShowMixer(long nBitField)
{
    int i;
    int j;
    int m;
    sceVif1Packet VPacket;
    unsigned int *pLastVifI;

    SetShinyMat(0, 1);
    SYNC_PATH("editorui.c", 1535);
    g_bFirstPacket = 1;
    pLastVifI = NULL;

    RenderPre();

    sceVif1PkInit(&VPacket, (u_long128 *) ((int) g_Vif1PacketBuffer | 0x20000000));
    sceVif1PkReset(&VPacket);

    for (i = 0; i < 6; i++) {
        for (j = 0; j < 3; j++) {
            if (!g_MixerPodModels[i][j].pModel || (char) g_MixerPodModels[i][j].bTexDynamic != 0) {
                continue;
            }
            BuildPackets(g_MixerPodModels[i], j, &VPacket, g_MixerLocalScreen);
        }
    }

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, 0x11000000);

    for (i = 0, m = -1; i < 6; i++) {
        if (!g_MixerModels[i].pModel || !((g_nMixerMask >> i) & 1)) {
            continue;
        }
        pLastVifI = AddDynamic(&VPacket, g_MixerModels, i, &m, g_MixerImages, g_nTex0MixerMapping[i]);

        if (!pLastVifI) {
            break;
        }
    }

    for (i = 0; i < 6; i++) {
        int j;

        for (j = 0; j < 3; j++) {
            if (!g_MixerPodModels[i][j].pModel || (char) g_MixerPodModels[i][j].bTexDynamic == 0) {
                continue;
            }
            pLastVifI = AddDynamic(&VPacket, g_MixerPodModels[i], j, &m, g_PodImages, g_nTex0PodMapping[j]);

            ASSERT(pLastVifI);
            if (!pLastVifI) {
                i = 6;
                break;
            }
        }
    }

    if (pLastVifI) {
        pLastVifI[-2] = 0;
    }
    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    ASSERT((int) VPacket.pCurrent - (int) VPacket.pBase < 7168U);
    *GIF_MODE |= 4;

    if (m >= 0) {
        *D2_QWC = 0;
        *D2_TADR = (int) g_GPackets[0].pBase & 0xFFFFFFF;
        SYNC_ALL();
        *D2_CHCR = 261;

        SYNC_ALL();

        g_nCurGifBuffer = 1;
    }

    g_nTimes[1] = *T1_COUNT;

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;

    SYNC_ALL();

    set_ctrl_sleep_function(EUI_dma_wait);

    WakeupThread(ControlThreadID);
    set_ctrl_sleep_function(NULL);

    WAIT_COP0();

    g_nTimes[1] = *T1_COUNT - g_nTimes[1];

    SYNC_PATH("editorui.c", 1652);
    DoSizeProfile(&VPacket, m + 1);
    g_nCurGifBuffer = -1;

    Release_image(g_Vram);
    Release_image(&g_Vram[1]);

    *GIF_MODE &= ~4;
}

/*
================
EUI_ShowDoughnut
================
*/
void EUI_ShowDoughnut(void)
{
    int i;
    sceVif1Packet VPacket;

    if (!current_doughnut) {
        return;
    }
    SetShinyMat(0, 1);
    SYNC_PATH("editorui.c", 1676);
    g_bFirstPacket = 1;

    g_fDoughnutPos[0] = current_doughnut->nCentreX - 320;
    g_fDoughnutPos[1] = current_doughnut->nCentreY - 240;

    sceVif1PkInit(&VPacket, (u_long128 *) ((int) g_Vif1PacketBuffer | 0x20000000));
    sceVif1PkReset(&VPacket);

    for (i = 0; i < 2; i++) {
        jmlfile_t *pCurModel;

        pCurModel = g_DoughnutModels[i].pModel;

        if (!pCurModel) {
            continue;
        }
        BuildPackets(g_DoughnutModels, i, &VPacket, g_LocalScreen);
    }

    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;
    SYNC_ALL();
    WAIT_COP0();

    SYNC_PATH("editorui.c", 1718);
}

/*
================
EUI_ShowIntro
================
*/
static void EUI_ShowIntro(void)
{
    int i;
    sceVif1Packet VPacket;
    sceVu0FMATRIX NormalLight;

    SetShinyMat(0, 1);
    SYNC_PATH("editorui.c", 1732);
    g_bFirstPacket = 1;

    sceVu0NormalLightMatrix(NormalLight, g_Light0, g_Light1, g_Light2);
    sceVu0LightColorMatrix(g_LightColour, g_Colour0, g_Colour1, g_Colour2, g_Ambient);

    sceVif1PkInit(&VPacket, (u_long128 *) ((int) g_Vif1PacketBuffer | 0x20000000));
    sceVif1PkReset(&VPacket);

    for (i = 0; i < 18; i++) {
        modeldata_t *pCurModel;

        if (i < 12) {
            pCurModel = &g_IntroModels[i];
        } else {
            int nIdx;

            nIdx = (g_nIntroMap[i - 12] + g_nIntroMode) % 6 + 12;
            pCurModel = &g_IntroModels[nIdx];
        }

        if (i >= 6 && i < 12) {
            sceVu0LightColorMatrix(g_LightColour, g_White, g_White, g_White, g_Ambient);
        } else {
            sceVu0LightColorMatrix(g_LightColour, g_Colour0, g_Colour1, g_Colour2, g_Ambient);
        }
        if (pCurModel->pModel) {
            sceVu0FMATRIX Anim;
            sceVu0FMATRIX AnimLocalScreen;
            int nFrame;

            nFrame = MIN(pCurModel->pModel->pMotion2->nFrames - 1, g_nIntroFrame);

            memcpy(Anim, &pCurModel->pModel->pMotion2->pEAnim[nFrame], sizeof(Anim));

            sceVu0NormalLightMatrix(NormalLight, g_Light0, g_Light1, g_Light2);
            sceVu0MulMatrix(g_NormalLight, NormalLight, Anim);

            BuildScreenMat(AnimLocalScreen, &Anim, 2);
            BuildPackets2(pCurModel, &VPacket, AnimLocalScreen);
        }
    }

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, 0x11000000);

    sceVif1PkOpenDirectCode(&VPacket, 0);
    sceVif1PkAddDataN(&VPacket, (unsigned int *) g_ZOn, 8);
    sceVif1PkCloseDirectCode(&VPacket);

    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;
    SYNC_ALL();
    WAIT_COP0();

    SYNC_PATH("editorui.c", 1808);
}

/*
================
EUI_Exit
================
*/
void EUI_Exit(void)
{
    int i;
    int j;

    free_vram_allocation(&g_Flare);
    for (i = 0; i < 200; i++) {
        free_vram_allocation(&g_Images[i].Alloc);
    }
    for (i = 0; i < 10; i++) {
        free_vram_allocation(&g_PodImages[i].Alloc);
    }
    for (i = 0; i < 45; i++) {
        free_vram_allocation(&g_MixerImages[i].Alloc);
    }
    for (i = 0; i < 28; i++) {
        if (g_AllModels[i].pModel) {
            free(g_AllModels[i].pModel);
            g_AllModels[i].pModel = NULL;
        }
    }
    for (i = 0; i < 6; i++) {
        if (g_MixerModels[i].pModel) {
            free(g_MixerModels[i].pModel);
            g_MixerModels[i].pModel = NULL;
        }
    }
    for (i = 0; i < 2; i++) {
        if (g_DoughnutModels[i].pModel) {
            free(g_DoughnutModels[i].pModel);
            g_DoughnutModels[i].pModel = NULL;
        }
    }
    for (i = 0; i < 18; i++) {
        if (g_IntroModels[i].pModel) {
            free(g_IntroModels[i].pModel);
            g_IntroModels[i].pModel = NULL;
        }
    }
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 3; j++) {
            if (g_MixerPodModels[i][j].pModel) {
                free(g_MixerPodModels[i][j].pModel);
                g_MixerPodModels[i][j].pModel = NULL;
            }
        }
    }

    DisableIntc(5);
    RemoveIntcHandler(5, g_nIntHandle);

    g_nWhichSkin = -1;
    g_nIntHandle = -1;
}
