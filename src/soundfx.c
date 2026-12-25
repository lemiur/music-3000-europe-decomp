// soundfx.c -- the effects. Each one is a stage of a chain that adds its input, changed, to its output: a delay, a
// low-pass filter, a chorus and a reverb. The samples are 16 bits, left and right in turn, 24000 a second. The reverb
// works in 24.8 fixed point (FIX).
//
// The numbers of an effect are in `param`, and as fixed point in `fixparam`: delay 0-1 time in ms (left, right), 2-5
// level of the sound and of the delayed sound for left, then right, 6-7 the time that is set now low pass 0 cut-off
// frequency, 1-2 speed and size of its swing, 3 width of the band chorus 0-1 position of the swing, 2-3 its speed, 4-5
// its size, 6-7 level of the sound, 8-9 level of the delayed sound reverb 0-3 gain and 4-7 length of the four combs for
// the left, 8-15 the same for the right, 16 gain of the all-passes, 17 share of the reverb

#include "common.h"

FIX allpassmem1L_fix = 0;
FIX allpassmem2L_fix = 0;
FIX allpassmem1R_fix = 0;
FIX allpassmem2R_fix = 0;
int comb_step1L = 0;
int comb_step2L = 0;
int comb_step3L = 0;
int comb_step4L = 0;
int comb_step1R = 0;
int comb_step2R = 0;
int comb_step3R = 0;
int comb_step4R = 0;
short *fx_buffer[5];
SOUND_FX soundfx[5];
int delayWritePosL;
int delayWritePosR;
int delayReadPosL;
int delayReadPosR;
FIX comb_buf1L_fix[8192];
FIX comb_buf2L_fix[8192];
FIX comb_buf3L_fix[8192];
FIX comb_buf4L_fix[8192];
FIX comb_buf1R_fix[8192];
FIX comb_buf2R_fix[8192];
FIX comb_buf3R_fix[8192];
FIX comb_buf4R_fix[8192];
short chorusBufL[24000];
short chorusBufR[24000];
int chorusWritePosL;
int chorusWritePosR;
short delayBufL[6000];
short delayBufR[6000];
LOW_PASS_FILTER lowpass;
LOW_PASS_FILTER bandpass;
float lowpass_cycleCount;

/*
================
fix2int
================
*/
inline int fix2int(FIX x)
{
    return x >> 8;
}

/*
================
short2fix

The original tests for a negative number and does the same either way
================
*/
inline FIX short2fix(short x)
{
    if (x < 0) {
        return x << 8;
    }
    return x << 8;
}

/*
================
float2fix
================
*/
inline FIX float2fix(float x)
{
    return x * 256.0f;
}

/*
================
fix2float
================
*/
inline float fix2float(FIX x)
{
    return x / 256.0f;
}

/*
================
fixmul
================
*/
inline FIX fixmul(FIX a, FIX b)
{
    return (a * b) >> 8;
}

/*
================
fixdiv
================
*/
inline FIX fixdiv(FIX a, FIX b)
{
    return (a << 8) / b;
}

/*
================
printfixed

For debugging
================
*/
void printfixed(FIX x)
{
    if (x < 0) {
        x = -x;
        scePrintf("-");
    } else {
        scePrintf("+");
    }
    scePrintf("%d.", x >> 8);
    x &= 0xFF;
    scePrintf("%03d", (x * 1000) >> 8);
}

/*
================
initialise_low_pass
================
*/
int initialise_low_pass(SOUND_FX *sound_fx)
{
    memset(&bandpass, 0, sizeof(bandpass));

    lowpass.bufL.x[0] = 0.0f;
    lowpass.bufL.x[1] = 0.0f;
    lowpass.bufL.y[0] = 0.0f;
    lowpass.bufL.y[1] = 0.0f;
    lowpass.bufR.x[0] = 0.0f;
    lowpass.bufR.x[1] = 0.0f;
    lowpass.bufR.y[0] = 0.0f;
    lowpass.bufR.y[1] = 0.0f;
    lowpass_cycleCount = 0.0f;
    return 0;
}

