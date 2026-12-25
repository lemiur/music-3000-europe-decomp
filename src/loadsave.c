// loadsave.c -- saves a song to a block of memory, and loads songs and riffs A saved song: the header with the number
// of entries of each kind, the sizes of the parts, then the entries one kind after the other. Things in memory get
// other numbers when they are loaded, so each remembers its old one (old_note_nr and so on) until the references to it
// are translated. device: 1 and 2 are the memory cards, 3 is the WAD on the disc, 4 a file of its own.

#include "common.h"

int lib_key_add = 0;
int usersample_count;
int usersample_blocksize[200];
int usersample_size;
int usersample_lastsize;
int usersample_ptr[200];
int usersample_pad[200];
char read_buffer[65536];
int bytes_read;
int fh;
int myfndelay;

/*
================
round_up_16
================
*/
int round_up_16(int size)
{
    size += 15;
    size &= ~0xF;
    return size;
}

/*
================
get_load_mem_needed

The memory that the song will take when it is loaded
================
*/
int get_load_mem_needed(void)
{
    int i;
    int load_mem_needed;
    int s;

    load_mem_needed = 0;
    for (i = 10; i < 1600; i++) {
        if (envelope_ptr[i]) {
            load_mem_needed += round_up_16(152);
        }
    }
    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            load_mem_needed += round_up_16(216);
        }
    }
    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            load_mem_needed += round_up_16(24);
        }
    }
    for (i = 0; i < 2048; i++) {
        if (riff_ptr[i]) {
            load_mem_needed += round_up_16(riff_ptr[i]->nr_notes * 4 + 32);
        }
    }
    for (i = 0; i < 256; i++) {
        if (sample_ptr[i].alloc_location) {
            if (sample_ptr[i].modified) {
                load_mem_needed += round_up_16(sample_ptr[i].length * 2);
            } else {
                s = WadPositionFile(0, sample_ptr[i].filename);
                load_mem_needed += round_up_16(s + 64);
            }
        }
    }

    return load_mem_needed;
}

