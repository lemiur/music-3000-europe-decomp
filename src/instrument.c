// instrument.c -- the instruments: a sample with its envelopes and effects. Number 0 is none

#include "common.h"

INSTRUMENT *instrument_ptr[500];
int default_volume_envelope;
int default_pitch_envelope;
int default_pan_envelope;

/*
================
init_instruments

No instruments yet, and the three envelopes that a new one gets
================
*/
void init_instruments(void)
{
    ENVELOPE_BD points[32];

    memset(instrument_ptr, 0, sizeof(instrument_ptr));

    memset(points, 0, sizeof(points));
    points[0].value = 0x7FFF;
    points[1].offset = 25;
    default_volume_envelope = new_envelope(0x7FFF, 0, 25, 2, 0, 0, 1, points);
    UseEnvelope(default_volume_envelope);

    memset(points, 0, sizeof(points));
    points[1].offset = 100;
    default_pitch_envelope = new_envelope(128, -128, 100, 2, 0, 1, 0, points);
    UseEnvelope(default_pitch_envelope);

    memset(points, 0, sizeof(points));
    points[1].offset = 100;
    default_pan_envelope = new_envelope(0x7FFF, -32767, 100, 2, 0, 0, 0, points);
    UseEnvelope(default_pan_envelope);
}

/*
================
check_sample_lengths

Limits each note's start in the sample to the sample's length
================
*/
void check_sample_lengths(void)
{
    int i;

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            if (note_ptr[i]->sample_offset
                    > sample_ptr[instrument_ptr[note_ptr[i]->instrument]->key_assign.sample_nr].length) {
                note_ptr[i]->sample_offset =
                        sample_ptr[instrument_ptr[note_ptr[i]->instrument]->key_assign.sample_nr].length;
            }
        }
    }
}