/*
================
checkproduct

For debugging: compares a product in floats with the same one in fixed point
================
*/
void checkproduct(float a, float b)
{
    FIX fa;    // our name
    FIX fb;    // our name

    fa = float2fix(a);
    fb = float2fix(b);

    scePrintf("---------------------\n");
    scePrintf("float: %6.3f*%6.3f=%6.3f\n", a, b, a * b);

    scePrintf("Fixed point");
    printfixed(fa);
    scePrintf("*");
    printfixed(fb);
    scePrintf("=");
    printfixed(fixmul(fa, fb));
    scePrintf("\n");
}

/*
================
LOWPASSLFO

A slow oscillator: moves on by cycleAdd and returns a sine of the size cycleLimit
================
*/
inline float LOWPASSLFO(float *cycleCount, float cycleAdd, float cycleLimit)
{
    *cycleCount += cycleAdd;
    if (*cycleCount > 6.2831853f) {
        *cycleCount -= 6.2831853f;
    }
    return sinf(*cycleCount) * cycleLimit;
}

/*
================
process_low_pass

A low-pass filter and a band-pass filter of the second order, added up
================
*/
int process_low_pass(SOUND_FX *sound_fx, int nr_samples)
{
    float outputSampleLow;
    float outputSampleBand;
    int i;
    int out;
    float cutOffFreq;
    float c;
    float d;
    short *from;
    short *to;

    cutOffFreq = sound_fx->param[0] + LOWPASSLFO(&lowpass_cycleCount, sound_fx->param[1], sound_fx->param[2]);
    c = 1.0f / tanf(cutOffFreq * 3.1415927f * (1.0f / 24000.0f));

    lowpass.a[0] = 1.0f / (1.0f + 1.4142135f * c + c * c);
    lowpass.a[1] = 2.0f * lowpass.a[0];
    lowpass.a[2] = lowpass.a[0];

    lowpass.b[0] = 2.0f * (1.0f - c * c) * lowpass.a[0];
    lowpass.b[1] = (1.0f - 1.4142135f * c + c * c) * lowpass.a[0];

    c = 1.0f / tanf(sound_fx->param[3] * 3.1415927f * (1.0f / 24000.0f));
    d = 2.0f * cosf(cutOffFreq * 6.2831853f * (1.0f / 24000.0f));

    bandpass.a[0] = 1.0f / (1.0f + c);
    bandpass.a[1] = 0.0f;
    bandpass.a[2] = -bandpass.a[0];

    bandpass.b[0] = -c * d * bandpass.a[0];
    bandpass.b[1] = (c - 1.0f) * bandpass.a[0];

    from = sound_fx->input;
    to = sound_fx->output;
    for (i = nr_samples >> 1; i; i--) {
        outputSampleLow = lowpass.a[0] * *from + lowpass.a[1] * lowpass.bufL.x[0] + lowpass.a[2] * lowpass.bufL.x[1]
                - lowpass.b[0] * lowpass.bufL.y[0] - lowpass.b[1] * lowpass.bufL.y[1];
        outputSampleBand = bandpass.a[0] * *from + bandpass.a[1] * bandpass.bufL.x[0] + bandpass.a[2]
                * bandpass.bufL.x[1] - bandpass.b[0] * bandpass.bufL.y[0] - bandpass.b[1] * bandpass.bufL.y[1];

        lowpass.bufL.x[1] = lowpass.bufL.x[0];
        lowpass.bufL.x[0] = *from;
        lowpass.bufL.y[1] = lowpass.bufL.y[0];
        lowpass.bufL.y[0] = outputSampleLow;
        out = (int) ((outputSampleLow + *to) * sound_fx->output_level) >> 15;

        bandpass.bufL.x[1] = bandpass.bufL.x[0];
        bandpass.bufL.x[0] = *from;
        bandpass.bufL.y[1] = bandpass.bufL.y[0];
        bandpass.bufL.y[0] = outputSampleBand;
        out += (int) ((outputSampleBand + *to) * sound_fx->output_level) >> 15;

        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }
        from++;

        outputSampleLow = lowpass.a[0] * *from + lowpass.a[1] * lowpass.bufR.x[0] + lowpass.a[2] * lowpass.bufR.x[1]
                - lowpass.b[0] * lowpass.bufR.y[0] - lowpass.b[1] * lowpass.bufR.y[1];
        outputSampleBand = bandpass.a[0] * *from + bandpass.a[1] * bandpass.bufR.x[0] + bandpass.a[2]
                * bandpass.bufR.x[1] - bandpass.b[0] * bandpass.bufR.y[0] - bandpass.b[1] * bandpass.bufR.y[1];

        lowpass.bufR.x[1] = lowpass.bufR.x[0];
        lowpass.bufR.x[0] = *from;
        lowpass.bufR.y[1] = lowpass.bufR.y[0];
        lowpass.bufR.y[0] = outputSampleLow;
        out = (int) ((outputSampleLow + *to) * sound_fx->output_level) >> 15;

        bandpass.bufR.x[1] = bandpass.bufR.x[0];
        bandpass.bufR.x[0] = *from;
        bandpass.bufR.y[1] = bandpass.bufR.y[0];
        bandpass.bufR.y[0] = outputSampleBand;
        out += (int) ((outputSampleBand + *to) * sound_fx->output_level) >> 15;

        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }
        from++;
    }
    return 0;
}

