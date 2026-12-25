// soundconv.c -- converts sound between 16-bit samples and Sony's VAG format: blocks of 28 samples in 16 bytes, four
// bits each, with one of five predictors

#include "common.h"

static int f10[5] = { 0, -60, -115, -98, -122 };
static int f11[5] = { 0, 0, 52, 55, 60 };
int gsc1;
int gsc2;
int gsp1;
int gsp2;
int gsd1;
int gsd2;

/*
================
oldpcm2vagSize
================
*/
int oldpcm2vagSize(int size)
{
    int r;

    r = size / 2 % 28;
    if (r) {
        size += (28 - r) * 2;
    }
    return (int) (size / 3.5);
}

/*
================
pcm2vagSize

Bytes of VAG for so many bytes of samples
================
*/
int pcm2vagSize(int size)
{
    int r;

    r = size / 2;
    if (r % 28 != 0) {
        r += 28;
    }
    r /= 28;
    r *= 16;
    return r;
}

/*
================
vag2pcmSize
================
*/
int vag2pcmSize(int size)
{
    int r;

    if (size % 16) {
        scePrintf("### WARNING: vag2pcmSize : samples are not a multiple of 28\n");
    }
    r = size / 16;
    r *= 28;
    r *= 2;
    return r;
}

/*
================
pack

Writes the 28 values of a block with the predictor and the shift that find_predict chose
================
*/
int pack(int **workSpace, unsigned char *dest, int predict_nr, int shift_factor, char clear)
{
    int *d_samples;
    int ds;
    int di;
    int s_0;
    int i;
    int f1;
    int f2;
    unsigned int opByte;

    d_samples = workSpace[predict_nr];
    f1 = f10[predict_nr];
    f2 = f11[predict_nr];

    for (i = 0; i < 28; i++) {
        s_0 = d_samples[i] + ((gsp1 * f1) >> 6) + ((gsp2 * f2) >> 6);
        ds = s_0 << shift_factor;
        di = ((ds >> 6) + 2048) & 0xFFFFF000;
        if (di > 0x7FFF) {
            di = 0x7FFF;
        }
        if (di < -32768) {
            di = -32768;
        }
        opByte = (di >> 12) & 0xF;

        di >>= shift_factor;
        gsp2 = gsp1;
        gsp1 = (di << 6) - s_0;

        i++;

        s_0 = d_samples[i] + ((gsp1 * f1) >> 6) + ((gsp2 * f2) >> 6);
        ds = s_0 << shift_factor;
        di = ((ds >> 6) + 2048) & 0xFFFFF000;
        if (di > 0x7FFF) {
            di = 0x7FFF;
        }
        if (di < -32768) {
            di = -32768;
        }
        opByte |= (di >> 8) & 0xF0;

        *dest++ = opByte;

        di >>= shift_factor;
        gsp2 = gsp1;
        gsp1 = (di << 6) - s_0;
    }

    return 0;
}

/*
================
find_predict

Tries the five predictors on a block and takes the one with the smallest peak, then finds the shift that uses the four
bits best. Works in the scratchpad
================
*/
int find_predict(short *samples, int **buffer, int *predict_nr, int *shift_factor, char clear)
{
    register int s_0;
    register int s_1;
    register int s_2;
    int i;
    int j;
    int min;
    int *max;
    int ds;
    int min2;
    int shift_mask;
    short *newSamp;
    int predict;
    int *buf;
    int *f1lookup;
    int *f2lookup;
    int thisMax;

    min = 0x7FFFFFFF;

    newSamp = (short *) 0x70000244;
    for (i = 0; i < 28; i++) {
        if (samples[i] < -30720) {
            newSamp[i] = -30720;
        } else if (samples[i] >= 0x7800) {
            newSamp[i] = 30719;
        } else {
            newSamp[i] = samples[i];
        }
    }
    predict = *predict_nr;

    max = (int *) 0x7000027C;
    f1lookup = (int *) 0x7000029C;
    f2lookup = (int *) 0x700002A0;

    for (i = 0; i < 5; i++) {
        max[i] = 0;
        s_1 = gsc1;
        s_2 = gsc2;
        buf = buffer[i];
        *f1lookup = f10[i];
        *f2lookup = f11[i];
        thisMax = max[i];

        for (j = 0; j < 28; j++) {
            s_0 = newSamp[j];
            ds = (s_0 << 6) + *f1lookup * s_1 + *f2lookup * s_2;
            buf[j] = ds;

            if (abs(ds) > thisMax) {
                max[i] = abs(ds);
                thisMax = abs(ds);
            }

            s_2 = s_1;
            s_1 = s_0;
        }

        if (max[i] < min) {
            min = max[i];
            if (min < 8) {
                predict = 0;
                break;
            }

            predict = i;
        }
    }

    gsc1 = s_1;
    gsc2 = s_2;

    min2 = min >> 6;

    *predict_nr = predict;

    shift_mask = 0x4000;
    *shift_factor = 0;

    while (*shift_factor < 12) {
        if (((shift_mask >> 3) + min2) & shift_mask) {
            break;
        }
        (*shift_factor)++;
        shift_mask >>= 1;
    }
    return 0;
}

