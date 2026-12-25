// samplerifffunc.c -- "sample a riff": makes a riff with one long note out of a recording

#include "common.h"

struct {
    int sample_rate;                                // 0x0
    int lower_key;                                  // 0x4
    int default_key;                                // 0x8
    int higher_key;                                 // 0xC
} sample_a_riff_key_lookup[4] = {
    { 48000, 6144, 7680, 9216 },
    { 24000, 4608, 6144, 7680 },
    { 12000, 3072, 4608, 6144 },
    { 6000, 1536, 3072, 4608 }
};

/*
================
get_new_size

How long a sample is at another rate
================
*/
int get_new_size(int current_size, int from_rate, int to_rate)
{
    unsigned long size;

    size = (long) current_size * to_rate;
    size /= from_rate;

    return size;
}

/*
================
convert_sample_rate

Converts a sample from one of the four rates to another. Returns 0, or -1
================
*/
int convert_sample_rate(short *source_sample, short *dest_sample, int nr_samples, int sample_rate_from,
        int sample_rate_to)
{
    int i;
    int found;

    if (!source_sample) {
        scePrintf("source specified is NULL\n");
        return -1;
    }
    if (!dest_sample) {
        scePrintf("dest   specified is NULL\n");
        return -1;
    }
    found = 0;
    for (i = 0; i < 4; i++) {
        if (sample_a_riff_key_lookup[i].sample_rate == sample_rate_from) {
            found = 1;
        }
    }
    if (found == 0) {
        scePrintf("from sample rate not supported\n");
        return -1;
    }
    found = 0;
    for (i = 0; i < 4; i++) {
        if (sample_a_riff_key_lookup[i].sample_rate == sample_rate_to) {
            found = 1;
        }
    }
    if (found == 0) {
        scePrintf("TO sample rate not supported\n");
        return -1;
    }

    resample(source_sample, dest_sample, nr_samples, sample_rate_from, sample_rate_to);

    return 0;
}

/*
================
sample_a_riff_process

Makes a sample, an instrument, a note and a riff out of bars start to end of a recording. Returns the riff's number, or
-1
================
*/
int sample_a_riff_process(char *name, short *pcm_data, int samplerate, int start, int end, int volume, int pitch,
        int loop, int effect_nr)
{
    NOTE note;
    int length;
    int note_nr;
    int offset;
    int sample_nr;
    int instrument_nr;
    int i;
    int riff_nr;
    INSTRUMENT instrument;
    float note_time;
    int dataSize;
    int size;
    short *sampledata;
    int calc_pitch;
    float beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
    int start_samp;
    int end_samp;

    for (i = 0; i < 4; i++) {
        if (sample_a_riff_key_lookup[i].sample_rate == samplerate) {
            int diff;

            diff = sample_a_riff_key_lookup[i].higher_key - sample_a_riff_key_lookup[i].lower_key;

            calc_pitch = diff * pitch / 100 + sample_a_riff_key_lookup[i].default_key;
            break;
        }
    }

    // BUG: calc_pitch has no value when the rate isn't in the table
    if (calc_pitch == -1) {
        return -1;
    }

    note_time = beats_per_bar / (current_bpm / 60.0f);
    note_time /= PS_get_notes_per_bar();
    dataSize = end - start;
    start_samp = (int) (start * note_time * samplerate);
    end_samp = (int) (end * note_time * samplerate);

    sample_nr = new_sample();
    if (sample_nr == -1) {
        return -1;
    }

    size = (int) (dataSize * note_time * samplerate);
    sample_ptr[sample_nr].alloc_location = NMF_alloc(size * 2, 1, &sample_ptr[sample_nr]);
    if (!sample_ptr[sample_nr].alloc_location) {
        return -1;
    }
    sampledata = sample_ptr[sample_nr].alloc_location;
    memcpy(sampledata, &pcm_data[start_samp], size * 2);

    sample_ptr[sample_nr].location = sampledata;
    sample_ptr[sample_nr].length = (unsigned int) (dataSize * note_time * samplerate);
    if (!loop) {
        sample_ptr[sample_nr].loop_start = (unsigned int) (dataSize * note_time * samplerate - 1.0f);
        sample_ptr[sample_nr].loop_end = (unsigned int) (dataSize * note_time * samplerate - 1.0f);
    } else {
        sample_ptr[sample_nr].loop_start = 0;
        sample_ptr[sample_nr].loop_end = (unsigned int) (dataSize * note_time * samplerate - 1.0f);
    }

    sample_ptr[sample_nr].recorded_rate = samplerate;
    sample_ptr[sample_nr].modified = 1;
    sample_ptr[sample_nr].instance = 0;
    sample_ptr[sample_nr].old_sample_nr = 0;

    sprintf(sample_ptr[sample_nr].filename, "/%s", name);
    add_item_to_palette(sample_palette, name, (void *) sample_nr);

    memset(&instrument, 0, sizeof(instrument));
    instrument.instance = 0;

    instrument.key_assign.sample_nr = sample_nr;
    instrument.key_assign.play_back_frequency = samplerate;

    instrument.volume_envelope = default_volume_envelope;
    instrument.pitch_envelope = default_pitch_envelope;
    instrument.pan_envelope = default_pan_envelope;
    instrument.sample_offset_envelope = 0;

    instrument.effect_chain_nr_1 = effect_nr;
    instrument.effect_chain_vol_1L = 0x3000;
    instrument.effect_chain_vol_1R = 0x3000;
    instrument.effect_chain_nr_2 = 4;
    instrument.effect_chain_vol_2L = 0x4FFF;
    instrument.effect_chain_vol_2R = 0x4FFF;

    strncpy(instrument.name, name, 32);

    instrument_nr = new_instrument(&instrument);
    add_item_to_palette(instrument_palette, name, (void *) instrument_nr);

    riff_to_work_buffer(0);

    length = dataSize * 32;

    memset(&note, 0, sizeof(note));
    note.instrument = instrument_nr;
    note.key_nr = (calc_pitch >> 7) & 0x7F;
    note.length = length;
    note.pitch_bend = 255;
    note.volume = volume * 32767 / 100;

    note_nr = NewNote(&note);

    offset = 0;
    if (add_note_to_riff(offset, note_nr) != -1) {
        UseNote(note_nr);
    }

    riff_nr = work_buffer_to_riff(0, 1);

    if (riff_nr != -1) {
        if (strcmp("User", hummed_riff[current_hummed_riff].riff.riff_name)) {
            sprintf(riff_ptr[riff_nr]->riff_name, "%s", hummed_riff[current_hummed_riff].riff.riff_name);
        } else {
            sprintf(riff_ptr[riff_nr]->riff_name, "Samp %03d", sample_a_riff_count);
        }
        add_item_to_palette(riff_palette, name, (void *) riff_nr);
        pasting_riff_nr = riff_nr;
    }

    return riff_nr;
}