/*
================
initdelays
================
*/
void initdelays(void)
{
    memset(comb_buf1L_fix, 0, sizeof(comb_buf1L_fix));
    memset(comb_buf2L_fix, 0, sizeof(comb_buf2L_fix));
    memset(comb_buf3L_fix, 0, sizeof(comb_buf3L_fix));
    memset(comb_buf4L_fix, 0, sizeof(comb_buf4L_fix));

    memset(comb_buf1R_fix, 0, sizeof(comb_buf1R_fix));
    memset(comb_buf2R_fix, 0, sizeof(comb_buf2R_fix));
    memset(comb_buf3R_fix, 0, sizeof(comb_buf3R_fix));
    memset(comb_buf4R_fix, 0, sizeof(comb_buf4R_fix));
}

/*
================
process_allpass

Only adds the input to the output
================
*/
int process_allpass(SOUND_FX *sound_fx, int nr_samples)
{
    int i;
    short *in;
    short *out;
    int x;

    in = sound_fx->input;
    out = sound_fx->output;

    for (i = 0; i < nr_samples; i++) {
        x = *in++;

        x = ((x + *out) * sound_fx->output_level) >> 15;
        x = x > 32767 ? 32767 : x;
        x = x < -32768 ? -32768 : x;

        *out++ = x;
    }
    return 0;
}

/*
================
LFO

Like LOWPASSLFO, but the result is never negative
================
*/
inline float LFO(float *cycleCount, float cycleAdd, float cycleLimit)
{
    float xx;

    *cycleCount += cycleAdd;
    if (*cycleCount > 6.2831853f) {
        *cycleCount -= 6.2831853f;
    }

    xx = sinf(*cycleCount) * cycleLimit;
    if (xx < 0.0f) {
        return -xx;
    }
    return xx;
}

/*
================
chorus
================
*/
inline void chorus(SOUND_FX *sound_fx, short *sampleL, short *sampleR)
{
    float outputSample;
    float offsetL;
    float offsetR;
    float L;
    float R;
    float diff;
    float frac;

    L = LFO(&sound_fx->param[0], sound_fx->param[2], sound_fx->param[4]);
    R = LFO(&sound_fx->param[1], sound_fx->param[3], sound_fx->param[5]);

    chorusBufL[chorusWritePosL] = *sampleL;
    chorusBufR[chorusWritePosR] = *sampleR;

    offsetL = chorusWritePosL - L;
    if (offsetL < 0.0f) {
        offsetL += 24000.0f;
    }
    offsetR = chorusWritePosR - R;
    if (offsetR < 0.0f) {
        offsetR += 24000.0f;
    }

    diff = chorusBufL[(int) (offsetL + 1.0f)] - chorusBufL[(int) offsetL];
    frac = 1.0f - (offsetL - (int) offsetL);
    outputSample = chorusBufL[(int) offsetL] + diff * frac;
    outputSample = outputSample * sound_fx->param[8] + *sampleL * sound_fx->param[6];
    *sampleL = outputSample;

    // BUG: the right side takes the difference from the left buffer
    diff = chorusBufL[(int) (offsetR + 1.0f)] - chorusBufL[(int) offsetR];
    frac = 1.0f - (offsetR - (int) offsetR);
    outputSample = chorusBufR[(int) offsetR] + diff * frac;
    outputSample = outputSample * sound_fx->param[9] + *sampleR * sound_fx->param[7];
    *sampleR = outputSample;

    chorusWritePosL++;
    if (chorusWritePosL == 24000) {
        chorusWritePosL = 0;
    }
    chorusWritePosR++;
    if (chorusWritePosR == 24000) {
        chorusWritePosR = 0;
    }
}

