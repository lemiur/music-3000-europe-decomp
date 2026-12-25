// fft.c -- the fast Fourier transform. This is Don Cross's public fourierf.c with ddcmath's helpers, for floats and for
// 16.16 fixed point

#include "common.h"

/*
================
IsPowerOfTwo
================
*/
int IsPowerOfTwo(unsigned int x)
{
    if (x < 2) {
        return 0;
    }
    if (x & (x - 1)) {
        return 0;
    }
    return 1;
}

/*
================
NumberOfBitsNeeded
================
*/
unsigned int NumberOfBitsNeeded(unsigned int PowerOfTwo)
{
    unsigned int i;

    if (PowerOfTwo < 2) {
        printf(">>> Error in fft.c: argument %d to NumberOfBitsNeeded is too small.\n", PowerOfTwo);
        exit(1);
    }

    for (i = 0; ; i++) {
        if (PowerOfTwo & (1 << i)) {
            return i;
        }
    }
}

/*
================
ReverseBits
================
*/
inline u_int ReverseBits(unsigned int index, unsigned int NumBits)
{
    unsigned int i;
    unsigned int rev;

    for (i = rev = 0; i < NumBits; i++) {
        rev = (rev << 1) | (index & 1);
        index >>= 1;
    }

    return rev;
}

/*
================
Index_to_frequency

Returns the frequency that an element of the result stands for, as a part of the sampling rate
================
*/
float Index_to_frequency(unsigned int NumSamples, unsigned int Index)
{
    if (Index >= NumSamples) {
        return 0.0f;
    } else if (Index <= NumSamples / 2) {
        return (float) Index / (float) NumSamples;
    }
    return -(float) (NumSamples - Index) / (float) NumSamples;
}

/*
================
CheckPointer
================
*/
static void CheckPointer(void *p, char *name)
{
    if (p == NULL) {
        printf("Error in fft_float():  %s == NULL\n", name);
        exit(1);
    }
}

float angle_numerator = DEG2RAD(360.0f);

/*
================
fft_float

BUG: angle_numerator is a global here, so its sign stays changed after an inverse transform
================
*/
void fft_float(unsigned int NumSamples, int InverseTransform, float *RealIn, float *ImagIn, float *RealOut,
        float *ImagOut)
{
    unsigned int NumBits;
    unsigned int i, j, k, n;
    unsigned int BlockSize;
    unsigned int BlockEnd;
    float tr;
    float ti;

    if (InverseTransform) {
        angle_numerator = -angle_numerator;
    }

    NumBits = NumberOfBitsNeeded(NumSamples);

    for (i = 0; i < NumSamples; i++) {
        j = ReverseBits(i, NumBits);
        RealOut[j] = RealIn[i];
        ImagOut[j] = ImagIn ? ImagIn[i] : 0.0f;
    }

    BlockEnd = 1;
    for (BlockSize = 2; BlockSize <= NumSamples; BlockSize <<= 1) {
        int i;
        float delta_angle = angle_numerator / (double) BlockSize;
        float sm2 = sinf(-2 * delta_angle);
        float sm1 = sinf(-delta_angle);
        float cm2 = cosf(-2 * delta_angle);
        float cm1 = cosf(-delta_angle);
        float w = 2 * cm1;
        float ar[3];
        float ai[3];

        for (i = 0; i < NumSamples; i += BlockSize) {
            int j;

            ar[2] = cm2;
            ar[1] = cm1;

            ai[2] = sm2;
            ai[1] = sm1;

            for (j = i, n = 0; n < BlockEnd; j++, n++) {
                ar[0] = w * ar[1] - ar[2];
                ar[2] = ar[1];
                ar[1] = ar[0];

                ai[0] = w * ai[1] - ai[2];
                ai[2] = ai[1];
                ai[1] = ai[0];

                k = j + BlockEnd;
                tr = ar[0] * RealOut[k] - ai[0] * ImagOut[k];
                ti = ar[0] * ImagOut[k] + ai[0] * RealOut[k];

                RealOut[k] = RealOut[j] - tr;
                ImagOut[k] = ImagOut[j] - ti;

                RealOut[j] += tr;
                ImagOut[j] += ti;
            }
        }

        BlockEnd = BlockSize;
    }

    if (InverseTransform) {
        float denom = (double) NumSamples;

        for (i = 0; i < NumSamples; i++) {
            RealOut[i] /= denom;
            ImagOut[i] /= denom;
        }
    }
}

/*
================
fft_int

The same in 16.16 fixed point. BUG: delta_angle is an integer that sinf takes as it is, so it is 0 from BlockSize 8 on,
and so is every angle after that
================
*/
void fft_int(unsigned int NumSamples, int InverseTransform, int *RealIn, int *ImagIn, int *RealOut, int *ImagOut)
{
    unsigned int NumBits;
    unsigned int i, j, k, n;
    unsigned int BlockSize;
    unsigned int BlockEnd;
    int angle_numerator = 411774;    // 2 * pi in 16.16
    int tr;
    int ti;

    if (!IsPowerOfTwo(NumSamples)) {
        printf("Error in fft():  NumSamples=%u is not power of two\n", NumSamples);
        exit(1);
    }

    if (InverseTransform) {
        angle_numerator = -angle_numerator;
    }

    CheckPointer(RealIn, "RealIn");
    CheckPointer(RealOut, "RealOut");
    CheckPointer(ImagOut, "ImagOut");

    NumBits = NumberOfBitsNeeded(NumSamples);

    for (i = 0; i < NumSamples; i++) {
        j = ReverseBits(i, NumBits);
        RealOut[j] = RealIn[i];
        ImagOut[j] = ImagIn ? ImagIn[i] : 0.0;
    }

    BlockEnd = 1;
    for (BlockSize = 2; BlockSize <= NumSamples; BlockSize <<= 1) {
        int delta_angle = angle_numerator / (BlockSize << 16);    // our name
        int sm2 = sinf(-2 * delta_angle) * 65536.0f;
        int sm1 = sinf(-delta_angle) * 65536.0f;
        int cm2 = cosf(-2 * delta_angle) * 65536.0f;
        int cm1 = cosf(-delta_angle) * 65536.0f;
        int w = 2 * cm1;
        int ar[3];
        int ai[3];

        for (i = 0; i < NumSamples; i += BlockSize) {
            ar[2] = cm2;
            ar[1] = cm1;

            ai[2] = sm2;
            ai[1] = sm1;

            for (j = i, n = 0; n < BlockEnd; j++, n++) {
                ar[0] = ((w * ar[1]) >> 16) - ar[2];
                ar[2] = ar[1];
                ar[1] = ar[0];

                ai[0] = ((w * ai[1]) >> 16) - ai[2];
                ai[2] = ai[1];
                ai[1] = ai[0];

                k = j + BlockEnd;
                tr = ((ar[0] * RealOut[k]) >> 16) - ((ai[0] * ImagOut[k]) >> 16);
                ti = ((ar[0] * ImagOut[k]) >> 16) + ((ai[0] * RealOut[k]) >> 16);

                RealOut[k] = RealOut[j] - tr;
                ImagOut[k] = ImagOut[j] - ti;

                RealOut[j] += tr;
                ImagOut[j] += ti;
            }
        }

        BlockEnd = BlockSize;
    }

    if (InverseTransform) {
        float denom = (double) NumSamples;

        for (i = 0; i < NumSamples; i++) {
            RealOut[i] /= denom;
            ImagOut[i] /= denom;
        }
    }
}
