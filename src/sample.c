// sample.c -- the 255 samples of a song: loading them from AIFF files, and the functions of the sample editor The
// editor's functions leave the sample as it is and return a changed copy. se_return gets the copy and its size in
// bytes.

#include "common.h"

static short *new_sample_ptr = NULL;
SAMPLE sample_ptr[256];

/*
================
get_free_sample_nr
================
*/
int get_free_sample_nr(void)
{
    int i;

    for (i = 1; i < 256; i++) {
        if (!sample_ptr[i].alloc_location) {
            return i;
        }
    }
    return -1;
}

/*
================
new_sample
================
*/
int new_sample(void)
{
    int sample_nr;

    sample_nr = get_free_sample_nr();

    if (sample_nr == -1) {
        scePrintf("FAILED TO CREATE NEW SAMPLE IN FILE :%s LINE%d\n", "sample.c", 55);
        return 0;
    }
    memset(&sample_ptr[sample_nr], 0, sizeof(sample_ptr[sample_nr]));
    return sample_nr;
}

/*
================
free_sample
================
*/
void free_sample(int sample_nr)
{
    NMF_free(sample_ptr[sample_nr].alloc_location);

    memset(&sample_ptr[sample_nr], 0, sizeof(sample_ptr[sample_nr]));
}

/*
================
use_sample
================
*/
int use_sample(int sample_nr)
{
    sample_ptr[sample_nr].instance++;

    return sample_ptr[sample_nr].instance;
}

/*
================
unuse_sample
================
*/
int unuse_sample(int sample_nr)
{
    return 1;
}

/*
================
FindText
================
*/
char *FindText(char *bin, char *text, int max)
{
    char *ptr;
    int len;
    int i;

    len = strlen(text);
    ptr = bin;
    for (i = 0; i < max - len; i++) {
        if (!memcmp(ptr, text, len)) {
            return ptr;
        }
        ptr++;
    }

    return NULL;
}

/*
================
update_sample_locations

After the heap has moved: corrects the pointers into the samples
================
*/
void update_sample_locations(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        if (sample_ptr[i].alloc_location) {
            sample_ptr[i].location = NMF_adjust_pointer(sample_ptr[i].location);
        }
    }
}

/*
================
init_samples
================
*/
void init_samples(void)
{
    memset(sample_ptr, 0, sizeof(sample_ptr));
    NMF_add_pointer_adjustment_callback(update_sample_locations);
}