/*
================
process_chorus
================
*/
int process_chorus(SOUND_FX *sound_fx, int nr_samples)
{
    int i;
    int out;
    short *from;
    short *to;
    short l;
    short r;

    from = sound_fx->input;
    to = sound_fx->output;

    for (i = nr_samples >> 1; i; i--) {
        l = *from++;
        r = *from++;

        chorus(sound_fx, &l, &r);

        out = ((l + *to) * sound_fx->output_level) >> 15;
        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }

        // BUG: this should be r
        out = ((l + *to) * sound_fx->output_level) >> 15;
        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }
    }
    return 0;
}

/*
================
init_chorus
================
*/
void init_chorus(SOUND_FX *sound_fx)
{
    chorusWritePosL = 0;
    chorusWritePosR = 0;
    memset(chorusBufL, 0, sizeof(chorusBufL));
    memset(chorusBufR, 0, sizeof(chorusBufR));

    sound_fx->param[6] = 0.5f;
    sound_fx->param[8] = -0.5f;
    sound_fx->param[7] = 0.5f;
    sound_fx->param[9] = -0.5f;

    sound_fx->param[0] = 0.0f;
    sound_fx->param[2] = 2.0 * 3.14159265 / 24000.0;
    sound_fx->param[4] = 80.0f;

    sound_fx->param[1] = 0.0f;
    sound_fx->param[3] = 2.0 * 3.14159265 / 24000.0;
    sound_fx->param[5] = 80.0f;
}

/*
================
init_delay
================
*/
void init_delay(SOUND_FX *sound_fx)
{
    sound_fx->param[2] = 0.5f;
    sound_fx->param[3] = 0.5f;
    sound_fx->param[4] = 0.5f;
    sound_fx->param[5] = 0.5f;
    sound_fx->param[0] = 50.0f;
    sound_fx->param[1] = 60.0f;

    delayReadPosL = 0;
    delayReadPosR = 0;

    delayWritePosL = delayReadPosL + sound_fx->param[0] * 24000.0f / 1000.0f;
    sound_fx->param[6] = sound_fx->param[0];

    delayWritePosR = delayReadPosR + sound_fx->param[1] * 24000.0f / 1000.0f;
    sound_fx->param[7] = sound_fx->param[1];
}

/*
================
delay
================
*/
inline void delay(SOUND_FX *sound_fx, short *sampleL, short *sampleR)
{
    delayBufL[delayWritePosL] = *sampleL;
    *sampleL = delayBufL[delayReadPosL] * sound_fx->param[3] + sound_fx->param[2] * *sampleL;
    if (++delayReadPosL >= 6000) {
        delayReadPosL = 0;
    }
    if (++delayWritePosL >= 6000) {
        delayWritePosL = 0;
    }

    delayBufR[delayWritePosR] = *sampleR;
    *sampleR = delayBufR[delayReadPosR] * sound_fx->param[5] + sound_fx->param[4] * *sampleR;
    if (++delayReadPosR >= 6000) {
        delayReadPosR = 0;
    }
    if (++delayWritePosR >= 6000) {
        delayWritePosR = 0;
    }
}