/*
================
_save_song_to_mem

Writes the song to a new block of memory. With get_size it only counts the bytes. Samples that the user made aren't in
the block: usersample_ptr and usersample_blocksize say which they are and how many bytes to write before each
================
*/
LOAD_SAVE *_save_song_to_mem(int *alloc_size, int get_size)
{
    LOAD_SAVE save;
    LOAD_SAVE header;
    int i;
    int u;
    int ch;
    int offset;
    int size;
    int riff_nr;
    int riff_offset;
    int repeat;

    usersample_count = 0;
    memset(usersample_blocksize, 0, sizeof(usersample_blocksize));
    usersample_size = 0;
    usersample_lastsize = 0;
    memset(usersample_ptr, 0, sizeof(usersample_ptr));
    memset(usersample_pad, 0, sizeof(usersample_pad));
    size = 0;

    if (get_size == 0) {
        save.save_header = memalign(64, *alloc_size);
        header.save_header = save.save_header;
        memset(header.save_header, 0, sizeof(*header.save_header));
        strncpy((char *) header.save_header, "PGMV", 4);
        header.save_header->key_add = lib_key_add;
        header.save_header->timing = options.time_sig;
        header.save_header->sfx_yn = 1;
        save.save_header++;
    }
    size += 164;

    if (get_size == 0) {
        save.save_blocksize->envelope_block_size = 0;
        for (i = 0; i < 1600; i++) {
            if (envelope_ptr[i]) {
                save.save_blocksize->envelope_block_size += 16;
                save.save_blocksize->envelope_block_size += envelope_ptr[i]->nrpoints * 4;
            }
        }

        save.save_blocksize->riff_block_size = 0;
        for (i = 0; i < 2048; i++) {
            if (riff_ptr[i]) {
                save.save_blocksize->riff_block_size += 24;
                save.save_blocksize->riff_block_size += riff_ptr[i]->nr_notes * 4;
            }
        }

        save.save_blocksize->overall_song_size = get_load_mem_needed();

        save.save_blocksize++;
    }
    size += 16;

    for (i = 0; i < 64; i++) {
        if (get_size == 0) {
            header.save_header->nr_track_header_items++;
            save.save_track_header->mute = song_data.track_header[i].mute;
            save.save_track_header++;
        }
        size += 4;
    }

    for (i = 0; i < 1600; i++) {
        if (envelope_ptr[i]) {
            if (get_size == 0) {
                header.save_header->nr_envelopes++;
                save.save_envelope->envelope_nr = i;
                save.save_envelope->HighValue = envelope_ptr[i]->HighValue;
                save.save_envelope->LowValue = envelope_ptr[i]->LowValue;
                save.save_envelope->NrCalls = envelope_ptr[i]->NrCalls;
                save.save_envelope->nrpoints = envelope_ptr[i]->nrpoints;
                save.save_envelope->delay = envelope_ptr[i]->delay;
                save.save_envelope->loop = envelope_ptr[i]->loop;
                save.save_envelope->sustain = envelope_ptr[i]->sustain;
                save.save_envelope->sp1 = envelope_ptr[i]->sp1;
                save.save_envelope++;

                for (u = 0; envelope_ptr[i]->nrpoints > u; u++) {
                    save.save_envelope_points->offset = envelope_ptr[i]->points[u].offset;
                    save.save_envelope_points->value = envelope_ptr[i]->points[u].value;
                    save.save_envelope_points++;
                }
            }
            size += 16;
            size += envelope_ptr[i]->nrpoints * 4;
        }
    }

    for (i = 0; i < 256; i++) {
        int len;
        int pad;
        int old_modified;

        if (sample_ptr[i].alloc_location) {
            old_modified = sample_ptr[i].modified;
            if (memcard_export_flag) {
                sample_ptr[i].modified = 1;
            }

            len = sample_ptr[i].length;
            if (sample_ptr[i].modified) {
                pad = len % 28;
                if (pad) {
                    pad = 28 - pad;
                    len += pad;
                    usersample_pad[usersample_count] = pad;
                }
            }

            if (get_size == 0) {
                header.save_header->nr_samples++;
                save.save_sample->sample_nr = i;
                save.save_sample->length = len;
                save.save_sample->loop_start = sample_ptr[i].loop_start;
                save.save_sample->loop_end = sample_ptr[i].loop_end;
                save.save_sample->recorded_rate = sample_ptr[i].recorded_rate;
                save.save_sample->modified = sample_ptr[i].modified;
                if (save.save_sample->modified) {
                    save.save_sample->modified |= pad << 8;
                }
                strncpy(save.save_sample->filename, sample_ptr[i].filename, 128);
                save.save_sample++;
            }
            size += 152;

            if (sample_ptr[i].modified) {
                usersample_ptr[usersample_count] = i;
                usersample_blocksize[usersample_count] = size - usersample_lastsize;
                usersample_lastsize = size;
                usersample_count++;
                usersample_size += pcm2vagSize(len * 2);
            }

            sample_ptr[i].modified = old_modified;
        }
    }

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            if (get_size == 0) {
                header.save_header->nr_instruments++;
                save.save_instrument->instrument_nr = i;
                memcpy(&save.save_instrument->key_assign, &instrument_ptr[i]->key_assign, 4);
                save.save_instrument->volume_envelope = instrument_ptr[i]->volume_envelope;
                save.save_instrument->pitch_envelope = instrument_ptr[i]->pitch_envelope;
                save.save_instrument->pan_envelope = instrument_ptr[i]->pan_envelope;
                save.save_instrument->effect_chain_nr_1 = instrument_ptr[i]->effect_chain_nr_1;
                save.save_instrument->effect_chain_vol_1L = instrument_ptr[i]->effect_chain_vol_1L;
                save.save_instrument->effect_chain_vol_1R = instrument_ptr[i]->effect_chain_vol_1R;
                save.save_instrument->effect_chain_nr_2 = instrument_ptr[i]->effect_chain_nr_2;
                save.save_instrument->effect_chain_vol_2L = instrument_ptr[i]->effect_chain_vol_2L;
                save.save_instrument->effect_chain_vol_2R = instrument_ptr[i]->effect_chain_vol_2R;
                save.save_instrument->sample_offset_envelope = instrument_ptr[i]->sample_offset_envelope;
                strncpy(save.save_instrument->filename, instrument_ptr[i]->filename, 128);
                strncpy(save.save_instrument->name, instrument_ptr[i]->name, 32);
                save.save_instrument++;
            }
            size += 192;
        }
    }

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            if (get_size == 0) {
                header.save_header->nr_notes++;
                save.save_note->note_nr = i;
                save.save_note->mute = note_ptr[i]->mute;
                save.save_note->key_nr = note_ptr[i]->key_nr;
                save.save_note->pitch_bend = note_ptr[i]->pitch_bend;
                save.save_note->length = note_ptr[i]->length;
                save.save_note->volume = note_ptr[i]->volume;
                save.save_note->instrument_nr = note_ptr[i]->instrument;
                save.save_note->sample_offset = note_ptr[i]->sample_offset;
                save.save_note++;
            }
            size += 20;
        }
    }

    for (i = 0; i < 2048; i++) {
        if (riff_ptr[i]) {
            if (get_size == 0) {
                header.save_header->nr_riffs++;
                save.save_riff->riff_nr = i;
                save.save_riff->nr_bars = riff_ptr[i]->nr_bars;
                save.save_riff->nr_notes = riff_ptr[i]->nr_notes;
                save.save_riff->category = riff_ptr[i]->category;
                save.save_riff->colour_index = riff_ptr[i]->colour_index;
                save.save_riff->modified = riff_ptr[i]->modified;
                strncpy(save.save_riff->name, riff_ptr[i]->riff_name, 16);
                save.save_riff++;
            }
            for (u = 0; u < riff_ptr[i]->nr_notes; u++) {
                if (get_size == 0) {
                    save.save_riff_note->note_nr = riff_ptr[i]->notes[u].note_nr;
                    save.save_riff_note->offset = riff_ptr[i]->notes[u].offset;
                    save.save_riff_note++;
                }
            }
            size += 24;
            size += riff_ptr[i]->nr_notes * 4;
        }
    }

    for (ch = 0; ch < 64; ch++) {
        for (offset = 0; offset < 999;) {
            if (song_data.track[ch].riff[offset]) {
                riff_nr = song_data.track[ch].riff[offset] & 0x3FFF;
                riff_offset = offset;
                repeat = 1;
                while (1) {
                    offset += riff_ptr[riff_nr]->nr_bars;
                    if (offset >= 999) {
                        break;
                    }
                    if ((song_data.track[ch].riff[offset] & 0x3FFF) != riff_nr) {
                        break;
                    }
                    repeat++;
                }

                if (get_size == 0) {
                    header.save_header->nr_song_items[ch]++;
                    save.save_song->offset = riff_offset;
                    save.save_song->riff_nr = riff_nr;
                    save.save_song->repeat = repeat;
                    save.save_song++;
                }
                size += 8;
            } else {
                offset++;
            }
        }
    }

    for (i = 0; i < 1024; i++) {
        if (layer_ptr[i]) {
            if (get_size == 0) {
                header.save_header->nr_layer_info++;
                save.save_layer_info->start_row = layer_ptr[i]->start_row;
                save.save_layer_info->start_column = layer_ptr[i]->start_column;
                save.save_layer_info->end_row = layer_ptr[i]->end_row;
                save.save_layer_info->end_column = layer_ptr[i]->end_column;
                save.save_layer_info->envelope_nr = layer_ptr[i]->envelope_nr;
                save.save_layer_info->from_volume = layer_ptr[i]->from_volume;
                save.save_layer_info->to_volume = layer_ptr[i]->to_volume;
                save.save_layer_info->ramp_id = layer_ptr[i]->ramp_id;
                save.save_layer_info++;
            }
            size += 76;    // BUG: an entry has 16 bytes, so the block is larger than what is in it
        }
    }

    for (i = 0; i < 999; i++) {
        if (track_envelopes.vol_track[i].ramp_id) {
            if (get_size == 0) {
                header.save_header->nr_volume_track++;
                save.save_vol_track->offset = i;
                save.save_vol_track->length = track_envelopes.vol_track[i].length;
                save.save_vol_track->from = track_envelopes.vol_track[i].from;
                save.save_vol_track->to = track_envelopes.vol_track[i].to;
                save.save_vol_track->rampid = track_envelopes.vol_track[i].ramp_id;
                save.save_vol_track->envelope_nr = track_envelopes.vol_track[i].envelope_nr;
                save.save_vol_track++;
            }
            size += 16;
        }
    }

    for (i = 0; i < 999; i++) {
        if (track_envelopes.bpm_track[i].ramp_id) {
            if (get_size == 0) {
                header.save_header->nr_bpm_track++;
                save.save_bpm_track->offset = i;
                save.save_bpm_track->length = track_envelopes.bpm_track[i].length;
                save.save_bpm_track->from = track_envelopes.bpm_track[i].from;
                save.save_bpm_track->to = track_envelopes.bpm_track[i].to;
                save.save_bpm_track->rampid = track_envelopes.bpm_track[i].ramp_id;
                save.save_bpm_track->envelope_nr = track_envelopes.bpm_track[i].envelope_nr;
                save.save_bpm_track++;
            }
            size += 16;
        }
    }

    for (i = 0; i < 999; i++) {
        if (song_data.label.label[i]) {
            if (get_size == 0) {
                header.save_header->nr_labels++;
                save.save_label->offset = i;
                memcpy(save.save_label->text, song_data.label.label[i], 32);
                save.save_label++;
            }
            size += 36;
        }
    }

    for (i = 0; i < 64; i++) {
        if (song_data.song_track_label[i]) {
            if (get_size == 0) {
                header.save_header->nr_labels++;
                save.save_label->offset = i + 2000;
                memcpy(save.save_label->text, song_data.song_track_label[i], 32);
                save.save_label++;
            }
            size += 36;
        }
    }

    for (i = 0; i < 5; i++) {
        if (song_data.video_track_label[i]) {
            if (get_size == 0) {
                header.save_header->nr_labels++;
                save.save_label->offset = i + 3000;
                memcpy(save.save_label->text, song_data.video_track_label[i], 32);
                save.save_label++;
            }
            size += 36;
        }
    }

    for (i = 0; i < 999; i++) {
        if (song_data.bookmark.mark[i]) {
            if (get_size == 0) {
                header.save_header->nr_bookmarks++;
                save.save_bookmark->offset = i;
                save.save_bookmark++;
            }
            size += 4;
        }
    }

    if (get_size == 0) {
        memcpy(save.fx_parameters, fx_parameters, sizeof(fx_parameters));
        save.fx_parameters++;
        save.fx_parameters++;
        save.fx_parameters++;
        save.fx_parameters++;
    }
    size += 32;

    *alloc_size = size;

    usersample_blocksize[usersample_count] = size - usersample_lastsize;

    return (LOAD_SAVE *) header.save_header;
}

