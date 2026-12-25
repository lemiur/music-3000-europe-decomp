// video_vu.c -- draws a layer of the video as a grid of triangles, which programs on the VU1 bend: sphere, lens,
// explosion, twirl, wave The parameters fParam1 and fParam2 of g_pVidFuncs mean something else for each effect.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define D1_CHCR    ((volatile u_int *) 0x10009000)
#define D1_QWC     ((volatile u_int *) 0x10009020)
#define D1_TADR    ((volatile u_int *) 0x10009030)
#define D_STAT     ((volatile u_int *) 0x1000E010)

enum {
    SCE_GP_PATH1,
    SCE_GP_PATH2,
    SCE_GP_PATH3
};

static void VV_GeneralPack(sceVif1Packet *pPacket, int nCode, unsigned int nBaseAddr, float fLeft, float fTop,
        float fRight, float fBottom, int nWidth, int nHeight, float fBaseU, float fBaseV, float fCornerU,
        float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal, int nRotZ);
static void VV_DrawMorphSphere(float fLeft, float fTop, float fRight, float fBottom, int nDummy1, int nDummy2,
        float fBaseU, float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour,
        unsigned int nZVal, int nRotZ, float fMorphVal, float fDummy1, int bTex);
static void VV_DrawLens(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fRadius, float fScale, int bTex);
static void VV_DrawExplodeGrav(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight,
        float fBaseU, float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour,
        unsigned int nZVal, int nRotZ, float fExpAmt, float fGravity, int bTex);
static void VV_DrawSprites(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fExpAmt, float fDummy1, int bTex);
static void VV_DrawMosaic(float fLeft, float fTop, float fRight, float fBottom, int nDummy1, int nDummy2, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fMosU, float fMosV, int bTex);
static void VV_DrawTwirl(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fRadius, float fRotate, int bTex);
static void VV_DrawWave(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fAmpX, float fAmpY, int bTex);