/*
================
process_delay
================
*/
int process_delay(SOUND_FX *sound_fx, int nr_samples)
{
    int i;
    int left;
    int right;
    short l;
    short r;
    int out;

    left = 0;
    right = 1;

    if (sound_fx->param[6] != sound_fx->param[0]) {
        delayWritePosL = delayReadPosL + sound_fx->param[0] * 24000.0f / 1000.0f;
        if (delayWritePosL > 6000) {
            delayWritePosL -= 6000;
        }
        sound_fx->param[6] = sound_fx->param[0];
    }
    if (sound_fx->param[7] != sound_fx->param[1]) {
        delayWritePosR = delayReadPosR + sound_fx->param[1] * 24000.0f / 1000.0f;
        if (delayWritePosR > 6000) {
            delayWritePosR -= 6000;
        }
        sound_fx->param[7] = sound_fx->param[1];
    }

    for (i = 0; i < nr_samples / 2; i++) {
        l = sound_fx->input[left];
        r = sound_fx->input[right];

        delay(sound_fx, &l, &r);

        out = ((l + sound_fx->output[left]) * sound_fx->output_level * 2) >> 16;
        if (out > 32767) {
            out = 32767;
        } else if (out < -32768) {
            out = -32768;
        }
        sound_fx->output[left] = out;

        // BUG: this should be r
        out = ((l + sound_fx->output[right]) * sound_fx->output_level * 2) >> 16;
        if (out > 32767) {
            out = 32767;
        } else if (out < -32768) {
            out = -32768;
        }
        sound_fx->output[right] = out;

        left += 2;
        right += 2;
    }
    return 0;
}

int g_save_sample = -1;

/*
================
process_fx_chain

Runs all effects. With g_save_sample set, it also writes that sample to a file on the development host
================
*/
void process_fx_chain(int nr_samples)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (soundfx[i].process) {
            soundfx[i].process(&soundfx[i], nr_samples);
        }
    }

    if (g_save_sample != -1) {
        int file;
        char s[128];

        if (sample_ptr[g_save_sample].alloc_location) {
            sprintf(s, "sample%d.pcm", g_save_sample);
            file = FileOpenWrite(s);
            FileWrite(file, (char *) sample_ptr[g_save_sample].location, sample_ptr[g_save_sample].length * 2);
            FileClose(file);
        }
        g_save_sample = -1;
    }
}

/*
================
initialise_dj_mixer_fx

The DJ mixer has only the filter and the chorus
================
*/
void initialise_dj_mixer_fx(void)
{
    float param[20];

    param[0] = 1000.0f;
    param[1] = 0.12566371f;
    param[2] = 750.0f;
    param[3] = 100.0f;
    set_process_chain(2, fx_buffer[2], fx_buffer[4], process_low_pass, param, 4, 32767);
    initialise_low_pass(&soundfx[2]);

    set_process_chain(3, fx_buffer[3], fx_buffer[4], process_chorus, param, 10, 32767);
    init_chorus(&soundfx[3]);
    soundfx[3].param[6] = 0.0f;
    soundfx[3].param[7] = 0.0f;
    soundfx[3].param[8] = -1.0f;
    soundfx[3].param[9] = -1.0f;
}

/*
================
process_fx_chain_dj_mixer
================
*/
void process_fx_chain_dj_mixer(int nr_samples)
{
    int i;

    for (i = 2; i < 5; i++) {
        if (soundfx[i].process) {
            soundfx[i].process(&soundfx[i], nr_samples);
        }
    }
}

/*
================
set_process_chain

Sets up a stage of the chain. The lengths of the combs are whole numbers in fixparam, not fixed point
================
*/
void set_process_chain(int chain_nr, short *input, short *output, int (*process)(), float *params, int nrparams,
        int output_level)
{
    int i;

    soundfx[chain_nr].input = input;
    soundfx[chain_nr].output = output;
    soundfx[chain_nr].process = process;
    soundfx[chain_nr].output_level = output_level;

    if (params) {
        for (i = 0; i < nrparams; i++) {
            soundfx[chain_nr].param[i] = params[i];
            soundfx[chain_nr].fixparam[i] = float2fix(params[i]);
        }

        soundfx[chain_nr].fixparam[4] >>= 8;
        soundfx[chain_nr].fixparam[5] >>= 8;
        soundfx[chain_nr].fixparam[6] >>= 8;
        soundfx[chain_nr].fixparam[7] >>= 8;
        soundfx[chain_nr].fixparam[12] >>= 8;
        soundfx[chain_nr].fixparam[13] >>= 8;
        soundfx[chain_nr].fixparam[14] >>= 8;
        soundfx[chain_nr].fixparam[15] >>= 8;
    }
}