/*
================
save_song_to_mem
================
*/
char *save_song_to_mem(int *size)
{
    LOAD_SAVE *save;
    int save_size;

    save = _save_song_to_mem(&save_size, 1);
    save = _save_song_to_mem(&save_size, 0);
    *size = save_size;
    return (char *) save;
}

/*
================
get_new_note_nr
================
*/
int get_new_note_nr(int old_note)
{
    int i;

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i] && note_ptr[i]->old_note_nr == old_note) {
            return i;
        }
    }
    scePrintf("CORRUPT : UNABLE TO LOCATE OLD NOTE NR (%d)\n", old_note);
    return -1;
}

/*
================
get_new_sample_nr
================
*/
int get_new_sample_nr(int old_sample)
{
    int i;

    for (i = 0; i < 256; i++) {
        if (sample_ptr[i].alloc_location && sample_ptr[i].old_sample_nr == old_sample) {
            return i;
        }
    }
    scePrintf("CORRUPT : UNABLE TO LOCATE OLD SAMPLE NR (%d)\n", old_sample);
    return -1;
}

/*
================
get_new_envelope_nr
================
*/
int get_new_envelope_nr(int old_envelope)
{
    int i;

    if (old_envelope == 0) {
        return 0;
    }
    for (i = 0; i < 1600; i++) {
        if (envelope_ptr[i] && envelope_ptr[i]->old_envelope_nr == old_envelope) {
            return i;
        }
    }
    scePrintf("CORRUPT : UNABLE TO LOCATE OLD ENVELOPE NR (%d)\n", old_envelope);
    return -1;
}

/*
================
get_new_riff_nr
================
*/
int get_new_riff_nr(int old_riff)
{
    int i;

    for (i = 0; i < 2048; i++) {
        if (riff_ptr[i] && riff_ptr[i]->old_riff_nr == old_riff) {
            return i;
        }
    }
    scePrintf("CORRUPT : UNABLE TO LOCATE OLD RIFF NR (%d)\n", old_riff);
    return -1;
}

/*
================
get_new_instrument_nr
================
*/
int get_new_instrument_nr(int old_instrument)
{
    int i;

    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i] && instrument_ptr[i]->old_instrument_nr == old_instrument) {
            return i;
        }
    }
    scePrintf("CORRUPT : UNABLE TO LOCATE OLD INSTRUMENT NR (%d)\n", old_instrument);
    return -1;
}