/*
================
get_free_instrument_nr

The first free number, or -1
================
*/
int get_free_instrument_nr(void)
{
    int i;

    for (i = 1; i < 500; i++) {
        if (!instrument_ptr[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
free_instrument
================
*/
void free_instrument(int instrument_nr)
{
    NMF_free(instrument_ptr[instrument_nr]);
    instrument_ptr[instrument_nr] = NULL;
}

/*
================
use_instrument

Counts one more user. Returns the count
================
*/
int use_instrument(int instrument_nr)
{
    instrument_ptr[instrument_nr]->instance++;
    return instrument_ptr[instrument_nr]->instance;
}

/*
================
unuse_instrument

Nothing to do: undoredo.c looks for unused ones itself
================
*/
int unuse_instrument(int instrument_nr)
{
    return 1;
}

/*
================
new_instrument

Returns the number of an equal instrument if there is one, else adds this one. 0: no room
================
*/
int new_instrument(INSTRUMENT *new_inst)
{
    int instrument_nr;
    int i;
    int same;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (new_inst->pan_envelope == instrument_ptr[i]->pan_envelope
                    && new_inst->pitch_envelope == instrument_ptr[i]->pitch_envelope
                    && new_inst->volume_envelope == instrument_ptr[i]->volume_envelope
                    && new_inst->sample_offset_envelope == instrument_ptr[i]->sample_offset_envelope
                    && new_inst->effect_chain_nr_1 == instrument_ptr[i]->effect_chain_nr_1
                    && new_inst->effect_chain_vol_1L == instrument_ptr[i]->effect_chain_vol_1L
                    && new_inst->effect_chain_vol_1R == instrument_ptr[i]->effect_chain_vol_1R
                    && new_inst->effect_chain_nr_2 == instrument_ptr[i]->effect_chain_nr_2
                    && new_inst->effect_chain_vol_2L == instrument_ptr[i]->effect_chain_vol_2L
                    && new_inst->effect_chain_vol_2R == instrument_ptr[i]->effect_chain_vol_2R) {
                // BUG: one that differs only in its sample ends the search: an equal one behind it is not found
                same = 1;

                if (new_inst->key_assign.sample_nr != instrument_ptr[i]->key_assign.sample_nr
                        || new_inst->key_assign.play_back_frequency
                        != instrument_ptr[i]->key_assign.play_back_frequency) {
                    same = 0;
                    break;
                }

                if (same == 1) {
                    return i;
                }
            }
        }
    }

    instrument_nr = get_free_instrument_nr();

    if (instrument_nr == -1) {
        scePrintf("FAILED TO CREATE NEW INSTRUMENT IN FILE :%s LINE%d\n", "instrument.c", 165);
        return 0;
    }
    instrument_ptr[instrument_nr] = NMF_alloc(sizeof(INSTRUMENT), 1, &instrument_ptr[instrument_nr]);

    if (!instrument_ptr[instrument_nr]) {
        scePrintf("FAILED TO CREATE NEW INSTRUMENT IN FILE :%s LINE%d\n", "instrument.c", 170);
        return 0;
    }
    memcpy(instrument_ptr[instrument_nr], new_inst, sizeof(*instrument_ptr[instrument_nr]));

    UseEnvelope(instrument_ptr[instrument_nr]->volume_envelope);
    UseEnvelope(instrument_ptr[instrument_nr]->pitch_envelope);
    UseEnvelope(instrument_ptr[instrument_nr]->pan_envelope);

    use_sample(instrument_ptr[instrument_nr]->key_assign.sample_nr);

    return instrument_nr;
}

/*
================
clone_instrument

Adds a copy of an instrument. Returns its number, or -1
================
*/
int clone_instrument(int nSource)
{
    int nNewInst = get_free_instrument_nr();

    if (nNewInst == -1) {
        scePrintf("Failed to clone instrument (%s, %d)\n", "instrument.c", 204);
        return -1;
    }

    instrument_ptr[nNewInst] = NMF_alloc(sizeof(INSTRUMENT), 1, &instrument_ptr[nNewInst]);
    if (!instrument_ptr[nNewInst]) {
        scePrintf("Failed to create mem for cloned instrument (%s, %d)\n", "instrument.c", 211);
        return -1;
    }

    memcpy(instrument_ptr[nNewInst], instrument_ptr[nSource], sizeof(*instrument_ptr[nNewInst]));

    return nNewInst;
}

/*
================
instrument_clear_all

Frees them all
================
*/
void instrument_clear_all(void)
{
    int i;

    for (i = 499; i >= 0; i--) {
        if (instrument_ptr[i]) {
            NMF_free(instrument_ptr[i]);
            instrument_ptr[i] = NULL;
        }
    }
}

/*
================
load_instrument

Loads an instrument with its sample from the library and puts it into the palette. Returns its number, or -1. The file
has room for 96 samples, one for each key; the last one read is used
================
*/
int load_instrument(char *filename, char *instrument_name)
{
    int i;
    ILOAD_INSTRUMENT iload_instrument;
    ILOAD_SAMPLES iload_samples;
    INSTRUMENT instrument;

    memset(&instrument, 0, sizeof(instrument));

    strncpy(instrument.filename, filename, 128);
    strncpy(instrument.name, instrument_name, 32);

    if (!WadPositionFile(0, filename)) {
        scePrintf("Failed to open instrument\n");
        return -1;
    }

    WadReadFile(0, (char *) &iload_instrument, sizeof(ILOAD_INSTRUMENT));
    for (i = 0; i < iload_instrument.nr_samples; i++) {
        int sample_nr;
        int loaded_samples[96];

        WadReadFile(0, (char *) &iload_samples, sizeof(ILOAD_SAMPLES));

        sample_nr = load_sample(iload_samples.sample_name);
        loaded_samples[i] = sample_nr;

        if (sample_nr == -1) {
            int u;

            for (u = 0; u < i - 1; i++) {
                free_sample(loaded_samples[u]);
            }

            return -1;
        }

        instrument.key_assign.sample_nr = sample_nr;
        instrument.key_assign.play_back_frequency = iload_samples.play_back_base;
    }

    instrument.volume_envelope = new_envelope(iload_instrument.volume_envelope.high_value,
            iload_instrument.volume_envelope.low_value, iload_instrument.volume_envelope.nr_calls,
            iload_instrument.volume_envelope.nr_points, iload_instrument.volume_envelope.delay,
            iload_instrument.volume_envelope.loop, 1, iload_instrument.volume_envelope.points);

    instrument.pitch_envelope = new_envelope(iload_instrument.pitch_envelope.high_value,
            iload_instrument.pitch_envelope.low_value, iload_instrument.pitch_envelope.nr_calls,
            iload_instrument.pitch_envelope.nr_points, iload_instrument.pitch_envelope.delay,
            iload_instrument.pitch_envelope.loop, 0, iload_instrument.pitch_envelope.points);

    instrument.pan_envelope = new_envelope(iload_instrument.pan_envelope.high_value,
            iload_instrument.pan_envelope.low_value, iload_instrument.pan_envelope.nr_calls,
            iload_instrument.pan_envelope.nr_points, iload_instrument.pan_envelope.delay,
            iload_instrument.pan_envelope.loop, 0, iload_instrument.pan_envelope.points);

    instrument.effect_chain_nr_1 = iload_instrument.effect_chain_nr_1;
    instrument.effect_chain_nr_2 = iload_instrument.effect_chain_nr_2;
    instrument.effect_chain_vol_1L = iload_instrument.effect_chain_vol_1L;
    instrument.effect_chain_vol_1R = iload_instrument.effect_chain_vol_1R;
    instrument.effect_chain_vol_2L = iload_instrument.effect_chain_vol_2L;
    instrument.effect_chain_vol_2R = iload_instrument.effect_chain_vol_2R;

    if (current_library == 1) {
        if (LIB_VARS[current_library].current_sample_library == 1
                || LIB_VARS[current_library].current_sample_library == 3) {
            instrument.effect_chain_nr_1 = 3;
            instrument.effect_chain_vol_1L = 3276;
            instrument.effect_chain_vol_1R = 3276;
            instrument.effect_chain_vol_2L = 0x7FFF - iload_instrument.effect_chain_vol_1L;
            instrument.effect_chain_vol_2R = 0x7FFF - iload_instrument.effect_chain_vol_1R;
        }
    }

    i = new_instrument(&instrument);

    add_item_to_palette(instrument_palette, instrument_name, (void *) i);

    return i;
}

/*
================
check_sample_used

An instrument that uses the sample, or 0
================
*/
int check_sample_used(int sample_nr)
{
    int i;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (instrument_ptr[i]->key_assign.sample_nr == sample_nr) {
                return i;
            }
        }
    }

    return 0;
}

/*
================
get_sample_in_instrument
================
*/
int get_sample_in_instrument(int instrument_nr)
{
    if (instrument_ptr[instrument_nr]) {
        return instrument_ptr[instrument_nr]->key_assign.sample_nr;
    } else {
        scePrintf("ERROR ASKED FOR A NON-EXISTENT INSTRUMENT NR in %s line %d\n", "instrument.c", 383);
        return -1;
    }
}

/*
================
set_sample_in_instrument

Gives an instrument another sample. Returns 0, or -1 if there is no such instrument
================
*/
int set_sample_in_instrument(int instrument_nr, int sample_nr)
{
    int x;

    if (instrument_ptr[instrument_nr]) {
        for (x = 0; x < 96; x++) {    // NOTE: once there was a sample for each key; now this sets the same one 96 times
            instrument_ptr[instrument_nr]->key_assign.sample_nr = sample_nr;
        }
        return 0;
    } else {
        scePrintf("ERROR ASKED FOR A NON-EXISTENT INSTRUMENT NR in %s line %d\n", "instrument.c", 403);
        return -1;
    }
}