static const float g_SphereCoords[] = {
    0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f,
    -1.0f, 0.0f, -1.0f, 0.0f, -1.0f, -0.30902f, -0.95106f, -0.29389f, -0.95106f, -0.25f, -0.95106f, -0.18164f,
    -0.95106f, -0.09549f, -0.95106f, 0.0f, -0.95106f, 0.09549f, -0.95106f, 0.18163f, -0.95106f, 0.25f, -0.95106f,
    0.29389f, -0.95106f, 0.30902f, -0.95106f, -0.58779f, -0.80902f, -0.55902f, -0.80902f, -0.47553f, -0.80902f,
    -0.34549f, -0.80902f, -0.18163f, -0.80902f, 0.0f, -0.80902f, 0.18164f, -0.80902f, 0.34549f, -0.80902f,
    0.47553f, -0.80902f, 0.55902f, -0.80902f, 0.58779f, -0.80902f, -0.80902f, -0.58779f, -0.76942f, -0.58779f,
    -0.65451f, -0.58779f, -0.47553f, -0.58779f, -0.25f, -0.58779f, 0.0f, -0.58779f, 0.25f, -0.58779f, 0.47553f,
    -0.58779f, 0.65451f, -0.58779f, 0.76942f, -0.58779f, 0.80902f, -0.58779f, -0.95106f, -0.30901f, -0.90451f,
    -0.30901f, -0.76942f, -0.30901f, -0.55902f, -0.30901f, -0.29389f, -0.30901f, 0.0f, -0.30901f, 0.2939f,
    -0.30901f, 0.55901f, -0.30901f, 0.76942f, -0.30901f, 0.90451f, -0.30901f, 0.95106f, -0.30901f, -1.0f, 0.0f,
    -0.95106f, 0.0f, -0.80902f, 0.0f, -0.58779f, 0.0f, -0.30901f, 0.0f, 0.0f, 0.0f, 0.30902f, 0.0f, 0.58778f, 0.0f,
    0.80901f, 0.0f, 0.95106f, 0.0f, 1.0f, 0.0f, -0.95106f, 0.30902f, -0.90451f, 0.30902f, -0.76942f, 0.30902f,
    -0.55902f, 0.30902f, -0.29389f, 0.30902f, 0.0f, 0.30902f, 0.2939f, 0.30902f, 0.55901f, 0.30902f, 0.76942f,
    0.30902f, 0.90451f, 0.30902f, 0.95106f, 0.30902f, -0.80902f, 0.58778f, -0.76942f, 0.58778f, -0.65451f,
    0.58778f, -0.47553f, 0.58778f, -0.25f, 0.58778f, 0.0f, 0.58778f, 0.25f, 0.58778f, 0.47553f, 0.58778f, 0.65451f,
    0.58778f, 0.76942f, 0.58778f, 0.80902f, 0.58778f, -0.58779f, 0.80901f, -0.55902f, 0.80901f, -0.47553f,
    0.80901f, -0.34549f, 0.80901f, -0.18164f, 0.80901f, 0.0f, 0.80901f, 0.18164f, 0.80901f, 0.34549f, 0.80901f,
    0.47553f, 0.80901f, 0.55902f, 0.80901f, 0.58779f, 0.80901f, -0.30902f, 0.95106f, -0.2939f, 0.95106f, -0.25f,
    0.95106f, -0.18164f, 0.95106f, -0.09549f, 0.95106f, 0.0f, 0.95106f, 0.09549f, 0.95106f, 0.18164f, 0.95106f,
    0.25f, 0.95106f, 0.2939f, 0.95106f, 0.30902f, 0.95106f, -0.0f, 1.0f, -0.0f, 1.0f, -0.0f, 1.0f, -0.0f, 1.0f,
    -0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, -1.0f
};
static const float g_SinCosTable[512] __attribute__((aligned(128))) = {
    0.0f, 1.0f, 0.02454f, 0.9997f, 0.04907f, 0.9988f, 0.07356f, 0.99729f, 0.09802f, 0.99518f, 0.12241f, 0.99248f,
    0.14673f, 0.98918f, 0.17096f, 0.98528f, 0.19509f, 0.98079f, 0.2191f, 0.9757f, 0.24298f, 0.97003f, 0.26671f,
    0.96378f, 0.29028f, 0.95694f, 0.31368f, 0.94953f, 0.33689f, 0.94154f, 0.3599f, 0.93299f, 0.38268f, 0.92388f,
    0.40524f, 0.91421f, 0.42756f, 0.90399f, 0.44961f, 0.89322f, 0.4714f, 0.88192f, 0.4929f, 0.87009f, 0.5141f,
    0.85773f, 0.535f, 0.84485f, 0.55557f, 0.83147f, 0.57581f, 0.81758f, 0.5957f, 0.80321f, 0.61523f, 0.78835f,
    0.63439f, 0.77301f, 0.65317f, 0.75721f, 0.67156f, 0.74095f, 0.68954f, 0.72425f, 0.70711f, 0.70711f, 0.72425f,
    0.68954f, 0.74095f, 0.67156f, 0.75721f, 0.65317f, 0.77301f, 0.63439f, 0.78835f, 0.61523f, 0.80321f, 0.5957f,
    0.81758f, 0.57581f, 0.83147f, 0.55557f, 0.84485f, 0.535f, 0.85773f, 0.5141f, 0.87009f, 0.4929f, 0.88192f,
    0.4714f, 0.89322f, 0.44961f, 0.90399f, 0.42756f, 0.91421f, 0.40524f, 0.92388f, 0.38268f, 0.93299f, 0.3599f,
    0.94154f, 0.33689f, 0.94953f, 0.31368f, 0.95694f, 0.29028f, 0.96378f, 0.26671f, 0.97003f, 0.24298f, 0.9757f,
    0.2191f, 0.98079f, 0.19509f, 0.98528f, 0.17096f, 0.98918f, 0.14673f, 0.99248f, 0.12241f, 0.99518f, 0.09802f,
    0.99729f, 0.07356f, 0.9988f, 0.04907f, 0.9997f, 0.02454f, 1.0f, -0.0f, 0.9997f, -0.02454f, 0.9988f, -0.04907f,
    0.99729f, -0.07356f, 0.99518f, -0.09802f, 0.99248f, -0.12241f, 0.98918f, -0.14673f, 0.98528f, -0.17096f,
    0.98079f, -0.19509f, 0.9757f, -0.2191f, 0.97003f, -0.24298f, 0.96378f, -0.26671f, 0.95694f, -0.29028f,
    0.94953f, -0.31368f, 0.94154f, -0.33689f, 0.93299f, -0.3599f, 0.92388f, -0.38268f, 0.91421f, -0.40524f,
    0.90399f, -0.42756f, 0.89322f, -0.44961f, 0.88192f, -0.4714f, 0.87009f, -0.4929f, 0.85773f, -0.5141f, 0.84485f,
    -0.535f, 0.83147f, -0.55557f, 0.81758f, -0.57581f, 0.80321f, -0.5957f, 0.78835f, -0.61523f, 0.77301f,
    -0.63439f, 0.75721f, -0.65317f, 0.74095f, -0.67156f, 0.72425f, -0.68954f, 0.70711f, -0.70711f, 0.68954f,
    -0.72425f, 0.67156f, -0.74095f, 0.65317f, -0.75721f, 0.63439f, -0.77301f, 0.61523f, -0.78835f, 0.5957f,
    -0.80321f, 0.57581f, -0.81758f, 0.55557f, -0.83147f, 0.535f, -0.84485f, 0.5141f, -0.85773f, 0.4929f, -0.87009f,
    0.4714f, -0.88192f, 0.44961f, -0.89322f, 0.42755f, -0.90399f, 0.40524f, -0.91421f, 0.38268f, -0.92388f,
    0.35989f, -0.93299f, 0.33689f, -0.94154f, 0.31368f, -0.94953f, 0.29028f, -0.95694f, 0.26671f, -0.96378f,
    0.24298f, -0.97003f, 0.2191f, -0.9757f, 0.19509f, -0.98079f, 0.17096f, -0.98528f, 0.14673f, -0.98918f,
    0.12241f, -0.99248f, 0.09802f, -0.99518f, 0.07356f, -0.99729f, 0.04907f, -0.9988f, 0.02454f, -0.9997f, -0.0f,
    -1.0f, -0.02454f, -0.9997f, -0.04907f, -0.9988f, -0.07356f, -0.99729f, -0.09802f, -0.99518f, -0.12241f,
    -0.99248f, -0.14673f, -0.98918f, -0.17096f, -0.98528f, -0.19509f, -0.98079f, -0.2191f, -0.9757f, -0.24298f,
    -0.97003f, -0.26671f, -0.96378f, -0.29028f, -0.95694f, -0.31368f, -0.94953f, -0.33689f, -0.94154f, -0.3599f,
    -0.93299f, -0.38268f, -0.92388f, -0.40524f, -0.91421f, -0.42756f, -0.90399f, -0.44961f, -0.89322f, -0.4714f,
    -0.88192f, -0.4929f, -0.87009f, -0.5141f, -0.85773f, -0.535f, -0.84485f, -0.55557f, -0.83147f, -0.57581f,
    -0.81758f, -0.5957f, -0.80321f, -0.61523f, -0.78835f, -0.63439f, -0.77301f, -0.65317f, -0.75721f, -0.67156f,
    -0.74095f, -0.68954f, -0.72425f, -0.70711f, -0.70711f, -0.72425f, -0.68954f, -0.74095f, -0.67156f, -0.75721f,
    -0.65317f, -0.77301f, -0.63439f, -0.78835f, -0.61523f, -0.80321f, -0.5957f, -0.81759f, -0.57581f, -0.83147f,
    -0.55557f, -0.84485f, -0.535f, -0.85773f, -0.5141f, -0.87009f, -0.4929f, -0.88192f, -0.4714f, -0.89322f,
    -0.44961f, -0.90399f, -0.42755f, -0.91421f, -0.40524f, -0.92388f, -0.38268f, -0.93299f, -0.35989f, -0.94154f,
    -0.33689f, -0.94953f, -0.31368f, -0.95694f, -0.29028f, -0.96378f, -0.26671f, -0.97003f, -0.24298f, -0.9757f,
    -0.2191f, -0.98079f, -0.19509f, -0.98528f, -0.17096f, -0.98918f, -0.14673f, -0.99248f, -0.12241f, -0.99518f,
    -0.09802f, -0.99729f, -0.07356f, -0.9988f, -0.04907f, -0.9997f, -0.02454f, -1.0f, 0.0f, -0.9997f, 0.02454f,
    -0.9988f, 0.04907f, -0.99729f, 0.07357f, -0.99518f, 0.09802f, -0.99248f, 0.12241f, -0.98918f, 0.14673f,
    -0.98528f, 0.17096f, -0.98079f, 0.19509f, -0.9757f, 0.2191f, -0.97003f, 0.24298f, -0.96378f, 0.26671f,
    -0.95694f, 0.29029f, -0.94953f, 0.31368f, -0.94154f, 0.33689f, -0.93299f, 0.3599f, -0.92388f, 0.38268f,
    -0.91421f, 0.40524f, -0.90399f, 0.42756f, -0.89322f, 0.44961f, -0.88192f, 0.4714f, -0.87009f, 0.4929f,
    -0.85773f, 0.5141f, -0.84485f, 0.535f, -0.83147f, 0.55557f, -0.81758f, 0.57581f, -0.80321f, 0.5957f, -0.78835f,
    0.61523f, -0.77301f, 0.63439f, -0.75721f, 0.65317f, -0.74095f, 0.67156f, -0.72425f, 0.68954f, -0.70711f,
    0.70711f, -0.68954f, 0.72425f, -0.67156f, 0.74095f, -0.65317f, 0.75721f, -0.63439f, 0.77301f, -0.61523f,
    0.78835f, -0.5957f, 0.80321f, -0.57581f, 0.81759f, -0.55557f, 0.83147f, -0.535f, 0.84485f, -0.5141f, 0.85773f,
    -0.4929f, 0.87009f, -0.4714f, 0.88192f, -0.44961f, 0.89322f, -0.42755f, 0.90399f, -0.40524f, 0.91421f,
    -0.38268f, 0.92388f, -0.35989f, 0.93299f, -0.33689f, 0.94154f, -0.31368f, 0.94953f, -0.29028f, 0.95694f,
    -0.26671f, 0.96378f, -0.24298f, 0.97003f, -0.2191f, 0.9757f, -0.19509f, 0.98079f, -0.17096f, 0.98528f,
    -0.14673f, 0.98918f, -0.12241f, 0.99248f, -0.09802f, 0.99518f, -0.07356f, 0.99729f, -0.04907f, 0.9988f,
    -0.02454f, 0.9997f
};
static const float g_SinTable[128] = {
    0.0f, 0.04907f, 0.09802f, 0.14673f, 0.19509f, 0.24298f, 0.29028f, 0.33689f, 0.38268f, 0.42756f, 0.4714f,
    0.5141f, 0.55557f, 0.5957f, 0.63439f, 0.67156f, 0.70711f, 0.74095f, 0.77301f, 0.80321f, 0.83147f, 0.85773f,
    0.88192f, 0.90399f, 0.92388f, 0.94154f, 0.95694f, 0.97003f, 0.98079f, 0.98918f, 0.99518f, 0.9988f, 1.0f,
    0.9988f, 0.99518f, 0.98918f, 0.98079f, 0.97003f, 0.95694f, 0.94154f, 0.92388f, 0.90399f, 0.88192f, 0.85773f,
    0.83147f, 0.80321f, 0.77301f, 0.74095f, 0.70711f, 0.67156f, 0.63439f, 0.5957f, 0.55557f, 0.5141f, 0.4714f,
    0.42756f, 0.38268f, 0.33689f, 0.29028f, 0.24298f, 0.19509f, 0.14673f, 0.09802f, 0.04907f, 0.0f, -0.04907f,
    -0.09802f, -0.14673f, -0.19509f, -0.24298f, -0.29028f, -0.33689f, -0.38268f, -0.42756f, -0.4714f, -0.5141f,
    -0.55557f, -0.5957f, -0.63439f, -0.67156f, -0.70711f, -0.74095f, -0.77301f, -0.80321f, -0.83147f, -0.85773f,
    -0.88192f, -0.90399f, -0.92388f, -0.94154f, -0.95694f, -0.97003f, -0.98079f, -0.98918f, -0.99518f, -0.9988f,
    -1.0f, -0.9988f, -0.99518f, -0.98918f, -0.98079f, -0.97003f, -0.95694f, -0.94154f, -0.92388f, -0.90399f,
    -0.88192f, -0.85773f, -0.83147f, -0.80321f, -0.77301f, -0.74095f, -0.70711f, -0.67156f, -0.63439f, -0.5957f,
    -0.55557f, -0.5141f, -0.4714f, -0.42756f, -0.38268f, -0.33689f, -0.29028f, -0.24298f, -0.19509f, -0.14673f,
    -0.09802f, -0.04907f
};
static u_long g_TileInit[12] = {
    0x1000000000000005L, 14, 0x624017100L, 7, 328032, 77, 0x10A0001B0L, 79, 0xEF0000013F0000L, 65, 0x700000006C00L,
    25
};
static u_long g_TileSwitch[8] = { 0x1000000000000003L, 14, 0x624016C00L, 7, 328072, 77, 1, 63 };
static u_long g_TileExit[4] = { 0x1000000000008001L, 14, 1, 63 };
static QWdata g_ConvBuffer[3];
static QWdata g_GifTag;
static sceVu0FMATRIX g_Mat;
static u_long128 Aaaarrgh[1024];
static u_long128 Aaaarrgh2[1024];