/*
================
reset_old_counters
================
*/
void reset_old_counters(void)
{
    int i;

    for (i = 0; i < 1600; i++) {
        if (envelope_ptr[i]) {
            envelope_ptr[i]->old_envelope_nr = 0;
        }
    }
    for (i = 0; i < 256; i++) {
        if (sample_ptr[i].alloc_location) {
            sample_ptr[i].old_sample_nr = 0;
        }
    }
    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            note_ptr[i]->old_note_nr = 0;
        }
    }
    for (i = 0; i < 500; i++) {
        if (instrument_ptr[i]) {
            instrument_ptr[i]->old_instrument_nr = 0;
        }
    }
    for (i = 0; i < 2048; i++) {
        if (riff_ptr[i]) {
            riff_ptr[i]->old_riff_nr = 0;
        }
    }
}

/*
================
device_open
================
*/
int device_open(int device, char *fname, int *len)
{
    FATTABLE *fat;
    int index;
    int ret;
    static sceMcTblGetDir device_open_info;

    memset(&device_open_info, 0, sizeof(device_open_info));

    if (device == 1 || device == 2) {
        *len = 0;
        ret = sceMcGetDir(device - 1, 0, fname, 0, 1, &device_open_info);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &myfndelay, &ret)) {
        }
        myfndelay = -1;

        if (ret != 1) {
            return -1;
        }
        *len = device_open_info.FileSizeByte;
        *len += 1023;
        *len &= ~0x3FF;

        ret = sceMcOpen(device - 1, 0, fname, 1);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &myfndelay, &ret)) {
        }
        myfndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fh = ret;
    } else if (device == 3) {
        index = WadFindFile(0, fname);
        if (index < 0) {
            return -1;
        }
        fat = &wad_info[0].wadfat[index];
        *len = fat->length;
        FileSeek(wad_info[0].wadfile, fat->sector << 11, 0);
    } else if (device == 4) {
        fh = FileOpen(fname);
        if (fh < 0) {
            return -1;
        }
        *len = FileSeek(fh, 0, 2);
        *len += 1023;
        *len &= ~0x3FF;
        FileSeek(fh, 0, 0);
    } else {
        return -1;
    }
    return 0;
}

/*
================
device_read
================
*/
int device_read(int device, char *buffer, int len, int progress_flag)
{
    int ret;

    if (device == 1 || device == 2) {
        ret = sceMcRead(fh, buffer, len);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &myfndelay, &ret)) {
        }
        myfndelay = -1;

        if (ret < 0) {
            return -1;
        }
    } else if (device == 3) {
        ret = FileRead(wad_info[0].wadfile, buffer, len);
    } else if (device == 4) {
        ret = FileRead(fh, buffer, len);
    } else {
        return -1;
    }
    bytes_read += len;
    if (progress_flag) {
        update_progress_bar_value(bytes_read);
    }
    return 0;
}

/*
================
device_close
================
*/
int device_close(int device)
{
    int ret;

    if (device == 1 || device == 2) {
        ret = sceMcClose(fh);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &myfndelay, &ret)) {
        }
        myfndelay = -1;

        if (ret < 0) {
            return -1;
        }
    } else if (device == 3) {
        // nothing under this test in the release
    } else if (device == 4) {
        FileClose(fh);
    } else {
        return -1;
    }

    return 0;
}