/*
================
load_sample

Loads an AIFF file into a new sample. Looks for the parts of the file by their names, turns the bytes around, and takes
the loop from the markers "beg loop" and "end loop". Returns the sample's number, or -1
================
*/
int load_sample(char *filename)
{
    short *ptr;
    unsigned char *cptr;
    int i;
    int sample_start;
    int sample_rate;
    int aiffsize;
    int begloop = 0;
    int endloop = 0;
    int loop;
    int filesize;
    int loop_offset;
    int sample_nr;
    int sample_length;
    long Sign;
    long Exponent;
    long Mantissa;

    sample_nr = new_sample();
    if (sample_nr < 0) {
        return -1;
    }

    filesize = WadPositionFile(0, filename);
    sample_ptr[sample_nr].alloc_location = NMF_alloc(filesize + 64, 1, &sample_ptr[sample_nr]);
    if (!sample_ptr[sample_nr].alloc_location) {
        return -1;
    }

    memset(sample_ptr[sample_nr].alloc_location, 0, filesize + 64);
    WadReadFile(0, (char *) sample_ptr[sample_nr].alloc_location, filesize);

    ptr = (short *) FindText((char *) sample_ptr[sample_nr].alloc_location, "COMM", 100);
    if (!ptr) {
        return -1;
    }
    ptr += 5;
    cptr = (unsigned char *) ptr;
    aiffsize = 0;
    aiffsize |= *cptr++ << 24;
    aiffsize |= *cptr++ << 16;
    aiffsize |= *cptr++ << 8;
    aiffsize |= *cptr;
    aiffsize *= 2;

    ptr += 3;
    cptr = (unsigned char *) ptr;
    sample_rate = 0;

    Sign = *cptr & 1;
    Exponent = ((*cptr & 0x7F) << 8) | cptr[1];
    Mantissa = 0;
    for (i = 2; i < 8; i++) {
        Mantissa <<= 8;
        Mantissa |= cptr[i];
    }

    Exponent = (Exponent - 0x3FFF) & 0x7FFF;

    i = 47 - Exponent;

    Mantissa >>= i;

    sample_rate = Mantissa;

    ptr = (short *) FindText((char *) sample_ptr[sample_nr].alloc_location, "beg loop", filesize);
    if (!ptr) {
        loop = 0;
        loop_offset = -1;
    } else {
        loop = 1;
        cptr = (unsigned char *) ptr;
        cptr -= 2;
        begloop = 0;
        begloop |= *cptr--;
        begloop |= *cptr-- << 8;
        begloop |= *cptr-- << 16;
        begloop |= *cptr << 24;
        begloop *= 2;
    }

    ptr = (short *) FindText((char *) sample_ptr[sample_nr].alloc_location, "end loop", filesize);
    if (!ptr) {
        loop = 0;
        loop_offset = -1;
    } else {
        loop = 1;
        cptr = (unsigned char *) ptr;
        cptr -= 2;
        endloop = 0;
        endloop |= *cptr--;
        endloop |= *cptr-- << 8;
        endloop |= *cptr-- << 16;
        endloop |= *cptr << 24;
        endloop *= 2;
    }

    ptr = (short *) FindText((char *) sample_ptr[sample_nr].alloc_location, "SSND", 200);
    if (!ptr) {
        scePrintf("ERROR TEXT NOT FOUND @line %d\n", 254);
        return -1;
    }
    ptr++;
    ptr++;

    cptr = (unsigned char *) ptr;

    sample_length = 0;
    sample_length |= *cptr++ << 24;
    sample_length |= *cptr++ << 16;
    sample_length |= *cptr++ << 8;
    sample_length |= *cptr;

    ptr += 6;
    sample_start = (int) ptr - (int) sample_ptr[sample_nr].alloc_location;

    for (i = 0; i < aiffsize / 2; i++) {
        *ptr = ((*ptr & 0xFF00) >> 8) | ((*ptr & 0xFF) << 8);
        ptr++;
    }

    ptr = (short *) cptr;

    memset(sample_ptr[sample_nr].alloc_location + sample_start / 2 + aiffsize, 0, 16);

    sample_ptr[sample_nr].alloc_location = sample_ptr[sample_nr].alloc_location;
    sample_ptr[sample_nr].location = &sample_ptr[sample_nr].alloc_location[sample_start / 2];

    sample_ptr[sample_nr].length = aiffsize / 2 - 1;
    if (loop) {
        sample_ptr[sample_nr].loop_start = begloop / 2 - 1;
        sample_ptr[sample_nr].loop_end = endloop / 2 - 1;
    } else {
        sample_ptr[sample_nr].loop_start = aiffsize / 2 - 2;
        sample_ptr[sample_nr].loop_end = aiffsize / 2 - 2;
    }
    sample_ptr[sample_nr].recorded_rate = sample_rate;
    strncpy(sample_ptr[sample_nr].filename, filename, 128);

    if (library_previewing == 0) {
        char ShortName[64];

        strcpy(ShortName, strrchr(filename, '/') + 1);
        *strrchr(ShortName, '.') = '\0';

        add_item_to_palette(sample_palette, ShortName, (void *) sample_nr);
    }

    return sample_nr;
}

/*
================
sample_clear_all
================
*/
void sample_clear_all(void)
{
    int i;

    for (i = 255; i >= 0; i--) {
        if (sample_ptr[i].alloc_location) {
            NMF_free(sample_ptr[i].alloc_location);
            memset(&sample_ptr[i], 0, sizeof(sample_ptr[i]));
        }
    }
}

/*
================
hermite3

The value at x between y1 and y2, on a curve through all four
================
*/
float hermite3(float x, float y0, float y1, float y2, float y3)
{
    float c0;
    float c1;
    float c2;
    float c3;
    float y0my1;

    c0 = y1;
    c1 = (y2 - y0) * 0.5;
    y0my1 = y0 - y1;
    c3 = y1 - y2 + (y3 - y0my1 - y2) * 0.5;
    c2 = y0my1 + c1 - c3;

    return ((c3 * x + c2) * x + c1) * x + c0;
}