/*
================
VV_Init
================
*/
void VV_Init(void)
{
    VU1_AddCode(&video_micro_a, eVuVideoA);
    VU1_AddCode((u_int *) &video_micro_b, eVuVideoB);
    VU1_AddCode((u_int *) &video_micro_c, eVuVideoC);
    VU1_AddCode((u_int *) &video_micro_d, eVuVideoD);
    VU1_AddCode((u_int *) &video_micro_e, eVuVideoE);
}

/*
================
BuildFXMat

The matrix that turns the layer around its centre
================
*/
static void BuildFXMat(float fLeft, float fTop, float fRight, float fBottom, int nRotZ)
{
    sceVu0FVECTOR Offs;
    sceVu0FMATRIX OffMat1;
    sceVu0FMATRIX OffMat2;
    float fRot;

    fRot = nRotZ;

    if (fRot > 180.0f) {
        fRot -= 360.0f;
    } else if (fRot < -180.0f) {
        fRot += 360.0f;
    }
    fRot *= 0.017453292519943295;

    Offs[0] = -((fRight + fLeft) * 0.5f) - 1728.0f;
    Offs[1] = -((fBottom + fTop) * 0.5f) - 1792.0f;
    Offs[2] = 0.0f;
    Offs[3] = 0.0f;

    sceVu0UnitMatrix(g_Mat);
    sceVu0UnitMatrix(OffMat1);
    sceVu0UnitMatrix(OffMat2);

    sceVu0TransMatrix(OffMat1, OffMat1, Offs);

    Offs[0] = -Offs[0];
    Offs[1] = -Offs[1];
    sceVu0TransMatrix(OffMat2, OffMat2, Offs);
    sceVu0RotMatrixZ(g_Mat, g_Mat, fRot);

    sceVu0MulMatrix(g_Mat, OffMat2, g_Mat);
    sceVu0MulMatrix(g_Mat, g_Mat, OffMat1);
}

