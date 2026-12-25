// trackenv.c -- tempo (bpm) and volume of the song: ramps over bars, each with one of six curves
//
// The first bar of a ramp has its number, 1 to 6, in ramp_id, the middle ones have 16 and the last one 32

#include "common.h"

TRACK_ENVELOPES track_envelopes;
int track_env[7];
int bpm_fast_lookup[1024];

/*
================
init_track_envelopes

Empties both tracks and makes the curves: up and down, each straight, bent and bent the other way
================
*/
void init_track_envelopes(void)
{
    ENVELOPE_BD points[32];

    memset(&track_envelopes, 0, sizeof(track_envelopes));

    memset(points, 0, sizeof(points));
    points[0].value = 0;
    points[0].offset = 0;

    points[1].value = 0x3FFF;
    points[1].offset = 1000;

    track_env[1] = new_envelope(0x3FFF, 0, 1000, 2, 0, 0, 0, points);
    UseEnvelope(track_env[1]);

    memset(points, 0, sizeof(points));

    points[0].value = 0x3FFF;
    points[0].offset = 0;

    points[1].value = 0;
    points[1].offset = 1000;

    track_env[2] = new_envelope(0x3FFF, 0, 1000, 2, 0, 0, 0, points);
    UseEnvelope(track_env[2]);

    points[0].value = 0;
    points[0].offset = 0;
    points[1].value = 64;
    points[1].offset = 32;
    points[2].value = 192;
    points[2].offset = 64;
    points[3].value = 320;
    points[3].offset = 96;
    points[4].value = 512;
    points[4].offset = 128;
    points[5].value = 704;
    points[5].offset = 160;
    points[6].value = 960;
    points[6].offset = 192;
    points[7].value = 1216;
    points[7].offset = 224;
    points[8].value = 1600;
    points[8].offset = 256;
    points[9].value = 1920;
    points[9].offset = 288;
    points[10].value = 2304;
    points[10].offset = 320;
    points[11].value = 2752;
    points[11].offset = 352;
    points[12].value = 3200;
    points[12].offset = 384;
    points[13].value = 3712;
    points[13].offset = 416;
    points[14].value = 4224;
    points[14].offset = 448;
    points[15].value = 4800;
    points[15].offset = 480;
    points[16].value = 5376;
    points[16].offset = 512;
    points[17].value = 6016;
    points[17].offset = 544;
    points[18].value = 6656;
    points[18].offset = 576;
    points[19].value = 7296;
    points[19].offset = 608;
    points[20].value = 7936;
    points[20].offset = 640;
    points[21].value = 8640;
    points[21].offset = 672;
    points[22].value = 9408;
    points[22].offset = 704;
    points[23].value = 10112;
    points[23].offset = 736;
    points[24].value = 10880;
    points[24].offset = 768;
    points[25].value = 11648;
    points[25].offset = 800;
    points[26].value = 12416;
    points[26].offset = 832;
    points[27].value = 13184;
    points[27].offset = 864;
    points[28].value = 13952;
    points[28].offset = 896;
    points[29].value = 14784;
    points[29].offset = 928;
    points[30].value = 15552;
    points[30].offset = 960;
    points[31].value = 0x3FFF;
    points[31].offset = 1000;
    track_env[3] = new_envelope(0x3FFF, 0, 1000, 32, 0, 0, 0, points);
    UseEnvelope(track_env[3]);

    points[0].value = 0;
    points[0].offset = 0;
    points[1].value = 832;
    points[1].offset = 32;
    points[2].value = 1600;
    points[2].offset = 64;
    points[3].value = 2432;
    points[3].offset = 96;
    points[4].value = 3200;
    points[4].offset = 128;
    points[5].value = 3968;
    points[5].offset = 160;
    points[6].value = 4736;
    points[6].offset = 192;
    points[7].value = 5504;
    points[7].offset = 224;
    points[8].value = 6272;
    points[8].offset = 256;
    points[9].value = 6976;
    points[9].offset = 288;
    points[10].value = 7744;
    points[10].offset = 320;
    points[11].value = 8448;
    points[11].offset = 352;
    points[12].value = 9088;
    points[12].offset = 384;
    points[13].value = 9728;
    points[13].offset = 416;
    points[14].value = 10368;
    points[14].offset = 448;
    points[15].value = 11008;
    points[15].offset = 480;
    points[16].value = 11584;
    points[16].offset = 512;
    points[17].value = 12160;
    points[17].offset = 544;
    points[18].value = 12672;
    points[18].offset = 576;
    points[19].value = 13184;
    points[19].offset = 608;
    points[20].value = 13632;
    points[20].offset = 640;
    points[21].value = 14080;
    points[21].offset = 672;
    points[22].value = 14464;
    points[22].offset = 704;
    points[23].value = 14784;
    points[23].offset = 736;
    points[24].value = 15168;
    points[24].offset = 768;
    points[25].value = 15424;
    points[25].offset = 800;
    points[26].value = 15680;
    points[26].offset = 832;
    points[27].value = 15872;
    points[27].offset = 864;
    points[28].value = 16064;
    points[28].offset = 896;
    points[29].value = 16192;
    points[29].offset = 928;
    points[30].value = 16320;
    points[30].offset = 960;
    points[31].value = 0x3FFF;
    points[31].offset = 1000;
    track_env[5] = new_envelope(0x3FFF, 0, 1000, 32, 0, 0, 0, points);
    UseEnvelope(track_env[5]);

    points[0].value = 16384;
    points[0].offset = 0;
    points[1].value = 16320;
    points[1].offset = 32;
    points[2].value = 16192;
    points[2].offset = 64;
    points[3].value = 16064;
    points[3].offset = 96;
    points[4].value = 15872;
    points[4].offset = 128;
    points[5].value = 15680;
    points[5].offset = 160;
    points[6].value = 15424;
    points[6].offset = 192;
    points[7].value = 15168;
    points[7].offset = 224;
    points[8].value = 14784;
    points[8].offset = 256;
    points[9].value = 14464;
    points[9].offset = 288;
    points[10].value = 14080;
    points[10].offset = 320;
    points[11].value = 13632;
    points[11].offset = 352;
    points[12].value = 13184;
    points[12].offset = 384;
    points[13].value = 12672;
    points[13].offset = 416;
    points[14].value = 12160;
    points[14].offset = 448;
    points[15].value = 11584;
    points[15].offset = 480;
    points[16].value = 11008;
    points[16].offset = 512;
    points[17].value = 10368;
    points[17].offset = 544;
    points[18].value = 9728;
    points[18].offset = 576;
    points[19].value = 9088;
    points[19].offset = 608;
    points[20].value = 8448;
    points[20].offset = 640;
    points[21].value = 7744;
    points[21].offset = 672;
    points[22].value = 6976;
    points[22].offset = 704;
    points[23].value = 6272;
    points[23].offset = 736;
    points[24].value = 5504;
    points[24].offset = 768;
    points[25].value = 4736;
    points[25].offset = 800;
    points[26].value = 3968;
    points[26].offset = 832;
    points[27].value = 3200;
    points[27].offset = 864;
    points[28].value = 2432;
    points[28].offset = 896;
    points[29].value = 1600;
    points[29].offset = 928;
    points[30].value = 832;
    points[30].offset = 960;
    points[31].value = 0;
    points[31].offset = 1000;
    track_env[4] = new_envelope(0x3FFF, 0, 1000, 32, 0, 0, 0, points);
    UseEnvelope(track_env[4]);

    points[0].value = 0x3FFF;
    points[0].offset = 0;
    points[1].value = 15552;
    points[1].offset = 32;
    points[2].value = 14784;
    points[2].offset = 64;
    points[3].value = 13952;
    points[3].offset = 96;
    points[4].value = 13184;
    points[4].offset = 128;
    points[5].value = 12416;
    points[5].offset = 160;
    points[6].value = 11648;
    points[6].offset = 192;
    points[7].value = 10880;
    points[7].offset = 224;
    points[8].value = 10112;
    points[8].offset = 256;
    points[9].value = 9408;
    points[9].offset = 288;
    points[10].value = 8640;
    points[10].offset = 320;
    points[11].value = 7936;
    points[11].offset = 352;
    points[12].value = 7296;
    points[12].offset = 384;
    points[13].value = 6656;
    points[13].offset = 416;
    points[14].value = 6016;
    points[14].offset = 448;
    points[15].value = 5376;
    points[15].offset = 480;
    points[16].value = 4800;
    points[16].offset = 512;
    points[17].value = 4224;
    points[17].offset = 544;
    points[18].value = 3712;
    points[18].offset = 576;
    points[19].value = 3200;
    points[19].offset = 608;
    points[20].value = 2752;
    points[20].offset = 640;
    points[21].value = 2304;
    points[21].offset = 672;
    points[22].value = 1920;
    points[22].offset = 704;
    points[23].value = 1600;
    points[23].offset = 736;
    points[24].value = 1216;
    points[24].offset = 768;
    points[25].value = 960;
    points[25].offset = 800;
    points[26].value = 704;
    points[26].offset = 832;
    points[27].value = 512;
    points[27].offset = 864;
    points[28].value = 320;
    points[28].offset = 896;
    points[29].value = 192;
    points[29].offset = 928;
    points[30].value = 64;
    points[30].offset = 960;
    points[31].value = 0;
    points[31].offset = 1000;
    track_env[6] = new_envelope(0x3FFF, 0, 1000, 32, 0, 0, 0, points);
    UseEnvelope(track_env[6]);
}