/*
================
load_song_from_device

Loads a song. append_offset is the bar where it begins, if it is added to the present one. Returns 0, -1 if the memory
is too small, -2 if the file can't be read, -3 if the beats per bar are different
================
*/
int load_song_from_device(int device, char *fname, int append_offset, int progress_flag)
{
    int i;
    int track_nr;
    int sample_type;
    int len;
    int sample_nr;
    int vagsize;
    int instrument_nr;
    int u;
    int nr_song_blocks;
    int envelope_block_size;
    int riff_block_size;
    int overall_song_size;
    int freemem;
    int freemem2;
    int offset;
    int repeat;
    int old_envelope_nr;
    int new_envelope_nr;
    int note_nr;
    int riff_nr;
    int layer_nr;
    char *vagbuffer;
    long pos;
    SAVE_HEADER header;
    SAVE_BLOCKSIZE blocksize;
    SAVE_TRACK_HEADER *track_header;
    SAVE_ENVELOPE *envelope;
    SAVE_ENVELOPE_POINTS *envelope_points;
    SAVE_SAMPLE *sample;
    SAVE_INSTRUMENT *inst;
    SAVE_NOTE *mynote;
    SAVE_RIFF *riff;
    SAVE_RIFF_NOTE *riff_note;
    SAVE_SONG *song;
    SAVE_LAYER_INFO *layer_info;
    SAVE_VOL_TRACK *vol_track;
    SAVE_BPM_TRACK *bpm_track;
    SAVE_LABEL *label;
    SAVE_BOOKMARK *bookmark;
    SAVE_DJ_TRACKS *dj_tracks;
    SAVE_DJ_DEFAULTS *dj_defaults;
    INSTRUMENT instrument;
    ENVELOPE new_env;
    ENVELOPE_BD points[32];
    NOTE note;
    VOLUME_LAYER layer;

    bytes_read = 0;

    reset_old_counters();

    if (device_open(device, fname, &len) < 0) {
        return -2;
    }

    if (progress_flag) {
        update_progress_bar_range(0.0f, len);
        update_progress_bar_value(0.0f);
    }

    if (device_read(device, header.id, sizeof(SAVE_HEADER), progress_flag) < 0) {
        return -2;
    }
    if (!memcmp(&header, "PGMA", 4)) {
        sample_type = 1;
    } else if (!memcmp(&header, "PGMV", 4)) {
        sample_type = 2;
    } else {
        return -2;
    }

    lib_key_add = header.key_add;

    if (append_offset > 0 && header.timing != options.time_sig) {
        return -3;
    }

    if (append_offset == 0 && header.timing != options.time_sig) {
        options.time_sig = header.timing;
        PS_set_beats_per_bar(header.timing);
    }

    if (device_read(device, (char *) &blocksize, sizeof(SAVE_BLOCKSIZE), progress_flag) < 0) {
        return -2;
    }
    envelope_block_size = blocksize.envelope_block_size;
    riff_block_size = blocksize.riff_block_size;
    overall_song_size = blocksize.overall_song_size;

    freemem = NM_get_free_ram_size();
    scePrintf("### freemem before song load = %d\n", freemem);
    scePrintf("### song memory required     = %d\n", overall_song_size);
    if (overall_song_size > freemem) {
        scePrintf("WOAH! WON'T FIT INTO MEMORY - SONG SIZE = %d - MEM FREE = %d\n", overall_song_size, freemem);
        return -1;
    }

    if (device_read(device, read_buffer, header.nr_track_header_items * 4, progress_flag) < 0) {
        return -2;
    }
    track_header = (SAVE_TRACK_HEADER *) read_buffer;
    for (i = 0; header.nr_track_header_items > i; i++) {
        song_data.track_header[i].mute = track_header->mute;
        track_header++;
    }

    if (device_read(device, read_buffer, envelope_block_size, progress_flag) < 0) {
        return -2;
    }
    envelope = (SAVE_ENVELOPE *) read_buffer;
    for (i = 0; header.nr_envelopes > i; i++) {
        old_envelope_nr = envelope->envelope_nr;
        new_env.HighValue = envelope->HighValue;
        new_env.LowValue = envelope->LowValue;
        new_env.NrCalls = envelope->NrCalls;
        new_env.nrpoints = envelope->nrpoints;
        new_env.delay = envelope->delay;
        new_env.loop = envelope->loop;
        new_env.sustain = envelope->sustain;
        new_env.sp1 = envelope->sp1;
        envelope++;

        envelope_points = (SAVE_ENVELOPE_POINTS *) envelope;
        memset(points, 0, sizeof(points));
        for (u = 0; new_env.nrpoints > u; u++) {
            points[u].offset = envelope_points->offset;
            points[u].value = envelope_points->value;
            envelope_points++;
        }

        if (points[new_env.nrpoints - 1].offset < new_env.NrCalls) {
            new_env.NrCalls = points[new_env.nrpoints - 1].offset;
        }
        new_envelope_nr = new_envelope(new_env.HighValue, new_env.LowValue, new_env.NrCalls, new_env.nrpoints,
                (unsigned char) new_env.delay, new_env.loop, new_env.sustain, points);
        envelope_ptr[new_envelope_nr]->old_envelope_nr = old_envelope_nr;

        envelope = (SAVE_ENVELOPE *) envelope_points;
    }

    for (i = 0; header.nr_samples > i; i++) {
        if (device_read(device, read_buffer, 152, progress_flag) < 0) {
            return -2;
        }
        sample = (SAVE_SAMPLE *) read_buffer;

        if (sample->modified == 0) {
            if (device == 3) {
                pos = FileSeek(wad_info[0].wadfile, 0, 1);
            }
            sample_nr = load_sample(sample->filename);
            if (device == 3) {
                FileSeek(wad_info[0].wadfile, (int) pos, 0);
            }
            if (sample_nr < 0) {
                return -1;
            }
            sample_ptr[sample_nr].old_sample_nr = sample->sample_nr;
        } else {
            sample_nr = new_sample();
            if (sample_nr < 0) {
                return -1;
            }

            sample_ptr[sample_nr].alloc_location = NMF_alloc(sample->length * 2, 1, &sample_ptr[sample_nr]);
            if (!sample_ptr[sample_nr].alloc_location) {
                return -1;
            }
            NMF_update_ptr(sample_ptr[sample_nr].alloc_location, &sample_ptr[sample_nr]);

            sample_ptr[sample_nr].location = sample_ptr[sample_nr].alloc_location;
            sample_ptr[sample_nr].length = sample->length;
            sample_ptr[sample_nr].instance = 0;
            sample_ptr[sample_nr].loop_start = sample->loop_start;
            sample_ptr[sample_nr].loop_end = sample->loop_end;
            sample_ptr[sample_nr].modified = sample->modified;
            sample_ptr[sample_nr].old_sample_nr = sample->sample_nr;
            sample_ptr[sample_nr].recorded_rate = sample->recorded_rate;
            strncpy(sample_ptr[sample_nr].filename, sample->filename, 128);

            if (sample_type == 1) {
                if (device_read(device, (char *) sample_ptr[sample_nr].alloc_location, sample_ptr[sample_nr].length * 2,
                        progress_flag) < 0) {
                    return -2;
                }
            } else if (sample_type == 2) {
                vagsize = pcm2vagSize(sample_ptr[sample_nr].length * 2);
                vagbuffer = memalign(64, vagsize);
                memset(vagbuffer, 0, vagsize);
                if (device_read(device, vagbuffer, vagsize, progress_flag) < 0) {
                    return -2;
                }
                vag2pcm(vagbuffer, (u_char *) sample_ptr[sample_nr].alloc_location, sample_ptr[sample_nr].length);
                free(vagbuffer);
            }
            sample_ptr[sample_nr].length -= (short) (sample_ptr[sample_nr].modified >> 8);
            sample_ptr[sample_nr].modified = 1;
        }

        add_item_to_palette(sample_palette, sample->filename, (void *) sample_nr);
    }

    if (device_read(device, read_buffer, header.nr_instruments * 192, progress_flag) < 0) {
        return -2;
    }
    inst = (SAVE_INSTRUMENT *) read_buffer;
    for (i = 0; header.nr_instruments > i; i++) {
        sample_nr = get_new_sample_nr(inst->key_assign.sample_nr);
        if (sample_nr == -1) {
            return -2;
        }
        instrument.key_assign.play_back_frequency = inst->key_assign.play_back_frequency;
        instrument.key_assign.sample_nr = sample_nr;
        instrument.volume_envelope = get_new_envelope_nr(inst->volume_envelope);
        instrument.pitch_envelope = get_new_envelope_nr(inst->pitch_envelope);
        instrument.pan_envelope = get_new_envelope_nr(inst->pan_envelope);
        instrument.sample_offset_envelope = get_new_envelope_nr(inst->sample_offset_envelope);
        if (instrument.volume_envelope == -1) {
            return -2;
        }
        if (instrument.pitch_envelope == -1) {
            return -2;
        }
        if (instrument.pan_envelope == -1) {
            return -2;
        }
        if (instrument.sample_offset_envelope == -1) {
            return -2;
        }
        instrument.effect_chain_nr_1 = inst->effect_chain_nr_1;
        instrument.effect_chain_vol_1L = inst->effect_chain_vol_1L;
        instrument.effect_chain_vol_1R = inst->effect_chain_vol_1R;
        instrument.effect_chain_nr_2 = inst->effect_chain_nr_2;
        instrument.effect_chain_vol_2L = inst->effect_chain_vol_2L;
        instrument.effect_chain_vol_2R = inst->effect_chain_vol_2R;
        strncpy(instrument.name, inst->name, 32);
        strncpy(instrument.filename, inst->filename, 128);

        instrument_nr = new_instrument(&instrument);
        instrument_ptr[instrument_nr]->old_instrument_nr = inst->instrument_nr;

        add_item_to_palette(instrument_palette, instrument.name, (void *) instrument_nr);
        inst++;
    }

    if (device_read(device, read_buffer, header.nr_notes * 20, progress_flag) < 0) {
        return -2;
    }
    mynote = (SAVE_NOTE *) read_buffer;
    for (i = 0; header.nr_notes > i; i++) {
        note.instrument = get_new_instrument_nr(mynote->instrument_nr);
        if (note.instrument == -1) {
            return -2;
        }
        note.key_nr = mynote->key_nr;
        note.length = mynote->length;
        note.mute = mynote->mute;
        note.pitch_bend = mynote->pitch_bend;
        note.volume = mynote->volume;
        note.sample_offset = mynote->sample_offset;

        note_nr = NewNote(&note);
        note_ptr[note_nr]->old_note_nr = mynote->note_nr;
        mynote++;
    }

    if (device_read(device, read_buffer, riff_block_size, progress_flag) < 0) {
        return -2;
    }
    riff = (SAVE_RIFF *) read_buffer;
    for (i = 0; header.nr_riffs > i; i++) {
        riff_nr = NewRiff();
        if (riff_nr == -1) {
            return -1;
        }
        riff_ptr[riff_nr] = resize_riff(riff_ptr[riff_nr], riff->nr_notes);
        NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);

        riff_ptr[riff_nr]->nr_bars = riff->nr_bars;
        riff_ptr[riff_nr]->nr_notes = riff->nr_notes;
        riff_ptr[riff_nr]->old_riff_nr = riff->riff_nr;
        riff_ptr[riff_nr]->category = riff->category;
        riff_ptr[riff_nr]->colour_index = riff->colour_index;
        riff_ptr[riff_nr]->modified = riff->modified;
        strncpy(riff_ptr[riff_nr]->riff_name, riff->name, 16);
        riff++;

        riff_note = (SAVE_RIFF_NOTE *) riff;
        for (u = 0; u < riff_ptr[riff_nr]->nr_notes; u++) {
            riff_ptr[riff_nr]->notes[u].note_nr = get_new_note_nr(riff_note->note_nr);
            if (riff_ptr[riff_nr]->notes[u].note_nr == -1) {
                return -2;
            }
            riff_ptr[riff_nr]->notes[u].offset = riff_note->offset;
            UseNote(riff_ptr[riff_nr]->notes[u].note_nr);
            riff_note++;
        }

        add_item_to_palette(riff_palette, riff_ptr[riff_nr]->riff_name, (void *) riff_nr);
        riff = (SAVE_RIFF *) riff_note;
    }

    nr_song_blocks = 0;
    for (track_nr = 0; track_nr < 64; track_nr++) {
        nr_song_blocks += header.nr_song_items[track_nr];
    }
    if (device_read(device, read_buffer, nr_song_blocks * 8, progress_flag) < 0) {
        return -2;
    }
    song = (SAVE_SONG *) read_buffer;
    for (track_nr = 0; track_nr < 64; track_nr++) {
        for (i = 0; header.nr_song_items[track_nr] > i; i++) {
            riff_nr = get_new_riff_nr(song->riff_nr);
            if (riff_nr == -1) {
                return -2;
            }
            song->riff_nr = riff_nr;
            for (offset = song->offset, repeat = 0; song->repeat > repeat; repeat++,
                    offset += riff_ptr[riff_nr]->nr_bars) {
                paste_riff_in_track(riff_nr, offset + append_offset, track_nr);
            }
            song++;
        }
    }

    if (device_read(device, read_buffer, header.nr_layer_info * 16, progress_flag) < 0) {
        return -2;
    }
    layer_info = (SAVE_LAYER_INFO *) read_buffer;
    for (i = 0; header.nr_layer_info > i; i++) {
        layer.start_column = layer_info->start_column;
        layer.end_column = layer_info->end_column;
        layer.start_row = layer_info->start_row + append_offset;
        layer.end_row = layer_info->end_row + append_offset;
        layer.envelope_nr = get_new_envelope_nr(layer_info->envelope_nr);
        if (layer.envelope_nr == -1) {
            return -2;
        }
        layer.from_volume = layer_info->from_volume;
        layer.to_volume = layer_info->to_volume;
        layer.ramp_id = layer_info->ramp_id;
        layer_nr = NewLayer(&layer);
        paste_layer_into_track(layer_nr);
        layer_info++;
    }

    if (device_read(device, read_buffer, header.nr_volume_track * 16, progress_flag) < 0) {
        return -2;
    }
    vol_track = (SAVE_VOL_TRACK *) read_buffer;
    for (i = 0; header.nr_volume_track > i; i++) {
        track_envelopes.vol_track[vol_track->offset + append_offset].length = vol_track->length;
        track_envelopes.vol_track[vol_track->offset + append_offset].from = vol_track->from;
        track_envelopes.vol_track[vol_track->offset + append_offset].to = vol_track->to;
        if (vol_track->rampid == 1234) {
            if ((unsigned int) vol_track->from <= vol_track->to) {
                track_envelopes.vol_track[vol_track->offset + append_offset].ramp_id = 1;
                track_envelopes.vol_track[vol_track->offset + append_offset].envelope_nr = track_env[1];
            } else {
                track_envelopes.vol_track[vol_track->offset + append_offset].ramp_id = 2;
                track_envelopes.vol_track[vol_track->offset + append_offset].envelope_nr = track_env[2];
            }
        } else {
            track_envelopes.vol_track[vol_track->offset + append_offset].ramp_id = vol_track->rampid;
            track_envelopes.vol_track[vol_track->offset
                    + append_offset].envelope_nr = get_new_envelope_nr(vol_track->envelope_nr);
            if (track_envelopes.vol_track[vol_track->offset + append_offset].envelope_nr == -1) {
                return -2;
            }
        }
        vol_track++;
    }

    if (device_read(device, read_buffer, header.nr_bpm_track * 16, progress_flag) < 0) {
        return -2;
    }
    bpm_track = (SAVE_BPM_TRACK *) read_buffer;
    for (i = 0; header.nr_bpm_track > i; i++) {
        track_envelopes.bpm_track[bpm_track->offset + append_offset].length = bpm_track->length;
        track_envelopes.bpm_track[bpm_track->offset + append_offset].from = bpm_track->from;
        track_envelopes.bpm_track[bpm_track->offset + append_offset].to = bpm_track->to;
        if (bpm_track->rampid == 1234) {
            if ((unsigned int) bpm_track->from <= bpm_track->to) {
                track_envelopes.bpm_track[bpm_track->offset + append_offset].ramp_id = 1;
                track_envelopes.bpm_track[bpm_track->offset + append_offset].envelope_nr = 1;
            } else {
                track_envelopes.bpm_track[bpm_track->offset + append_offset].ramp_id = 2;
                track_envelopes.bpm_track[bpm_track->offset + append_offset].envelope_nr = 2;
            }
        } else {
            track_envelopes.bpm_track[bpm_track->offset + append_offset].ramp_id = bpm_track->rampid;
            track_envelopes.bpm_track[bpm_track->offset
                    + append_offset].envelope_nr = get_new_envelope_nr(bpm_track->envelope_nr);
            if (track_envelopes.bpm_track[bpm_track->offset + append_offset].envelope_nr == -1) {
                return -2;
            }
        }
        bpm_track++;
    }

    bpm_update_fast_lookup();

    if (device_read(device, read_buffer, header.nr_labels * 36, progress_flag) < 0) {
        return -2;
    }
    label = (SAVE_LABEL *) read_buffer;
    for (i = 0; header.nr_labels > i; i++) {
        set_label(label->offset + append_offset, label->text);
        label++;
    }

    if (device_read(device, read_buffer, header.nr_bookmarks * 4, progress_flag) < 0) {
        return -2;
    }
    bookmark = (SAVE_BOOKMARK *) read_buffer;
    for (i = 0; header.nr_bookmarks > i; i++) {
        toggle_bookmark(bookmark->offset + append_offset);
        bookmark++;
    }

    dj_set_nr_song_names(header.nr_dj_tracks);
    if (device_read(device, read_buffer, header.nr_dj_tracks * 32, progress_flag) < 0) {
        return -2;
    }
    dj_tracks = (SAVE_DJ_TRACKS *) read_buffer;
    for (i = 0; header.nr_dj_tracks > i; i++) {
        dj_set_song_info(i, dj_tracks->start_track, dj_tracks->end_track, dj_tracks->name);
        dj_tracks++;
    }

    if (header.dj_default_yn) {
        if (device_read(device, read_buffer, 40, progress_flag) < 0) {
            return -2;
        }
        dj_defaults = (SAVE_DJ_DEFAULTS *) read_buffer;
        for (i = 0; i < 6; i++) {
            load_defaults(i, dj_defaults->song_nr[i], dj_defaults->volume[i], dj_defaults->effect[i],
                    dj_defaults->filter[i], dj_defaults->group[i]);
        }
        for (i = 0; i < 4; i++) {
            load_group_defaults(i, dj_defaults->group_mute[i], dj_defaults->group_volume[i]);
        }
    }

    if (header.sfx_yn) {
        if (device_read(device, read_buffer, 32, progress_flag) < 0) {
            return -2;
        }
        memcpy(fx_parameters, read_buffer, sizeof(fx_parameters));
        fx_parameters_update();
    }

    device_close(device);

    freemem2 = NM_get_free_ram_size();
    scePrintf("### freemem after song load  = %d\n", freemem2);
    scePrintf("### memory used              = %d\n", freemem - freemem2);

    return 0;
}

