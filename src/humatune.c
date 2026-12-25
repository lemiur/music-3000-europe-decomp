// humatune.c -- "voice to music" (mode 5): records a voice with the microphone on the USB port and makes a riff of it.
// The screen has seven slots for recordings; hummed_riff[7] keeps the one that was deleted last, for undo. "Sample a
// riff" (mode 6, samplerifffunc.c) uses the same slots, buttons and recorder, but keeps the sound itself; it can also
// record from an audio CD.
//
// hum_phase: 1 start, 2 counting in, 3 recording, 4 finished. usb_or_cd: 0 (HUMA_USB_MODE) the microphone, 1 the CD.

#include "common.h"

float noteFreq[128] = {
    8.176f, 8.662f, 9.177f, 9.723f, 10.301f, 10.913f, 11.562f, 12.25f, 12.978f, 13.75f, 14.568f, 15.434f,
    16.352f, 17.324f, 18.354f, 19.445f, 20.601f, 21.826f, 23.124f, 24.499f, 25.956f, 27.5f, 29.135f, 30.867f,
    32.703f, 34.648f, 36.708f, 38.89f, 41.203f, 43.653f, 46.249f, 48.999f, 51.913f, 55.0f, 58.27f, 61.735f,
    65.406f, 69.295f, 73.416f, 77.781f, 82.406f, 87.307f, 92.499f, 97.998f, 103.82f, 110.0f, 116.54f, 123.47f,
    130.81f, 138.59f, 146.83f, 155.56f, 164.81f, 174.61f, 184.99f, 195.99f, 207.65f, 220.0f, 233.08f, 246.94f,
    261.63f, 277.18f, 293.66f, 311.13f, 329.63f, 349.23f, 369.99f, 391.99f, 415.31f, 440.0f, 466.16f, 493.88f,
    523.25f, 554.37f, 587.33f, 622.25f, 659.26f, 698.46f, 739.99f, 783.99f, 830.61f, 880.0f, 932.32f, 987.77f,
    1046.5f, 1108.7f, 1174.7f, 1244.5f, 1318.5f, 1396.9f, 1480.0f, 1568.0f, 1661.2f, 1760.0f, 1864.7f,
    1975.5f, 2093.0f, 2217.5f, 2349.3f, 2489.0f, 2637.0f, 2793.8f, 2960.0f, 3136.0f, 3322.4f, 3520.0f,
    3729.3f, 3951.1f, 4186.0f, 4434.9f, 4698.6f, 4978.0f, 5274.0f, 5587.7f, 5919.9f, 6271.9f, 6644.9f, 7040.0f,
    7458.6f, 7902.1f, 8372.0f, 8869.8f, 9397.3f, 9956.1f, 10548.1f, 11175.3f, 11839.8f, 12543.9f
};
char *noteKey[12] = { "C ", "C#", "D ", "D#", "E ", "F ", "F#", "G ", "G#", "A ", "A# ", "B " };
const RGBAQ huma_textbar_on_rgb = { 40, 223, 255, 0, 0 };
const RGBAQ huma_textbar_off_rgb = { 24, 135, 147, 0, 0 };
const RGBAQ segment_rgb[2] = { { 40, 223, 255, 0, 0 }, { 24, 135, 147, 0, 0 } };
int huma_samplea_playing = 0;
int usb_or_cd = 0;
int hum_type = 1;
int huma_feedback = 0;
volatile int hum_phase = 1;    // volatile: its store stays out of the delay slot of the jump behind it (huma_stop_recording)
int hum_flash_count = 0;
int hum_beat_count = 0;
int hum_bar_count = 0;
float hum_metro = 0.0f;
HUM_A_TUNE_RULES hum_a_tune_rules[4] = { { 0, 0, 127, 0, 24000 }, { 1, 71, 102, 523, 3000 }, { 1, 39, 67, 80, 400 }, { 1, 39, 77, 80, 700 } };
int current_hum_rule = 0;
int rules_fix_to_c = 0;
int palette_button_pressed_timer = 0;
int huma_vol_slider = -1;
int huma_play_channel = -1;
int sampler_init = 0;
int last_usb_plugged_in = 0;
int usb_message_active = -1;
int sample_a_riff_count = 0;
int v2m_riff_count = 0;
int huma_alpha;
int input_volume;
int huma_mode;
int current_hummed_riff;
HUMMED_RIFF hummed_riff[8];
int huma_button_repeat_counter;
int huma_button_repeat_speed;
int huma_button_repeat_acceleration;
int huma_button_repeat_max_speed;
short *hum_sample_data;
int hum_sample_size;
float realIn[8192];
float realOut[8192];
float imageIn[8192];
float imageOut[8192];
int *noteData;
NOTE_CONSTRUCT *noteConstruct;
NOTE_CONSTRUCT *refinedConstruct;
int nrDataNotes;
int nrNoteConstructs;
int nrRefinedConstructs;
HUMATUNEPARAM HumATuneParameters;
int hum_prev_beat_count;
volatile int current_hum_address;    // volatile: sample_callback reads it twice from memory, with no store in between
short *spawn_pcm_data;
int spawn_dataSize;
int spawn_instrument_nr;
char huma_undo_name[16];
int undo_redo_palette_index;
static int huma_icon_id[87];
static BUTTON *huma_buttons[15];
static int huma_buttons_cursor_over[15];
static int huma_specific_icon_id[38];
static BUTTON *huma_specific_buttons[4];
static int huma_specific_buttons_cursor_over[4];
static int input_vol_vu_id;
static int huma_sliding;
static int huma_x_offset;
static int huma_y_offset;
static int huma_z_offset;

/*
================
get_record_mode_button

The functions down to get_fx_button are for the tutorial, which points at the buttons
================
*/
BUTTON *get_record_mode_button(void)
{
    return NULL;
}

/*
================
get_mode_button
================
*/
BUTTON *get_mode_button(void)
{
    return huma_specific_buttons[HUMA_TYPE];
}

/*
================
get_c_pitch_button
================
*/
BUTTON *get_c_pitch_button(void)
{
    return huma_specific_buttons[HUMA_C_PITCH];
}

/*
================
get_record_button
================
*/
BUTTON *get_record_button(void)
{
    return huma_buttons[HUMA_RECORD];
}

/*
================
get_item_button
================
*/
BUTTON *get_item_button(void)
{
    return huma_buttons[HUMA_TEXT_BAR_1_MAIN];
}

/*
================
get_add2palette_button
================
*/
BUTTON *get_add2palette_button(void)
{
    return huma_buttons[HUMA_SEND_TO_LIB];
}

/*
================
get_play_button
================
*/
BUTTON *get_play_button(void)
{
    return NULL;
}

/*
================
get_fx_button
================
*/
BUTTON *get_fx_button(int whichone)
{
    return huma_buttons[whichone + HUMA_FX_1_ON];
}

/*
================
FindNearestPowerOf2

The first power of two above x
================
*/
int FindNearestPowerOf2(int x)
{
    int i;
    int p = 1;

    for (i = 0; i < 31; i++) {
        if (p > x) {
            return p;
        }
        p <<= 1;
    }
    return -1;
}

/*
================
findNote

The note whose frequency is nearest to freq. Not used: see findNoteFast
================
*/
int findNote(float freq)
{
    int i;
    int index = 0;
    float distl;
    float disth;    // our name

    for (i = 0; i < 128; i++) {
        // BUG: the last pass reads noteFreq[128], one behind the table
        if (noteFreq[i] < freq && noteFreq[i + 1] > freq) {
            disth = noteFreq[i + 1] - freq;
            distl = noteFreq[i] - freq;
            if ((disth < 0.0f ? -disth : disth) < (distl < 0.0f ? -distl : distl)) {
                index = i + 1;
            } else {
                index = i;
            }
            break;
        }
    }
    return index;
}

/*
================
check_index_fix_to_c

Moves a black key to the nearer of the two white keys beside it
================
*/
int check_index_fix_to_c(int index, float freq)
{
    int key = index % 12;    // our name

    if (key == 1 || key == 3 || key == 6 || key == 8 || key == 10) {
        int l = index - 1;
        int h = index + 1;
        float distl = noteFreq[l] - freq < 0.0f ? -(noteFreq[l] - freq) : noteFreq[l] - freq;
        float disth = noteFreq[h] - freq < 0.0f ? -(noteFreq[h] - freq) : noteFreq[h] - freq;

        if (!(distl < disth)) {
            return h;
        }
        return l;
    }
    return index;
}

/*
================
findNoteFast

Like findNote, with a binary search. rules_fix_to_c allows only the notes of C major
================
*/
int findNoteFast(float freq)
{
    int index = 0;
    float distl;
    float disth;    // our name
    int found = 0;
    int i = 64;
    int c = 64;

    while (!found) {
        if (noteFreq[i] < freq && noteFreq[i + 1] > freq) {
            disth = noteFreq[i + 1] - freq;
            distl = noteFreq[i] - freq;
            if ((disth < 0.0f ? -disth : disth) < (distl < 0.0f ? -distl : distl)) {
                index = i + 1;
                if (rules_fix_to_c) {
                    index = check_index_fix_to_c(index, freq);
                }
            } else {
                index = i;
                if (rules_fix_to_c) {
                    index = check_index_fix_to_c(index, freq);
                }
            }
            found = 1;
        } else if (noteFreq[i] > freq) {
            i -= c / 2;
            c = c / 2;
            if (c != 0) {
                continue;
            }
            break;
        } else if (noteFreq[i] < freq) {
            i += c / 2;
            c = c / 2;
            if (c != 0) {
                continue;
            }
            break;
        } else {
            // BUG: a frequency that is exactly the one of noteFreq[i] gets here, and nothing changes i: the loop never
            // ends
            scePrintf("WTF : in %s line %d\n", "humatune.c", 456);
        }
    }
    return index;
}

/*
================
GetFrequency

Adds the note of the loudest frequency of a spectrum to noteData
================
*/
void GetFrequency(int numSamples, float *realD, float *imagD, int samplingRate)
{
    int i;
    int indexr;
    float maxr;
    int indexi;
    float maxi;
    float freqr;
    float freqi;
    float avs;
    int note;    // our name

    maxr = maxi = 0.0f;
    indexr = indexi = 0;
    for (i = 0; i < numSamples; i++) {
        if ((realD[i] < 0.0f ? -realD[i] : realD[i]) > (maxr < 0.0f ? -maxr : maxr)) {
            maxr = realD[i];
            indexr = i;
        }
        if ((imagD[i] < 0.0f ? -imagD[i] : imagD[i]) > (maxi < 0.0f ? -maxi : maxi)) {
            maxi = imagD[i];
            indexi = i;
        }
    }
    freqr = Index_to_frequency(numSamples, indexr) * samplingRate;
    freqi = Index_to_frequency(numSamples, indexi) * samplingRate;
    avs = ((freqr < 0.0f ? -freqr : freqr) + (freqi < 0.0f ? -freqi : freqi)) / 2.0f;
    note = findNoteFast(avs);
    nrDataNotes++;
    noteData[nrDataNotes] = note;
}

/*
================
hum_a_tune_release_buffers
================
*/
void hum_a_tune_release_buffers(void)
{
    if (refinedConstruct) {
        NMF_free(refinedConstruct);
    }
    if (noteConstruct) {
        NMF_free(noteConstruct);
    }
    if (noteData) {
        NMF_free(noteData);
    }
}

/*
================
hum_get_valid_note
================
*/
int hum_get_valid_note(int key_nr)
{
    if (key_nr >= hum_a_tune_rules[current_hum_rule].start_range
            && key_nr <= hum_a_tune_rules[current_hum_rule].end_range) {
        return 1;
    }
    return 0;
}

float hum_percent_complete = 0.0f;

