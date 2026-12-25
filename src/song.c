// song.c -- the song: riffs in 64 tracks of 999 bars, bookmarks and labels A cell of a track has the number of the
// riff, and 0x8000 in the first bar of a longer one, 0x4000 in the middle and 0xC000 in the last.

#include "common.h"

SONG_DATA song_data;

/*
================
song_track_mute
================
*/
void song_track_mute(int track_nr)
{
    song_data.track_header[track_nr].track_mute = 255;
}

/*
================
song_track_unmute
================
*/
void song_track_unmute(int track_nr)
{
    song_data.track_header[track_nr].track_mute = 0;
}

/*
================
get_song_track_mute_status
================
*/
int get_song_track_mute_status(int track_nr)
{
    return song_data.track_header[track_nr].track_mute;
}

/*
================
init_song
================
*/
void init_song(void)
{
    int i;

    memset(&song_data, 0, sizeof(song_data));
    for (i = 0; i < 64; i++) {
        init_track(&song_data.track[i]);
        init_track_header(&song_data.track_header[i]);
    }
}

/*
================
toggle_bookmark
================
*/
int toggle_bookmark(int offset)
{
    callback_bookmark();
    song_data.bookmark.mark[offset] = ~song_data.bookmark.mark[offset];
    return song_data.bookmark.mark[offset];
}