/*
================
linear
================
*/
float linear(float frac_pos, float xm1, float x0, float x1, float x2)
{
    return xm1 * (1.0f - frac_pos) + x0 * frac_pos;
}

/*
================
resample

Writes the sample in another rate. Returns its new length
================
*/
int resample(short *src, short *dest, int nr, int sr_from, int sr_to)
{
    int inpos;
    float finpos;
    float p;
    float scale;
    short xm1;
    short x0;
    short x1;
    short x2;
    int t;
    int i;

    i = 1;
    p = 1.0f;
    inpos = 1;
    scale = (float) sr_from / sr_to;
    while (inpos < nr) {
        inpos = (int) p;
        finpos = p - (int) p;

        xm1 = src[inpos - 1];
        x0 = src[inpos];
        x1 = src[inpos + 1];
        x2 = src[inpos + 2];

        t = (int) hermite3(finpos, xm1, x0, x1, x2);

        if (t > 0x7FFF) {
            t = 0x7FFF;
        }
        if (t < -32768) {
            t = -32768;
        }
        dest[i] = (int) (t + 0.5);
        p += scale;

        i++;
    }

    return i;
}

/*
================
upsample
================
*/
int upsample(short *source, short *dest, int sourceSize, int sourceFreq, int destFreq)
{
    int upsampleRate = destFreq * 10000 / sourceFreq;
    int destOffset = 0;
    int sampleGroupSize;
    int epsilon;
    int i;
    int j;

    epsilon = 0;

    if (destFreq <= sourceFreq) {
        return 0;
    }
    for (i = 0; i < sourceSize; i++) {
        epsilon += upsampleRate;
        sampleGroupSize = epsilon / 10000;
        epsilon -= sampleGroupSize * 10000;
        for (j = 0; j < sampleGroupSize; j++) {
            dest[destOffset + j] = source[i];
        }
        destOffset += sampleGroupSize;
    }
    return destOffset;
}

/*
================
downsample

Each new value is the mean of the old ones in its place
================
*/
int downsample(short *source, short *dest, int sourceSize, int sourceFreq, int destFreq)
{
    int downsampleRate = sourceFreq * 10000 / destFreq;
    int destSize = sourceSize * destFreq / sourceFreq;
    int srcOffset = 0;
    int sampleGroupSize;
    int epsilon;
    int i;
    int j;
    int sum;
    int sample;

    epsilon = 0;

    if (destFreq >= sourceFreq) {
        return 0;
    }
    for (i = 0; i < destSize; i++) {
        epsilon += downsampleRate;
        sampleGroupSize = epsilon / 10000;
        epsilon -= sampleGroupSize * 10000;

        sum = 0;
        for (j = 0; j < sampleGroupSize; j++) {
            sample = source[srcOffset + j];
            sum += sample;
        }

        dest[i] = sum / sampleGroupSize;

        srcOffset += sampleGroupSize;
    }
    return destSize;
}