/*
================
_hum_a_tune_process

Makes a riff of a recording and returns its number, 0 if there are no notes in it. Phase 1 finds the note of each slice
of 1/8 of a step, phase 2 joins equal ones and drops those that are too short, phase 3 joins what is equal now, phase 4
writes the riff
================
*/
int _hum_a_tune_process(short *pcm_data, int dataSize, int instrument_nr)
{
    int i;
    int start_buf;
    int end_buf;
    int noteIndex;
    int prevNote;
    int length;
    int first;
    int lastNote;
    int riff_nr = 0;

    hum_percent_complete = 0.0f;
    update_progress_bar_value(hum_percent_complete);

    refinedConstruct = NULL;
    noteConstruct = NULL;
    noteData = NULL;

    noteData = NMF_alloc(0x8000, 1, &noteData);
    if (!noteData) {
        hum_a_tune_release_buffers();
        return 0;
    }
    noteConstruct = NMF_alloc(0x10000, 1, &noteConstruct);
    if (!noteConstruct) {
        hum_a_tune_release_buffers();
        return 0;
    }
    refinedConstruct = NMF_alloc(0x10000, 1, &refinedConstruct);
    if (!refinedConstruct) {
        hum_a_tune_release_buffers();
        return 0;
    }
    rules_fix_to_c = hum_a_tune_rules[current_hum_rule].fix_to_c;

    nrDataNotes = 0;
    nrNoteConstructs = 0;
    nrRefinedConstructs = 0;

    if (!pcm_data || !instrument_ptr[instrument_nr]) {
        hum_a_tune_release_buffers();
        return 0;
    }
    {
        int file;

        // for debugging: the recording goes to a file of the development machine
        file = FileOpenWrite("savesamp.pcm");
        FileWrite(file, (char *) pcm_data, dataSize * 2);
        FileClose(file);
    }

    HumATuneParameters.samplingRate = 48000;
    HumATuneParameters.bpm = 130;
    HumATuneParameters.barTime = 4.0f / (130.0f / 60.0f);
    HumATuneParameters.volumeCutOff = 256;

    HumATuneParameters.res = HumATuneParameters.barTime / (PS_notes_per_bar * 8);
    HumATuneParameters.samp = HumATuneParameters.res * HumATuneParameters.samplingRate;

    HumATuneParameters.bufSize = FindNearestPowerOf2(HumATuneParameters.samp * 8.0f);
    HumATuneParameters.headSize = HumATuneParameters.bufSize - HumATuneParameters.samp;

    if (HumATuneParameters.bufSize > 8192) {
        scePrintf("Buffer Size too big!\n");
        BREAK();
    }

    end_buf = HumATuneParameters.bufSize;
    start_buf = 0;
    scePrintf("---------------PHASE 1 -----------------------\n");
    while (end_buf < dataSize) {
        int range;
        int b;

        if (dataSize > 0) {
            hum_percent_complete = end_buf * 70 / dataSize;
            update_progress_bar_value(hum_percent_complete);
        }
        for (i = start_buf; i < end_buf; i++) {
            realIn[i - start_buf] = pcm_data[i];
        }

        // BUG: this is meant to keep the frequencies between start_freq and end_freq, but it clears samples at both
        // ends and in the middle of the buffer, before the transform
        range = hum_a_tune_rules[current_hum_rule].start_freq * (HumATuneParameters.bufSize / 2) / 48000;
        for (b = 0; b < range; b++) {
            realIn[b] = 0.0f;
            realIn[HumATuneParameters.bufSize - b - 1] = 0.0f;
            imageIn[b] = 0.0f;
            imageIn[HumATuneParameters.bufSize - b - 1] = 0.0f;
        }
        range = hum_a_tune_rules[current_hum_rule].end_freq * (HumATuneParameters.bufSize / 2) / 48000;
        for (b = range; b < HumATuneParameters.bufSize / 2; b++) {
            realIn[b] = 0.0f;
            realIn[HumATuneParameters.bufSize - b - 1] = 0.0f;
            imageIn[b] = 0.0f;
            imageIn[HumATuneParameters.bufSize - b - 1] = 0.0f;
        }

        fft_float(HumATuneParameters.bufSize, 0, realIn, imageIn, realOut, imageOut);

        GetFrequency(HumATuneParameters.bufSize, realOut, imageOut, HumATuneParameters.samplingRate);

        start_buf += HumATuneParameters.bufSize - HumATuneParameters.headSize;
        end_buf += HumATuneParameters.bufSize - HumATuneParameters.headSize;

        if (start_buf > dataSize) {
            break;
        }
        if (end_buf > dataSize) {
            memset(realIn, 0, sizeof(realIn));
            end_buf = dataSize;
        }
    }

    scePrintf("---------------PHASE 2 -----------------------\n");
    prevNote = 0;
    lastNote = 0;
    i = 1;
    length = 1;
    first = 1;
    nrNoteConstructs = -1;
    nrRefinedConstructs = -1;

    while (i <= nrDataNotes) {
        if (nrDataNotes > 0) {
            hum_percent_complete = i * 10 / nrDataNotes + 70;
            update_progress_bar_value(hum_percent_complete);
        }
        noteIndex = noteData[i];
        if (first == 1) {
            lastNote = noteIndex;
            prevNote = noteIndex;
            first = 0;
        }
        if (prevNote == noteIndex) {
            length++;
        } else {
            prevNote = length > 3 ? prevNote : lastNote;
            nrNoteConstructs++;
            noteConstruct[nrNoteConstructs].noteIndex = prevNote;
            noteConstruct[nrNoteConstructs].length = length * 4;

            length = 1;
            lastNote = prevNote;
        }
        prevNote = noteIndex;
        i++;
    }
    if (length > 0) {
        nrNoteConstructs++;
        noteConstruct[nrNoteConstructs].noteIndex = prevNote;
        noteConstruct[nrNoteConstructs].length = length * 4;
    }

    scePrintf("---------------PHASE 3 -----------------------\n");
    i = 0;
    first = 1;
    length = 0;
    while (i <= nrNoteConstructs) {
        if (nrNoteConstructs > 0) {
            hum_percent_complete = i * 10 / nrNoteConstructs + 80;
            update_progress_bar_value(hum_percent_complete);
        }
        if (first == 1) {
            prevNote = noteConstruct[i].noteIndex;
            first = 0;
        }
        noteIndex = noteConstruct[i].noteIndex;
        if (noteIndex == prevNote) {
            length += noteConstruct[i].length;
        } else {
            nrRefinedConstructs++;
            refinedConstruct[nrRefinedConstructs].noteIndex = prevNote;
            refinedConstruct[nrRefinedConstructs].length = length;

            scePrintf("note index %d note [%s-%d] length %d (%d)\n", prevNote, noteKey[prevNote % 12], prevNote / 21,
                    length, (length + 16) / 32);
            length = noteConstruct[i].length;
        }
        prevNote = noteIndex;
        i++;
    }
    if (length > 0) {
        nrRefinedConstructs++;
        refinedConstruct[nrRefinedConstructs].noteIndex = prevNote;
        refinedConstruct[nrRefinedConstructs].length = length;
        scePrintf("note index %d note [%s-%d] length %d (%d)\n", prevNote, noteKey[prevNote % 12], prevNote / 21,
                length, (length + 16) / 32);
    }

    scePrintf("---------------PHASE 4 -----------------------\n");
    if (nrRefinedConstructs) {
        int nr_notes = 0;
        int offset = 0;

        riff_to_work_buffer(0);
        user_riff_count--;

        for (i = 0; i <= nrRefinedConstructs; i++) {
            NOTE note;
            int length = (refinedConstruct[i].length + 16) / 32 * 32;

            if (nrRefinedConstructs > 0) {
                hum_percent_complete = i * 10 / nrRefinedConstructs + 90;
                update_progress_bar_value(hum_percent_complete);
            }
            if (refinedConstruct[i].noteIndex && hum_get_valid_note(refinedConstruct[i].noteIndex) == 1) {
                int note_nr;

                memset(&note, 0, sizeof(note));

                note.instrument = instrument_nr;
                note.key_nr = refinedConstruct[i].noteIndex < 96 ? refinedConstruct[i].noteIndex : 95;
                note.length = length;
                note.pitch_bend = 255;
                note.volume = 32767;

                note_nr = NewNote(&note);

                if (add_note_to_riff(offset, note_nr) != -1) {
                    UseNote(note_nr);
                }
                nr_notes++;
            }
            offset += length;
        }

        if (nr_notes) {
            riff_nr = work_buffer_to_riff(0, 1);
        }
    }

    hum_a_tune_release_buffers();
    return riff_nr;
}

/*
================
hum_spawn_process

Not used: the work was meant to run in a thread of its own
================
*/
int hum_spawn_process(int user_data)
{
    int result;    // our name

    scePrintf("hum a tune process started\n");
    result = _hum_a_tune_process(spawn_pcm_data, spawn_dataSize, spawn_instrument_nr);
    return result;
}

/*
================
hum_spawn_finished

Notes the new riff in its slot, with the octaves it can be moved to, or says that there is none
================
*/
int hum_spawn_finished(int result)
{
    hummed_riff[current_hummed_riff].riff.old_riff_nr = result;
    if (hummed_riff[current_hummed_riff].riff.old_riff_nr) {
        if (riff_ptr[hummed_riff[current_hummed_riff].riff.old_riff_nr]->nr_notes > 0) {
            int riff_nr = hummed_riff[current_hummed_riff].riff.old_riff_nr;    // our name
            int i;
            int low;
            int high;

            // BUG: update_octave counts from 1, this from 0: the first step up changes only the number on the screen
            hummed_riff[current_hummed_riff].octave_pitch = note_ptr[riff_ptr[riff_nr]->notes[0].note_nr]->key_nr / 12;

            // the octaves that the riff uses
            low = 8;
            high = 0;
            for (i = 0; i < riff_ptr[riff_nr]->nr_notes; i++) {
                int o = note_ptr[riff_ptr[riff_nr]->notes[i].note_nr]->key_nr / 12;

                if (o < low) {
                    low = o;
                }
                if (o > high) {
                    high = o;
                }
            }
            hummed_riff[current_hummed_riff].highest_octave = 7 - high + hummed_riff[current_hummed_riff].octave_pitch;
            hummed_riff[current_hummed_riff].lowest_octave = hummed_riff[current_hummed_riff].octave_pitch - low;
            hummed_riff[current_hummed_riff].highest_octave++;
            hummed_riff[current_hummed_riff].lowest_octave++;
        }
        callback_goodhumariff();
    } else {
        hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
        hummed_riff[current_hummed_riff].riff.nr_bars = 0;
        hummed_riff[current_hummed_riff].riff.old_riff_nr = 0;

        Create_Message2(0, LANG_HUMA_NO_RIFF_CREATED, 1, 1, 0, NULL, NULL);
        callback_badhumariff();
    }
    huma_mode = HUMA_MODE_MAIN;
    scePrintf("hum a tune process finished result %d\n", result);
    comms_usbsampler_setvolume(huma_feedback);
    return 0;
}

/*
================
hum_a_tune_process
================
*/
int hum_a_tune_process(short *pcm_data, int dataSize, int instrument_nr)
{
    int result;    // our name

    spawn_pcm_data = pcm_data;
    spawn_dataSize = dataSize;
    spawn_instrument_nr = instrument_nr;

    create_progress_bar(language[LANG_HUMA_V2M_PROCESSING].string);
    update_progress_bar_value(0.0f);
    result = _hum_a_tune_process(spawn_pcm_data, spawn_dataSize, spawn_instrument_nr);
    hum_spawn_finished(result);
    destroy_progress_bar();

    return 0;
}

/*
================
update_instrument

Gives all notes of a riff the current instrument
================
*/
void update_instrument(int riff)
{
    int i;

    if (riff_ptr[riff]) {
        for (i = 0; i < riff_ptr[riff]->nr_notes; i++) {
            NOTE note;
            int note_nr;

            note_nr = riff_ptr[riff]->notes[i].note_nr;

            note = *note_ptr[note_nr];

            note.instrument = current_instrument_nr;

            riff_ptr[riff]->notes[i].note_nr = ChangeNoteProperties(&note, note_nr);
        }
    }
}