/*
================
undo_sample_a_riff_process

Deletes all of that again
================
*/
int undo_sample_a_riff_process(int riff_nr)
{
    int note_nr;
    int instrument_nr;
    int sample_nr;
    int palette_item;

    note_nr = riff_ptr[riff_nr]->notes[0].note_nr;
    instrument_nr = note_ptr[note_nr]->instrument;
    sample_nr = instrument_ptr[instrument_nr]->key_assign.sample_nr;

    palette_item = find_palette_item(sample_palette, (void *) sample_nr);
    remove_item_from_palette(sample_palette, palette_item);
    free_sample(sample_nr);

    palette_item = find_palette_item(instrument_palette, (void *) instrument_nr);
    remove_item_from_palette(instrument_palette, palette_item);
    free_instrument(instrument_nr);

    DeleteNote(note_nr);

    palette_item = find_palette_item(riff_palette, (void *) riff_nr);
    remove_item_from_palette(riff_palette, palette_item);
    delete_riff(riff_nr, 1);

    return riff_nr;
}

/*
================
play_sample_data

Plays bars start to end of a recording. Returns the channel, or -1
================
*/
int play_sample_data(short *sample_address, int start, int end, int sample_rate, int volume, int pitch, int effect_nr)
{
    float beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
    int size;
    int ch;
    int calc_pitch;
    int i;
    float note_time;
    int dataSize;
    int start_samp;
    int end_samp;

    calc_pitch = -1;
    for (i = 0; i < 4; i++) {
        if (sample_a_riff_key_lookup[i].sample_rate == sample_rate) {
            int diff;

            diff = sample_a_riff_key_lookup[i].higher_key - sample_a_riff_key_lookup[i].lower_key;

            calc_pitch = diff * pitch / 100 + sample_a_riff_key_lookup[i].default_key;
            break;
        }
    }

    if (calc_pitch == -1) {
        return -1;
    }

    note_time = beats_per_bar / (current_bpm / 60.0f);
    note_time /= PS_get_notes_per_bar();
    dataSize = end - start;
    start_samp = (int) (start * note_time * sample_rate);
    end_samp = (int) (end * note_time * sample_rate);

    size = (int) (dataSize * note_time * sample_rate);

    ch = get_free_channel();

    if (ch == -1) {
        scePrintf("channel over-run!!!\n");
        return -1;
    }

    memset(&channels[ch], 0, sizeof(channels[ch]));

    channels[ch].location = &sample_address[start_samp];
    channels[ch].length = (int) (dataSize * note_time * sample_rate);
    channels[ch].loop_start = (int) (dataSize * note_time * sample_rate - 1.0f);
    channels[ch].loop_end = (int) (dataSize * note_time * sample_rate - 1.0f);

    channels[ch].pitch = calc_pitch;
    channels[ch].volumeL = volume * 327;
    channels[ch].volumeR = volume * 327;

    channels[ch].mix_output[0] = effect_nr;
    channels[ch].mix_output[1] = 4;
    channels[ch].mix_output[2] = 0;
    channels[ch].mix_output[3] = 0;

    channels[ch].output_levelL[0] = 0x3000;
    channels[ch].output_levelL[1] = 0x4FFF;
    channels[ch].output_levelL[2] = 0;
    channels[ch].output_levelL[3] = 0;

    channels[ch].output_levelR[0] = 0x3000;
    channels[ch].output_levelR[1] = 0x4FFF;
    channels[ch].output_levelR[2] = 0;
    channels[ch].output_levelR[3] = 0;

    channels[ch].flags = 4;

    initialise_sound_channel(ch);

    channel_play_flags[(ch & 0x20) >> 5] |= 1 << (ch & 0x1F);

    return ch;
}

/*
================
init_c_tone
================
*/
void init_c_tone(void)
{
}

/*
================
start_c_tone

Plays the tone C as a guide for singing
================
*/
void start_c_tone(int usb_or_cd)
{
    comms_play_vag_loop(10);
}

/*
================
stop_c_tone
================
*/
void stop_c_tone(int usb_or_cd)
{
    comms_stop_vag_loop();
}

/*
================
destroy_c_tone
================
*/
void destroy_c_tone(int usb_or_cd)
{
}