/*
================
VV_DoTile

Draws the picture several times beside and below itself into the texture, made smaller
================
*/
static void VV_DoTile(int nAmtX, int nAmtY, unsigned int nColour)
{
    int i;
    int j;
    sceGifPacket GPacket;
    tilesprite_t Spr;

    nAmtX = MAX(1, nAmtX);
    nAmtY = MAX(1, nAmtY);

    SYNC_PATH("video_vu.c", 259);
    memset(&Spr, 0, sizeof(Spr));
    Spr.z0 = -1;
    Spr.z1 = -1;

    sceGifPkInit(&GPacket, Aaaarrgh);
    sceGifPkReset(&GPacket);

    sceGifPkAddGsDataN(&GPacket, g_TileInit, 12);

    sceGifPkAddGsData(&GPacket, 0x2000000000000001L);
    sceGifPkAddGsData(&GPacket, 1);

    sceGifPkAddGsData(&GPacket, 0x8000000080L);
    sceGifPkAddGsData(&GPacket, 0x8000000080L);

    sceGifPkAddGsData(&GPacket, 790);
    sceGifPkAddGsData(&GPacket, 0);

    sceGifPkAddGsData(&GPacket, 0x4400000000000001L);
    sceGifPkAddGsData(&GPacket, 21331);

    Spr.x0 = 0x6C00;
    Spr.x1 = ((320 / nAmtX) << 4) + 27648;
    Spr.y0 = 0x7000;
    Spr.y1 = ((240 / nAmtY) << 4) + 28672;
    Spr.u1 = 5104;
    Spr.v1 = 3824;
    sceGifPkAddGsDataN(&GPacket, (unsigned long *) &Spr, 4);

    sceGifPkAddGsDataN(&GPacket, g_TileSwitch, 8);

    sceGifPkAddGsData(&GPacket, (nAmtX * nAmtY) | 0x4400000000000000L);
    sceGifPkAddGsData(&GPacket, 21331);

    Spr.u0 = 0;
    Spr.u1 = (319 / nAmtX) << 4;
    Spr.v0 = 0;
    Spr.v1 = (239 / nAmtY) << 4;

    for (i = 0; i < nAmtX; i++) {
        Spr.x0 = ((i * 320 / nAmtX) << 4) + 27648;
        Spr.x1 = (((i + 1) * 320 / nAmtX) << 4) + 27648;

        for (j = 0; j < nAmtY; j++) {
            Spr.y0 = ((j * 240 / nAmtY) << 4) + 28672;
            Spr.y1 = (((j + 1) * 240 / nAmtY) << 4) + 28672;

            sceGifPkAddGsDataN(&GPacket, (unsigned long *) &Spr, 4);
        }
    }

    sceGifPkAddGsDataN(&GPacket, g_TileExit, 4);

    FlushCache(0);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) GPacket.pBase & 0xFFFFFFF), sceGifPkSize(&GPacket), 327, "video_vu.c");
    SYNC_PATH("video_vu.c", 328);
}