/*
================
update_octave

Moves a riff so that its first note is in the given octave, which counts from 1
================
*/
void update_octave(int octave, int riff)
{
    int i;
    int shift;

    if (riff_ptr[riff]) {
        int current = note_ptr[riff_ptr[riff]->notes[0].note_nr]->key_nr / 12;    // our name

        current++;
        shift = octave - current;

        for (i = 0; i < riff_ptr[riff]->nr_notes; i++) {
            NOTE note;
            int note_nr;

            note_nr = riff_ptr[riff]->notes[i].note_nr;

            note = *note_ptr[note_nr];

            note.key_nr += shift * 12;

            riff_ptr[riff]->notes[i].note_nr = ChangeNoteProperties(&note, note_nr);
        }
    }
}

/*
================
huma_add_to_palette
================
*/
int huma_add_to_palette(int riff)
{
    int index = -1;

    if (!riff_ptr[riff]) {
        return -1;
    }
    if (riff > 0) {
        if (strcmp("User", hummed_riff[current_hummed_riff].riff.riff_name)) {
            sprintf(riff_ptr[riff]->riff_name, "%s", hummed_riff[current_hummed_riff].riff.riff_name);
        } else {
            sprintf(riff_ptr[riff]->riff_name, "V2M %03d", ++v2m_riff_count);
        }
        index = add_item_to_palette(riff_palette, " ", (void *) riff);
        pasting_riff_nr = riff;
    }
    return index;
}

/*
================
huma_apply_filters
================
*/
void huma_apply_filters(int filters, int riff)
{
    int instrument_nr;

    if (riff_ptr[riff]) {
        instrument_nr = note_ptr[riff_ptr[riff]->notes[0].note_nr]->instrument;

        instrument_ptr[instrument_nr]->effect_chain_nr_1 = filters;
    }
}

/*
================
sample_callback

Gets the data of the recorder: size is in bytes
================
*/
void sample_callback(short *data, int size)
{
    int i;

    if (hum_phase == 3) {
        if (current_hum_address + size < hum_sample_size * sizeof(short)) {
            memcpy((char *) hum_sample_data + current_hum_address, data, size);
            current_hum_address += size;
        } else {
            scePrintf("HUMA SAMPLE OVERFLOW!\n");
            hum_phase = 4;
        }
    }

    input_volume = 0;
    // BUG: size is the number of bytes, so this reads twice as far as the data goes
    for (i = 0; i < size; i++) {
        if (data[i] > input_volume) {
            input_volume = data[i];
        }
    }
}

/*
================
homo_sampler_control_loop

Watches the microphone's plug and leads the recording through its phases. The metronome's four lamps blink with the beat
================
*/
void homo_sampler_control_loop(void)
{
    if (usb_message_active != -1 && !messages[usb_message_active]) {
        usb_message_active = -1;
    }
    if (usb_plugged_in != last_usb_plugged_in) {
        if (usb_plugged_in) {
            comms_usbsampler_close();
            comms_usbsampler_open();
            if (huma_samplea_playing) {
                huma_sampler_stop_playback();
            } else {
                huma_sound_driver_disable();
            }
            comms_usbsampler_setvolume(huma_feedback);
            if (usb_message_active != -1) {
                Kill_Message(usb_message_active);
            }
        } else {
            comms_usbsampler_setvolume(0);
            clear_fx_buffers(0x2000);
            clear_audio_buffer();
            comms_clear_iop_buffers();
            clear_comb_filters();
            input_volume = 0;
            callback_nousb();
            usb_message_active = Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 2, 1, 0, NULL, NULL);
        }
        last_usb_plugged_in = usb_plugged_in;
    }

    if (huma_mode == HUMA_MODE_RECORDING) {
        switch (hum_phase) {
        case 1:
            hum_metro = 0.0f;
            hum_flash_count = 0;
            hum_beat_count = 0;
            hum_phase = 2;
            current_hum_address = 0;
            hum_bar_count = 0;
            PS_reset_timer_counters();
        case 2:
            if (usb_or_cd == HUMA_USB_MODE && options.metronome) {
                int metro_a;

                metro_a = sinf(hum_metro) * (huma_alpha * 0.5f) + huma_alpha * 0.5f;

                if (hum_flash_count == 0) {
                    if (hum_prev_beat_count != counters[7]) {
                        comms_play_vag(1);
                        hum_metro = 0.0f;
                        hum_flash_count = 5;
                        hum_beat_count++;
                        if (hum_beat_count == PS_notes_per_bar / PS_notes_per_beat * 2) {
                            hum_phase = 3;
                            hum_beat_count = 0;
                        }
                    }
                } else {
                    hum_flash_count--;
                    hum_metro += 0.6283185308;
                }
                hum_prev_beat_count = counters[7];

                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_1], 0xFFDF28 | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_2], 0xFFDF28 | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_3], 0xFFDF28 | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_4], 0xFFDF28 | (metro_a << 24));
            } else {
                hum_phase = 3;
                hum_beat_count = 0;
            }
            break;
        case 3: {
                int metro_r = 140;    // our name
                int metro_g = 50;
                int metro_b = 50;
                int metro_a;
                float beats_per_bar;
                float samples_per_bar;

                metro_a = sinf(hum_metro) * (huma_alpha * 0.5f) + huma_alpha * 0.5f;

                if (hum_flash_count == 0) {
                    if (hum_prev_beat_count != counters[7]) {
                        if (options.metronome == 1 && usb_or_cd == HUMA_USB_MODE) {
                            comms_play_vag(1);
                        }
                        hum_metro = 0.0f;
                        hum_flash_count = 5;
                    }
                } else {
                    hum_flash_count--;
                    hum_metro += 0.6283185308;
                }
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_1],
                        metro_r | (metro_g << 8) | (metro_b << 16) | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_2],
                        metro_r | (metro_g << 8) | (metro_b << 16) | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_3],
                        metro_r | (metro_g << 8) | (metro_b << 16) | (metro_a << 24));
                BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_4],
                        metro_r | (metro_g << 8) | (metro_b << 16) | (metro_a << 24));

                if (hum_prev_beat_count != counters[7]) {
                    hum_beat_count++;
                    if (hum_beat_count == PS_notes_per_beat) {
                        hum_bar_count++;
                        hum_beat_count = 0;
                    }
                }
                hum_prev_beat_count = counters[7];

                beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
                samples_per_bar = beats_per_bar / (current_bpm / 60.0f) * 48000.0f * 2.0f + 0.5f;
                hummed_riff[current_hummed_riff].riff.nr_bars = ceil(current_hum_address / samples_per_bar);

                if ((!usb_plugged_in && usb_or_cd == HUMA_USB_MODE) || (!cd_num_tracks && usb_or_cd)) {
                    hum_phase = 4;
                }
                break;
            }
        case 4:
            huma_stop_recording();
            break;
        }
    }
}

/*
================
undo_redo_huma_delete_riff

Exchanges slot a with the one kept for undo
================
*/
int undo_redo_huma_delete_riff(int a, int b, int c, int d, int e, int f)
{
    HUMMED_RIFF temp_hummed_riff;

    undoredo_add_item(2, a, 0, 0, 0, 0, 0, undo_redo_huma_delete_riff, NULL, NULL, NULL);

    memcpy(&temp_hummed_riff, &hummed_riff[7], sizeof(HUMMED_RIFF));
    if (hummed_riff[7].sample_data[0]) {
        NMF_update_ptr(hummed_riff[7].sample_data[0], &temp_hummed_riff.sample_data[0]);
    }
    if (hummed_riff[7].sample_data[1]) {
        NMF_update_ptr(hummed_riff[7].sample_data[1], &temp_hummed_riff.sample_data[1]);
    }

    hummed_riff[7] = hummed_riff[a];
    if (hummed_riff[a].sample_data[0]) {
        NMF_update_ptr(hummed_riff[a].sample_data[0], &hummed_riff[7].sample_data[0]);
    }
    if (hummed_riff[a].sample_data[1]) {
        NMF_update_ptr(hummed_riff[a].sample_data[1], &hummed_riff[7].sample_data[1]);
    }

    hummed_riff[a] = temp_hummed_riff;
    if (temp_hummed_riff.sample_data[0]) {
        NMF_update_ptr(temp_hummed_riff.sample_data[0], &hummed_riff[a].sample_data[0]);
    }
    if (temp_hummed_riff.sample_data[1]) {
        NMF_update_ptr(temp_hummed_riff.sample_data[1], &hummed_riff[a].sample_data[1]);
    }
    return 0;
}

/*
================
undo_redo_huma_effect_flags
================
*/
int undo_redo_huma_effect_flags(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, hummed_riff[b].effects_flags, b, 0, 0, 0, 0, undo_redo_huma_effect_flags, NULL, NULL, NULL);

    hummed_riff[b].effects_flags = a;
    if (current_mode == 5) {
        huma_apply_filters(a, hummed_riff[b].riff.old_riff_nr);
    }
    return 0;
}

/*
================
undo_redo_huma_volume
================
*/
int undo_redo_huma_volume(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, hummed_riff[b].volume, b, 0, 0, 0, 0, undo_redo_huma_volume, NULL, NULL, NULL);

    hummed_riff[b].volume = a;
    if (current_mode == 5) {
        set_slider_value(huma_vol_slider, a);
        if (huma_set_riff_volume(hummed_riff[current_hummed_riff].riff.old_riff_nr,
                hummed_riff[current_hummed_riff].volume) == -1) {
            library_load_out_of_mem();
            reset_undo_buffer();
        }
    } else {
        set_slider_value(sampler_vol_slider, a);
    }
    return 0;
}

/*
================
undo_redo_huma_octave

In mode 6 octave_pitch is the pitch in percent
================
*/
int undo_redo_huma_octave(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, hummed_riff[b].octave_pitch, b, 0, 0, 0, 0, undo_redo_huma_octave, NULL, NULL, NULL);

    hummed_riff[b].octave_pitch = a;
    if (current_mode == 5) {
        update_octave(a, hummed_riff[b].riff.old_riff_nr);
    } else {
        set_slider_value(sampler_pitch_slider, a - 100);
    }
    return 0;
}

/*
================
undo_redo_huma_add_to_palette

b: 1 takes the riff out of the palette, 0 puts it in
================
*/
int undo_redo_huma_add_to_palette(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b == 0, 0, 0, 0, 0, undo_redo_huma_add_to_palette, NULL, NULL, NULL);

    if (current_mode == 5) {
        if (b) {
            remove_item_from_palette(riff_palette, undo_redo_palette_index);
            if (!strcmp("User", hummed_riff[a].riff.riff_name)) {
                v2m_riff_count--;
            }
        } else {
            undo_redo_palette_index = huma_add_to_palette(hummed_riff[a].riff.old_riff_nr);
        }
    } else {
        if (b) {
            riff_palette_delete_ok();
            remove_item_from_palette(riff_palette, undo_redo_palette_index);
            instrument_palette_delete_ok();
            sample_a_riff_count--;
        } else {
            if (hummed_riff[a].sample_data[0]) {
                int data = hummed_riff[a].sample_data[1] != NULL;
                char temp_string[128];

                if (strcmp("User", hummed_riff[a].riff.riff_name)) {
                    sprintf(temp_string, "%s", hummed_riff[a].riff.riff_name);
                } else {
                    sprintf(temp_string, "Samp %03d", ++sample_a_riff_count);
                }
                undo_redo_palette_index = sample_a_riff_process(temp_string, hummed_riff[a].sample_data[data],
                        hummed_riff[a].sample_rate, hummed_riff[a].start_end[0] * options.time_sig / 4,
                        hummed_riff[a].start_end[1] * options.time_sig / 4, hummed_riff[a].volume,
                        hummed_riff[a].octave_pitch - 100, hummed_riff[a].loop, hummed_riff[a].effects_flags);

                LIB_VARS[0].library_mode = 1;
                refresh_palette_list();
                if (undo_redo_palette_index == -1) {
                    library_load_out_of_mem();
                    reset_undo_buffer();
                }
            }
        }
    }
    return 0;
}