/*
================
bpm_vol_find_riff_head

The first bar of the ramp at a row, or -1. Column 0 is the volume, 1 the tempo
================
*/
int bpm_vol_find_riff_head(int column, int row)
{
    int i;
    BPM_TRACK *track = column ? track_envelopes.bpm_track : (BPM_TRACK *) track_envelopes.vol_track;

    for (i = row; i >= 0; i--) {
        if (track[i].ramp_id == 0) {
            return -1;
        }
        if (track[i].ramp_id & 0xF) {
            return i;
        }
    }
    return -1;
}

/*
================
bpm_update_fast_lookup

Works out the sum of the tempos up to each bar
================
*/
void bpm_update_fast_lookup(void)
{
    int last_bpm = 0;
    int acc_bpm = 0;
    int i;

    for (i = 0; i < 999; i++) {
        last_bpm = get_bpm_at_cursor(i);

        acc_bpm += last_bpm;

        bpm_fast_lookup[i] = acc_bpm;
    }
}

/*
================
get_bpm_fast_lookup
================
*/
int get_bpm_fast_lookup(int song_pos)
{
    return bpm_fast_lookup[song_pos];
}

/*
================
trackenv_clear_all

Clears the tempo and volume tracks
================
*/
void trackenv_clear_all(void)
{
    memset(track_env, 0, sizeof(track_env));
    // BUG: the size of the other table: only the first bars are cleared
    memset(&track_envelopes, 0, sizeof(track_env));
    bpm_update_fast_lookup();
}

