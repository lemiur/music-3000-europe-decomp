// spectrum.c -- the display of the sound on the full screen: a wave, moving blocks, a bar for each channel, or a
// spectrum

#include "common.h"

int spectrum_style = 0;
int spectrum_mode = 0;
int spectrum_colour = 0;
int spectrum_buffer = 0;
int spectrum_size[2] = { 0 };
GROOVY_COLOURS groovy_colours[256] = {
    { 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0 },
    { 0, 255, 0, 255, 0, 0, 255, 0, 0, 0, 255, 0 },
    { 0, 255, 255, 255, 0, 0, 255, 0, 0, 0, 255, 255 },
    { 0, 0, 255, 255, 0, 0, 255, 0, 0, 0, 0, 255 },
    { 128, 128, 128, 255, 0, 0, 255, 0, 0, 128, 128, 128 },
    { 255, 0, 255, 255, 0, 0, 255, 0, 0, 255, 0, 255 },
    { 128, 128, 128, 255, 0, 0, 255, 0, 0, 128, 128, 128 },
    { 0, 128, 0, 255, 0, 0, 255, 0, 0, 0, 128, 0 },
    { 192, 192, 192, 255, 0, 0, 255, 0, 0, 192, 192, 192 },
    { 128, 0, 0, 255, 0, 0, 255, 0, 0, 128, 0, 0 },
    { 128, 128, 0, 255, 0, 0, 255, 0, 0, 128, 128, 0 },
    { 128, 0, 128, 255, 0, 0, 255, 0, 0, 128, 0, 128 },
    { 192, 192, 192, 255, 0, 0, 255, 0, 0, 192, 192, 192 },
    { 0, 128, 128, 255, 0, 0, 255, 0, 0, 0, 128, 128 },
    { 255, 255, 255, 255, 0, 0, 255, 0, 0, 255, 255, 255 },
    { 255, 255, 0, 255, 0, 0, 255, 0, 0, 255, 255, 0 },
    { 255, 0, 0, 0, 255, 0, 0, 255, 0, 255, 0, 0 },
    { 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0 },
    { 0, 255, 255, 0, 255, 0, 0, 255, 0, 0, 255, 255 },
    { 0, 0, 255, 0, 255, 0, 0, 255, 0, 0, 0, 255 },
    { 128, 128, 128, 0, 255, 0, 0, 255, 0, 128, 128, 128 },
    { 255, 0, 255, 0, 255, 0, 0, 255, 0, 255, 0, 255 },
    { 128, 128, 128, 0, 255, 0, 0, 255, 0, 128, 128, 128 },
    { 0, 128, 0, 0, 255, 0, 0, 255, 0, 0, 128, 0 },
    { 192, 192, 192, 0, 255, 0, 0, 255, 0, 192, 192, 192 },
    { 128, 0, 0, 0, 255, 0, 0, 255, 0, 128, 0, 0 },
    { 128, 128, 0, 0, 255, 0, 0, 255, 0, 128, 128, 0 },
    { 128, 0, 128, 0, 255, 0, 0, 255, 0, 128, 0, 128 },
    { 192, 192, 192, 0, 255, 0, 0, 255, 0, 192, 192, 192 },
    { 0, 128, 128, 0, 255, 0, 0, 255, 0, 0, 128, 128 },
    { 255, 255, 255, 0, 255, 0, 0, 255, 0, 255, 255, 255 },
    { 255, 255, 0, 0, 255, 0, 0, 255, 0, 255, 255, 0 },
    { 255, 0, 0, 0, 255, 255, 0, 255, 255, 255, 0, 0 },
    { 0, 255, 0, 0, 255, 255, 0, 255, 255, 0, 255, 0 },
    { 0, 255, 255, 0, 255, 255, 0, 255, 255, 0, 255, 255 },
    { 0, 0, 255, 0, 255, 255, 0, 255, 255, 0, 0, 255 },
    { 128, 128, 128, 0, 255, 255, 0, 255, 255, 128, 128, 128 },
    { 255, 0, 255, 0, 255, 255, 0, 255, 255, 255, 0, 255 },
    { 128, 128, 128, 0, 255, 255, 0, 255, 255, 128, 128, 128 },
    { 0, 128, 0, 0, 255, 255, 0, 255, 255, 0, 128, 0 },
    { 192, 192, 192, 0, 255, 255, 0, 255, 255, 192, 192, 192 },
    { 128, 0, 0, 0, 255, 255, 0, 255, 255, 128, 0, 0 },
    { 128, 128, 0, 0, 255, 255, 0, 255, 255, 128, 128, 0 },
    { 128, 0, 128, 0, 255, 255, 0, 255, 255, 128, 0, 128 },
    { 192, 192, 192, 0, 255, 255, 0, 255, 255, 192, 192, 192 },
    { 0, 128, 128, 0, 255, 255, 0, 255, 255, 0, 128, 128 },
    { 255, 255, 255, 0, 255, 255, 0, 255, 255, 255, 255, 255 },
    { 255, 255, 0, 0, 255, 255, 0, 255, 255, 255, 255, 0 },
    { 255, 0, 0, 0, 0, 255, 0, 0, 255, 255, 0, 0 },
    { 0, 255, 0, 0, 0, 255, 0, 0, 255, 0, 255, 0 },
    { 0, 255, 255, 0, 0, 255, 0, 0, 255, 0, 255, 255 },
    { 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255 },
    { 128, 128, 128, 0, 0, 255, 0, 0, 255, 128, 128, 128 },
    { 255, 0, 255, 0, 0, 255, 0, 0, 255, 255, 0, 255 },
    { 128, 128, 128, 0, 0, 255, 0, 0, 255, 128, 128, 128 },
    { 0, 128, 0, 0, 0, 255, 0, 0, 255, 0, 128, 0 },
    { 192, 192, 192, 0, 0, 255, 0, 0, 255, 192, 192, 192 },
    { 128, 0, 0, 0, 0, 255, 0, 0, 255, 128, 0, 0 },
    { 128, 128, 0, 0, 0, 255, 0, 0, 255, 128, 128, 0 },
    { 128, 0, 128, 0, 0, 255, 0, 0, 255, 128, 0, 128 },
    { 192, 192, 192, 0, 0, 255, 0, 0, 255, 192, 192, 192 },
    { 0, 128, 128, 0, 0, 255, 0, 0, 255, 0, 128, 128 },
    { 255, 255, 255, 0, 0, 255, 0, 0, 255, 255, 255, 255 },
    { 255, 255, 0, 0, 0, 255, 0, 0, 255, 255, 255, 0 },
    { 255, 0, 0, 128, 128, 128, 128, 128, 128, 255, 0, 0 },
    { 0, 255, 0, 128, 128, 128, 128, 128, 128, 0, 255, 0 },
    { 0, 255, 255, 128, 128, 128, 128, 128, 128, 0, 255, 255 },
    { 0, 0, 255, 128, 128, 128, 128, 128, 128, 0, 0, 255 },
    { 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128 },
    { 255, 0, 255, 128, 128, 128, 128, 128, 128, 255, 0, 255 },
    { 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128 },
    { 0, 128, 0, 128, 128, 128, 128, 128, 128, 0, 128, 0 },
    { 192, 192, 192, 128, 128, 128, 128, 128, 128, 192, 192, 192 },
    { 128, 0, 0, 128, 128, 128, 128, 128, 128, 128, 0, 0 },
    { 128, 128, 0, 128, 128, 128, 128, 128, 128, 128, 128, 0 },
    { 128, 0, 128, 128, 128, 128, 128, 128, 128, 128, 0, 128 },
    { 192, 192, 192, 128, 128, 128, 128, 128, 128, 192, 192, 192 },
    { 0, 128, 128, 128, 128, 128, 128, 128, 128, 0, 128, 128 },
    { 255, 255, 255, 128, 128, 128, 128, 128, 128, 255, 255, 255 },
    { 255, 255, 0, 128, 128, 128, 128, 128, 128, 255, 255, 0 },
    { 255, 0, 0, 255, 0, 255, 255, 0, 255, 255, 0, 0 },
    { 0, 255, 0, 255, 0, 255, 255, 0, 255, 0, 255, 0 },
    { 0, 255, 255, 255, 0, 255, 255, 0, 255, 0, 255, 255 },
    { 0, 0, 255, 255, 0, 255, 255, 0, 255, 0, 0, 255 },
    { 128, 128, 128, 255, 0, 255, 255, 0, 255, 128, 128, 128 },
    { 255, 0, 255, 255, 0, 255, 255, 0, 255, 255, 0, 255 },
    { 128, 128, 128, 255, 0, 255, 255, 0, 255, 128, 128, 128 },
    { 0, 128, 0, 255, 0, 255, 255, 0, 255, 0, 128, 0 },
    { 192, 192, 192, 255, 0, 255, 255, 0, 255, 192, 192, 192 },
    { 128, 0, 0, 255, 0, 255, 255, 0, 255, 128, 0, 0 },
    { 128, 128, 0, 255, 0, 255, 255, 0, 255, 128, 128, 0 },
    { 128, 0, 128, 255, 0, 255, 255, 0, 255, 128, 0, 128 },
    { 192, 192, 192, 255, 0, 255, 255, 0, 255, 192, 192, 192 },
    { 0, 128, 128, 255, 0, 255, 255, 0, 255, 0, 128, 128 },
    { 255, 255, 255, 255, 0, 255, 255, 0, 255, 255, 255, 255 },
    { 255, 255, 0, 255, 0, 255, 255, 0, 255, 255, 255, 0 },
    { 255, 0, 0, 128, 128, 128, 128, 128, 128, 255, 0, 0 },
    { 0, 255, 0, 128, 128, 128, 128, 128, 128, 0, 255, 0 },
    { 0, 255, 255, 128, 128, 128, 128, 128, 128, 0, 255, 255 },
    { 0, 0, 255, 128, 128, 128, 128, 128, 128, 0, 0, 255 },
    { 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128 },
    { 255, 0, 255, 128, 128, 128, 128, 128, 128, 255, 0, 255 },
    { 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128 },
    { 0, 128, 0, 128, 128, 128, 128, 128, 128, 0, 128, 0 },
    { 192, 192, 192, 128, 128, 128, 128, 128, 128, 192, 192, 192 },
    { 128, 0, 0, 128, 128, 128, 128, 128, 128, 128, 0, 0 },
    { 128, 128, 0, 128, 128, 128, 128, 128, 128, 128, 128, 0 },
    { 128, 0, 128, 128, 128, 128, 128, 128, 128, 128, 0, 128 },
    { 192, 192, 192, 128, 128, 128, 128, 128, 128, 192, 192, 192 },
    { 0, 128, 128, 128, 128, 128, 128, 128, 128, 0, 128, 128 },
    { 255, 255, 255, 128, 128, 128, 128, 128, 128, 255, 255, 255 },
    { 255, 255, 0, 128, 128, 128, 128, 128, 128, 255, 255, 0 },
    { 255, 0, 0, 0, 128, 0, 0, 128, 0, 255, 0, 0 },
    { 0, 255, 0, 0, 128, 0, 0, 128, 0, 0, 255, 0 },
    { 0, 255, 255, 0, 128, 0, 0, 128, 0, 0, 255, 255 },
    { 0, 0, 255, 0, 128, 0, 0, 128, 0, 0, 0, 255 },
    { 128, 128, 128, 0, 128, 0, 0, 128, 0, 128, 128, 128 },
    { 255, 0, 255, 0, 128, 0, 0, 128, 0, 255, 0, 255 },
    { 128, 128, 128, 0, 128, 0, 0, 128, 0, 128, 128, 128 },
    { 0, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0 },
    { 192, 192, 192, 0, 128, 0, 0, 128, 0, 192, 192, 192 },
    { 128, 0, 0, 0, 128, 0, 0, 128, 0, 128, 0, 0 },
    { 128, 128, 0, 0, 128, 0, 0, 128, 0, 128, 128, 0 },
    { 128, 0, 128, 0, 128, 0, 0, 128, 0, 128, 0, 128 },
    { 192, 192, 192, 0, 128, 0, 0, 128, 0, 192, 192, 192 },
    { 0, 128, 128, 0, 128, 0, 0, 128, 0, 0, 128, 128 },
    { 255, 255, 255, 0, 128, 0, 0, 128, 0, 255, 255, 255 },
    { 255, 255, 0, 0, 128, 0, 0, 128, 0, 255, 255, 0 },
    { 255, 0, 0, 192, 192, 192, 192, 192, 192, 255, 0, 0 },
    { 0, 255, 0, 192, 192, 192, 192, 192, 192, 0, 255, 0 },
    { 0, 255, 255, 192, 192, 192, 192, 192, 192, 0, 255, 255 },
    { 0, 0, 255, 192, 192, 192, 192, 192, 192, 0, 0, 255 },
    { 128, 128, 128, 192, 192, 192, 192, 192, 192, 128, 128, 128 },
    { 255, 0, 255, 192, 192, 192, 192, 192, 192, 255, 0, 255 },
    { 128, 128, 128, 192, 192, 192, 192, 192, 192, 128, 128, 128 },
    { 0, 128, 0, 192, 192, 192, 192, 192, 192, 0, 128, 0 },
    { 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192 },
    { 128, 0, 0, 192, 192, 192, 192, 192, 192, 128, 0, 0 },
    { 128, 128, 0, 192, 192, 192, 192, 192, 192, 128, 128, 0 },
    { 128, 0, 128, 192, 192, 192, 192, 192, 192, 128, 0, 128 },
    { 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192 },
    { 0, 128, 128, 192, 192, 192, 192, 192, 192, 0, 128, 128 },
    { 255, 255, 255, 192, 192, 192, 192, 192, 192, 255, 255, 255 },
    { 255, 255, 0, 192, 192, 192, 192, 192, 192, 255, 255, 0 },
    { 255, 0, 0, 128, 0, 0, 128, 0, 0, 255, 0, 0 },
    { 0, 255, 0, 128, 0, 0, 128, 0, 0, 0, 255, 0 },
    { 0, 255, 255, 128, 0, 0, 128, 0, 0, 0, 255, 255 },
    { 0, 0, 255, 128, 0, 0, 128, 0, 0, 0, 0, 255 },
    { 128, 128, 128, 128, 0, 0, 128, 0, 0, 128, 128, 128 },
    { 255, 0, 255, 128, 0, 0, 128, 0, 0, 255, 0, 255 },
    { 128, 128, 128, 128, 0, 0, 128, 0, 0, 128, 128, 128 },
    { 0, 128, 0, 128, 0, 0, 128, 0, 0, 0, 128, 0 },
    { 192, 192, 192, 128, 0, 0, 128, 0, 0, 192, 192, 192 },
    { 128, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0, 0 },
    { 128, 128, 0, 128, 0, 0, 128, 0, 0, 128, 128, 0 },
    { 128, 0, 128, 128, 0, 0, 128, 0, 0, 128, 0, 128 },
    { 192, 192, 192, 128, 0, 0, 128, 0, 0, 192, 192, 192 },
    { 0, 128, 128, 128, 0, 0, 128, 0, 0, 0, 128, 128 },
    { 255, 255, 255, 128, 0, 0, 128, 0, 0, 255, 255, 255 },
    { 255, 255, 0, 128, 0, 0, 128, 0, 0, 255, 255, 0 },
    { 255, 0, 0, 128, 128, 0, 128, 128, 0, 255, 0, 0 },
    { 0, 255, 0, 128, 128, 0, 128, 128, 0, 0, 255, 0 },
    { 0, 255, 255, 128, 128, 0, 128, 128, 0, 0, 255, 255 },
    { 0, 0, 255, 128, 128, 0, 128, 128, 0, 0, 0, 255 },
    { 128, 128, 128, 128, 128, 0, 128, 128, 0, 128, 128, 128 },
    { 255, 0, 255, 128, 128, 0, 128, 128, 0, 255, 0, 255 },
    { 128, 128, 128, 128, 128, 0, 128, 128, 0, 128, 128, 128 },
    { 0, 128, 0, 128, 128, 0, 128, 128, 0, 0, 128, 0 },
    { 192, 192, 192, 128, 128, 0, 128, 128, 0, 192, 192, 192 },
    { 128, 0, 0, 128, 128, 0, 128, 128, 0, 128, 0, 0 },
    { 128, 128, 0, 128, 128, 0, 128, 128, 0, 128, 128, 0 },
    { 128, 0, 128, 128, 128, 0, 128, 128, 0, 128, 0, 128 },
    { 192, 192, 192, 128, 128, 0, 128, 128, 0, 192, 192, 192 },
    { 0, 128, 128, 128, 128, 0, 128, 128, 0, 0, 128, 128 },
    { 255, 255, 255, 128, 128, 0, 128, 128, 0, 255, 255, 255 },
    { 255, 255, 0, 128, 128, 0, 128, 128, 0, 255, 255, 0 },
    { 255, 0, 0, 128, 0, 128, 128, 0, 128, 255, 0, 0 },
    { 0, 255, 0, 128, 0, 128, 128, 0, 128, 0, 255, 0 },
    { 0, 255, 255, 128, 0, 128, 128, 0, 128, 0, 255, 255 },
    { 0, 0, 255, 128, 0, 128, 128, 0, 128, 0, 0, 255 },
    { 128, 128, 128, 128, 0, 128, 128, 0, 128, 128, 128, 128 },
    { 255, 0, 255, 128, 0, 128, 128, 0, 128, 255, 0, 255 },
    { 128, 128, 128, 128, 0, 128, 128, 0, 128, 128, 128, 128 },
    { 0, 128, 0, 128, 0, 128, 128, 0, 128, 0, 128, 0 },
    { 192, 192, 192, 128, 0, 128, 128, 0, 128, 192, 192, 192 },
    { 128, 0, 0, 128, 0, 128, 128, 0, 128, 128, 0, 0 },
    { 128, 128, 0, 128, 0, 128, 128, 0, 128, 128, 128, 0 },
    { 128, 0, 128, 128, 0, 128, 128, 0, 128, 128, 0, 128 },
    { 192, 192, 192, 128, 0, 128, 128, 0, 128, 192, 192, 192 },
    { 0, 128, 128, 128, 0, 128, 128, 0, 128, 0, 128, 128 },
    { 255, 255, 255, 128, 0, 128, 128, 0, 128, 255, 255, 255 },
    { 255, 255, 0, 128, 0, 128, 128, 0, 128, 255, 255, 0 },
    { 255, 0, 0, 192, 192, 192, 192, 192, 192, 255, 0, 0 },
    { 0, 255, 0, 192, 192, 192, 192, 192, 192, 0, 255, 0 },
    { 0, 255, 255, 192, 192, 192, 192, 192, 192, 0, 255, 255 },
    { 0, 0, 255, 192, 192, 192, 192, 192, 192, 0, 0, 255 },
    { 128, 128, 128, 192, 192, 192, 192, 192, 192, 128, 128, 128 },
    { 255, 0, 255, 192, 192, 192, 192, 192, 192, 255, 0, 255 },
    { 128, 128, 128, 192, 192, 192, 192, 192, 192, 128, 128, 128 },
    { 0, 128, 0, 192, 192, 192, 192, 192, 192, 0, 128, 0 },
    { 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192 },
    { 128, 0, 0, 192, 192, 192, 192, 192, 192, 128, 0, 0 },
    { 128, 128, 0, 192, 192, 192, 192, 192, 192, 128, 128, 0 },
    { 128, 0, 128, 192, 192, 192, 192, 192, 192, 128, 0, 128 },
    { 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192, 192 },
    { 0, 128, 128, 192, 192, 192, 192, 192, 192, 0, 128, 128 },
    { 255, 255, 255, 192, 192, 192, 192, 192, 192, 255, 255, 255 },
    { 255, 255, 0, 192, 192, 192, 192, 192, 192, 255, 255, 0 },
    { 255, 0, 0, 0, 128, 128, 0, 128, 128, 255, 0, 0 },
    { 0, 255, 0, 0, 128, 128, 0, 128, 128, 0, 255, 0 },
    { 0, 255, 255, 0, 128, 128, 0, 128, 128, 0, 255, 255 },
    { 0, 0, 255, 0, 128, 128, 0, 128, 128, 0, 0, 255 },
    { 128, 128, 128, 0, 128, 128, 0, 128, 128, 128, 128, 128 },
    { 255, 0, 255, 0, 128, 128, 0, 128, 128, 255, 0, 255 },
    { 128, 128, 128, 0, 128, 128, 0, 128, 128, 128, 128, 128 },
    { 0, 128, 0, 0, 128, 128, 0, 128, 128, 0, 128, 0 },
    { 192, 192, 192, 0, 128, 128, 0, 128, 128, 192, 192, 192 },
    { 128, 0, 0, 0, 128, 128, 0, 128, 128, 128, 0, 0 },
    { 128, 128, 0, 0, 128, 128, 0, 128, 128, 128, 128, 0 },
    { 128, 0, 128, 0, 128, 128, 0, 128, 128, 128, 0, 128 },
    { 192, 192, 192, 0, 128, 128, 0, 128, 128, 192, 192, 192 },
    { 0, 128, 128, 0, 128, 128, 0, 128, 128, 0, 128, 128 },
    { 255, 255, 255, 0, 128, 128, 0, 128, 128, 255, 255, 255 },
    { 255, 255, 0, 0, 128, 128, 0, 128, 128, 255, 255, 0 },
    { 255, 0, 0, 255, 255, 255, 255, 255, 255, 255, 0, 0 },
    { 0, 255, 0, 255, 255, 255, 255, 255, 255, 0, 255, 0 },
    { 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 255, 255 },
    { 0, 0, 255, 255, 255, 255, 255, 255, 255, 0, 0, 255 },
    { 128, 128, 128, 255, 255, 255, 255, 255, 255, 128, 128, 128 },
    { 255, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 255 },
    { 128, 128, 128, 255, 255, 255, 255, 255, 255, 128, 128, 128 },
    { 0, 128, 0, 255, 255, 255, 255, 255, 255, 0, 128, 0 },
    { 192, 192, 192, 255, 255, 255, 255, 255, 255, 192, 192, 192 },
    { 128, 0, 0, 255, 255, 255, 255, 255, 255, 128, 0, 0 },
    { 128, 128, 0, 255, 255, 255, 255, 255, 255, 128, 128, 0 },
    { 128, 0, 128, 255, 255, 255, 255, 255, 255, 128, 0, 128 },
    { 192, 192, 192, 255, 255, 255, 255, 255, 255, 192, 192, 192 },
    { 0, 128, 128, 255, 255, 255, 255, 255, 255, 0, 128, 128 },
    { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
    { 255, 255, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0 },
    { 255, 0, 0, 255, 255, 0, 255, 255, 0, 255, 0, 0 },
    { 0, 255, 0, 255, 255, 0, 255, 255, 0, 0, 255, 0 },
    { 0, 255, 255, 255, 255, 0, 255, 255, 0, 0, 255, 255 },
    { 0, 0, 255, 255, 255, 0, 255, 255, 0, 0, 0, 255 },
    { 128, 128, 128, 255, 255, 0, 255, 255, 0, 128, 128, 128 },
    { 255, 0, 255, 255, 255, 0, 255, 255, 0, 255, 0, 255 },
    { 128, 128, 128, 255, 255, 0, 255, 255, 0, 128, 128, 128 },
    { 0, 128, 0, 255, 255, 0, 255, 255, 0, 0, 128, 0 },
    { 192, 192, 192, 255, 255, 0, 255, 255, 0, 192, 192, 192 },
    { 128, 0, 0, 255, 255, 0, 255, 255, 0, 128, 0, 0 },
    { 128, 128, 0, 255, 255, 0, 255, 255, 0, 128, 128, 0 },
    { 128, 0, 128, 255, 255, 0, 255, 255, 0, 128, 0, 128 },
    { 192, 192, 192, 255, 255, 0, 255, 255, 0, 192, 192, 192 },
    { 0, 128, 128, 255, 255, 0, 255, 255, 0, 0, 128, 128 },
    { 255, 255, 255, 255, 255, 0, 255, 255, 0, 255, 255, 255 },
    { 255, 255, 0, 255, 255, 0, 255, 255, 0, 255, 255, 0 }
};
SPRITE_LIST *fft_sprite;
TRI_LIST_SMOOTH *spectrum_block;
LINE_LIST *spectrum_lines;
SPRITE_LIST *underblocks;
float merged[2][2048];
float filtered[2048];
EQUALIZER the_eq;
FFT_SPRITE_COLS fft_sprite_cols[8];

/*
================
init_spectrum
================
*/
void init_spectrum(void)
{
    spectrum_lines = create_line_list(256);
    spectrum_block = create_tri_list_smooth(128);
    fft_sprite = create_sprite_list(128, 10, 10);
    underblocks = create_sprite_list(64, 2, 4);

    spectrum_mode = spectrum_style = spectrum_buffer = 0;
    spectrum_colour = 16;
}

/*
================
spectrum_change_alpha
================
*/
void spectrum_change_alpha(int a)
{
    the_eq.alpha = a;
}

/*
================
set_equalizer_xy

Moves the display
================
*/
void set_equalizer_xy(int x, int y)
{
    int i;
    int t;
    int c;
    int r;

    the_eq.x = x;
    the_eq.y = y;

    for (i = 0, t = 0; i < 64; i++, t++) {
        spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz2.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz2.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz3.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz3.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz3.z = the_eq.z + 4;
        t++;
        spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz2.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz2.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz3.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz3.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz3.z = the_eq.z + 4;
    }

    for (i = 0; i < 64; i++) {
        underblocks->sprite_set->sprite_list[i].xyz1.x = ((the_eq.x + i * 4 + 1) << 4) + 27648;
        underblocks->sprite_set->sprite_list[i].xyz1.y = (the_eq.y << 4) + 28672;
        underblocks->sprite_set->sprite_list[i].xyz1.z = the_eq.z;
        underblocks->sprite_set->sprite_list[i].xyz2.x = ((the_eq.x + i * 4 + 2) << 4) + 27648;
        underblocks->sprite_set->sprite_list[i].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        underblocks->sprite_set->sprite_list[i].xyz2.z = the_eq.z;
    }

    t = the_eq.h / 8;
    for (c = 0, i = 0; c < 16; c++) {
        for (r = 0; r < 8; r++, i++) {
            fft_sprite->sprite_set->sprite_list[i].xyz1.x = ((the_eq.x + c * 16) << 4) + 27648;
            fft_sprite->sprite_set->sprite_list[i].xyz1.y = ((the_eq.y + r * t + 4) << 4) + 28672;
            fft_sprite->sprite_set->sprite_list[i].xyz1.z = the_eq.z;

            fft_sprite->sprite_set->sprite_list[i].xyz2.x = ((the_eq.x + c * 16 + 14) << 4) + 27648;
            fft_sprite->sprite_set->sprite_list[i].xyz2.y = ((the_eq.y + r * t + (t - 2) + 4) << 4) + 28672;
            fft_sprite->sprite_set->sprite_list[i].xyz2.z = the_eq.z;
        }
    }
}

/*
================
spectrum_change_Block_col

Sets the colours of the four corners of the bars, from the top left on
================
*/
void spectrum_change_Block_col(int r0, int g0, int b0, int r1, int g1, int b1, int r2, int g2, int b2, int r3,
        int g3, int b3)
{
    int i;
    int t;

    the_eq.block_col[0][0] = r0;
    the_eq.block_col[0][1] = g0;
    the_eq.block_col[0][2] = b0;

    the_eq.block_col[1][0] = r1;
    the_eq.block_col[1][1] = g1;
    the_eq.block_col[1][2] = b1;

    the_eq.block_col[2][0] = r2;
    the_eq.block_col[2][1] = g2;
    the_eq.block_col[2][2] = b2;

    the_eq.block_col[3][0] = r3;
    the_eq.block_col[3][1] = g3;
    the_eq.block_col[3][2] = b3;

    for (i = 0, t = 0; i < 64; i++, t++) {
        spectrum_block->tri_set->tri_list[t].rgb1.r = the_eq.block_col[0][0];
        spectrum_block->tri_set->tri_list[t].rgb1.g = the_eq.block_col[0][1];
        spectrum_block->tri_set->tri_list[t].rgb1.b = the_eq.block_col[0][2];
        spectrum_block->tri_set->tri_list[t].rgb1.a = 128;
        spectrum_block->tri_set->tri_list[t].rgb2.r = the_eq.block_col[1][0];
        spectrum_block->tri_set->tri_list[t].rgb2.g = the_eq.block_col[1][1];
        spectrum_block->tri_set->tri_list[t].rgb2.b = the_eq.block_col[1][2];
        spectrum_block->tri_set->tri_list[t].rgb2.a = 128;
        spectrum_block->tri_set->tri_list[t].rgb3.r = the_eq.block_col[2][0];
        spectrum_block->tri_set->tri_list[t].rgb3.g = the_eq.block_col[2][1];
        spectrum_block->tri_set->tri_list[t].rgb3.b = the_eq.block_col[2][2];
        spectrum_block->tri_set->tri_list[t].rgb3.a = 128;
        t++;
        spectrum_block->tri_set->tri_list[t].rgb1.r = the_eq.block_col[0][0];
        spectrum_block->tri_set->tri_list[t].rgb1.g = the_eq.block_col[0][1];
        spectrum_block->tri_set->tri_list[t].rgb1.b = the_eq.block_col[0][2];
        spectrum_block->tri_set->tri_list[t].rgb1.a = 128;
        spectrum_block->tri_set->tri_list[t].rgb2.r = the_eq.block_col[2][0];
        spectrum_block->tri_set->tri_list[t].rgb2.g = the_eq.block_col[2][1];
        spectrum_block->tri_set->tri_list[t].rgb2.b = the_eq.block_col[2][2];
        spectrum_block->tri_set->tri_list[t].rgb2.a = 128;
        spectrum_block->tri_set->tri_list[t].rgb3.r = the_eq.block_col[3][0];
        spectrum_block->tri_set->tri_list[t].rgb3.g = the_eq.block_col[3][1];
        spectrum_block->tri_set->tri_list[t].rgb3.b = the_eq.block_col[3][2];
        spectrum_block->tri_set->tri_list[t].rgb3.a = 128;
    }
}

/*
================
set_spectrum_colours

Takes the colours of all displays from the table, with a run of colours for the lines and for the blocks
================
*/
void set_spectrum_colours(void)
{
    int i;
    float step[3];
    float add[3];

    add[0] = groovy_colours[spectrum_colour].r1;
    add[1] = groovy_colours[spectrum_colour].g1;
    add[2] = groovy_colours[spectrum_colour].b1;
    step[0] = ((float) groovy_colours[spectrum_colour].r0 - (float) groovy_colours[spectrum_colour].r1)
            * (1.0f / 256.0f);
    step[1] = ((float) groovy_colours[spectrum_colour].g0 - (float) groovy_colours[spectrum_colour].g1)
            * (1.0f / 256.0f);
    step[2] = ((float) groovy_colours[spectrum_colour].b0 - (float) groovy_colours[spectrum_colour].b1)
            * (1.0f / 256.0f);

    spectrum_lines->nr_lines = 256;
    for (i = 0; i < 256; i++) {
        spectrum_lines->line_set->line_list[i].rgb.r = (int) add[0];
        spectrum_lines->line_set->line_list[i].rgb.g = (int) add[1];
        spectrum_lines->line_set->line_list[i].rgb.b = (int) add[2];
        spectrum_lines->line_set->line_list[i].rgb.a = 128;
        add[0] += step[0];
        add[1] += step[1];
        add[2] += step[2];
    }

    spectrum_change_Block_col(groovy_colours[spectrum_colour].r0, groovy_colours[spectrum_colour].g0,
            groovy_colours[spectrum_colour].b0, groovy_colours[spectrum_colour].r1, groovy_colours[spectrum_colour].g1,
            groovy_colours[spectrum_colour].b1, groovy_colours[spectrum_colour].r2, groovy_colours[spectrum_colour].g2,
            groovy_colours[spectrum_colour].b2, groovy_colours[spectrum_colour].r3, groovy_colours[spectrum_colour].g3,
            groovy_colours[spectrum_colour].b3);

    add[0] = groovy_colours[spectrum_colour].r1;
    add[1] = groovy_colours[spectrum_colour].g1;
    add[2] = groovy_colours[spectrum_colour].b1;
    step[0] = ((float) groovy_colours[spectrum_colour].r0 - (float) groovy_colours[spectrum_colour].r1) * (1.0f / 8.0f);
    step[1] = ((float) groovy_colours[spectrum_colour].g0 - (float) groovy_colours[spectrum_colour].g1) * (1.0f / 8.0f);
    step[2] = ((float) groovy_colours[spectrum_colour].b0 - (float) groovy_colours[spectrum_colour].b1) * (1.0f / 8.0f);

    for (i = 0; i < 8; i++) {
        fft_sprite_cols[i].r = add[0];
        fft_sprite_cols[i].g = add[1];
        fft_sprite_cols[i].b = add[2];
        add[0] += step[0];
        add[1] += step[1];
        add[2] += step[2];
    }
}

/*
================
create_equalizer
================
*/
void create_equalizer(int x, int y, int z, int w, int h, int style, int nr_channels, int nr_steps, int Hspacing,
        int Vspacing, int fall_rate, int peak_fall_delay, int peak_fall_rate, char block_bground)
{
    int i;
    int t;
    int r;
    int c;
    int prev_x;
    int prev_y;

    the_eq.x = x;
    the_eq.y = y;
    the_eq.w = w;
    the_eq.h = h;
    the_eq.z = z;

    the_eq.alpha = 128;

    the_eq.style = style;
    the_eq.nr_channels = nr_channels;
    the_eq.nr_steps = nr_steps;
    the_eq.fall_rate = fall_rate;
    the_eq.Hspacing = Hspacing;
    the_eq.Vspacing = Vspacing;

    the_eq.peak_fall_delay = peak_fall_delay;
    the_eq.peak_fall_rate = peak_fall_rate;
    the_eq.block_bground = block_bground;

    the_eq.back_col[0] = 32;
    the_eq.back_col[1] = 32;
    the_eq.back_col[2] = 64;

    the_eq.line_col[0] = 255;
    the_eq.line_col[1] = 255;
    the_eq.line_col[2] = 32;

    prev_x = (x << 4) + 27648;
    prev_y = ((y + h / 2) << 4) + 28672;

    spectrum_lines->nr_lines = 256;
    for (i = 0; i < 256; i++) {
        spectrum_lines->line_set->line_list[i].xyz1.x = prev_x;
        spectrum_lines->line_set->line_list[i].xyz1.y = prev_y;
        spectrum_lines->line_set->line_list[i].xyz1.z = the_eq.z;

        spectrum_lines->line_set->line_list[i].xyz2.x = ((the_eq.x + i) << 4) + 27648;
        spectrum_lines->line_set->line_list[i].xyz2.y = ((the_eq.y + the_eq.h / 2) << 4) + 28672;
        spectrum_lines->line_set->line_list[i].xyz2.z = the_eq.z;

        prev_x = spectrum_lines->line_set->line_list[i].xyz2.x;
        prev_y = spectrum_lines->line_set->line_list[i].xyz2.y;
    }

    spectrum_block->nr_tris = 128;
    for (i = 0, t = 0; i < 64; i++, t++) {
        spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz2.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz2.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz3.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz3.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz3.z = the_eq.z + 4;
        t++;
        spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz2.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz2.z = the_eq.z + 4;

        spectrum_block->tri_set->tri_list[t].xyz3.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
        spectrum_block->tri_set->tri_list[t].xyz3.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        spectrum_block->tri_set->tri_list[t].xyz3.z = the_eq.z + 4;
    }

    underblocks->nr_sprites = 64;
    for (i = 0; i < 64; i++) {
        underblocks->sprite_set->sprite_list[i].xyz1.x = ((the_eq.x + i * 4 + 1) << 4) + 27648;
        underblocks->sprite_set->sprite_list[i].xyz1.y = (the_eq.y << 4) + 28672;
        underblocks->sprite_set->sprite_list[i].xyz1.z = the_eq.z;
        underblocks->sprite_set->sprite_list[i].xyz2.x = ((the_eq.x + i * 4 + 2) << 4) + 27648;
        underblocks->sprite_set->sprite_list[i].xyz2.y = ((the_eq.y + the_eq.h) << 4) + 28672;
        underblocks->sprite_set->sprite_list[i].xyz2.z = the_eq.z;
        underblocks->sprite_set->sprite_list[i].rgb.r = 84;
        underblocks->sprite_set->sprite_list[i].rgb.g = 84;
        underblocks->sprite_set->sprite_list[i].rgb.b = 84;
        underblocks->sprite_set->sprite_list[i].rgb.a = 128;
    }

    t = the_eq.h / 8;
    for (c = 0, i = 0; c < 16; c++) {
        for (r = 0; r < 8; r++, i++) {
            fft_sprite->sprite_set->sprite_list[i].xyz1.x = ((the_eq.x + c * 16) << 4) + 27648;
            fft_sprite->sprite_set->sprite_list[i].xyz1.y = ((the_eq.y + r * t + 4) << 4) + 28672;
            fft_sprite->sprite_set->sprite_list[i].xyz1.z = the_eq.z;

            fft_sprite->sprite_set->sprite_list[i].xyz2.x = ((the_eq.x + c * 16 + 14) << 4) + 27648;
            fft_sprite->sprite_set->sprite_list[i].xyz2.y = ((the_eq.y + r * t + (t - 2) + 4) << 4) + 28672;
            fft_sprite->sprite_set->sprite_list[i].xyz2.z = the_eq.z;
        }
    }

    fft_sprite->nr_sprites = 128;
    set_spectrum_colours();
}

/*
================
spectrum_change_line_col
================
*/
void spectrum_change_line_col(int r, int g, int b)
{
    the_eq.line_col[0] = r;
    the_eq.line_col[1] = g;
    the_eq.line_col[2] = b;
}

/*
================
spectrum_change_peak_col
================
*/
void spectrum_change_peak_col(int r, int g, int b)
{
    the_eq.peak_colour[0] = r;
    the_eq.peak_colour[1] = g;
    the_eq.peak_colour[2] = b;
}

/*
================
spectrum_change_back_col
================
*/
void spectrum_change_back_col(int r, int g, int b)
{
    the_eq.back_col[0] = r;
    the_eq.back_col[1] = g;
    the_eq.back_col[2] = b;
}

/*
================
spectrum_change_style
================
*/
void spectrum_change_style(int style)
{
    the_eq.style = style;
}

/*
================
Hartley_In_Fast_InPlace

The fast Hartley transform: a Fourier transform for real numbers
================
*/
void Hartley_In_Fast_InPlace(float *outb, int Len)
{
    int i;
    int j;
    int m;
    int n;
    int p;
    float wi;
    float wr;
    float wpi;
    float wpr;
    float temp;
    float theta;
    float t1;
    float root;    // our name

    j = Len >> 1;
    for (i = 1; i < Len - 1; i++) {
        if (i < j) {
            temp = outb[i];
            outb[i] = outb[j];
            outb[j] = temp;
        }
        m = Len >> 1;
        while (m > 0 && j >= m) {
            j -= m;
            m >>= 1;
        }
        j += m;
    }

    j = 0;
    while (j < Len) {
        temp = outb[j + 1];
        outb[j + 1] = outb[j] - temp;
        outb[j] = outb[j] + temp;
        j += 2;
    }

    j = 0;
    while (j < Len) {
        // BUG: this belongs to the end of the loop. The first four elements are left out, and four behind the end are
        // changed
        j += 4;
        temp = outb[j + 2];
        outb[j + 2] = outb[j] - temp;
        outb[j] = outb[j] + temp;
        temp = outb[j + 3];
        outb[j + 3] = outb[j + 1] - temp;
        outb[j + 1] = outb[j + 1] + temp;
    }

    root = sqrtf(0.5f);
    j = 0;
    while (j < Len) {
        temp = outb[j + 4];
        outb[j + 4] = outb[j] - temp;
        outb[j] = outb[j] + temp;
        temp = outb[j + 6];
        outb[j + 6] = outb[j + 2] - temp;
        outb[j + 2] = outb[j + 2] + temp;
        temp = outb[j + 7];
        wr = root * (outb[j + 5] - temp);
        outb[j + 7] = outb[j + 3] - wr;
        outb[j + 3] = outb[j + 3] + wr;
        wi = root * (outb[j + 5] + temp);
        outb[j + 5] = outb[j + 1] - wi;
        outb[j + 1] = outb[j + 1] + wi;
        j += 8;
    }

    m = 8;
    n = 4;
    do {
        p = m;
        theta = 3.14159265f / m;
        wpi = sinf(theta);
        wpr = cosf(theta);
        j = 0;
        while (j < Len) {
            temp = outb[p];
            outb[p] = outb[j] - temp;
            outb[j] = outb[j] + temp;
            wi = wpi;
            wr = wpr;
            for (i = 1; i < n - 1; i++) {
                t1 = outb[p + m - i];
                temp = wi * outb[p + i] - wr * t1;
                outb[p + m - i] = outb[p - i] - temp;
                outb[p - i] = outb[p - i] + temp;
                temp = wr * outb[p + i] + wi * t1;
                outb[p + i] = outb[j + i] - temp;
                outb[j + i] = outb[j + i] + temp;
                temp = wr;
                wr = temp * wpr - wi * wpi;
                wi = temp * wpi + wi * wpr;
            }
            temp = outb[p + n];
            outb[p + n] = outb[j + n] - temp;
            outb[j + n] = outb[j + n] + temp;

            j += m * 2;
            p += m * 2;
        }
        n = m;
        m = m * 2;
    } while (m < Len);
}

/*
================
Hartley_In_Fast
================
*/
void Hartley_In_Fast(float *inb, float *outb, int Len)
{
    int i;

    for (i = 0; i < Len; i++) {
        outb[i] = inb[i];
    }
    Hartley_In_Fast_InPlace(outb, Len);
}

/*
================
update_spectrum_buffer

Takes over the sound that is played, both sides mixed. There are two buffers: one is filled while the other is shown
================
*/
void update_spectrum_buffer(short *sample_data, int nsample_data)
{
    int i;
    int t;
    int vol;

    vol = options.master_vol;
    if (nsample_data > 0) {
        nsample_data = MIN(nsample_data, 2048);

        for (i = 0; i < nsample_data; i++) {
            t = (sample_data[0] + sample_data[1]) >> 1;
            t = t * vol / 100;
            merged[spectrum_buffer][i] = t;
            sample_data += 2;
        }

        nsample_data >>= 1;
        spectrum_size[spectrum_buffer] = nsample_data;
    }
}

/*
================
draw_spectrum
================
*/
void draw_spectrum(int gnsample_data)
{
    int i;
    int nsample_data;

    nsample_data = spectrum_size[spectrum_buffer];
    if (nsample_data <= 0) {
        return;
    }
    spectrum_buffer = (spectrum_buffer + 1) & 1;

    switch (spectrum_style) {
    case 0: {
            int x;
            int skip;
            int prev_x;
            int prev_y;

            skip = nsample_data / 256;

            prev_x = (the_eq.x << 4) + 27648;
            prev_y = ((the_eq.y + the_eq.h / 2) << 4) + 28672;

            for (i = 0; i < 256; i++) {
                int c;
                int h;

                c = 0;
                for (x = i; x < i + skip; x++) {
                    c += merged[spectrum_buffer][x];
                }
                c /= skip;
                if (c > 32768) {
                    c = 32768;
                } else if (c < -32768) {
                    c = -32768;
                }

                spectrum_lines->line_set->line_list[i].xyz1.x = prev_x;
                spectrum_lines->line_set->line_list[i].xyz1.y = prev_y;

                h = the_eq.h / 2 * c / 32768;
                spectrum_lines->line_set->line_list[i].xyz2.x = ((the_eq.x + i) << 4) + 27648;
                spectrum_lines->line_set->line_list[i].xyz2.y = ((the_eq.y + the_eq.h / 2 + h) << 4) + 28672;

                prev_x = spectrum_lines->line_set->line_list[i].xyz2.x;
                prev_y = spectrum_lines->line_set->line_list[i].xyz2.y;
            }

            spectrum_lines->line_set->line_list[0].xyz1.y = spectrum_lines->line_set->line_list[0].xyz2.y;
            render_line_list(spectrum_lines);
            break;
        }

    case 1: {
            int c;
            int r;
            int x;
            int y;
            int nr_items;
            int fpb;
            int last;    // our name
            int first;    // our name
            static int levels[16];
            static int tot[16];

            first = nsample_data / 240;
            last = nsample_data / 6;
            nr_items = last - first;
            fpb = nr_items / 16;

            Hartley_In_Fast(merged[spectrum_buffer], filtered, nsample_data);

            for (c = 0, i = 0, x = first; x < last; x += fpb, i++) {
                tot[i] = 0;
                for (y = 0; y < fpb; y++) {
                    tot[i] += filtered[x + y] < 0.0f ? -filtered[x + y] : filtered[x + y];
                }
                tot[i] /= fpb;
                tot[i] = (tot[i] << 3) >> 16;

                tot[0] >>= 2;
                tot[1] >>= 1;
                tot[2] >>= 1;

                c += 8;
                if (levels[i] < tot[i]) {
                    levels[i] = MIN(tot[i], 16);
                } else {
                    levels[i]--;
                }

                for (r = 0; r < 8; r++) {
                    c--;
                    if (r < levels[i] >> 1) {
                        fft_sprite->sprite_set->sprite_list[c].rgb.r = fft_sprite_cols[r].r;
                        fft_sprite->sprite_set->sprite_list[c].rgb.g = fft_sprite_cols[r].g;
                        fft_sprite->sprite_set->sprite_list[c].rgb.b = fft_sprite_cols[r].b;
                    } else {
                        fft_sprite->sprite_set->sprite_list[c].rgb.r = fft_sprite_cols[r].r >> 1;
                        fft_sprite->sprite_set->sprite_list[c].rgb.g = fft_sprite_cols[r].g >> 1;
                        fft_sprite->sprite_set->sprite_list[c].rgb.b = fft_sprite_cols[r].b >> 1;
                    }
                }
                c += 8;
            }

            render_sprite_list(fft_sprite);
            break;
        }

    case 2: {
            int i;
            int t;

            render_sprite_list(underblocks);
            for (i = 0, t = 0; i < 64; i++, t++) {
                int volume;

                volume = the_eq.h * (ABS(channels[i].final_volumeL) + ABS(channels[i].final_volumeR)) / 65536;

                spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
                spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h - volume) << 4) + 28672;
                spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z;
                t++;
                spectrum_block->tri_set->tri_list[t].xyz1.x = ((the_eq.x + i * 4) << 4) + 27648;
                spectrum_block->tri_set->tri_list[t].xyz1.y = ((the_eq.y + the_eq.h - volume) << 4) + 28672;
                spectrum_block->tri_set->tri_list[t].xyz1.z = the_eq.z;
                spectrum_block->tri_set->tri_list[t].xyz2.x = ((the_eq.x + i * 4 + 4) << 4) + 27648;
                spectrum_block->tri_set->tri_list[t].xyz2.y = ((the_eq.y + the_eq.h - volume) << 4) + 28672;
                spectrum_block->tri_set->tri_list[t].xyz2.z = the_eq.z;
            }
            render_tri_list_smooth(spectrum_block);
            break;
        }

    case 3: {
            int x;
            int prev_x;
            int prev_y;
            int end_range;
            float skip;
            float nr_elements;
            float nr_lines;    // our name: it leaves no record, but the original divides by a register

            end_range = nsample_data / 2;
            nr_elements = end_range;
            nr_lines = 256.0f;

            Hartley_In_Fast(merged[spectrum_buffer], filtered, nsample_data);

            skip = nr_elements / nr_lines;

            prev_x = (the_eq.x << 4) + 27648;
            prev_y = ((the_eq.y + the_eq.h) << 4) + 28672;

            for (i = 0; i < 256; i++) {
                int c;
                int h;

                c = 0;
                for (x = i; x < i + skip; x++) {
                    c += filtered[x] < 0.0f ? -filtered[x] : filtered[x];
                }
                c = c / skip;

                spectrum_lines->line_set->line_list[i].xyz1.x = prev_x;
                spectrum_lines->line_set->line_list[i].xyz1.y = prev_y;

                h = the_eq.h / 2 * c / 65536;
                h = MIN(h, the_eq.h);
                spectrum_lines->line_set->line_list[i].xyz2.x = ((the_eq.x + i) << 4) + 27648;
                spectrum_lines->line_set->line_list[i].xyz2.y = ((the_eq.y + the_eq.h - h) << 4) + 28672;

                prev_x = spectrum_lines->line_set->line_list[i].xyz2.x;
                prev_y = spectrum_lines->line_set->line_list[i].xyz2.y;
            }

            render_line_list(spectrum_lines);
            break;
        }
    }
}

/*
================
vumodedown

The next colours for the lower edge: the upper four bits of spectrum_colour
================
*/
void vumodedown(struct _BUTTON_ *btn)
{
    int x;

    x = spectrum_colour;
    x += 16;
    x &= 0xF0;
    spectrum_colour = (spectrum_colour & 0x0F) | x;

    set_spectrum_colours();
}

/*
================
vumodeup

The next colours for the upper edge: the lower four bits
================
*/
void vumodeup(struct _BUTTON_ *btn)
{
    int x;

    x = spectrum_colour;
    x += 1;
    x &= 0x0F;
    spectrum_colour = (spectrum_colour & 0xF0) | x;

    set_spectrum_colours();
}

/*
================
vumodereset

The next kind of display
================
*/
void vumodereset(struct _BUTTON_ *btn)
{
    spectrum_mode++;
    spectrum_style = spectrum_mode & 3;

    set_spectrum_colours();
}