/*
================
undo_redo_huma_rename
================
*/
int undo_redo_huma_rename(int a, int b, int c, int d, int e, int f)
{
    char temp_string[16];

    undoredo_add_item(2, a, 0, 0, 0, 0, 0, undo_redo_huma_rename, NULL, NULL, NULL);

    strcpy(temp_string, hummed_riff[a].riff.riff_name);
    strcpy(hummed_riff[a].riff.riff_name, huma_undo_name);
    strcpy(huma_undo_name, temp_string);
    return 0;
}

/*
================
huma_rename_riff_confirmed
================
*/
void huma_rename_riff_confirmed(char *the_text)
{
    strcpy(huma_undo_name, hummed_riff[current_hummed_riff].riff.riff_name);
    reset_undo_buffer();
    undoredo_add_item(2, current_hummed_riff, 0, 0, 0, 0, 0, undo_redo_huma_rename, NULL, NULL, NULL);

    strcpy(hummed_riff[current_hummed_riff].riff.riff_name, the_text);
    set_scroll_name(hummed_riff[current_hummed_riff].riff.riff_name);
}

/*
================
huma_rename_riff
================
*/
void huma_rename_riff(BUTTON *btn)
{
    if (hummed_riff[current_hummed_riff].riff.nr_bars) {
        qwerty_slide_out();
        qwerty_set_text(hummed_riff[current_hummed_riff].riff.riff_name);
        qwerty_set_confirm_callback(huma_rename_riff_confirmed);
        qwerty_set_max_chars(16);
    }
}

/*
================
huma_samplea_insert_M3_disc_message
================
*/
void huma_samplea_insert_M3_disc_message(void)
{
    if (game_disc_in()) {
        modecontrol_change_mode(1);
    } else {
        allow_message_shutdown = 0;
    }
}

/*
================
huma_samplea_exit_message

Leaves the mode as soon as the game's disc is back in the drive
================
*/
void huma_samplea_exit_message(void)
{
    allow_message_cancel = 1;

    if (!game_disc_in()) {
        Create_Message2(0, LANG_INSERT_M3_DISC, 1, 1, 0, huma_samplea_insert_M3_disc_message, NULL);
    } else {
        modecontrol_change_mode(1);
    }
}

/*
================
huma_samplea_start_sampler

Makes room for 8 bars
================
*/
int huma_samplea_start_sampler(void)
{
    int alloc_size;
    float beats_per_bar;

    beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
    alloc_size = beats_per_bar / (current_bpm / 60.0f) * 48000.0f * 8.0f + 0.5f;
    hum_sample_data = NMF_alloc(alloc_size * 2, 1, &hum_sample_data);
    if (!hum_sample_data) {
        allow_message_cancel = 0;
        Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, huma_samplea_exit_message, NULL);
        return -1;
    }
    hum_sample_size = alloc_size;
    disable_sound_mixer();

    if (usb_or_cd) {
        comms_cdsampler_open();
    } else {
        comms_usbsampler_open();
    }
    return 1;
}

/*
================
Hum_a_riff_loop
================
*/
int Hum_a_riff_loop(void)
{
    static int instrument = 0;

    if (!huma_sliding) {
        huma_samplera_render(huma_x_offset, huma_y_offset, huma_z_offset);
        huma_render_specific(huma_x_offset, huma_y_offset, huma_z_offset);

        if (sampler_init == 0) {
            sampler_init = -1;
            if (huma_samplea_start_sampler() == -1) {
                return -1;
            }
            sampler_init = 1;
        } else if (sampler_init == 1) {
            if (!usb_plugged_in) {
                callback_nousb();
                usb_message_active = Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 2, 1, 0, NULL, NULL);
            }
            sampler_init = 2;
        }
    }
    homo_sampler_control_loop();

    if (!huma_sliding) {
        if (huma_mode == HUMA_MODE_MAIN) {
            if (!IsQwertyActive()) {
                huma_samplea_process_buttons();
                huma_process_specific_buttons();
            }
        } else if (huma_mode == HUMA_MODE_RECORDING) {
            if (*controller1.ONaction_btn) {
                huma_stop_recording();
            }
        }
    }

    if (huma_samplea_playing == 1 && PS_song_mode == 1) {
        huma_sampler_stop_playback();
    }
    if (instrument != current_instrument_nr) {
        update_instrument(hummed_riff[current_hummed_riff].riff.old_riff_nr);
    }
    instrument = current_instrument_nr;
    huma_sliding = 0;

    return 1;
}

/*
================
huma_set_riff_volume
================
*/
int huma_set_riff_volume(int riff_nr, int volume)
{
    int i;

    if (riff_ptr[riff_nr]) {
        for (i = 0; i < riff_ptr[riff_nr]->nr_notes; i++) {
            NOTE note;
            int note_nr;

            note_nr = riff_ptr[riff_nr]->notes[i].note_nr;
            note = *note_ptr[note_nr];
            note.volume = volume * 327;
            note_nr = NewNote(&note);
            if (note_nr == -1) {
                return -1;
            }
            riff_ptr[riff_nr]->notes[i].note_nr = note_nr;
        }
    }
    return 0;
}

/*
================
huma_vol_slider_callback
================
*/
void huma_vol_slider_callback(int value)
{
    if (*controller1.ONaction_btn) {
        reset_undo_buffer();
        undoredo_add_item(2, hummed_riff[current_hummed_riff].volume, current_hummed_riff, 0, 0, 0, 0,
                undo_redo_huma_volume, NULL, NULL, NULL);
    }
    hummed_riff[current_hummed_riff].volume = value;
    if (current_mode == 5) {
        if (huma_set_riff_volume(hummed_riff[current_hummed_riff].riff.old_riff_nr, value) == -1) {
            library_load_out_of_mem();
            reset_undo_buffer();
        }
    }
}

/*
================
Hum_a_riff_init
================
*/
void Hum_a_riff_init(struct _BUTTON_ *btn)
{
    int c1;
    int instrument_nr;

    if (modecontrol_change_mode(5)) {
        huma_samplea_init();

        rhythm_button_click(NULL);

        instrument_nr = find_palette_item_by_name(instrument_palette, "piano c3", 0);
        if (instrument_nr == -1) {
            instrument_library_click_action("ee/instruments/melody/keyboards/piano/piano c3", "piano c3", 0);
        } else {
            current_instrument_nr = (int) get_palette_item_data(instrument_palette, instrument_nr);
            default_note.instrument = current_instrument_nr;
            strncpy(current_instrument_name, "piano c3", sizeof(current_instrument_name));
        }

        for (c1 = 0; c1 < NUM_HUMA_SPECIFIC_ICONS; c1++) {
            huma_specific_icon_id[c1] = BF_IconPrint(huma_specific_icon_xyetc[c1].icon, 0, 0, 0,
                    huma_specific_icon_xyetc[c1].r | (huma_specific_icon_xyetc[c1].g << 8)
                    | (huma_specific_icon_xyetc[c1].b << 16) | (huma_alpha << 24), 0);
        }
        for (c1 = 0; c1 < 4; c1++) {
            int width;
            int height;

            BF_IconGetSize(huma_specific_icon_xyetc[c1].icon, &width, &height);
            huma_specific_buttons[c1] = Create_Button(huma_specific_icon_xyetc[c1].x, huma_specific_icon_xyetc[c1].y,
                    width, height, c1 == HUMA_C_PITCH ? NULL : click_fx_dummy, NULL, set_cursor_over, reset_cursor_over,
                    1, NULL, huma_specific_icon_xyetc[c1].tooltip);
            huma_specific_buttons[c1]->data_store = &huma_specific_buttons_cursor_over[c1];
            huma_specific_buttons_cursor_over[c1] = 0;
        }

        huma_vol_slider = create_slider(huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].x,
                huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].y, huma_vol_slider_xyetc[HUMA_VOL_ARROW_RIGHT].x,
                huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].y, 1700, 0, 0, 100, hummed_riff[current_hummed_riff].volume,
                huma_vol_slider_callback, huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].icon,
                huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].tooltip, huma_vol_slider_xyetc[HUMA_VOL_ARROW_RIGHT].icon,
                huma_vol_slider_xyetc[HUMA_VOL_ARROW_RIGHT].tooltip, huma_vol_slider_xyetc[HUMA_VOL_SCROLLBAR].icon,
                huma_vol_slider_xyetc[HUMA_VOL_SCROLLBAR].tooltip, 3);

        huma_mode = HUMA_MODE_MAIN;
        ToolTip_SetMode(2, 6);
        ToolTip_SetMode(0, 1);
        current_hum_rule = 1;
    }
}

/*
================
huma_samplea_init

The part of the start that both modes share
================
*/
void huma_samplea_init(void)
{
    int c1;

    usb_plugged_in = 0;
    last_usb_plugged_in = 0;
    usb_message_active = -1;

    memset(hummed_riff, 0, sizeof(hummed_riff));
    init_c_tone();

    current_hummed_riff = 0;

    for (c1 = 0; c1 < NUM_HUMA_ICONS; c1++) {
        huma_icon_id[c1] = BF_IconPrint(huma_icon_xyetc[c1].icon, 0, 0, 0,
                huma_icon_xyetc[c1].r | (huma_icon_xyetc[c1].g << 8) | (huma_icon_xyetc[c1].b << 16)
                | (huma_alpha << 24), 0);
    }

    for (c1 = 0; c1 < 15; c1++) {
        int width;
        int height;

        BF_IconGetSize(huma_icon_xyetc[c1].icon, &width, &height);
        huma_buttons[c1] = Create_Button(huma_icon_xyetc[c1].x, huma_icon_xyetc[c1].y, width, height, click_fx_dummy,
                NULL, set_cursor_over, reset_cursor_over, 1, NULL, huma_icon_xyetc[c1].tooltip);
        huma_buttons[c1]->data_store = &huma_buttons_cursor_over[c1];
        huma_buttons_cursor_over[c1] = 0;
    }

    for (c1 = 0; c1 < 8; c1++) {
        hummed_riff[c1].effects_flags = 4;
        hummed_riff[c1].volume = 70;
        hummed_riff[c1].octave_pitch = new_mode == 5 ? 3 : 100;
    }
    huma_update_effect_button(4);
    huma_update_text_bar_colour();
    set_title_click_action(huma_rename_riff);

    set_sampler_callback(sample_callback);

    input_vol_vu_init();

    sampler_init = 0;
}

/*
================
Hum_a_riff_can_close
================
*/
int Hum_a_riff_can_close(void)
{
    return huma_mode != HUMA_MODE_RECORDING;
}

/*
================
Hum_a_riff_close
================
*/
int Hum_a_riff_close(void)
{
    int c1;

    scePrintf("closing hum a riff\n");

    huma_samplea_destroy();
    for (c1 = 0; c1 < NUM_HUMA_SPECIFIC_ICONS; c1++) {
        BF_IconUnPrint(&huma_specific_icon_id[c1]);
    }
    for (c1 = 0; c1 < 4; c1++) {
        Destroy_Button(huma_specific_buttons[c1]);
        huma_specific_buttons[c1] = NULL;
    }

    NMF_free(hum_sample_data);
    hum_sample_data = NULL;

    trackedit_show_song_name();

    destroy_slider(&huma_vol_slider);
    return 1;
}