/*
================
VV_GeneralPack

Adds what all effects have in common to the packet, starts the VU program nCode, and waits until everything is drawn
================
*/
static void VV_GeneralPack(sceVif1Packet *pPacket, int nCode, unsigned int nBaseAddr, float fLeft, float fTop,
        float fRight, float fBottom, int nWidth, int nHeight, float fBaseU, float fBaseV, float fCornerU,
        float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal, int nRotZ)
{
    BuildFXMat(fLeft, fTop, fRight, fBottom, nRotZ);

    if (nTileU >= 2 || nTileV >= 2) {
        VV_DoTile(nTileU, nTileV, nColour);
    }
    sceVif1PkOpenUpkCode(pPacket, (unsigned short) nBaseAddr, 108, 4, 4);

    sceVif1PkAddUpkData64(pPacket, 0x1000000000008001L);
    sceVif1PkAddUpkData64(pPacket, 1);

    sceVif1PkAddUpkData32(pPacket, nColour);
    sceVif1PkAddUpkData32(pPacket, nColour >> 8);
    sceVif1PkAddUpkData32(pPacket, nColour >> 16);
    sceVif1PkAddUpkData32(pPacket, nColour >> 24);

    sceVif1PkAddUpkData128(pPacket, g_GifTag.ul128);

    sceVif1PkAddUpkData32(pPacket, nWidth);
    sceVif1PkAddUpkData32(pPacket, nHeight);
    sceVif1PkAddUpkData32(pPacket, nZVal);
    sceVif1PkAddUpkData32(pPacket, 0);

    g_ConvBuffer[0].f32[0] = fLeft + 1728.0f;
    g_ConvBuffer[0].f32[1] = fTop + 1792.0f;
    g_ConvBuffer[0].f32[2] = (fRight - fLeft) / nWidth;
    g_ConvBuffer[0].f32[3] = (fBottom - fTop) / nHeight;

    g_ConvBuffer[2].f32[0] = fBaseU;
    g_ConvBuffer[2].f32[1] = fBaseV;
    g_ConvBuffer[2].f32[2] = (fCornerU - fBaseU) / nWidth;
    g_ConvBuffer[2].f32[3] = (fCornerV - fBaseV) / nHeight;

    sceVif1PkAddUpkData128N(pPacket, &g_ConvBuffer[0].ul128, 3);
    sceVif1PkAddUpkData128N(pPacket, (u_long128 *) g_Mat, 4);

    sceVif1PkCloseUpkCode(pPacket);

    sceVif1PkAddCode(pPacket, (nCode << 1) | 0x14000000);
    sceVif1PkAddCode(pPacket, 0x11000000);

    sceVif1PkEnd(pPacket, 0);
    sceVif1PkTerminate(pPacket);

    FlushCache(0);

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) pPacket->pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;
    SYNC_ALL();
    WAIT_COP0();

    SYNC_PATH("video_vu.c", 410);
}