/*
================
clear_comb_filters
================
*/
void clear_comb_filters(void)
{
    memset(comb_buf1L_fix, 0, sizeof(comb_buf1L_fix));
    memset(comb_buf2L_fix, 0, sizeof(comb_buf2L_fix));
    memset(comb_buf3L_fix, 0, sizeof(comb_buf3L_fix));
    memset(comb_buf4L_fix, 0, sizeof(comb_buf4L_fix));
    memset(comb_buf1R_fix, 0, sizeof(comb_buf1R_fix));
    memset(comb_buf2R_fix, 0, sizeof(comb_buf2R_fix));
    memset(comb_buf3R_fix, 0, sizeof(comb_buf3R_fix));
    memset(comb_buf4R_fix, 0, sizeof(comb_buf4R_fix));

    memset(chorusBufL, 0, sizeof(chorusBufL));
    memset(chorusBufR, 0, sizeof(chorusBufR));
    memset(delayBufL, 0, sizeof(delayBufL));
    memset(delayBufR, 0, sizeof(delayBufR));
}

/*
================
clear_fx_buffers
================
*/
void clear_fx_buffers(int nr_samples)
{
    int i;

    for (i = 0; i < 5; i++) {
        memset(fx_buffer[i], 0, nr_samples * 2);
    }
}

/*
================
initialise_normal_mixer_fx
================
*/
void initialise_normal_mixer_fx(void)
{
    float param[20];

    // param has no values yet; init_delay sets them all
    set_process_chain(0, fx_buffer[0], fx_buffer[1], process_delay, param, 8, 32767);
    init_delay(&soundfx[0]);

    param[0] = 1000.0f;
    param[1] = 0.12566371f;
    param[2] = 750.0f;
    param[3] = 100.0f;
    set_process_chain(1, fx_buffer[1], fx_buffer[2], process_low_pass, param, 4, 32767);
    initialise_low_pass(&soundfx[1]);

    set_process_chain(2, fx_buffer[2], fx_buffer[3], process_chorus, param, 10, 32767);
    init_chorus(&soundfx[2]);

    param[0] = -0.8f;
    param[1] = -0.6f;
    param[2] = -0.7f;
    param[3] = -0.75f;
    param[4] = 2649.0f;
    param[5] = 4856.0f;
    param[6] = 6122.0f;
    param[7] = 4074.0f;

    param[8] = -0.8f;
    param[9] = -0.6f;
    param[10] = -0.7f;
    param[11] = -0.75f;
    param[12] = 2849.0f;
    param[13] = 4556.0f;
    param[14] = 6522.0f;
    param[15] = 3674.0f;

    param[16] = 0.70710678f;
    param[17] = 0.12f;

    set_process_chain(3, fx_buffer[3], fx_buffer[4], process_reverb, param, 18, 32767);
}

/*
================
initialise_fx
================
*/
void initialise_fx(void)
{
    int i;    // our name

    // BUG: this clears only the first of the five
    memset(soundfx, 0, sizeof(soundfx[0]));

    initdelays();

    for (i = 0; i < 5; i++) {
        fx_buffer[i] = memalign(64, 0x4000);
        if (fx_buffer[i] == NULL) {
            scePrintf("out of memory in %s line %d\n", "soundfx.c", 1095);
            while (1) {
            }
        }
        memset(fx_buffer[i], 0, 0x4000);
    }

    set_process_chain(0, fx_buffer[0], fx_buffer[1], process_allpass, NULL, 0, 32767);
    set_process_chain(1, fx_buffer[1], fx_buffer[2], process_allpass, NULL, 0, 32767);
    set_process_chain(2, fx_buffer[2], fx_buffer[3], process_allpass, NULL, 0, 32767);
    set_process_chain(3, fx_buffer[3], fx_buffer[4], process_allpass, NULL, 0, 32767);

    initialise_normal_mixer_fx();
}

/*
================
allpass

The all-pass in floats, not used any more
================
*/
float allpass(float sample, float *allpassmem, float gain)
{
    float b;    // our name

    b = *allpassmem;
    *allpassmem = gain * (sample + b);
    return b - sample;
}