/*
================
huma_samplea_destroy
================
*/
void huma_samplea_destroy(void)
{
    int c1;

    comms_usbsampler_setvolume(0);
    clear_fx_buffers(0x2000);
    clear_audio_buffer();
    comms_clear_iop_buffers();
    clear_comb_filters();

    destroy_c_tone(usb_or_cd);

    for (c1 = 0; c1 < NUM_HUMA_ICONS; c1++) {
        BF_IconUnPrint(&huma_icon_id[c1]);
    }
    for (c1 = 0; c1 < 15; c1++) {
        Destroy_Button(huma_buttons[c1]);
        huma_buttons[c1] = NULL;
    }
    trackedit_show_song_name();

    input_vol_vu_destroy();

    huma_sampler_stop_playback();
    if (usb_or_cd) {
        comms_cdsampler_close();
    } else {
        comms_usbsampler_close();
    }
    enable_sound_mixer();
}

/*
================
huma_button_repeat

Tells whether a button that is held down counts again. The pause gets shorter each time
================
*/
int huma_button_repeat(int *repeat_counter, int *speed, int *acceleration, int *max_speed)
{
    int repeat = 0;

    if (*repeat_counter % *speed == 0) {
        *speed -= *acceleration;
        if (*speed < *max_speed) {
            *speed = *max_speed;
        }
        repeat = 1;
        *repeat_counter = 0;
    }
    (*repeat_counter)++;

    return repeat;
}

/*
================
clear_humma_kludge
================
*/
void clear_humma_kludge(void)
{
    memset(huma_specific_buttons_cursor_over, 0, sizeof(huma_specific_buttons_cursor_over));
    memset(huma_buttons_cursor_over, 0, sizeof(huma_buttons_cursor_over));
}

/*
================
huma_process_specific_buttons
================
*/
void huma_process_specific_buttons(void)
{
    int c1;
    int *octave;

    octave = &hummed_riff[current_hummed_riff].octave_pitch;

    if (!message_active) {
        for (c1 = 0; c1 < 4; c1++) {
            Process_Button(huma_specific_buttons[c1]);
        }
    }
    if (hummed_riff[current_hummed_riff].riff.nr_bars) {
        if (huma_specific_buttons_cursor_over[HUMA_OCT_ARROW_LEFT]) {
            if (*controller1.ONaction_btn) {
                reset_undo_buffer();
                undoredo_add_item(2, *octave, current_hummed_riff, 0, 0, 0, 0, undo_redo_huma_octave, NULL, NULL, NULL);
            }
            if (*controller1.action_btn) {
                if (huma_button_repeat(&huma_button_repeat_counter, &huma_button_repeat_speed,
                        &huma_button_repeat_acceleration, &huma_button_repeat_max_speed)) {
                    scePrintf("humatune.c line %d\n", 1924);
                    huma_sampler_stop_playback();

                    if (*octave > hummed_riff[current_hummed_riff].lowest_octave) {
                        (*octave)--;
                    }
                    update_octave(*octave, hummed_riff[current_hummed_riff].riff.old_riff_nr);
                }
            }
        }
        if (huma_specific_buttons_cursor_over[HUMA_OCT_ARROW_RIGHT]) {
            if (*controller1.ONaction_btn) {
                reset_undo_buffer();
                undoredo_add_item(2, *octave, current_hummed_riff, 0, 0, 0, 0, undo_redo_huma_octave, NULL, NULL, NULL);
            }
            if (*controller1.action_btn) {
                if (huma_button_repeat(&huma_button_repeat_counter, &huma_button_repeat_speed,
                        &huma_button_repeat_acceleration, &huma_button_repeat_max_speed)) {
                    scePrintf("humatune.c line %d\n", 1947);
                    huma_sampler_stop_playback();

                    if (*octave < hummed_riff[current_hummed_riff].highest_octave) {
                        (*octave)++;
                    }
                    update_octave(*octave, hummed_riff[current_hummed_riff].riff.old_riff_nr);
                }
            }
        }
    }
    if (huma_specific_buttons_cursor_over[HUMA_C_PITCH]) {
        if (*controller1.ONaction_btn) {
            scePrintf("Start c tone\n");
            start_c_tone(usb_or_cd);
            callback_start_c_tone();
            set_pointer_bounds(pointer.x, pointer.y, pointer.x, pointer.y);
        } else if (*controller1.OFFaction_btn) {
            scePrintf("End c tone\n");
            stop_c_tone(usb_or_cd);
            set_pointer_bounds_to_default();
        }
    }
    if (huma_specific_buttons_cursor_over[HUMA_TYPE]) {
        if (*controller1.ONaction_btn && !nomorev2mmode) {
            scePrintf("change type!!\n");
            hum_type++;
            // the types 2 and 3 can't be reached any more
            if (hum_type >= 2) {
                hum_type = 0;
            }
            switch (hum_type) {
            case 0:
                ToolTip_SetMode(0, 0);
                current_hum_rule = 0;
                break;
            case 1:
                ToolTip_SetMode(0, 1);
                current_hum_rule = 1;
                break;
            case 2:
                ToolTip_SetMode(0, 2);
                current_hum_rule = 2;
                break;
            case 3:
                ToolTip_SetMode(0, 3);
                current_hum_rule = 3;
                break;
            }
        }
    }
}