/*
================
VV_DrawMorphSphere

Between a plane and a sphere
================
*/
static void VV_DrawMorphSphere(float fLeft, float fTop, float fRight, float fBottom, int nDummy1, int nDummy2,
        float fBaseU, float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour,
        unsigned int nZVal, int nRotZ, float fMorphVal, float fDummy1, int bTex)
{
    sceVif1Packet VPacket;
    int nBaseSize = 122;

    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);
    sceVif1PkRef(&VPacket, g_SphereCoords, nBaseSize >> 1, 0x1000404, (nBaseSize << 16) | 0x64000000, 0);

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, nBaseSize | 0x4000000);

    g_GifTag.ul64[0] = ((long) ((bTex << 4) | 0x144) << 47) | 0x400040000000800BL;
    g_GifTag.ul64[1] = 21331;

    g_ConvBuffer[1].f32[0] = (fLeft + fRight) * 0.5f + 1728.0f;
    g_ConvBuffer[1].f32[1] = (fTop + fBottom) * 0.5f + 1792.0f;
    g_ConvBuffer[1].f32[2] = fMorphVal;
    g_ConvBuffer[1].f32[3] = (fRight - fLeft) * 0.5f;

    VV_GeneralPack(&VPacket, 2, nBaseSize, fLeft, fTop, fRight, fBottom, 10, 10, fBaseU, fBaseV, fCornerU, fCornerV,
            nTileU, nTileV, nColour, nZVal, nRotZ);
}

/*
================
VV_DrawLens
================
*/
static void VV_DrawLens(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fRadius, float fScale, int bTex)
{
    sceVif1Packet VPacket;

    ASSERT(nWidth < 100);
    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);
    sceVif1PkCnt(&VPacket, 0);

    g_GifTag.ul64[0] = (nWidth + 1) | 0x8000 | 0x400000000000L | ((long) ((bTex << 4) | 0x144) << 47)
            | 0x4000000000000000L;
    g_GifTag.ul64[1] = 21331;

    g_ConvBuffer[1].f32[0] = (fRight + fLeft) * 0.5f + 1728.0f;
    g_ConvBuffer[1].f32[1] = (fBottom + fTop) * 0.5f + 1792.0f;
    g_ConvBuffer[1].f32[2] = fScale;
    g_ConvBuffer[1].f32[3] = fRadius * (fRight - fLeft);

    VV_GeneralPack(&VPacket, 3, 0, fLeft, fTop, fRight, fBottom, nWidth, nHeight, fBaseU, fBaseV, fCornerU, fCornerV,
            nTileU, nTileV, nColour, nZVal, nRotZ);
}