/*
================
comb

The comb in floats, not used any more
================
*/
float comb(float sample, float *buf, float gain, int *step, float delay)
{
    int s;

    s = *step + 1;
    if (s > delay) {
        s = 0;
    }
    buf[*step] = sample + gain * buf[s];
    *step = s;
    return buf[s];
}

/*
================
allpassxx
================
*/
inline FIX allpassxx(FIX sample, FIX *allpassmem, FIX gain)
{
    FIX temp;    // our name

    temp = *allpassmem - sample;
    *allpassmem = fixmul(gain, sample + *allpassmem);
    return temp;
}

/*
================
combxx

A comb: a delay that feeds back. Returns what comes out of the delay
================
*/
inline FIX combxx(FIX sample, FIX *buf, FIX gain, int *step, FIX delay)
{
    int s;

    s = *step + 1;
    if (s > delay) {
        s = 0;
    }
    buf[*step] = sample + fixmul(gain, buf[s]);
    *step = s;
    return buf[s];
}

/*
================
reverb_l

Four combs side by side, then two all-passes
================
*/
inline void reverb_l(SOUND_FX *sound_fx, FIX *sampleL)
{
    FIX sL;

    sL = (combxx(*sampleL, comb_buf1L_fix, sound_fx->fixparam[0], &comb_step1L, sound_fx->fixparam[4])
            + combxx(*sampleL, comb_buf2L_fix, sound_fx->fixparam[1], &comb_step2L, sound_fx->fixparam[5])
            + combxx(*sampleL, comb_buf3L_fix, sound_fx->fixparam[2], &comb_step3L, sound_fx->fixparam[6])
            + combxx(*sampleL, comb_buf4L_fix, sound_fx->fixparam[3], &comb_step4L, sound_fx->fixparam[7])) >> 2;
    sL = allpassxx(sL, &allpassmem2L_fix, sound_fx->fixparam[16]);
    sL = allpassxx(sL, &allpassmem1L_fix, sound_fx->fixparam[16]);

    *sampleL = fixmul(float2fix(1.0f) - sound_fx->fixparam[17], *sampleL) + fixmul(sound_fx->fixparam[17], sL);
}

/*
================
reverb_r
================
*/
inline void reverb_r(SOUND_FX *sound_fx, FIX *sample)
{
    FIX sL;

    sL = (combxx(*sample, comb_buf1R_fix, sound_fx->fixparam[8], &comb_step1R, sound_fx->fixparam[12])
            + combxx(*sample, comb_buf2R_fix, sound_fx->fixparam[9], &comb_step2R, sound_fx->fixparam[13])
            + combxx(*sample, comb_buf3R_fix, sound_fx->fixparam[10], &comb_step3R, sound_fx->fixparam[14])
            + combxx(*sample, comb_buf4R_fix, sound_fx->fixparam[11], &comb_step4R, sound_fx->fixparam[15])) >> 2;
    sL = allpassxx(sL, &allpassmem2R_fix, sound_fx->fixparam[16]);
    sL = allpassxx(sL, &allpassmem1R_fix, sound_fx->fixparam[16]);

    *sample = fixmul(float2fix(1.0f) - sound_fx->fixparam[17], *sample) + fixmul(sound_fx->fixparam[17], sL);
}

/*
================
process_reverb
================
*/
int process_reverb(SOUND_FX *sound_fx, int nr_samples)
{
    int i;
    FIX data;
    int out;
    short *from;
    short *to;
    FIX one = 256;    // our name: it leaves no record, but the original multiplies by a register that holds 256

    from = sound_fx->input;
    to = sound_fx->output;

    for (i = nr_samples >> 1; i; i--) {
        data = *from++;
        reverb_l(sound_fx, &data);
        out = fixmul(*to + data, one);
        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }

        data = *from++;
        reverb_r(sound_fx, &data);
        out = fixmul(*to + data, one);
        if (out > 32767) {
            *to++ = 32767;
        } else if (out < -32768) {
            *to++ = -32768;
        } else {
            *to++ = out;
        }
    }
    return 0;
}