/*
================
huma_samplea_process_buttons
================
*/
void huma_samplea_process_buttons(void)
{
    int c1;
    int c2;
    u_int *pad_on;

    pad_on = &controller1.ONLeft;
    for (c1 = 0; &pad_on[c1] < &controller1.OFFLeft; c1++) {
        if (pad_on[c1]) {
            huma_button_repeat_counter = 0;
            huma_button_repeat_speed = 15;
            huma_button_repeat_acceleration = 2;
            huma_button_repeat_max_speed = 1;
        }
    }

    for (c1 = 0; c1 < 15; c1++) {
        int process = 1;

        if (c1 >= HUMA_SEND_TO_LIB && c1 <= HUMA_FX_SPEAKER && !hummed_riff[current_hummed_riff].riff.nr_bars) {
            process = 0;
        }
        if (c1 == HUMA_FEEDBACK && usb_or_cd) {
            process = 0;
        }
        if (process) {
            Process_Button(huma_buttons[c1]);
        }
    }
    if (!message_active) {
        for (c1 = 0; c1 < 7; c1++) {
            if (huma_buttons_cursor_over[c1 + HUMA_TEXT_BAR_1_MAIN]) {
                if (*controller1.ONaction_btn) {
                    scePrintf("humatune.c line %d\n", 2059);
                    huma_sampler_stop_playback();
                    current_hummed_riff = c1;
                    if (current_mode == 5) {
                        set_slider_value(huma_vol_slider, hummed_riff[c1].volume);
                    } else {
                        set_slider_value(sampler_vol_slider, hummed_riff[c1].volume);
                        set_slider_value(sampler_pitch_slider, hummed_riff[current_hummed_riff].octave_pitch - 100);
                    }
                }
                // BUG: undo restores current_hummed_riff, but the slot under the pointer is deleted
                if (*controller1.ONdelete_btn) {
                    if (hummed_riff[c1].riff.nr_bars) {
                        scePrintf("humatune.c line %d\n", 2074);
                        huma_sampler_stop_playback();
                        reset_undo_buffer();
                        undoredo_add_item(2, current_hummed_riff, 0, 0, 0, 0, 0, undo_redo_huma_delete_riff,
                                NULL, NULL, NULL);

                        hummed_riff[7] = hummed_riff[c1];
                        if (hummed_riff[c1].sample_data[0]) {
                            NMF_update_ptr(hummed_riff[c1].sample_data[0], &hummed_riff[7].sample_data[0]);
                        }
                        if (hummed_riff[c1].sample_data[1]) {
                            NMF_update_ptr(hummed_riff[c1].sample_data[1], &hummed_riff[7].sample_data[1]);
                        }
                        hummed_riff[c1].riff.riff_name[0] = 0;
                        hummed_riff[c1].riff.nr_bars = 0;
                        if (current_mode == 5) {
                            RiffUnUse(hummed_riff[c1].riff.old_riff_nr, 0);
                            hummed_riff[c1].riff.old_riff_nr = 0;
                        } else {
                            for (c2 = 0; c2 < 2; c2++) {
                                if (hummed_riff[c1].sample_data[c2]) {
                                    NMF_free(hummed_riff[c1].sample_data[c2]);
                                    hummed_riff[c1].sample_data[c2] = NULL;
                                    hummed_riff[c1].sample_size[c2] = 0;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (hummed_riff[current_hummed_riff].riff.nr_bars) {
            for (c1 = 0; c1 < 4; c1++) {
                if (huma_buttons_cursor_over[c1 + HUMA_FX_1_ON]) {
                    if (*controller1.ONaction_btn) {
                        reset_undo_buffer();
                        undoredo_add_item(2, hummed_riff[current_hummed_riff].effects_flags, current_hummed_riff, 0, 0,
                                0, 0, undo_redo_huma_effect_flags, NULL, NULL, NULL);

                        if (c1 == hummed_riff[current_hummed_riff].effects_flags && c1 != 4) {
                            hummed_riff[current_hummed_riff].effects_flags = c1 + 1;
                        } else {
                            hummed_riff[current_hummed_riff].effects_flags = c1;
                        }
                        huma_update_effect_button(hummed_riff[current_hummed_riff].effects_flags);
                        huma_apply_filters(hummed_riff[current_hummed_riff].effects_flags,
                                hummed_riff[current_hummed_riff].riff.old_riff_nr);
                    }
                }
            }
            if (huma_buttons_cursor_over[HUMA_FX_SPEAKER]) {
                if (*controller1.ONaction_btn) {
                    reset_undo_buffer();
                    undoredo_add_item(2, hummed_riff[current_hummed_riff].effects_flags, current_hummed_riff, 0, 0, 0,
                            0, undo_redo_huma_effect_flags, NULL, NULL, NULL);

                    hummed_riff[current_hummed_riff].effects_flags = 4;
                    huma_update_effect_button(4);
                    huma_apply_filters(hummed_riff[current_hummed_riff].effects_flags,
                            hummed_riff[current_hummed_riff].riff.old_riff_nr);
                }
            }
        }
        if (huma_buttons_cursor_over[HUMA_RECORD]) {
            if (*controller1.ONaction_btn) {
                scePrintf("humatune.c line %d\n", 2182);
                huma_sampler_stop_playback();
                if (!huma_enter_riff_into_hummed_list()) {
                    Create_Message2(0, LANG_HUMA_NO_MORE_FREE_SLOTS, 1, 1, 0, NULL, NULL);
                    printf("NO FREE HUMMED RIFF SLOTS");
                } else {
                    reset_undo_buffer();

                    memset(hum_sample_data, 0, hum_sample_size * 2);

                    if (usb_or_cd) {
                        if (cd_num_tracks) {
                            callback_startedcdrecord();
                            comms_cdsampler_record();
                            comms_cdsampler_play();
                        } else {
                            callback_badcdrecord();
                            Create_Message2(0, LANG_HUMA_INSERT_CD_FIRST, 1, 1, 0, NULL, NULL);
                            hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
                            hummed_riff[current_hummed_riff].riff.nr_bars = 0;
                            return;
                        }
                    } else {
                        if (!usb_plugged_in) {
                            callback_nousb();
                            usb_message_active = Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 1, 1, 0, NULL, NULL);
                            hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
                            hummed_riff[current_hummed_riff].riff.nr_bars = 0;
                            return;
                        }
                    }
                    hum_phase = 1;
                    huma_mode = HUMA_MODE_RECORDING;

                    set_pointer_bounds(pointer.x, pointer.y, pointer.x, pointer.y);
                }
            }
        }
        if (huma_buttons_cursor_over[HUMA_SEND_TO_LIB]) {
            if (*controller1.ONaction_btn) {
                scePrintf("humatune.c line %d\n", 2235);

                if (hummed_riff[current_hummed_riff].riff.nr_bars) {
                    huma_sampler_stop_playback();

                    reset_undo_buffer();

                    if (current_mode == 5) {
                        undo_redo_palette_index =
                                huma_add_to_palette(hummed_riff[current_hummed_riff].riff.old_riff_nr);
                    } else {
                        if (hummed_riff[current_hummed_riff].sample_data[0]) {
                            int data = hummed_riff[current_hummed_riff].sample_data[1] != NULL;
                            char temp_string[128];

                            if (strcmp("User", hummed_riff[current_hummed_riff].riff.riff_name)) {
                                sprintf(temp_string, "%s", hummed_riff[current_hummed_riff].riff.riff_name);
                            } else {
                                sprintf(temp_string, "Samp %03d", ++sample_a_riff_count);
                            }
                            undo_redo_palette_index = sample_a_riff_process(temp_string,
                                    hummed_riff[current_hummed_riff].sample_data[data],
                                    hummed_riff[current_hummed_riff].sample_rate,
                                    hummed_riff[current_hummed_riff].start_end[0] * options.time_sig / 4,
                                    hummed_riff[current_hummed_riff].start_end[1] * options.time_sig / 4,
                                    hummed_riff[current_hummed_riff].volume,
                                    hummed_riff[current_hummed_riff].octave_pitch - 100,
                                    hummed_riff[current_hummed_riff].loop,
                                    hummed_riff[current_hummed_riff].effects_flags);

                            LIB_VARS[0].library_mode = 1;
                            refresh_palette_list();
                            if (undo_redo_palette_index == -1) {
                                library_load_out_of_mem();
                                reset_undo_buffer();
                            }
                        }
                    }
                    palette_button_pressed_timer = 10;
                }
            }
        }
        if (huma_buttons_cursor_over[HUMA_FEEDBACK]) {
            if (*controller1.ONaction_btn) {
                huma_feedback = !huma_feedback;
                comms_usbsampler_setvolume(huma_feedback);
            }
        }
        if (controller1.ONStart) {
            scePrintf("Pressed START!!\n");
            if ((pointer.x >> 4) > 212) {
                huma_sampler_start_playback();
            }
            controller1.ONStart = 0;
        }
        if (*controller1.OFFcancel_btn && !*controller1.action_btn) {
            int message = 0;

            for (c1 = 0; c1 < 7; c1++) {
                if (hummed_riff[c1].riff.nr_bars) {
                    message = 1;
                }
            }
            callback_endv2m();
            if (message) {
                Create_Message2(0, LANG_HUMA_EXIT, 1, 1, 1, huma_samplea_exit_message, NULL);
            } else {
                huma_samplea_exit_message();
            }
            *controller1.OFFcancel_btn = 0;
        }
    }
}

/*
================
Hum_a_riff_xyzaoffset
================
*/
int Hum_a_riff_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    huma_sliding = 1;

    huma_x_offset = x;
    huma_y_offset = y;
    huma_z_offset = z;
    huma_alpha = 128;

    set_slider_pos(huma_vol_slider, x + huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].x,
            y + huma_vol_slider_xyetc[HUMA_VOL_ARROW_LEFT].y, x + huma_vol_slider_xyetc[HUMA_VOL_ARROW_RIGHT].x,
            y + huma_vol_slider_xyetc[HUMA_VOL_ARROW_RIGHT].y);
    if (new_mode && !mode_coordinates[new_mode].scroll_out_count) {
        return 1;
    }
    if (alpha) {
        huma_samplera_render(huma_x_offset, huma_y_offset, huma_z_offset);
        huma_render_specific(huma_x_offset, huma_y_offset, huma_z_offset);
    }
    instrument_list_alpha = alpha;
    return 1;
}

/*
================
huma_enter_riff_into_hummed_list

Takes the first free slot
================
*/
int huma_enter_riff_into_hummed_list(void)
{
    int c1;

    for (c1 = 0; c1 < 7; c1++) {
        if (!hummed_riff[c1].riff.nr_bars) {
            current_hummed_riff = c1;
            sprintf(hummed_riff[c1].riff.riff_name, "User");
            return 1;
        }
    }
    return 0;
}

/*
================
msg_process_v2m_yes
================
*/
void msg_process_v2m_yes(void)
{
    allow_message_cancel = 1;
    hum_phase = 1;
    scePrintf("ANALISING\n");
    comms_usbsampler_setvolume(0);
    hum_a_tune_process(hum_sample_data, current_hum_address / 2, current_instrument_nr);
}

/*
================
msg_process_v2m_no
================
*/
void msg_process_v2m_no(void)
{
    allow_message_cancel = 1;
    huma_mode = HUMA_MODE_MAIN;
    hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
    hummed_riff[current_hummed_riff].riff.nr_bars = 0;
    hummed_riff[current_hummed_riff].riff.old_riff_nr = 0;
}

/*
================
huma_stop_recording
================
*/
void huma_stop_recording(void)
{
    huma_mode = HUMA_MODE_MAIN;
    BF_IconEditRGBA(huma_icon_id[HUMA_RECORD], huma_icon_xyetc[HUMA_RECORD].r | (huma_icon_xyetc[HUMA_RECORD].g << 8)
            | (huma_icon_xyetc[HUMA_RECORD].b << 16) | (huma_alpha << 24));
    BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_1],
            huma_icon_xyetc[HUMA_METRONOME_1].r | (huma_icon_xyetc[HUMA_METRONOME_1].g << 8)
            | (huma_icon_xyetc[HUMA_METRONOME_1].b << 16) | (huma_alpha << 24));
    BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_2],
            huma_icon_xyetc[HUMA_METRONOME_2].r | (huma_icon_xyetc[HUMA_METRONOME_2].g << 8)
            | (huma_icon_xyetc[HUMA_METRONOME_2].b << 16) | (huma_alpha << 24));
    BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_3],
            huma_icon_xyetc[HUMA_METRONOME_3].r | (huma_icon_xyetc[HUMA_METRONOME_3].g << 8)
            | (huma_icon_xyetc[HUMA_METRONOME_3].b << 16) | (huma_alpha << 24));
    BF_IconEditRGBA(huma_icon_id[HUMA_METRONOME_4],
            huma_icon_xyetc[HUMA_METRONOME_4].r | (huma_icon_xyetc[HUMA_METRONOME_4].g << 8)
            | (huma_icon_xyetc[HUMA_METRONOME_4].b << 16) | (huma_alpha << 24));

    if (usb_or_cd) {
        comms_cdsampler_record();
        comms_cdsampler_pause();
    }
    if (hummed_riff[current_hummed_riff].riff.nr_bars) {
        if (current_mode == 5) {
            allow_message_cancel = 0;
            Create_Message2(1, LANG_HUMA_V2M_PROCESS_QUESTION, 1, 1, 1, msg_process_v2m_yes, msg_process_v2m_no);
            huma_mode = HUMA_MODE_PROCESSING;
        } else {
            int alloc_size;
            float beats_per_bar;

            beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;

            callback_goodhumariff();
            alloc_size = beats_per_bar / (current_bpm / 60.0f) * 48000.0f
                    * hummed_riff[current_hummed_riff].riff.nr_bars + 0.5f;

            alloc_size *= 2;

            hummed_riff[current_hummed_riff].sample_data[0] = NMF_alloc(alloc_size, 1,
                    &hummed_riff[current_hummed_riff].sample_data[0]);
            if (!hummed_riff[current_hummed_riff].sample_data[0]) {
                Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);
                hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
                hummed_riff[current_hummed_riff].riff.nr_bars = 0;
                hummed_riff[current_hummed_riff].riff.old_riff_nr = 0;
            } else {
                hummed_riff[current_hummed_riff].sample_size[0] = alloc_size / 2;

                memcpy(hummed_riff[current_hummed_riff].sample_data[0], hum_sample_data, alloc_size);

                hummed_riff[current_hummed_riff].sample_rate = 48000;

                hummed_riff[current_hummed_riff].start_end[0] = 0;
                hummed_riff[current_hummed_riff].start_end[1] = hummed_riff[current_hummed_riff].riff.nr_bars * 16;

                sample_rate = 0;
            }
            hum_phase = 1;
        }
    } else {
        hummed_riff[current_hummed_riff].riff.riff_name[0] = 0;
        hummed_riff[current_hummed_riff].riff.nr_bars = 0;
        hummed_riff[current_hummed_riff].riff.old_riff_nr = 0;
    }
    set_pointer_bounds_to_default();

    hummed_riff[current_hummed_riff].volume = 70;
    if (current_mode == 5) {
        set_slider_value(huma_vol_slider, 70);
    } else {
        set_slider_value(sampler_vol_slider, 70);
        hummed_riff[current_hummed_riff].octave_pitch = 100;
        set_slider_value(sampler_pitch_slider, 0);
    }
}

/*
================
huma_sampler_start_playback

Plays the slot under the pointer or else the current one. While one plays, stops it
================
*/
void huma_sampler_start_playback(void)
{
    scePrintf("huma_sampler_start_playback():Entry\n");
    if (!huma_samplea_playing) {
        int c1;
        int playback_riff = -1;

        scePrintf("@@start\n");

        for (c1 = 0; c1 < 7; c1++) {
            if (huma_buttons_cursor_over[c1 + HUMA_TEXT_BAR_1_MAIN]) {
                playback_riff = c1;
            }
        }
        if (playback_riff == -1) {
            playback_riff = current_hummed_riff;
        }
        if (hummed_riff[playback_riff].riff.nr_bars) {
            comms_usbsampler_setvolume(0);
            clear_fx_buffers(0x2000);
            clear_audio_buffer();
            comms_clear_iop_buffers();
            clear_comb_filters();

            if (usb_or_cd) {
                comms_cdsampler_close();
            } else {
                comms_usbsampler_close();
            }
            enable_sound_mixer();
            callback_playriff();
            if (current_mode == 5) {
                scePrintf("huma_samplea_playing riff\n");
                riff_to_work_buffer(hummed_riff[playback_riff].riff.old_riff_nr);
                scePrintf("really riff\n");
                PS_start_riff_edit_play(0, -1);
            } else {
                comms_cdsampler_stop();
                if (hummed_riff[playback_riff].sample_data[1]) {
                    huma_play_channel = play_sample_data(hummed_riff[playback_riff].sample_data[1],
                            hummed_riff[playback_riff].start_end[0] * options.time_sig / 4,
                            hummed_riff[playback_riff].start_end[1] * options.time_sig / 4,
                            hummed_riff[playback_riff].sample_rate, hummed_riff[playback_riff].volume,
                            hummed_riff[playback_riff].octave_pitch - 100, hummed_riff[playback_riff].effects_flags);
                } else {
                    huma_play_channel = play_sample_data(hummed_riff[playback_riff].sample_data[0],
                            hummed_riff[playback_riff].start_end[0] * options.time_sig / 4,
                            hummed_riff[playback_riff].start_end[1] * options.time_sig / 4,
                            hummed_riff[playback_riff].sample_rate, hummed_riff[playback_riff].volume,
                            hummed_riff[playback_riff].octave_pitch - 100, hummed_riff[playback_riff].effects_flags);
                }
            }
            huma_samplea_playing = 1;
        }
    } else {
        scePrintf("@@endt\n");
        huma_sampler_stop_playback();
    }
}

/*
================
huma_sampler_stop_playback
================
*/
void huma_sampler_stop_playback(void)
{
    scePrintf("humatune.c line %d\n", 2542);
    if (huma_samplea_playing) {
        set_master_volume(0);
        huma_samplea_playing = 0;
        if (current_mode == 5) {
            PS_stop_riff_edit_play(0);
        } else {
            if (huma_play_channel >= 0) {
                stop_a_channel(huma_play_channel);
                huma_play_channel = -1;
            }
        }
        disable_sound_mixer();

        if (usb_or_cd == HUMA_USB_MODE) {
            comms_usbsampler_open();
        } else {
            comms_cdsampler_open();
        }
        set_master_volume(options.master_vol);
    }
    comms_usbsampler_setvolume(huma_feedback);
}

/*
================
huma_sound_driver_disable
================
*/
void huma_sound_driver_disable(void)
{
    disable_sound_mixer();
    if (usb_or_cd == HUMA_USB_MODE) {
        comms_usbsampler_open();
    } else {
        comms_cdsampler_open();
    }
}