/*
================
VV_DrawExplodeGrav

The picture in pieces that fly apart and fall. The amount is always set to 0, so nothing flies
================
*/
static void VV_DrawExplodeGrav(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight,
        float fBaseU, float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour,
        unsigned int nZVal, int nRotZ, float fExpAmt, float fGravity, int bTex)
{
    sceVif1Packet VPacket;

    nWidth = 5;
    nHeight = 1;
    fExpAmt = 0.0f;

    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);
    sceVif1PkCnt(&VPacket, 0);

    ASSERT(nWidth < 60);
    g_GifTag.ul64[0] = (nWidth << 1) | 0x8000 | 0x400000000000L | ((long) ((bTex << 4) | 0x144) << 47)
            | 0x4000000000000000L;
    g_GifTag.ul64[1] = 21331;

    g_ConvBuffer[1].f32[0] = (fRight + fLeft) * 0.5f + 1728.0f;

    if (fGravity <= 1.0f) {
        g_ConvBuffer[1].f32[1] = (fBottom + fTop) * 0.5f + 1792.0f;
    } else {
        g_ConvBuffer[1].f32[1] = fBottom + 1792.0f;
    }
    g_ConvBuffer[1].f32[2] = fExpAmt;
    g_ConvBuffer[1].f32[3] = (fRight - fLeft) * (fGravity + 0.5f);

    VV_GeneralPack(&VPacket, 4, 0, fLeft, fTop, fRight, fBottom, nWidth, nHeight, fBaseU, fBaseV, fCornerU, fCornerV,
            nTileU, nTileV, nColour, nZVal, nRotZ);
}

/*
================
VV_DrawSprites
================
*/
static void VV_DrawSprites(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fExpAmt, float fDummy1, int bTex)
{
    VV_DrawExplodeGrav(fLeft, fTop, fRight, fBottom, nWidth, nHeight, fBaseU, fBaseV, fCornerU, fCornerV, nTileU,
            nTileV, nColour, nZVal, nRotZ, fExpAmt, 0.0f, bTex);
}

/*
================
VV_DrawMosaic

Makes large pixels with the GS's own masks for texture coordinates, without a VU program
================
*/
static void VV_DrawMosaic(float fLeft, float fTop, float fRight, float fBottom, int nDummy1, int nDummy2, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fMosU, float fMosV, int bTex)
{
    sceGifPacket GPacket;
    int nUVal = (1 << (int) fMosU) - 1;
    int nVVal = (1 << (int) fMosV) - 1;
    sceVu0FVECTOR Points[4];
    float UVVals[2][2];
    int i;

    if (nTileU >= 2 || nTileV >= 2) {
        VV_DoTile(nTileU, nTileV, nColour);
    }

    memset(Points, 0, sizeof(Points));
    BuildFXMat(fLeft, fTop, fRight, fBottom, nRotZ);

    Points[0][0] = fLeft + 1728.0f;
    Points[0][1] = fTop + 1792.0f;
    Points[0][3] = 1.0f;

    Points[1][0] = fRight + 1728.0f;
    Points[1][1] = fTop + 1792.0f;
    Points[1][3] = 1.0f;

    Points[2][0] = fLeft + 1728.0f;
    Points[2][1] = fBottom + 1792.0f;
    Points[2][3] = 1.0f;

    Points[3][0] = fRight + 1728.0f;
    Points[3][1] = fBottom + 1792.0f;
    Points[3][3] = 1.0f;

    for (i = 0; i < 4; i++) {
        sceVu0ApplyMatrix(Points[i], g_Mat, Points[i]);
    }

    UVVals[0][0] = fBaseU * 16.0f;
    UVVals[0][1] = fBaseV * 16.0f;

    UVVals[1][0] = (fCornerU - nUVal) * 16.0f;
    UVVals[1][1] = (fCornerV - nVVal) * 16.0f;

    SYNC_PATH("video_vu.c", 589);
    sceGifPkInit(&GPacket, Aaaarrgh2);
    sceGifPkReset(&GPacket);

    sceGifPkAddGsData(&GPacket, 0xC400000000008001L);
    sceGifPkAddGsData(&GPacket, 0x853535353180L);

    sceGifPkAddGsData(&GPacket, ((long) bTex << 4) | 0x144);
    sceGifPkAddGsData(&GPacket, ((long) nUVal << 14) | 0x3FF003FFFL | ((long) nVVal << 34));
    sceGifPkAddGsData(&GPacket, nColour | 0x3F80000000000000L);

    for (i = 0; i < 4; i++) {
        sceGifPkAddGsData(&GPacket, (u_long) UVVals[i & 1][0] | ((u_long) UVVals[i >> 1][1] << 16));
        sceGifPkAddGsData(&GPacket, (u_long) (Points[i][0] * 16.0f) | ((u_long) (Points[i][1] * 16.0f) << 16)
                | ((long) nZVal << 32));
    }

    sceGifPkAddGsData(&GPacket, 5);

    sceGifPkTerminate(&GPacket);
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) GPacket.pBase & 0xFFFFFFF), sceGifPkSize(&GPacket), 614, "video_vu.c");
}