/*
================
new_bpm_vol_track_env

Adds a ramp. Returns -1 when one of its bars is taken, else 1
================
*/
int new_bpm_vol_track_env(int offset, int length, int from_bpm, int to_bpm, int ramp_id, int column)
{
    int i;
    BPM_TRACK *track;

    track = column ? track_envelopes.bpm_track : (BPM_TRACK *) track_envelopes.vol_track;

    for (i = 0; i < length; i++) {
        if (track[offset + i].ramp_id) {
            return -1;
        }
    }

    track[offset].from = from_bpm;
    track[offset].to = to_bpm;
    track[offset].ramp_id = ramp_id;
    track[offset].length = length;
    track[offset].envelope_nr = track_env[ramp_id];

    if (length >= 2) {
        for (i = offset + 1; i < offset + length - 1; i++) {
            track[i].ramp_id = 16;
        }

        track[offset + length - 1].ramp_id = 32;
    }

    bpm_update_fast_lookup();
    return 1;
}

/*
================
delete_bpm_vol_track_env

Deletes the ramp at a bar. The one at the start only goes when that is forced
================
*/
void delete_bpm_vol_track_env(int offset, int column, int force_deletion, int update_fast_lookup)
{
    int index;
    BPM_TRACK *track = column ? track_envelopes.bpm_track : (BPM_TRACK *) track_envelopes.vol_track;

    if (track[offset].ramp_id) {
        int length;

        index = bpm_vol_find_riff_head(column, offset);
        if (index == -1) {
            return;
        }
        length = track[index].length;

        if (index || force_deletion) {
            int i;

            for (i = index; i < index + length; i++) {
                if (track[i].ramp_id & 0xF) {
                    memset(&track[i], 0, sizeof(track[i]));
                } else {
                    track[i].ramp_id = 0;
                }
            }
        }
    }
    if (update_fast_lookup == 0) {
        bpm_update_fast_lookup();
    }
}

/*
================
get_bpm_at_cursor

The tempo at a bar, on a ramp or behind it
================
*/
int get_bpm_at_cursor(int offset)
{
    ENVELOPE *envelope;
    ENVELOPE_TRACK_PROCESS process;
    int bpm_offset = -1;
    int i;
    int value;
    int end_passed;

    end_passed = 0;

    for (i = offset; i >= 0; i--) {
        if (i < offset) {
            if (track_envelopes.bpm_track[i].ramp_id == 32 || track_envelopes.bpm_track[i].length == 1) {
                end_passed = 1;
            }
        }
        if (track_envelopes.bpm_track[i].ramp_id & 0xF) {
            bpm_offset = i;
            break;
        }
    }

    if (bpm_offset == -1) {
        return 0;
    }

    if (track_envelopes.bpm_track[bpm_offset].envelope_nr) {
        int high;
        int low;

        envelope = envelope_ptr[track_envelopes.bpm_track[bpm_offset].envelope_nr];

        process.status = 2;
        process.sustain = 0;
        process.delay_count = 0;
        process.last_value = 0;
        process.nrcalls = PS_get_notes_per_bar() * track_envelopes.bpm_track[bpm_offset].length * PS_beats_per_bar;
        process.position = (offset - bpm_offset) * PS_notes_per_bar * PS_beats_per_bar;
        process.env_pos = (offset - bpm_offset) * PS_notes_per_bar * PS_beats_per_bar;

        high = MAX(track_envelopes.bpm_track[bpm_offset].to, track_envelopes.bpm_track[bpm_offset].from);
        low = MIN(track_envelopes.bpm_track[bpm_offset].to, track_envelopes.bpm_track[bpm_offset].from);
        process.highval = high;
        process.lowval = low;

        if (end_passed) {
            value = track_envelopes.bpm_track[bpm_offset].to;
        } else {
            value = envelope_process_track(envelope, &process);
        }
    }

    return value;
}