/*
================
get_next_bookmark
================
*/
int get_next_bookmark(int offset)
{
    int i;

    for (i = offset; i < 999; i++) {
        if (song_data.bookmark.mark[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
set_label

Sets the label of a bar (0 to 998), of a song track (from 2000 on) or of a video track (from 3000 on). An empty text
removes it
================
*/
char *set_label(int offset, char *text)
{
    int len;

    len = strlen(text);
    if (len >= 31) {
        len = 30;
    }
    if (offset >= 0 && offset < 999) {
        if (song_data.label.label[offset]) {
            free(song_data.label.label[offset]);
            song_data.label.label[offset] = NULL;
        }
        if (len > 0) {
            song_data.label.label[offset] = memalign(64, len + 1);
            strcpy(song_data.label.label[offset], text);
        }
        return song_data.label.label[offset];
    } else if (offset >= 2000 && offset < 2064) {
        offset -= 2000;

        if (song_data.song_track_label[offset]) {
            free(song_data.song_track_label[offset]);
            song_data.song_track_label[offset] = NULL;
        }
        if (len > 0) {
            song_data.song_track_label[offset] = memalign(64, len + 1);
            strcpy(song_data.song_track_label[offset], text);
        }
        return song_data.song_track_label[offset];
    } else if (offset >= 3000 && offset < 3005) {
        offset -= 3000;

        if (song_data.video_track_label[offset]) {
            free(song_data.video_track_label[offset]);
            song_data.video_track_label[offset] = NULL;
        }
        if (len > 0) {
            song_data.video_track_label[offset] = memalign(64, len + 1);
            strcpy(song_data.video_track_label[offset], text);
        }
        return song_data.video_track_label[offset];
    }
    return NULL;
}

/*
================
clear_label
================
*/
void clear_label(int offset)
{
    if (song_data.label.label[offset]) {
        free(song_data.label.label[offset]);
        song_data.label.label[offset] = NULL;
    }
}

/*
================
paste_riff_in_track

Puts a riff into a track if its bars are free. The first riff of a song also sets the speed: 90 for the categories indie
and hip hop, otherwise 130. Returns the riff's number, or -1
================
*/
int paste_riff_in_track(int riff_nr, int offset, int track_nr)
{
    int length;
    int i;
    char temp_string[64];

    if (offset >= 1000 || track_nr >= 64) {
        comms_play_vag(0);
        return -1;
    }

    if (!riff_ptr[riff_nr]) {
        comms_play_vag(0);
        return -1;
    }

    length = get_riff_nr_bars(riff_nr);
    if (offset + length >= 1000) {
        comms_play_vag(0);
        return -1;
    }

    if (current_mode != 16) {
        if (!get_last_song_pos(1, 0, 0) && track_envelopes.bpm_track[0].length == 1) {
            DirectoryItem(&LIB_VARS[0].categorylist, LIB_VARS[0].categoryindex, temp_string);
            strupr(temp_string);
            if (!strcmp(temp_string, "INDIE") || !strcmp(temp_string, "HIPHOP")) {
                track_envelopes.bpm_track[0].from = 90;
                track_envelopes.bpm_track[0].to = 90;
            } else {
                track_envelopes.bpm_track[0].from = 130;
                track_envelopes.bpm_track[0].to = 130;
            }
        }
    }

    for (i = offset; i < offset + length; i++) {
        if (song_data.track[track_nr].riff[i]) {
            scePrintf("riff already here, no paste\n");
            comms_play_vag(0);
            return -1;
        }
    }

    if (length >= 2) {
        song_data.track[track_nr].riff[offset] = riff_nr | 0x8000;
        for (i = offset + 1; i < offset + length - 1; i++) {
            song_data.track[track_nr].riff[i] = riff_nr | 0x4000;
        }
        song_data.track[track_nr].riff[offset + length - 1] = riff_nr | 0xC000;
    } else {
        song_data.track[track_nr].riff[offset] = riff_nr;
    }

    changes_made_music_flag = 1;

    RiffUse(riff_nr);
    return riff_nr;
}

/*
================
paste_riff_in_track_fast_as_f__k

The same without sound, messages and the riff's count
================
*/
int paste_riff_in_track_fast_as_f__k(int riff_nr, int offset, int track_nr)
{
    int length;
    int i;

    if (offset >= 1000 || track_nr >= 64) {
        return -1;
    }
    if (!riff_ptr[riff_nr]) {
        return -1;
    }
    length = get_riff_nr_bars(riff_nr);
    if (offset + length >= 1000) {
        return -1;
    }

    for (i = offset; i < offset + length; i++) {
        if (song_data.track[track_nr].riff[i]) {
            return -1;
        }
    }

    if (length >= 2) {
        song_data.track[track_nr].riff[offset] = riff_nr | 0x8000;
        for (i = offset + 1; i < offset + length - 1; i++) {
            song_data.track[track_nr].riff[i] = riff_nr | 0x4000;
        }
        song_data.track[track_nr].riff[offset + length - 1] = riff_nr | 0xC000;
    } else {
        song_data.track[track_nr].riff[offset] = riff_nr;
    }

    changes_made_music_flag = 1;

    return riff_nr;
}

/*
================
delete_riff_from_track

Removes the riff that has a part in the cell
================
*/
int delete_riff_from_track(int offset, int track_nr)
{
    int riff_nr;
    int riff_flag;
    int start_offset;

    riff_nr = song_data.track[track_nr].riff[offset] & ~0xC000;
    riff_flag = song_data.track[track_nr].riff[offset] & 0xC000;
    start_offset = offset;

    if (riff_nr == 0) {
        scePrintf("No Riff to Delete at location offset %d track %d\n", offset, track_nr);
        comms_play_vag(0);
        return -1;
    }

    switch (riff_flag) {
    case 0:
        RiffUnUse(riff_nr, 0);
        song_data.track[track_nr].riff[offset] = 0;
        break;
    case 0x4000:
    case 0xC000:
        {
            int i;

            for (i = offset; i >= 0; i--) {
                if (song_data.track[track_nr].riff[i] == (riff_nr | 0x8000)) {
                    start_offset = i;
                    break;
                }
            }
        }
        // fall through
    case 0x8000:
        {
            int i;
            int riff_length;

            riff_length = get_riff_nr_bars(riff_nr);

            RiffUnUse(riff_nr, 0);
            for (i = start_offset; i < start_offset + riff_length; i++) {
                song_data.track[track_nr].riff[i] = 0;
            }
        }
        break;
    }

    changes_made_music_flag = 1;

    return 0;
}

/*
================
get_song_info
================
*/
int get_song_info(int offset, int track_nr)
{
    return song_data.track[track_nr].riff[offset];
}

/*
================
get_last_song_pos

The last bar that has something in it: riffs, video, or changes of volume and speed
================
*/
int get_last_song_pos(char song, char video, char volbpm)
{
    int t;
    int p;
    int l;
    int lastpos = 0;

    if (song) {
        for (t = 0; t < 64; t++) {
            for (p = 0; p < 999; p++) {
                if (song_data.track[t].riff[p] == 0) {
                    continue;
                }
                if (!(song_data.track[t].riff[p] & 0xC000) || (song_data.track[t].riff[p] & 0xC000) == 0x8000) {
                    l = riff_ptr[song_data.track[t].riff[p] & ~0xC000]->nr_bars - 1;
                    if (p + l > lastpos) {
                        lastpos = p + l;
                    }
                }
            }
        }
    }
    if (video) {
        for (t = 0; t < 5; t++) {
            for (p = 0; p < 999; p++) {
                if (video_data.Video_tracks[t].video_riff[p] == 0) {
                    continue;
                }
                if (!(video_data.Video_tracks[t].video_riff[p] & 0xC000)
                        || (video_data.Video_tracks[t].video_riff[p] & 0xC000) == 0x8000) {
                    l = vid_riff_ptr[video_data.Video_tracks[t].video_riff[p] & ~0xC000]->length - 1;
                    if (p + l > lastpos) {
                        lastpos = p + l;
                    }
                }
            }
        }
    }
    if (volbpm) {
        for (p = 0; p < 999; p++) {
            if (track_envelopes.bpm_track[p].ramp_id > 0) {
                l = track_envelopes.bpm_track[p].length - 1;
                if (p + l > lastpos) {
                    lastpos = p + l;
                }
            }
            if (track_envelopes.vol_track[p].ramp_id > 0) {
                l = track_envelopes.vol_track[p].length - 1;
                if (p + l > lastpos) {
                    lastpos = p + l;
                }
            }
        }
    }

    return lastpos;
}

/*
================
song_clear_all
================
*/
void song_clear_all(void)
{
    int i;
    int u;

    for (i = 0; i < 64; i++) {
        for (u = 0; u < 999; u++) {
            song_data.track[i].riff[u] = 0;
            song_data.track[i].volume_layer[u] = 0;
            song_data.track_header[i].track_mute = 0;
            song_data.bookmark.mark[u] = '\0';
            if (song_data.label.label[u]) {
                free(song_data.label.label[u]);
                song_data.label.label[u] = NULL;
            }
        }
    }

    for (u = 0; u < 64; u++) {
        if (song_data.song_track_label[u]) {
            free(song_data.song_track_label[u]);
            song_data.song_track_label[u] = NULL;
        }
    }

    for (u = 0; u < 5; u++) {
        if (song_data.video_track_label[u]) {
            free(song_data.video_track_label[u]);
            song_data.video_track_label[u] = NULL;
        }
    }
}

/*
================
reset_song_name
================
*/
void reset_song_name(void)
{
    switch (the_language) {
    case 1:
        strcpy(memcard_save_name, "No Name");
        break;
    case 2:
        strcpy(memcard_save_name, "Aucun Nom");
        break;
    case 3:
        strcpy(memcard_save_name, "Kein Name");
        break;
    case 4:
        strcpy(memcard_save_name, "Nessun Nome");
        break;
    case 5:
        strcpy(memcard_save_name, "Ningun Nombre");
        break;
    }
    trackedit_show_song_name();
}

/*
================
wipe_entire_song

Deletes the song with its samples, instruments, notes and riffs, and starts a new one
================
*/
void wipe_entire_song(void)
{
    DI2();

    memset(&song_data, 0, sizeof(song_data));

    stop_all_channels();

    PS_stop_song();

    sample_clear_all();

    instrument_clear_all();

    NoteClearAll();

    RiffClearAll();

    song_clear_all();

    LayerClearAll();

    trackenv_clear_all();

    fx_parameters_set_values();

    envelope_clear_all();

    init_track_envelopes();
    new_bpm_vol_track_env(0, 1, 0x7FFF, 0x7FFF, 1, 0);
    new_bpm_vol_track_env(0, 1, 130, 130, 1, 1);

    init_instruments();

    if (instrument_palette) {
        clear_palette(instrument_palette);
    }
    if (riff_palette) {
        clear_palette(riff_palette);
    }
    if (sample_palette) {
        clear_palette(sample_palette);
    }

    pasting_riff_nr = 0;

    user_riff_count = 0;
    user_instrument_count = 0;

    lib_key_add = 0;

    init_song();

    reset_song_name();

    changes_made_music_flag = 0;

    memcard_hide_library = 0;

    update_grid(song_grid);
    update_grid(song_mute_grid);
    update_grid(number_grid);
    update_grid(number_mute_grid);
    update_grid(fx_grid);
    update_grid(fx_mute_grid);

    default_note.instrument = 0;
    current_instrument_nr = 0;
    pasting_riff_nr = 0;
    if (song_grid) {
        song_grid->x_pos = 0;
        song_grid->y_pos = 0;
        song_grid->snap_to_x = 0;
        song_grid->snap_to_y = 0;
        song_grid->changed = 1;
        song_grid->scrolled = 1;

        if (song_mute_grid) {
            song_mute_grid->last_x_scroll = song_grid->last_x_scroll;
            song_mute_grid->x_pos = song_grid->x_pos;
            song_mute_grid->changed = song_grid->changed;
            song_mute_grid->scrolled = song_grid->scrolled;
        }

        if (video_grid && fx_grid && number_grid) {
            video_grid->last_y_scroll = fx_grid->last_y_scroll = number_grid->last_y_scroll = song_grid->last_y_scroll;
            video_grid->y_pos = fx_grid->y_pos = number_grid->y_pos = song_grid->y_pos;
            video_grid->changed = fx_grid->changed = number_grid->changed = song_grid->changed;
            video_grid->scrolled = fx_grid->scrolled = number_grid->scrolled = song_grid->scrolled;
            video_grid->snap_to_y = fx_grid->snap_to_y = number_grid->snap_to_y = song_grid->snap_to_y;
        }
    }

    FlushCache(0);

    EI2();
}

/*
================
get_max_riff_length

How long a riff can be made, 16 bars at most: in the free space at the cursor, or for all copies of the riff there
================
*/
int get_max_riff_length(int row, int column)
{
    int riff_nr;
    int r;
    int i;
    int t;
    int o;
    int len;
    int l;
    int incr;

    riff_nr = get_song_info(row, column) & 0x3FFF;

    if (riff_nr) {
        len = 16;
        for (t = 0; t < 64; t++) {
            l = 0;
            incr = 0;
            for (o = 0; o < 999; o++) {
                r = song_data.track[t].riff[o];

                if (r == riff_nr || r == (riff_nr | 0x8000)) {
                    if (l > 0 && l < len) {
                        len = l;
                    }
                    l = 0;
                    incr = 1;
                } else if (r > 0 && (r & ~0xC000) != riff_nr) {
                    if (l > 0 && l < len) {
                        len = l;
                    }
                    l = 0;
                    incr = 0;
                }
                l += incr;
            }
            if (l > 0 && l < len) {
                len = l;
            }
        }
    } else {
        len = 0;
        for (i = row; i < row + 16; i++) {
            if (song_data.track[column].riff[i]) {
                break;
            }
            len++;
        }
    }

    return len;
}

/*
================
RiffUsed
================
*/
int RiffUsed(int riff_nr)
{
    int i;
    int u;
    int c = 0;

    for (i = 0; i < 64; i++) {
        for (u = 0; u < 999; u++) {
            if ((song_data.track[i].riff[u] & ~0xC000) == riff_nr) {
                c++;
                return c;
            }
        }
    }
    return 0;
}

/*
================
InstrumentUsed
================
*/
int InstrumentUsed(int instrument_nr)
{
    int i;
    int x;

    for (i = 0; i < 2048; i++) {
        int riff_nr = i;

        if (riff_ptr[riff_nr]) {
            for (x = 0; x < riff_ptr[riff_nr]->nr_notes; x++) {
                int note_nr = riff_ptr[riff_nr]->notes[x].note_nr;

                if (note_ptr[note_nr]->instrument == instrument_nr) {
                    return 1;
                }
            }
        }
    }
    if (work_riff) {
        for (x = 0; x < work_riff->nr_notes; x++) {
            int note_nr = work_riff->notes[x].note_nr;

            if (note_ptr[note_nr]->instrument == instrument_nr) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
SampleUsed
================
*/
int SampleUsed(int sample_nr)
{
    int i;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (instrument_ptr[i]->key_assign.sample_nr == sample_nr) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
song_replace_riff_nr
================
*/
void song_replace_riff_nr(int old_riff_nr, int new_riff_nr)
{
    int i;

    for (i = 0; i < 64; i++) {
        track_replace_riff(&song_data.track[i], old_riff_nr, new_riff_nr);
    }
}

/*
================
song_any_data

A track that is not empty, or -1
================
*/
int song_any_data(void)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (track_any_data(&song_data.track[i]) != -1) {
            return i;
        }
    }
    return -1;
}

/*
================
update_song_data
================
*/
void update_song_data(int riff_nr)
{
    int i;

    for (i = 0; i < 64; i++) {
        track_update_data(&song_data.track[i], riff_nr);
    }
}