/*
================
VV_DrawTwirl
================
*/
static void VV_DrawTwirl(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fRadius, float fRotate, int bTex)
{
    sceVif1Packet VPacket;
    int nNumVULines = 256;

    nWidth <<= 1;
    nHeight <<= 1;
    ASSERT(nWidth < 90);
    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);
    sceVif1PkRef(&VPacket, g_SinCosTable, nNumVULines / 4, 0x1000404, ((nNumVULines / 2) << 16) | 0x64000000, 0);

    sceVif1PkRef(&VPacket, &g_SinCosTable[256], nNumVULines / 4, 0x1000404,
            (nNumVULines / 2) | ((nNumVULines / 2) << 16) | 0x64000000, 0);

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, nNumVULines | 0x4000000);

    g_GifTag.ul64[0] = (nWidth + 1) | 0x8000 | 0x400000000000L | ((long) ((bTex << 4) | 0x144) << 47)
            | 0x4000000000000000L;
    g_GifTag.ul64[1] = 21331;

    g_ConvBuffer[1].f32[0] = (fLeft + fRight) * 0.5f + 1728.0f;
    g_ConvBuffer[1].f32[1] = (fTop + fBottom) * 0.5f + 1792.0f;
    g_ConvBuffer[1].f32[2] = fRadius * (fRight - fLeft);
    g_ConvBuffer[1].f32[3] = fRotate;

    VV_GeneralPack(&VPacket, 1, nNumVULines, fLeft, fTop, fRight, fBottom, nWidth, nHeight, fBaseU, fBaseV, fCornerU,
            fCornerV, nTileU, nTileV, nColour, nZVal, nRotZ);
}

/*
================
VV_DrawWave
================
*/
static void VV_DrawWave(float fLeft, float fTop, float fRight, float fBottom, int nWidth, int nHeight, float fBaseU,
        float fBaseV, float fCornerU, float fCornerV, int nTileU, int nTileV, unsigned int nColour, unsigned int nZVal,
        int nRotZ, float fAmpX, float fAmpY, int bTex)
{
    sceVif1Packet VPacket;
    int nNumVULines = 128;

    nWidth <<= 1;
    nHeight <<= 1;
    ASSERT(nWidth < 100);
    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);
    sceVif1PkRef(&VPacket, g_SinTable, 32, 0x1000404, (nNumVULines << 16) | 0x60000000, 0);

    sceVif1PkCnt(&VPacket, 0);
    sceVif1PkAddCode(&VPacket, nNumVULines | 0x4000000);

    g_GifTag.ul64[0] = (nWidth + 1) | 0x8000 | 0x400000000000L | ((long) ((bTex << 4) | 0x144) << 47)
            | 0x4000000000000000L;
    g_GifTag.ul64[1] = 21331;

    g_ConvBuffer[1].f32[0] = fAmpX * 0.02f * (fRight - fLeft);
    g_ConvBuffer[1].f32[1] = fAmpY * 0.02f * (fBottom - fTop);
    g_ConvBuffer[1].ui32[2] = 13;

    VV_GeneralPack(&VPacket, 5, nNumVULines, fLeft, fTop, fRight, fBottom, nWidth, nHeight, fBaseU, fBaseV, fCornerU,
            fCornerV, nTileU, nTileV, nColour, nZVal, nRotZ);
}

static const long g_InitData[24] = {
    0x2000000000008001L, 96, 470, 0, 0x2000000668028000L, 0, 0x1000000000000002L, 14, 0x80000000A8L, 66,
    0x3F80000080404040L, 1, 0x4000000000008001L, 21331, 0x1000000000000002L, 14, 0x2000000068L, 66,
    0x3F80000080808080L, 1, 0x4000000000008001L, 21331, 0x4000000000008001L, 21331
};

/*
================
VV_Screen
================
*/
void VV_Screen(void)
{
    sceVif1Packet VPacket;

    sceVif1PkInit(&VPacket, Aaaarrgh2);
    sceVif1PkReset(&VPacket);

    sceVif1PkCnt(&VPacket, 0);

    sceVif1PkOpenUpkCode(&VPacket, 0, 108, 4, 4);
    sceVif1PkAddUpkData128N(&VPacket, (u_long128 *) g_InitData, 12);
    sceVif1PkCloseUpkCode(&VPacket);
    sceVif1PkAddCode(&VPacket, 0x14000010);
    sceVif1PkAddCode(&VPacket, 0x13000000);
    sceVif1PkEnd(&VPacket, 0);
    sceVif1PkTerminate(&VPacket);

    FlushCache(0);

    *D_STAT = 2;
    *D1_QWC = 0;
    *D1_TADR = (int) VPacket.pBase & 0xFFFFFFF;
    SYNC_ALL();
    *D1_CHCR = 325;
    SYNC_ALL();
    WAIT_COP0();

    SYNC_PATH("video_vu.c", 755);
}

const pVideoVuFunc g_pVidFuncs[8] = {
    VV_DrawSprites, VV_DrawMorphSphere, VV_DrawLens, VV_DrawExplodeGrav, VV_DrawMosaic, VV_DrawTwirl, VV_DrawLens,
    VV_DrawWave
};