/*
================
SE_trim_sample

Keeps the selection only. A sample has at least 32 values
================
*/
short *SE_trim_sample(SE_RETURN *se_return, short *sample_data, int start, int end)
{
    int act_size = end - start;
    int size = MAX(32, act_size) * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        if (new_sample_ptr) {
            memcpy(new_sample_ptr, &sample_data[start], size);
        }
        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_delete_from_sample
================
*/
short *SE_delete_from_sample(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end)
{
    int act_size = sample_size - (end - start);
    int size = MAX(32, act_size) * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        if (act_size < 32) {
            memset(new_sample_ptr, 0, size);
        } else {
            memcpy(new_sample_ptr, sample_data, start * 2);
            memcpy(start + new_sample_ptr, &sample_data[end], (sample_size - end) * 2);
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_normalise

Makes the selection as loud as possible
================
*/
short *SE_normalise(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end)
{
    int i;
    int maxv = 0;
    int size = sample_size * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        for (i = start; i < end; i++) {
            if (abs(new_sample_ptr[i]) > maxv) {
                maxv = abs(new_sample_ptr[i]);
            }
        }
        maxv = MAX(1, maxv);

        for (i = start; i < end; i++) {
            int t;

            t = new_sample_ptr[i];
            t = t * 32767 / maxv;
            new_sample_ptr[i] = t;
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_dc_offset

Moves the selection so that its highest and lowest values are the same distance from 0
================
*/
short *SE_dc_offset(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end)
{
    int i;
    int minv;
    int maxv;
    int diff;
    int size = sample_size * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        minv = maxv = new_sample_ptr[start];
        for (i = start + 1; i < end; i++) {
            maxv = MAX(maxv, new_sample_ptr[i]);
            minv = MIN(minv, new_sample_ptr[i]);
        }

        diff = minv + (maxv - minv) / 2;

        for (i = start; i < end; i++) {
            int t;

            t = new_sample_ptr[i];
            t -= diff;
            new_sample_ptr[i] = t;
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_volume
================
*/
short *SE_volume(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int volume)
{
    int i;
    int size = sample_size * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        for (i = start; i < end; i++) {
            int t;

            t = new_sample_ptr[i];
            t = t * volume / 100;
            new_sample_ptr[i] = t < -32767 ? -32767 : t > 32767 ? 32767 : t;
        }
        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_compress

Makes what is above the threshold quieter by the ratio, then everything as loud as possible. An envelope serves as the
curve
================
*/
short *SE_compress(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end,
        int threshold, int ratio)
{
    int i;
    int size = sample_size * 2;
    int threshold_value;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        ENVELOPE compress_env;
        ENVELOPE_PROCESS compress_env_process;
        int maxv;

        ratio = 100 - ratio;

        memcpy(new_sample_ptr, sample_data, size);

        threshold_value = threshold * 32767 / 100;

        compress_env.NrCalls = 999999;

        compress_env.nrpoints = 3;
        compress_env.points[0].offset = 0;
        compress_env.points[0].value = 0;
        compress_env.points[1].offset = 0x3FFF;
        compress_env.points[1].value = threshold_value;
        compress_env.points[2].offset = 0x7FFF;
        compress_env.points[2].value = threshold_value + (0x7FFF - threshold_value) * ratio / 100;

        initialise_envelope_process(&compress_env, &compress_env_process);

        compress_env_process.status = 2;

        for (i = start; i < end; i++) {
            int t;

            compress_env_process.position = sample_data[i];
            t = envelope_process(&compress_env, &compress_env_process);
            if (t > 0x7FFF) {
                t = 0x7FFF;
            }
            if (t < -32768) {
                t = -32768;
            }
            new_sample_ptr[i] = t;
        }

        maxv = abs(new_sample_ptr[start]);
        for (i = start + 1; i < end; i++) {
            if (abs(new_sample_ptr[i]) > maxv) {
                maxv = abs(new_sample_ptr[i]);
            }
        }
        maxv = MAX(1, maxv);

        for (i = start; i < end; i++) {
            int t;

            t = new_sample_ptr[i];
            t = t * 32767 / maxv;
            new_sample_ptr[i] = t;
        }
        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_low_pass_filter

Adds what a second filter lets through around the limit, twice, for the resonance
================
*/
short *SE_low_pass_filter(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int freq,
        int sampleRate, int resonanceWidth)
{
    int i;
    int size = sample_size * 2;
    float la[3];
    float lb[3];
    TBUF lbuf;
    float lc;
    float loutputSample;
    float ba[3];
    float bb[3];
    TBUF bbuf;
    float bc;
    float bd;
    float boutputSample;
    float cutOffFreq;
    float bandwidth;
    float centrefreq;

    memset(la, 0, sizeof(la));
    memset(lb, 0, sizeof(lb));
    memset(&lbuf, 0, sizeof(lbuf));
    memset(ba, 0, sizeof(ba));
    memset(bb, 0, sizeof(bb));
    memset(&bbuf, 0, sizeof(bbuf));
    lc = 0.0f;
    bc = 0.0f;
    bd = 0.0f;
    boutputSample = 0.0f;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        cutOffFreq = freq;

        lc = 1.0f / tanf(cutOffFreq * 3.1415927f / sampleRate);

        la[0] = 1.0 / (sqrt(2.0) * lc + 1.0 + lc * lc);
        la[1] = la[0] * 2.0f;
        la[2] = la[0];

        lb[0] = 2.0 * (1.0 - lc * lc) * la[0];
        lb[1] = (1.0 - sqrt(2.0) * lc + lc * lc) * la[0];

        bandwidth = resonanceWidth / 4;
        centrefreq = freq;

        bc = 1.0f / tanf(bandwidth * 3.1415927f / sampleRate);
        bd = cosf(centrefreq * DEG2RAD(360.0f) / sampleRate) * 2.0f;

        ba[0] = 1.0 / (bc + 1.0);
        ba[1] = 0.0f;
        ba[2] = -ba[0];

        bb[0] = -bc * bd * ba[0];
        bb[1] = (bc - 1.0) * ba[0];

        for (i = start; i < end; i++) {
            loutputSample = new_sample_ptr[i] * la[0] + la[1] * lbuf.x[0] + la[2] * lbuf.x[1] - lb[0] * lbuf.y[0]
                    - lb[1] * lbuf.y[1];
            lbuf.x[1] = lbuf.x[0];
            lbuf.x[0] = new_sample_ptr[i];
            lbuf.y[1] = lbuf.y[0];
            lbuf.y[0] = loutputSample;

            boutputSample = new_sample_ptr[i] * ba[0] + ba[1] * bbuf.x[0] + ba[2] * bbuf.x[1] - bb[0] * bbuf.y[0]
                    - bb[1] * bbuf.y[1];
            bbuf.x[1] = bbuf.x[0];
            bbuf.x[0] = new_sample_ptr[i];
            bbuf.y[1] = bbuf.y[0];
            bbuf.y[0] = boutputSample;

            new_sample_ptr[i] = (int) (loutputSample + boutputSample + boutputSample);
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_high_pass_filter
================
*/
short *SE_high_pass_filter(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int freq,
        int sampleRate, int resonanceWidth)
{
    int i;
    int size = sample_size * 2;
    float ha[3];
    float hb[3];
    TBUF hbuf;
    float hc;
    float houtputSample;
    float ba[3];
    float bb[3];
    TBUF bbuf;
    float bc;
    float bd;
    float boutputSample;
    float cutOffFreq;
    float bandwidth;
    float centrefreq;

    NEW_SAMPLE(size);
    memset(ha, 0, sizeof(ha));
    memset(hb, 0, sizeof(hb));
    memset(&hbuf, 0, sizeof(hbuf));
    memset(ba, 0, sizeof(ba));
    memset(bb, 0, sizeof(bb));
    memset(&bbuf, 0, sizeof(bbuf));
    hc = 0.0f;
    bc = 0.0f;
    bd = 0.0f;
    boutputSample = 0.0f;

    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        cutOffFreq = freq;

        hc = tanf(cutOffFreq * 3.1415927f / sampleRate);

        ha[0] = 1.0f / (sqrtf(2.0f) * hc + 1.0f + hc * hc);
        ha[1] = ha[0] * -2.0f;
        ha[2] = ha[0];

        hb[0] = (hc * hc - 1.0f) * 2.0f * ha[0];
        hb[1] = (1.0f - sqrtf(2.0f) * hc + hc * hc) * ha[0];

        bandwidth = resonanceWidth;
        centrefreq = freq;

        bc = 1.0f / tanf(bandwidth * 3.1415927f / sampleRate);
        bd = cosf(centrefreq * DEG2RAD(360.0f) / sampleRate) * 2.0f;

        ba[0] = 1.0f / (bc + 1.0f);
        ba[1] = 0.0f;
        ba[2] = -ba[0];

        bb[0] = -bc * bd * ba[0];
        bb[1] = (bc - 1.0) * ba[0];

        for (i = start; i < end; i++) {
            houtputSample = new_sample_ptr[i] * ha[0] + ha[1] * hbuf.x[0] + ha[2] * hbuf.x[1] - hb[0] * hbuf.y[0]
                    - hb[1] * hbuf.y[1];
            hbuf.x[1] = hbuf.x[0];
            hbuf.x[0] = new_sample_ptr[i];
            hbuf.y[1] = hbuf.y[0];
            hbuf.y[0] = houtputSample;

            boutputSample = new_sample_ptr[i] * ba[0] + ba[1] * bbuf.x[0] + ba[2] * bbuf.x[1] - bb[0] * bbuf.y[0]
                    - bb[1] * bbuf.y[1];
            bbuf.x[1] = bbuf.x[0];
            bbuf.x[0] = new_sample_ptr[i];
            bbuf.y[1] = bbuf.y[0];
            bbuf.y[0] = boutputSample;

            new_sample_ptr[i] = (int) (houtputSample + boutputSample + boutputSample);
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_band_pass_filter
================
*/
short *SE_band_pass_filter(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int freq,
        int sampleRate, int bandWidth)
{
    int i;
    int size = sample_size * 2;
    float ba[3];
    float bb[3];
    TBUF bbuf;
    float bc;
    float bd;
    float boutputSample;
    float centrefreq;

    memset(&bbuf, 0, sizeof(bbuf));
    memset(ba, 0, sizeof(ba));
    memset(bb, 0, sizeof(bb));
    bc = 0.0f;
    bd = 0.0f;
    boutputSample = 0.0f;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);

        centrefreq = freq;

        bc = 1.0f / tanf(bandWidth * 3.1415927f / sampleRate);
        bd = cosf(centrefreq * DEG2RAD(360.0f) / sampleRate) * 2.0f;

        ba[0] = 1.0f / (bc + 1.0f);
        ba[1] = 0.0f;
        ba[2] = -ba[0];

        bb[0] = -bc * bd * ba[0];
        bb[1] = (bc - 1.0f) * ba[0];

        for (i = start; i < end; i++) {
            boutputSample = new_sample_ptr[i] * ba[0] + ba[1] * bbuf.x[0] + ba[2] * bbuf.x[1] - bb[0] * bbuf.y[0]
                    - bb[1] * bbuf.y[1];
            bbuf.x[1] = bbuf.x[0];
            bbuf.x[0] = new_sample_ptr[i];
            bbuf.y[1] = bbuf.y[0];
            bbuf.y[0] = boutputSample;

            new_sample_ptr[i] = (int) boutputSample;
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_reverse
================
*/
short *SE_reverse(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end)
{
    int i;
    int j;
    int size;

    size = sample_size * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);
        for (i = start, j = end; i < j; i++, j--) {
            int t;

            t = new_sample_ptr[i];
            new_sample_ptr[i] = new_sample_ptr[j];
            new_sample_ptr[j] = t;
        }
        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_resample
================
*/
short *SE_resample(SE_RETURN *se_return, short *sample_data, int sample_size, int current_sample_rate,
        int new_sample_rate)
{
    int size = get_new_size(sample_size, current_sample_rate, new_sample_rate) * 2;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        resample(sample_data, new_sample_ptr, sample_size, current_sample_rate, new_sample_rate);
        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_timestretch

Repeats or leaves out parts of blocks of 512 values, so that the pitch stays the same
================
*/
short *SE_timestretch(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int percent)
{
    int size;
    int destBlockSize;
    int nrblocks;
    int sourceBlockSize;
    int sBlockPos;
    int dBlockPos;
    int sourceSamp;
    int destSamp;
    int newsize;
    int x;

    x = 0;

    size = sample_size - end + start + (percent + 100) * (end - start) / 100;
    newsize = size;
    size *= 2;

    NEW_SAMPLE(size);
    memset(new_sample_ptr, 0, size);

    if (new_sample_ptr) {
        sourceBlockSize = 512;
        destBlockSize = (percent + 100) * sourceBlockSize / 100;
        nrblocks = (end - start) / sourceBlockSize;

        sourceSamp = start;
        destSamp = start;
        while (sourceSamp < end) {
            dBlockPos = 0;
            sBlockPos = 0;
            while (dBlockPos < destBlockSize) {
                x += sample_data[sourceSamp + sBlockPos];
                x >>= 1;
                new_sample_ptr[destSamp] = x;
                dBlockPos++;
                sBlockPos++;
                destSamp++;
                if (destSamp == newsize) {
                    break;
                }
                if (sBlockPos > sourceBlockSize) {
                    sBlockPos = 0;
                }
            }
            if (destSamp == newsize) {
                break;
            }
            sourceSamp += sourceBlockSize;
        }

        memcpy(new_sample_ptr, sample_data, start * 2);
        memcpy(destSamp + new_sample_ptr, &sample_data[end], (sample_size - end) * 2);

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_mix

Mixes another sample into this one from start on
================
*/
short *SE_mix(SE_RETURN *se_return, short *sample_data, int sample_size, int start, short *mix_sample, int mix_length,
        int original, int copy)
{
    int i;
    int size = sample_size * 2;

    mix_length >>= 1;

    NEW_SAMPLE(size);
    if (new_sample_ptr) {
        memcpy(new_sample_ptr, sample_data, size);
        for (i = 0; i < mix_length; i++) {
            int t;

            t = new_sample_ptr[start + i] * original / 100 + mix_sample[i] * copy / 100;
            if (t > 0x7FFF) {
                t = 0x7FFF;
            }
            if (t < -32768) {
                t = -32768;
            }
            new_sample_ptr[start + i] = t;
        }

        if (se_return) {
            se_return->sample = new_sample_ptr;
            se_return->length = size;
        }
    }

    return new_sample_ptr;
}

/*
================
SE_reverb

Four comb filters side by side, then two all-pass filters
================
*/
short *SE_reverb(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int reverb_size,
        int wet_ratio)
{
    int size = sample_size * 2;
    float *comb_buffer[4];
    float comb_delay_size[4];
    int comb_counters[4];
    float allpassmem1;
    float allpassmem2;
    int t;
    int i;
    float reverb_amount;

    memset(comb_counters, 0, sizeof(comb_counters));

    reverb_amount = wet_ratio * 0.01f;

    t = (reverb_size + 100) * 17 / 100;
    comb_delay_size[0] = t * 0x4000 / 100;

    t = (reverb_size + 100) * 28 / 100;
    comb_delay_size[1] = t * 0x4000 / 100;

    t = (reverb_size + 100) * 40 / 100;
    comb_delay_size[2] = t * 0x4000 / 100;

    t = (reverb_size + 100) * 22 / 100;
    comb_delay_size[3] = t * 0x4000 / 100;

    new_sample_ptr = NMF_alloc(size, 1, &new_sample_ptr);
    if (!new_sample_ptr) {
        return NULL;
    }
    for (i = 0; i < 4; i++) {
        comb_buffer[i] = NMF_alloc((int) (comb_delay_size[i] * 4.0f), 1, &comb_buffer[i]);
        if (!comb_buffer[i]) {
            for (t = i - 1; t >= 0; t--) {
                NMF_free(comb_buffer[t]);
            }
            NMF_free(new_sample_ptr);
            new_sample_ptr = NULL;

            return NULL;
        }

        memset(comb_buffer[i], 0, (unsigned int) (comb_delay_size[i] * 4.0f));
    }

    memcpy(new_sample_ptr, sample_data, size);
    for (i = start; i < end; i++) {
        float sample;

        sample = (comb(new_sample_ptr[i], comb_buffer[0], -0.8f, comb_counters, comb_delay_size[0] - 1.0f)
                + comb(new_sample_ptr[i], comb_buffer[1], -0.7f, &comb_counters[1], comb_delay_size[1] - 1.0f)
                + comb(new_sample_ptr[i], comb_buffer[2], -0.6f, &comb_counters[2], comb_delay_size[2] - 1.0f)
                + comb(new_sample_ptr[i], comb_buffer[3], -0.75f, &comb_counters[3], comb_delay_size[3] - 1.0f)) / 4.0f;

        sample = reverb_amount * allpass(allpass(sample, &allpassmem2, 0.70710677f), &allpassmem1, 0.70710677f);

        sample += (1.0f - reverb_amount) * new_sample_ptr[i];

        if (sample > 32767.0f) {
            sample = 32767.0f;
        }
        if (sample < -32768.0f) {
            sample = -32768.0f;
        }
        new_sample_ptr[i] = (int) sample;

        if (i == comb_delay_size[0] - 10.0f) {
            t *= 2;
        }
    }
    if (se_return) {
        se_return->sample = new_sample_ptr;
        se_return->length = size;
    }

    for (t = 3; t >= 0; t--) {
        NMF_free(comb_buffer[t]);
    }
    return new_sample_ptr;
}

/*
================
SE_delay
================
*/
short *SE_delay(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int sample_rate,
        int delay_time, int wet_ratio_percent)
{
    int size = sample_size * 2;
    int i;
    short *delay_buf;
    int delay_buf_size;
    int delay_read_pos;
    int delay_write_pos;
    float wet_ratio;
    float dry_ratio;

    wet_ratio = wet_ratio_percent / 100.0f;
    dry_ratio = 1.0f;

    new_sample_ptr = NMF_alloc(size, 1, &new_sample_ptr);
    if (!new_sample_ptr) {
        return NULL;
    }
    delay_buf_size = delay_time * sample_rate / 1000;
    delay_buf = NMF_alloc(delay_buf_size * 2, 1, &delay_buf);
    if (!delay_buf) {
        NMF_free(new_sample_ptr);
        new_sample_ptr = NULL;

        return NULL;
    }

    delay_read_pos = 0;
    delay_write_pos = delay_time * sample_rate / 1000 - 1;

    memset(delay_buf, 0, delay_buf_size * 2);
    memcpy(new_sample_ptr, sample_data, size);

    for (i = start; i < end; i++) {
        int t;

        t = (int) (delay_buf[delay_write_pos] * wet_ratio + new_sample_ptr[i]);
        if (t > 0x7FFF) {
            t = 0x7FFF;
        }
        if (t < -32768) {
            t = -32768;
        }
        delay_buf[delay_write_pos] = t;

        new_sample_ptr[i] = delay_buf[delay_read_pos];
        if (++delay_read_pos == delay_buf_size) {
            delay_read_pos = 0;
        }
        if (++delay_write_pos == delay_buf_size) {
            delay_write_pos = 0;
        }
    }
    if (se_return) {
        se_return->sample = new_sample_ptr;
        se_return->length = size;
    }

    NMF_free(delay_buf);

    return new_sample_ptr;
}

/*
================
SE_chorus

Mixes in the sound of a moment ago. How long ago follows a sine
================
*/
short *SE_chorus(SE_RETURN *se_return, short *sample_data, int sample_size, int start, int end, int sample_rate,
        int wet_ratio_percent, int lfo_depth, int lfo_time)
{
    int size = sample_size * 2;
    int i;
    int chorus_buf_size;
    int chorus_write_pos;
    short *chorus_buf;
    float wet_ratio;
    float dry_ratio;
    float cyclecount;
    float cycleadd;
    float cyclelimit;
    float feedbackgain;
    float outputsample;
    float offset;
    float diff;
    float frac;

    chorus_buf_size = 24000;

    wet_ratio = wet_ratio_percent * 0.01f;
    dry_ratio = 1.0f - wet_ratio < 0.0f ? -(1.0f - wet_ratio) : 1.0f - wet_ratio;
    feedbackgain = 0.0f;

    chorus_write_pos = 0;
    cyclecount = 0.0f;
    cycleadd = DEG2RAD(360.0f) / (lfo_time * sample_rate / 1000);
    cyclelimit = lfo_depth;

    new_sample_ptr = NMF_alloc(size, 1, &new_sample_ptr);
    if (!new_sample_ptr) {
        return NULL;
    }
    chorus_buf = NMF_alloc(chorus_buf_size * 2, 1, &chorus_buf);
    if (!chorus_buf) {
        NMF_free(new_sample_ptr);
        new_sample_ptr = NULL;

        return NULL;
    }

    memset(chorus_buf, 0, chorus_buf_size * 2);
    memcpy(new_sample_ptr, sample_data, size);

    for (i = start; i < end; i++) {
        if (chorus_write_pos == chorus_buf_size) {
            chorus_write_pos = 0;
        }
        chorus_buf[chorus_write_pos] = new_sample_ptr[i];

        cyclecount += cycleadd;

        offset = chorus_write_pos - (sinf(cyclecount) * cyclelimit < 0.0f ? -(sinf(cyclecount) * cyclelimit)
                : sinf(cyclecount) * cyclelimit);
        if (offset < 0.0f) {
            offset += chorus_buf_size;
        }
        diff = chorus_buf[(int) (offset + 1.0f)] - chorus_buf[(int) offset];
        frac = 1.0f - (offset - (int) offset);

        outputsample = chorus_buf[(int) offset] + diff * frac;

        outputsample = outputsample * wet_ratio + new_sample_ptr[i] * dry_ratio;

        chorus_write_pos++;
        new_sample_ptr[i] = (int) outputsample;
    }

    if (se_return) {
        se_return->sample = new_sample_ptr;
        se_return->length = size;
    }

    NMF_free(chorus_buf);

    return new_sample_ptr;
}