/*
================
save_riff_add_item

Adds a number to a list, unless it is there already. Returns its place, or -1 if it is new
================
*/
int save_riff_add_item(int item_nr, int *item_list, int nr_items)
{
    int i;
    int x = -1;

    for (i = 0; i < nr_items; i++) {
        if (item_list[i] == 0 && x == -1) {
            x = i;
        }
        if (item_list[i] == item_nr) {
            return i;
        }
    }

    item_list[x] = item_nr;
    return -1;
}

/*
================
save_riff_get_nr_items
================
*/
int save_riff_get_nr_items(int *item_list, int nr_items)
{
    int i;
    int c = 0;

    for (i = 0; i < nr_items; i++) {
        if (item_list[i]) {
            c++;
        }
    }
    return c;
}

/*
================
load_library_riff

Loads a riff of the library with its notes, instruments, envelopes and samples. The folder gives the category
================
*/
int load_library_riff(char *filename, char *name)
{
    LIBRARY_RIFF save;
    LIBRARY_RIFF_HEADER header;
    int i;
    int sample_nr;
    int riff_nr;
    char buffer[100];

    reset_old_counters();

    save.save_header = (LIBRARY_RIFF_HEADER *) WadReadAlloc(0, filename);
    if (!save.save_header) {
        return -1;
    }

    memcpy(&header, save.save_header, sizeof(header));
    save.save_header++;

    for (i = 0; i < header.nr_save_samples; i++) {
        if (save.save_sample->modified == 0) {
            sample_nr = load_sample(save.save_sample->filename);
            if (sample_nr < 0) {
                return -1;
            }
            sample_ptr[sample_nr].old_sample_nr = save.save_sample->sample_nr;
            // BUG: a changed sample isn't stepped over, so the loop would stay at it. The library has none
            save.save_sample++;
        }
    }

    for (i = 0; i < header.nr_save_envelopes; i++) {
        ENVELOPE new_env;
        ENVELOPE_BD points[32];
        int old_envelope_nr;
        int new_envelope_nr;
        int u;

        memset(points, 0, sizeof(points));

        old_envelope_nr = save.save_envelope->envelope_nr;
        new_env.HighValue = save.save_envelope->HighValue;
        new_env.LowValue = save.save_envelope->LowValue;
        new_env.NrCalls = save.save_envelope->NrCalls;
        new_env.nrpoints = save.save_envelope->nrpoints;
        new_env.delay = save.save_envelope->delay;
        new_env.loop = save.save_envelope->loop;
        new_env.sustain = save.save_envelope->sustain;
        new_env.sp1 = save.save_envelope->sp1;
        save.save_envelope++;

        for (u = 0; new_env.nrpoints > u; u++) {
            points[u].offset = save.save_envelope_points->offset;
            points[u].value = save.save_envelope_points->value;
            save.save_envelope_points++;
        }

        new_env.NrCalls = points[new_env.nrpoints - 1].offset;
        new_envelope_nr = new_envelope(new_env.HighValue, new_env.LowValue, new_env.NrCalls, new_env.nrpoints,
                (unsigned char) new_env.delay, new_env.loop, new_env.sustain, points);
        envelope_ptr[new_envelope_nr]->old_envelope_nr = old_envelope_nr;
    }

    for (i = 0; i < header.nr_save_instruments; i++) {
        INSTRUMENT instrument;
        int instrument_nr;

        instrument.key_assign.play_back_frequency = save.save_instrument->key_assign.play_back_frequency;
        instrument.key_assign.sample_nr = get_new_sample_nr(save.save_instrument->key_assign.sample_nr);
        instrument.volume_envelope = get_new_envelope_nr(save.save_instrument->volume_envelope);
        instrument.pitch_envelope = get_new_envelope_nr(save.save_instrument->pitch_envelope);
        instrument.pan_envelope = get_new_envelope_nr(save.save_instrument->pan_envelope);
        instrument.sample_offset_envelope = get_new_envelope_nr(save.save_instrument->sample_offset_envelope);
        instrument.effect_chain_nr_1 = save.save_instrument->effect_chain_nr_1;
        instrument.effect_chain_vol_1L = save.save_instrument->effect_chain_vol_1L;
        instrument.effect_chain_vol_1R = save.save_instrument->effect_chain_vol_1R;
        instrument.effect_chain_nr_2 = save.save_instrument->effect_chain_nr_2;
        instrument.effect_chain_vol_2L = save.save_instrument->effect_chain_vol_2L;
        instrument.effect_chain_vol_2R = save.save_instrument->effect_chain_vol_2R;

        strncpy(instrument.name, save.save_instrument->name, 32);
        strncpy(instrument.filename, save.save_instrument->filename, 128);

        instrument_nr = new_instrument(&instrument);
        instrument_ptr[instrument_nr]->old_instrument_nr = save.save_instrument->instrument_nr;

        add_item_to_palette(instrument_palette, instrument.name, (void *) instrument_nr);

        save.save_instrument++;
    }

    for (i = 0; i < header.nr_save_notes; i++) {
        NOTE note;
        int note_nr;

        note.instrument = get_new_instrument_nr(save.save_note->instrument_nr);
        note.key_nr = save.save_note->key_nr + lib_key_add;
        note.length = save.save_note->length;
        note.mute = save.save_note->mute;
        note.pitch_bend = save.save_note->pitch_bend;
        note.volume = save.save_note->volume;
        note.sample_offset = save.save_note->sample_offset;

        note_nr = NewNote(&note);
        note_ptr[note_nr]->old_note_nr = save.save_note->note_nr;

        save.save_note++;
    }

    riff_nr = NewRiff();
    if (riff_nr < 0) {
        return -1;
    }

    riff_ptr[riff_nr] = resize_riff(riff_ptr[riff_nr], save.save_riff->nr_notes);
    NMF_update_ptr(riff_ptr[riff_nr], &riff_ptr[riff_nr]);

    riff_ptr[riff_nr]->nr_bars = save.save_riff->nr_bars;
    riff_ptr[riff_nr]->nr_notes = save.save_riff->nr_notes;
    riff_ptr[riff_nr]->old_riff_nr = save.save_riff->riff_nr;
    riff_ptr[riff_nr]->category = save.save_riff->category;
    riff_ptr[riff_nr]->colour_index = save.save_riff->colour_index;
    strncpy(riff_ptr[riff_nr]->riff_name, name, 16);
    save.save_riff++;

    strcpy(buffer, filename);
    strlwr(filename);
    if (strstr(buffer, "/rhythm/")) {
        riff_ptr[riff_nr]->category = 0;
    } else if (strstr(buffer, "/bass/")) {
        riff_ptr[riff_nr]->category = 1;
    } else if (strstr(buffer, "/melody/")) {
        riff_ptr[riff_nr]->category = 2;
    } else if (strstr(buffer, "/vocals/")) {
        riff_ptr[riff_nr]->category = 3;
    }

    for (i = 0; i < riff_ptr[riff_nr]->nr_notes; i++) {
        riff_ptr[riff_nr]->notes[i].note_nr = get_new_note_nr(save.save_riff_note->note_nr);
        riff_ptr[riff_nr]->notes[i].offset = save.save_riff_note->offset;
        UseNote(riff_ptr[riff_nr]->notes[i].note_nr);
        save.save_riff_note++;
    }

    return riff_nr;
}