/*
================
pcm2vag

Returns the number of bytes written. The last block can be marked as the end
================
*/
int pcm2vag(u_char *source, u_char *dest, int nr_samples, int mark_last_block)
{
    short *ptr;
    int **workSpace;
    int predict_nr;
    int shift_factor;
    int flags;
    int i;
    int chunks;
    int r;
    char *opPtr;
    u_char *orig_dest;
    u_char d;

    orig_dest = dest;

    r = nr_samples % 28;
    if (r) {
        nr_samples += 28 - r;
    }
    gsp2 = 0;
    gsp1 = 0;
    gsd2 = 0;
    gsd1 = 0;
    gsc2 = 0;
    gsc1 = 0;

    workSpace = (int **) 0x70000000;
    opPtr = (char *) (workSpace + 5);
    for (i = 0; i < 5; i++) {
        workSpace[i] = (int *) opPtr;
        opPtr += 112;
    }

    chunks = nr_samples / 28;
    for (i = 0; i < chunks; i++) {
        flags = 0;
        if (i == chunks - 1 && mark_last_block) {
            flags = 7;
        }

        ptr = (short *) &source[i * 56];
        find_predict(ptr, workSpace, &predict_nr, &shift_factor, 0);
        d = (predict_nr << 4) | shift_factor;
        *dest++ = d;
        *dest++ = flags;

        pack(workSpace, dest, predict_nr, shift_factor, 0);
        dest += 14;
    }

    return dest - orig_dest;
}

/*
================
vag2pcm

Decodes up to the block with the end mark. Returns the number of bytes written
================
*/
int vag2pcm(u_char *source, u_char *dest, int nr_samples)
{
    float f[5][2] = { { 0.0f }, { 0.9375f }, { 1.796875f, -0.8125f }, { 1.53125f, -0.859375f },
            { 1.90625f, -0.9375f } };
    float samples[28];
    float s_1 = 0.0f;
    float s_2;
    int predict_nr;
    int shift_factor;
    int flags;
    int i;
    int d;
    int s;
    u_char *orig_dest;

    s_2 = 0.0f;

    if (nr_samples % 28 != 0) {
        scePrintf("### WARNING: VAG samples are not a multiple of 28\n");
    }
    orig_dest = dest;

    while (1) {
        predict_nr = *source++;
        shift_factor = predict_nr & 0xF;
        predict_nr >>= 4;
        flags = *source++;

        for (i = 0; i < 28; i += 2) {
            d = *source++;
            s = (d & 0xF) << 12;
            if (s & 0x8000) {
                s |= ~0xFFFF;
            }
            samples[i] = s >> shift_factor;

            s = (d & 0xF0) << 8;
            if (s & 0x8000) {
                s |= ~0xFFFF;
            }
            samples[i + 1] = s >> shift_factor;
        }

        for (i = 0; i < 28; i++) {
            if (predict_nr >= 5) {
                predict_nr = 0;
            }
            samples[i] = samples[i] + s_1 * f[predict_nr][0] + s_2 * f[predict_nr][1];
            s_2 = s_1;
            s_1 = samples[i];
            d = (int) (samples[i] + 0.5);
            *dest++ = d & 0xFF;
            *dest++ = d >> 8;
        }

        nr_samples -= 28;
        // BUG: an array is never NULL, so the count of samples doesn't end the loop. nr_samples was surely meant
        if (!samples) {
            break;
        }
        if (flags == 7) {
            break;
        }
    }

    return dest - orig_dest;
}
