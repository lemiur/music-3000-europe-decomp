// track.c -- the tracks of the song: a riff's number for each of 999 bars
//
// A riff over several bars has its number in all of them, with two bits on top: 0x8000 in the first bar, 0x4000 in the
// middle ones and 0xC000 in the last one. A riff of one bar has neither

#include "common.h"

/*
================
init_track

Empties a track
================
*/
void init_track(TRACK *track)
{
    int i;

    for (i = 0; i < 999; i++) {
        track->riff[i] = 0;
        track->volume_layer[i] = 0;
    }
}

/*
================
init_track_header

Not muted, full volume, no effects
================
*/
void init_track_header(TRACK_HEADER *track_header)
{
    track_header->mute = 0;
    track_header->track_mute = 0;
    track_header->layer_volume = 0x7FFF;
    track_header->current_layer_nr = 0;
    track_header->use_track_effect = 0;
    track_header->effect_levels[0] = 0;
    track_header->effect_levels[1] = 0;
    track_header->effect_levels[2] = 0;
}

/*
================
assign_riff_in_track

Puts a riff into the track from bar offset on
================
*/
void assign_riff_in_track(TRACK *track, int offset, int riff_nr)
{
    int i;
    int length;

    if (riff_nr == 0) {
        return;
    }
    if (!riff_ptr[riff_nr]) {
        return;
    }
    length = get_riff_nr_bars(riff_nr);

    if (length == 1) {
        track->riff[offset] = riff_nr;
    } else {
        track->riff[offset] = riff_nr | 0x8000;
        for (i = offset + 1; i < offset + length - 1; i++) {
            track->riff[i] = riff_nr | 0x4000;
        }
        track->riff[offset + length - 1] = riff_nr | 0xC000;
    }
}

/*
================
unassign_riff_in_track

Empties the riff's bars
================
*/
void unassign_riff_in_track(TRACK *track, int offset, int riff_nr)
{
    int i;

    for (i = offset; i < riff_ptr[riff_nr]->nr_bars + offset; i++) {
        track->riff[i] = 0;
    }
}

/*
================
track_replace_riff

Exchanges a riff for another one everywhere
================
*/
void track_replace_riff(TRACK *track, int old_riff_nr, int new_riff_nr)
{
    int i;
    int x;

    for (i = 0; i < 999; i++) {
        if ((track->riff[i] & ~0xC000) == old_riff_nr) {
            if ((track->riff[i] & 0xC000) == 0x8000) {
                x = i;

                do {
                    track->riff[x] = 0;
                    x++;
                } while ((track->riff[x] & 0xC000) != 0xC000);
                track->riff[x] = 0;

                assign_riff_in_track(track, i, new_riff_nr);
            } else {
                track->riff[i] = new_riff_nr;
            }
        }
    }
}

/*
================
track_any_data

The first bar that isn't empty, or -1
================
*/
int track_any_data(TRACK *track)
{
    int i;

    for (i = 0; i < 999; i++) {
        if (track->riff[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
track_update_data

Writes a riff's bars again, after its length has changed
================
*/
void track_update_data(TRACK *track, int riff_nr)
{
    int i;

    for (i = 0; i < 999; i++) {
        if (track->riff[i] != riff_nr && track->riff[i] != (riff_nr | 0x8000)) {
            continue;
        }

        unassign_riff_in_track(track, i, riff_nr);
        assign_riff_in_track(track, i, riff_nr);
    }
}
