// vid_fxfunc.c -- the waves that move the parameters of the video effects. "co" is a quarter period ahead, "half" has
// the sign removed

#include "common.h"

float (*FX_function[26])(float x);

/*
================
getsine
================
*/
inline float getsine(float v)
{
    float ret;

    ret = sinf(v);
    return ret;
}

/*
================
gethalfsine
================
*/
inline float gethalfsine(float v)
{
    float ret;

    ret = sinf(v);
    if (ret < 0.0f) {
        ret = ret < 0.0f ? -ret : ret;
    }
    return ret;
}

/*
================
getcos
================
*/
inline float getcos(float v)
{
    float ret;

    ret = cosf(v);
    return ret;
}

/*
================
gethalfcos
================
*/
inline float gethalfcos(float v)
{
    float ret;

    ret = cosf(v);
    if (ret < 0.0f) {
        ret = ret < 0.0f ? -ret : ret;
    }
    return ret;
}

/*
================
gettri

Triangle: one straight line for each quarter of the period
================
*/
inline float gettri(float x)
{
    int quad;
    float section;

    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return section;
    case 1:
        return 1.0f - section;
    case 2:
        return -section;
    case 3:
        return -1.0f + section;
    }
    return 0.0f;
}

/*
================
gethalftri
================
*/
inline float gethalftri(float x)
{
    float r;

    r = gettri(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getcotri
================
*/
inline float getcotri(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return section;
    case 1:
        return 1.0f - section;
    case 2:
        return -section;
    case 3:
        return -1.0f + section;
    }
    return 0.0f;
}

/*
================
gethalfcotri
================
*/
inline float gethalfcotri(float x)
{
    float r;

    r = getcotri(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getramp

Sawtooth: rises to 1, then from -1 to 0
================
*/
inline float getramp(float x)
{
    int quad;
    float section;

    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return section / 2.0f;
    case 1:
        return 0.5 + section / 2.0f;
    case 2:
        return -1.0f + section / 2.0f;
    case 3:
        return -0.5 + section / 2.0f;
    }
    return 0.0f;
}

/*
================
gethalframp
================
*/
inline float gethalframp(float x)
{
    float r;

    r = getramp(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getcoramp
================
*/
inline float getcoramp(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return section / 2.0f;
    case 1:
        return 0.5 + section / 2.0f;
    case 2:
        return -1.0f + section / 2.0f;
    case 3:
        return -0.5 + section / 2.0f;
    }
    return 0.0f;
}

/*
================
gethalfcoramp
================
*/
inline float gethalfcoramp(float x)
{
    float r;

    r = getcoramp(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getsquare
================
*/
inline float getsquare(float x)
{
    int quad;
    float section;

    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfsquare
================
*/
inline float gethalfsquare(float x)
{
    float r;

    r = getsquare(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getcosquare
================
*/
inline float getcosquare(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcosquare
================
*/
inline float gethalfcosquare(float x)
{
    float r;

    r = getcosquare(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getpulse25

High for the first quarter of the period
================
*/
inline float getpulse25(float x)
{
    int quad;
    float section;

    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return -1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfpulse25
================
*/
inline float gethalfpulse25(float x)
{
    float r;

    r = getpulse25(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getcopulse25
================
*/
inline float getcopulse25(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return -1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcopulse25
================
*/
inline float gethalfcopulse25(float x)
{
    float r;

    r = getcopulse25(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getpulse75

High for three quarters
================
*/
inline float getpulse75(float x)
{
    int quad;
    float section;

    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return 1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfpulse75
================
*/
inline float gethalfpulse75(float x)
{
    float r;

    r = getpulse75(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getcopulse75
================
*/
inline float getcopulse75(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = (int) (x / 1.570796327);
    section = x - quad * 1.570796327;
    section /= 1.570796327;
    quad %= 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return 1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcopulse75
================
*/
inline float gethalfcopulse75(float x)
{
    float r;

    r = getcopulse75(x);
    if (r < 0.0f) {
        return r < 0.0f ? -r : r;
    }
    return r;
}

/*
================
getnoise
================
*/
inline float getnoise(float x)
{
    float r;

    r = rand() % 1000000;
    r /= 1000000.0f;
    return r;
}

/*
================
getdefault
================
*/
inline float getdefault(float x)
{
    float r;

    r = 1.0f;
    return r;
}

/*
================
initialise_fx_func
================
*/
void initialise_fx_func(void)
{
    FX_function[0] = getdefault;
    FX_function[1] = getsine;
    FX_function[2] = gethalfsine;
    FX_function[3] = getcos;
    FX_function[4] = gethalfcos;
    FX_function[5] = gettri;
    FX_function[6] = gethalftri;
    FX_function[7] = getcotri;
    FX_function[8] = gethalfcotri;
    FX_function[9] = getramp;
    FX_function[10] = gethalframp;
    FX_function[11] = getcoramp;
    FX_function[12] = gethalfcoramp;
    FX_function[13] = getsquare;
    FX_function[14] = gethalfsquare;
    FX_function[15] = getcosquare;
    FX_function[16] = gethalfcosquare;
    FX_function[17] = getpulse25;
    FX_function[18] = gethalfpulse25;
    FX_function[19] = getcopulse25;
    FX_function[20] = gethalfcopulse25;
    FX_function[21] = getpulse75;
    FX_function[22] = gethalfpulse75;
    FX_function[23] = getcopulse75;
    FX_function[24] = gethalfcopulse75;
    FX_function[25] = getnoise;
}