/*
================
huma_sound_driver_enable
================
*/
void huma_sound_driver_enable(void)
{
    if (usb_or_cd == HUMA_USB_MODE) {
        comms_usbsampler_close();
    } else {
        comms_cdsampler_close();
    }
    enable_sound_mixer();
}

/*
================
huma_samplera_render

Draws what both modes share
================
*/
void huma_samplera_render(int x_offset, int y_offset, int z_offset)
{
    int c1;
    RGBAQ rgb = { huma_icon_xyetc[HUMA_RECORD].r, huma_icon_xyetc[HUMA_RECORD].g, huma_icon_xyetc[HUMA_RECORD].b };

    for (c1 = 0; c1 < NUM_HUMA_ICONS; c1++) {
        if (c1 == HUMA_BOTTOM_ARROW) {
            BF_IconEditXYZ(huma_icon_id[HUMA_BOTTOM_ARROW], huma_icon_xyetc[HUMA_BOTTOM_ARROW].x + x_offset,
                    huma_icon_xyetc[HUMA_BOTTOM_ARROW].y + y_offset, z_offset, 2);
        } else {
            BF_IconEditXYZ(huma_icon_id[c1], huma_icon_xyetc[c1].x + x_offset, huma_icon_xyetc[c1].y + y_offset,
                    z_offset, 0);
        }
        BF_IconEditRGBA(huma_icon_id[c1], huma_icon_xyetc[c1].r | (huma_icon_xyetc[c1].g << 8)
                | (huma_icon_xyetc[c1].b << 16) | (huma_alpha << 24));
    }

    huma_samplea_draw_text(x_offset, z_offset);
    huma_update_text_bar_colour();
    huma_update_effect_button(hummed_riff[current_hummed_riff].effects_flags);

    if (huma_mode == HUMA_MODE_RECORDING) {
        rgb = pulse_it_rec(rgb.r, rgb.g, rgb.b);
    }
    BF_IconEditRGBA(huma_icon_id[HUMA_RECORD], rgb.r | (rgb.g << 8) | (rgb.b << 16) | (huma_alpha << 24));

    {
        int alpha = hummed_riff[current_hummed_riff].riff.nr_bars ? 128 : 64;

        if (palette_button_pressed_timer) {
            palette_button_pressed_timer--;
        }
        BF_IconEditRGBA(huma_icon_id[HUMA_SEND_TO_LIB],
                huma_icon_xyetc[HUMA_SEND_TO_LIB].r | (huma_icon_xyetc[HUMA_SEND_TO_LIB].g << 8)
                | (huma_icon_xyetc[HUMA_SEND_TO_LIB].b << 16)
                | ((palette_button_pressed_timer ? alpha / 2 : alpha) << 24));
    }
    {
        int alpha = huma_feedback ? 128 : 64;

        if (usb_or_cd) {
            alpha = 0;
        }
        BF_IconEditRGBA(huma_icon_id[HUMA_FEEDBACK], huma_icon_xyetc[HUMA_FEEDBACK].r
                | (huma_icon_xyetc[HUMA_FEEDBACK].g << 8) | (huma_icon_xyetc[HUMA_FEEDBACK].b << 16) | (alpha << 24));
    }
    input_vol_vu_update();
}

/*
================
huma_render_specific

Draws what only this mode has
================
*/
void huma_render_specific(int x_offset, int y_offset, int z_offset)
{
    int c1;

    for (c1 = 0; c1 < NUM_HUMA_SPECIFIC_ICONS; c1++) {
        BF_IconEditXYZ(huma_specific_icon_id[c1], x_offset + huma_specific_icon_xyetc[c1].x,
                y_offset + huma_specific_icon_xyetc[c1].y, z_offset, 0);
        BF_IconEditRGBA(huma_specific_icon_id[c1], huma_specific_icon_xyetc[c1].r
                | (huma_specific_icon_xyetc[c1].g << 8) | (huma_specific_icon_xyetc[c1].b << 16) | (huma_alpha << 24));
    }
    huma_alpha_out_vol_oct();
    huma_update_octave_arrows();

    BF_IconEditIcon(huma_specific_icon_id[HUMA_TYPE], huma_specific_icon_xyetc[HUMA_TYPE].icon + hum_type);
}

/*
================
huma_samplea_draw_text
================
*/
void huma_samplea_draw_text(int x_offset, int z_offset)
{
    char temp_string[128];
    int c1;

    int *octave = &hummed_riff[current_hummed_riff].octave_pitch;

    if (current_mode == 5 || new_mode == 5) {
        int width;
        int height;

        BF_IconGetSize(huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].icon, &width, &height);

        sprintf(temp_string, "%d", *octave);
        BF_FntPrintCentre(temp_string, x_offset + huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].x + width,
                x_offset + huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].x,
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].y, z_offset,
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].r | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].g << 8)
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].b << 16)
                | ((hummed_riff[current_hummed_riff].riff.old_riff_nr ? huma_alpha : (huma_alpha + 1) / 2) << 24),
                FONT_SIZE_NORM);

        BF_FntPrint(current_instrument_name, x_offset + 267, 232, z_offset, (huma_alpha << 24) | 0xFFDF28,
                FONT_SIZE_NORM);
    }

    for (c1 = 0; c1 < 7; c1++) {
        int width;
        int height;

        BF_IconGetSize(huma_icon_xyetc[c1 + HUMA_TEXT_BAR_1_MAIN].icon, &width, &height);
        if (hummed_riff[c1].riff.nr_bars) {
            BF_FntPrintCentre(hummed_riff[c1].riff.riff_name, x_offset + huma_icon_xyetc[c1 + HUMA_TEXT_BAR_1_MAIN].x,
                    x_offset + huma_icon_xyetc[c1 + HUMA_TEXT_BAR_1_MAIN].x + width,
                    huma_icon_xyetc[c1 + HUMA_TEXT_BAR_1_MAIN].y - 4, z_offset + 200, huma_alpha << 24, FONT_SIZE_NORM);
        }
    }

    for (c1 = 0; c1 < 8; c1++) {
        if (c1 < hummed_riff[current_hummed_riff].riff.nr_bars) {
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_RECORDING_1],
                    segment_rgb[0].r | (segment_rgb[0].g << 8) | (segment_rgb[0].b << 16) | (huma_alpha << 24));
        } else {
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_RECORDING_1],
                    segment_rgb[1].r | (segment_rgb[1].g << 8) | (segment_rgb[1].b << 16) | (huma_alpha << 24));
        }
    }

    if (!IsQwertyActive()) {
        qwerty_set_text(hummed_riff[current_hummed_riff].riff.riff_name);
        qwerty_set_max_chars(16);
        set_scroll_name(hummed_riff[current_hummed_riff].riff.riff_name);
    }
}

/*
================
huma_update_effect_button
================
*/
void huma_update_effect_button(int effect)
{
    int c1;
    int on_off;
    int alpha;

    alpha = hummed_riff[current_hummed_riff].riff.nr_bars ? 128 : 64;
    for (c1 = 0; c1 < 4; c1++) {
        if (c1 >= effect) {
            on_off = 1;
        } else {
            on_off = 0;
        }

        BF_IconEditRGBA(huma_icon_id[c1 + HUMA_FX_1_ON],
                huma_icon_xyetc[c1 + HUMA_FX_1_ON].r | (huma_icon_xyetc[c1 + HUMA_FX_1_ON].g << 8)
                | (huma_icon_xyetc[c1 + HUMA_FX_1_ON].b << 16) | ((huma_alpha * on_off * alpha) << 17));
        BF_IconEditRGBA(huma_icon_id[c1 + HUMA_FX_1_OFF],
                huma_icon_xyetc[c1 + HUMA_FX_1_OFF].r | (huma_icon_xyetc[c1 + HUMA_FX_1_OFF].g << 8)
                | (huma_icon_xyetc[c1 + HUMA_FX_1_OFF].b << 16) | (on_off ? 0 : (huma_alpha * alpha) << 17));
    }
    BF_IconEditRGBA(huma_icon_id[HUMA_FX_SPEAKER], huma_icon_xyetc[HUMA_FX_SPEAKER].r
            | (huma_icon_xyetc[HUMA_FX_SPEAKER].g << 8) | (huma_icon_xyetc[HUMA_FX_SPEAKER].b << 16)
            | ((huma_alpha * alpha) << 17));
}

/*
================
huma_update_text_bar_colour
================
*/
void huma_update_text_bar_colour(void)
{
    int c1;

    for (c1 = 0; c1 < 7; c1++) {
        if (current_hummed_riff == c1) {
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_MAIN],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | (huma_alpha << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_START],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | (huma_alpha << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_END],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | (huma_alpha << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_CIRCUIT_1],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | (huma_alpha << 24));
        } else {
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_MAIN],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | ((huma_alpha / 2) << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_START],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | ((huma_alpha / 2) << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_TEXT_BAR_1_END],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | ((huma_alpha / 2) << 24));
            BF_IconEditRGBA(huma_icon_id[c1 + HUMA_CIRCUIT_1],
                    huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                    | ((huma_alpha / 2) << 24));
        }
    }
    if (current_hummed_riff == 0) {
        BF_IconEditRGBA(huma_icon_id[HUMA_CIRCUIT_1_1],
                huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                | (huma_alpha << 24));
    } else {
        BF_IconEditRGBA(huma_icon_id[HUMA_CIRCUIT_1_1],
                huma_textbar_on_rgb.r | (huma_textbar_on_rgb.g << 8) | (huma_textbar_on_rgb.b << 16)
                | ((huma_alpha / 2) << 24));
    }
}

/*
================
huma_update_octave_arrows
================
*/
void huma_update_octave_arrows(void)
{
    int *octave = &hummed_riff[current_hummed_riff].octave_pitch;

    if (*octave <= hummed_riff[current_hummed_riff].lowest_octave) {
        *octave = hummed_riff[current_hummed_riff].lowest_octave;

        BF_IconEditRGBA(huma_specific_icon_id[HUMA_OCT_ARROW_LEFT],
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].r | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].g << 8)
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].b << 16)
                | ((hummed_riff[current_hummed_riff].riff.old_riff_nr ? 64 : 32) << 24));
    } else {
        BF_IconEditRGBA(huma_specific_icon_id[HUMA_OCT_ARROW_LEFT],
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].r | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].g << 8)
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_LEFT].b << 16)
                | ((hummed_riff[current_hummed_riff].riff.old_riff_nr ? 128 : 64) << 24));
    }
    if (*octave >= hummed_riff[current_hummed_riff].highest_octave) {
        *octave = hummed_riff[current_hummed_riff].highest_octave;

        BF_IconEditRGBA(huma_specific_icon_id[HUMA_OCT_ARROW_RIGHT],
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].r
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].g << 8)
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].b << 16)
                | ((hummed_riff[current_hummed_riff].riff.old_riff_nr ? 64 : 32) << 24));
    } else {
        BF_IconEditRGBA(huma_specific_icon_id[HUMA_OCT_ARROW_RIGHT],
                huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].r
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].g << 8)
                | (huma_specific_icon_xyetc[HUMA_OCT_ARROW_RIGHT].b << 16)
                | ((hummed_riff[current_hummed_riff].riff.old_riff_nr ? 128 : 64) << 24));
    }
}

/*
================
huma_alpha_out_vol_oct
================
*/
void huma_alpha_out_vol_oct(void)
{
    int c1;
    int alpha;

    if (hummed_riff[current_hummed_riff].riff.nr_bars) {
        alpha = 128;
        set_slider_enabledyn(huma_vol_slider, 1);
    } else {
        alpha = 64;
        set_slider_enabledyn(huma_vol_slider, 0);
    }
    for (c1 = HUMA_OCT_ARROW_LEFT; c1 <= HUMA_OCTAVE; c1++) {
        BF_IconEditRGBA(huma_specific_icon_id[c1], huma_specific_icon_xyetc[c1].r
                | (huma_specific_icon_xyetc[c1].g << 8) | (huma_specific_icon_xyetc[c1].b << 16) | (alpha << 24));
    }
}

/*
================
pulse_it_rec
================
*/
RGBAQ pulse_it_rec(int base_r, int base_g, int base_b)
{
    static float pulse_counter = -1.75f;
    RGBAQ rgb;

    pulse_counter += 0.1;

    rgb.r = sinf(pulse_counter) * (base_r * 0.25f) + base_r * 0.75f;
    rgb.g = sinf(pulse_counter) * (base_g * 0.25f) + base_g * 0.75f;
    rgb.b = sinf(pulse_counter) * (base_b * 0.25f) + base_b * 0.75f;

    return rgb;
}

SPRITE_LIST *cd_player_vu_sprites = NULL;
int *cd_player_vu_value = &input_volume;
int cd_current_track = 0;
int cd_num_tracks = 0;
int cd_time_into_track = 0;
int cd_time_left = 0;

/*
================
input_vol_vu_init
================
*/
void input_vol_vu_init(void)
{
    int c1;
    int x;
    int y;    // our name

    x = input_vol_vu_info.x;
    y = input_vol_vu_info.y;

    input_vol_vu_id = BF_IconPrint(input_vol_vu_info.icon, x, y, 2700,
            input_vol_vu_info.r | (input_vol_vu_info.g << 8) | (input_vol_vu_info.b << 16)
            | ((usb_or_cd * 96 + 32) << 24), 0);

    cd_player_vu_sprites = create_sprite_list(8, 0, 0);
    for (c1 = 0; c1 < 8; c1++) {
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz1.x = (x << 4) + 27648;
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz1.y = ((y + 47 - c1 * 4) << 4) + 28672;
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz1.z = 2700;
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz2.x =
                cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz1.x + 464;
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz2.y =
                cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz1.y + 48;
        cd_player_vu_sprites->sprite_set->sprite_list[c1].xyz2.z = 2700;

        *(u_long *) &cd_player_vu_sprites->sprite_set->sprite_list[c1].rgb = (u_long) (c1 * 255 / 8)
                | ((u_long) (255 - c1 * 255 / 8) << 8) | ((u_long) (usb_or_cd * 96 + 32) << 24) | 0x3F80000000000000L;
    }
}

/*
================
input_vol_vu_destroy
================
*/
void input_vol_vu_destroy(void)
{
    BF_IconUnPrint(&input_vol_vu_id);

    if (cd_player_vu_sprites) {
        free_sprite_list(cd_player_vu_sprites);
        cd_player_vu_sprites = NULL;
    }
}

/*
================
input_vol_vu_update
================
*/
void input_vol_vu_update(void)
{
    int c1;
    int graph_value = 0;

    if (usb_plugged_in) {
        graph_value = (*cd_player_vu_value < 0 ? -*cd_player_vu_value : *cd_player_vu_value) / 32767.0f * 9.0f;
    }
    for (c1 = 0; c1 < 8; c1++) {
        if (c1 < graph_value) {
            cd_player_vu_sprites->sprite_set->sprite_list[c1].rgb.a = 128;
        } else {
            cd_player_vu_sprites->sprite_set->sprite_list[c1].rgb.a = 32;
        }
    }
    if (graph_value == 9) {
        BF_IconEditRGBA(input_vol_vu_id, input_vol_vu_info.r | (input_vol_vu_info.g << 8) | (input_vol_vu_info.b << 16)
                | (128 << 24));
    } else {
        BF_IconEditRGBA(input_vol_vu_id, input_vol_vu_info.r | (input_vol_vu_info.g << 8) | (input_vol_vu_info.b << 16)
                | (32 << 24));
    }
    render_sprite_list(cd_player_vu_sprites);
}

const XY_ETC huma_icon_xyetc[87] = {
    { 487, 224, 255, 0, 0, ICON_HUM_RECORD, 29 },
    { 229, 109, 24, 135, 147, ICON_HUM_TEXTBAR, 33 },
    { 229, 122, 24, 135, 147, ICON_HUM_TEXTBAR, 34 },
    { 229, 135, 24, 135, 147, ICON_HUM_TEXTBAR, 35 },
    { 229, 148, 24, 135, 147, ICON_HUM_TEXTBAR, 36 },
    { 229, 161, 24, 135, 147, ICON_HUM_TEXTBAR, 37 },
    { 229, 174, 24, 135, 147, ICON_HUM_TEXTBAR, 38 },
    { 229, 187, 24, 135, 147, ICON_HUM_TEXTBAR, 39 },
    { 416, 226, 40, 223, 255, ICON_HUM_SENDTOLIB, 30 },
    { 224, 323, 40, 223, 255, ICON_HUM_FX1ON, 40 },
    { 268, 323, 40, 223, 255, ICON_HUM_FX2ON, 41 },
    { 312, 323, 40, 223, 255, ICON_HUM_FX3ON, 42 },
    { 356, 323, 40, 223, 255, ICON_HUM_FX4ON, 43 },
    { 408, 323, 40, 223, 255, ICON_HUM_SPEAKER, 44 },
    { 413, 264, 40, 223, 255, ICON_HUMARIFF_FEEDBACK, 45 },
    { 501, 148, 24, 135, 147, ICON_HUM_SEGMENT1, 0 },
    { 523, 156, 24, 135, 147, ICON_HUM_SEGMENT2, 46 },
    { 540, 176, 24, 135, 147, ICON_HUM_SEGMENT3, 47 },
    { 552, 206, 24, 135, 147, ICON_HUM_SEGMENT4, 48 },
    { 550, 242, 24, 135, 147, ICON_HUM_SEGMENT5, 49 },
    { 539, 262, 24, 135, 147, ICON_HUM_SEGMENT6, 50 },
    { 522, 278, 24, 135, 147, ICON_HUM_SEGMENT7, 51 },
    { 501, 289, 24, 135, 147, ICON_HUM_SEGMENT8, 52 },
    { 464, 150, 40, 223, 255, ICON_HUM_TOPARROW, 0 },
    { 464, 295, 40, 223, 255, ICON_HUM_TOPARROW, 0 },
    { 499, 193, 24, 135, 147, ICON_HUM_METRONOME1, 0 },
    { 530, 207, 24, 135, 147, ICON_HUM_METRONOME2, 0 },
    { 531, 241, 24, 135, 147, ICON_HUM_METRONOME3, 0 },
    { 499, 269, 24, 135, 147, ICON_HUM_METRONOME4, 0 },
    { 223, 322, 40, 223, 255, ICON_HUM_FX1OFF, 0 },
    { 267, 322, 40, 223, 255, ICON_HUM_FX2OFF, 0 },
    { 311, 322, 40, 223, 255, ICON_HUM_FX3OFF, 0 },
    { 355, 322, 40, 223, 255, ICON_HUM_FX4OFF, 0 },
    { 217, 109, 24, 135, 147, ICON_HUM_TEXTBAR1, 0 },
    { 214, 122, 24, 135, 147, ICON_HUM_TEXTBAR2, 0 },
    { 211, 135, 24, 135, 147, ICON_HUM_TEXTBAR3, 0 },
    { 211, 148, 24, 135, 147, ICON_HUM_TEXTBAR4, 0 },
    { 212, 161, 24, 135, 147, ICON_HUM_TEXTBAR5, 0 },
    { 215, 174, 24, 135, 147, ICON_HUM_TEXTBAR6, 0 },
    { 220, 187, 24, 135, 147, ICON_HUM_TEXTBAR7, 0 },
    { 371, 111, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 124, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 137, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 150, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 163, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 176, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 371, 189, 24, 135, 147, ICON_HUM_CIRCUITMAIN, 0 },
    { 398, 116, 24, 135, 147, ICON_HUM_CIRCUIT1, 0 },
    { 398, 129, 24, 135, 147, ICON_HUM_CIRCUIT2, 0 },
    { 398, 142, 24, 135, 147, ICON_HUM_CIRCUIT3, 0 },
    { 398, 154, 24, 135, 147, ICON_HUM_CIRCUIT4, 0 },
    { 398, 168, 24, 135, 147, ICON_HUM_CIRCUIT5, 0 },
    { 398, 181, 24, 135, 147, ICON_HUM_CIRCUIT6, 0 },
    { 398, 194, 24, 135, 147, ICON_HUM_CIRCUIT7, 0 },
    { 420, 137, 24, 135, 147, ICON_HUM_CIRCUIT11, 0 },
    { 214, 337, 24, 135, 147, ICON_HUM_LINE1, 0 },
    { 214, 314, 24, 135, 147, ICON_HUM_LINE2, 0 },
    { 228, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 238, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 248, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 258, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 268, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 278, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 288, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 298, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 308, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 318, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 328, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 338, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 348, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 358, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 368, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 378, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 388, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 398, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 408, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 418, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 428, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 438, 314, 24, 135, 147, ICON_HUM_LINE3, 0 },
    { 448, 294, 24, 135, 147, ICON_HUM_LINE4, 0 },
    { 465, 262, 24, 135, 147, ICON_HUM_LINE5, 0 },
    { 488, 253, 24, 135, 147, ICON_HUM_LINE6, 0 },
    { 532, 231, 24, 135, 147, ICON_HUM_LINE7, 0 },
    { 512, 208, 24, 135, 147, ICON_HUM_LINE8, 0 },
    { 409, 207, 24, 135, 147, ICON_HUM_LINE9, 0 },
    { 409, 230, 24, 135, 147, ICON_HUM_LINE10, 0 },
    { 409, 237, 24, 135, 147, ICON_HUM_LINE11, 0 }
};

const XY_ETC huma_vol_slider_xyetc[3] = {
    { 254, 289, 24, 135, 147, ICON_HUM_SCROLLARROWLEFT, 54 },
    { 342, 289, 24, 135, 147, ICON_HUM_SCROLLARROWRIGHT, 55 },
    { 263, 289, 24, 135, 147, ICON_HUM_SCROLLBAR, 56 }
};

const XY_ETC huma_specific_icon_xyetc[38] = {
    { 412, 201, 40, 223, 255, ICON_HUMARIFF_KEYBOARD, 53 },
    { 422, 171, 40, 223, 255, ICON_SAMPLE_CPITCH, 32 },
    { 401, 289, 40, 223, 255, ICON_HUM_SCROLLARROWLEFT, 57 },
    { 432, 289, 40, 223, 255, ICON_HUM_SCROLLARROWRIGHT, 58 },
    { 228, 293, 40, 223, 255, ICON_HUM_VOLUME, 0 },
    { 370, 292, 40, 223, 255, ICON_HUM_OCTAVE, 0 },
    { 224, 287, 40, 223, 255, ICON_HUM_SMALLTUBELEFT, 0 },
    { 232, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 242, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 252, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 262, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 272, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 282, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 292, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 302, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 312, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 322, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 332, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 342, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 352, 287, 40, 223, 255, ICON_HUM_SMALLTUBERIGHT, 0 },
    { 364, 287, 40, 223, 255, ICON_HUM_SMALLTUBELEFT, 0 },
    { 372, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 382, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 392, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 402, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 412, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 422, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 432, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, 0 },
    { 442, 287, 40, 223, 255, ICON_HUM_SMALLTUBERIGHT, 0 },
    { 250, 223, 40, 223, 255, ICON_HUM_BIGTUBELEFT, 0 },
    { 263, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 278, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 293, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 308, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 323, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 338, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 353, 223, 40, 223, 255, ICON_HUM_BIGTUBEMID, 0 },
    { 368, 223, 40, 223, 255, ICON_HUM_BIGTUBERIGHT, 0 }
};

const XY_ETC input_vol_vu_info = { 241, 412, 255, 0, 0, ICON_SAMPLE_WARNING, 0 };
