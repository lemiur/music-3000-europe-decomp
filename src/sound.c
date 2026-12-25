// sound.c -- the sound driver: 64 channels are mixed into buffers for the effects, and from there into a ring buffer
// that the I/O processor plays Three things run on their own: a timer interrupt plays the notes and moves the
// envelopes, one thread mixes the sound, another talks to the I/O processor. Volumes go up to 32767.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T0_COUNT   ((volatile u_int *) 0x10000000)
#define T0_MODE    ((volatile u_int *) 0x10000010)
#define T0_COMP    ((volatile u_int *) 0x10000020)

int second_count = 0;
int vb_count = 0;
int alarm_count = 0;
int timer100 = 0;
int timer100check = 0;
u_int channel_play_flags[2] = { 0 };
int GSoundTime = 0;
int disable_sound_driver = 0;
void (*channel_process_fn)() = NULL;
void (*fx_chain_process_fn)() = NULL;
int have_initialised_sound = 0;
int envelope_timer_add = 0;
int envelope_timer_count = 0;
int g_numSamples;
int ControlThreadID;
SAMPLE_CHANNEL channels[64];
char ControlStack[2048];
int hmusic4int;
int hmusic4vb;
short *audio_buffer;
int ctrl_first;
char commsstack[32768];
int commsthreadID;
int comms4intc;
int comms_thread_id;

/*
================
set_channel_process_fn
================
*/
void set_channel_process_fn(void (*process_fn)())
{
    channel_process_fn = process_fn;
}

/*
================
set_fx_chain_process_fn
================
*/
void set_fx_chain_process_fn(void (*process_fn)())
{
    fx_chain_process_fn = process_fn;
}

/*
================
init_channels
================
*/
void init_channels(void)
{
    int ch;

    channel_play_flags[0] = 0;
    channel_play_flags[1] = 0;

    for (ch = 0; ch < 64; ch++) {
        memset(&channels[ch], 0, sizeof(channels[ch]));
    }

    channel_play_flags[0] = 0;
    channel_play_flags[1] = 0;
}

int (*check_ctrl_sleep_function)() = NULL;

/*
================
set_ctrl_sleep_function

The mixer calls this function between its steps, and sleeps when it returns 0
================
*/
void set_ctrl_sleep_function(int (*function)())
{
    check_ctrl_sleep_function = function;
}

/*
================
check_ctrl_sleep
================
*/
void check_ctrl_sleep(void)
{
    if (check_ctrl_sleep_function) {
        if (!check_ctrl_sleep_function()) {
            SleepThread();
        }
    }
}

/*
================
get_free_channel

A channel that doesn't play, or else the quietest
================
*/
int get_free_channel(void)
{
    int i;
    int lowest_value = 99999999;
    int lowest_channel = -1;

    for (i = 0; i < 64; i++) {
        if (!(channels[i].flags & 4)) {
            return i;
        }
    }

    for (i = 0; i < 64; i++) {
        int vol = channels[i].final_volumeL + channels[i].final_volumeR;

        if (vol < lowest_value) {
            lowest_value = vol;
            lowest_channel = i;
        }
    }
    return lowest_channel;
}

/*
================
set_channel_levels

Works out the volumes of both sides, for the three effect buffers too, from the note, the song, the volume layer and the
mixer. The pitch gives the step through the sample
================
*/
inline void set_channel_levels(int ch, int volume, int pitch, int pan)
{
    int volL;
    int volR;
    int i;

    if (pan > 0) {
        volL = 0x7FFF;
    } else {
        volL = 0x7FFF - abs(pan);
    }
    if (pan < 0) {
        volR = 0x7FFF;
    } else {
        volR = 0x7FFF - abs(pan);
    }

    volL = volume * volL / 32767;
    volR = volume * volR / 32767;

    volL = volL * channels[ch].volumeL / 32767;
    volR = volR * channels[ch].volumeR / 32767;

    volL = volL * volume_track / 32767;
    volR = volR * volume_track / 32767;

    if (song_data.track_header[channels[ch].owning_track].current_layer_nr != channels[ch].owning_tracks_layer_nr) {
        volume = song_data.track_header[channels[ch].owning_track].old_layer_volume;
    } else {
        volume = song_data.track_header[channels[ch].owning_track].layer_volume;
    }

    volL = volume * volL / 32767;
    volR = volume * volR / 32767;

    if (song_data.track_header[channels[ch].owning_track].use_dj_volume) {
        int a;

        a = song_data.track_header[channels[ch].owning_track].effect_levels[0]
                + song_data.track_header[channels[ch].owning_track].effect_levels[1]
                + song_data.track_header[channels[ch].owning_track].effect_levels[2];

        volume = a;
        volL = volume * volL / 32767;
        volR = volume * volR / 32767;
    }

    volL = MIN(0x7FFF, volL);
    volL = MAX(-32767, volL);
    volR = MIN(0x7FFF, volR);
    volR = MAX(-32767, volR);

    channels[ch].final_volumeL = volL;
    channels[ch].final_volumeR = volR;

    for (i = 0; i < 3; i++) {
        channels[ch].routput_level[i][0][0] = channels[ch].final_volumeL * channels[ch].output_levelL[i] / 32767;
        channels[ch].routput_level[i][1][0] = channels[ch].final_volumeL * channels[ch].output_levelL[i] / 32767;
        channels[ch].routput_level[i][2][0] = channels[ch].final_volumeL * channels[ch].output_levelL[i] / 32767;
        channels[ch].routput_level[i][3][0] = channels[ch].final_volumeL * channels[ch].output_levelL[i] / 32767;

        channels[ch].routput_level[i][0][1] = channels[ch].final_volumeR * channels[ch].output_levelR[i] / 32767;
        channels[ch].routput_level[i][1][1] = channels[ch].final_volumeR * channels[ch].output_levelR[i] / 32767;
        channels[ch].routput_level[i][2][1] = channels[ch].final_volumeR * channels[ch].output_levelR[i] / 32767;
        channels[ch].routput_level[i][3][1] = channels[ch].final_volumeR * channels[ch].output_levelR[i] / 32767;
    }

    pitch += channels[ch].pitch;
    pitch += channels[ch].pitch_bend_total >> 15;

    pitch = MIN(0x80000, pitch);
    pitch = MAX(80, pitch);

    channels[ch].final_pitch = PS_notes[pitch];
}

/*
================
initialise_sound_channel

Starts the envelopes of a new note
================
*/
int initialise_sound_channel(int ch)
{
    int volume;
    int pitch;
    int pan;

    volume = pitch = pan = 0;

    if (envelope_ptr[channels[ch].volume_envelope]) {
        initialise_envelope_process(envelope_ptr[channels[ch].volume_envelope], &channels[ch].volume_process);
        volume = channels[ch].volume_process.last_value;
    }
    if (envelope_ptr[channels[ch].pan_envelope]) {
        initialise_envelope_process(envelope_ptr[channels[ch].pan_envelope], &channels[ch].pan_process);
        pan = channels[ch].pan_process.last_value;
    }

    if (envelope_ptr[channels[ch].pitch_envelope]) {
        initialise_envelope_process(envelope_ptr[channels[ch].pitch_envelope], &channels[ch].pitch_process);
        pitch = channels[ch].pitch_process.last_value;
    }

    set_channel_levels(ch, volume, pitch, pan);

    return 0;
}

/*
================
stop_a_channel
================
*/
void stop_a_channel(int ch)
{
    channel_play_flags[(ch & 0x20) >> 5] &= ~(1 << (ch & 0x1F));
    channels[ch].flags = 0;
}

/*
================
get_channel_status
================
*/
int get_channel_status(int ch)
{
    return channels[ch].flags;
}

/*
================
process_channels_dj_mixer

Mixes all channels, each into three buffers. Two neighbouring values of the sample give one of the sound. The
multiplications and additions are done for eight values at a time with the EE's 128-bit instructions, which C doesn't
have
================
*/
void process_channels_dj_mixer(int nr_samples, int offset)
{
    int ch;
    short *fmix[3];
    int m;
    int x;

    if (nr_samples >= 0x2001) {
        nr_samples = 0x2000;
    }

    for (ch = 0; ch < 64; ch++) {
        check_ctrl_sleep();

        if (channel_play_flags[(ch & 0x20) >> 5] & (1 << (ch & 0x1F))) {
            u_int pos;
            int pitch;
            int length;
            short *location;
            short *p;
            int flags;
            int nr_loop;
            long128 Sgather[3];
            short *volumes;

            volumes = channels[ch].routput_level[0][0];

            fmix[0] = &fx_buffer[channels[ch].mix_output[0]][offset];
            fmix[1] = &fx_buffer[channels[ch].mix_output[1]][offset];
            fmix[2] = &fx_buffer[channels[ch].mix_output[2]][offset];

            pos = channels[ch].position;
            pitch = channels[ch].final_pitch;

            location = channels[ch].location;
            length = channels[ch].length;
            flags = channels[ch].flags;

            if (!(flags & 2)) {
                channels[ch].flags |= 2;
            }

            nr_loop = nr_samples >> 1;

            for (m = 0; m < nr_loop; m += 4) {
                int *gp[3];
                short *fmixp;

                fmixp = (short *) fmix;

                gp[0] = (int *) Sgather;
                gp[1] = (int *) &Sgather[1];
                gp[2] = (int *) &Sgather[2];

                for (x = 0; x < 4; x++) {
                    int s;

                    if (pos >> 11 >= channels[ch].loop_end) {
                        if (!(channels[ch].flags & 1)) {
                            channels[ch].flags &= ~4;
                        }

                        pos = channels[ch].loop_start << 11;
                    }

                    p = &location[pos >> 11];

                    s = (*p * (2048 - (pos & 0x7FF)) + p[1] * (pos & 0x7FF)) >> 12;
                    pos += pitch;

                    s = (s & 0xFFFF) | (s << 16);

                    *gp[0]++ = s;
                    *gp[1]++ = s;
                    *gp[2]++ = s;
                }

                // Volumes times samples, eight at a time: the products are shifted by 15 bits and packed to 16 bits
                // again
                __asm__ volatile(
                        "lq $9, 0(%1)\n"
                        "lq $10, 0(%2)\n"
                        "pmulth $8, $10, $9\n"
                        "lq $12, 16(%1)\n"
                        "lq $13, 32(%1)\n"
                        "pmfhi $9\n"
                        "pmflo $11\n"
                        "psraw $9, $9, 15\n"
                        "psraw $11, $11, 15\n"
                        "pmthi $9\n"
                        "pmtlo $11\n"
                        "pmfhl.lh $9\n"
                        "lq $10, 16(%2)\n"
                        "pmulth $8, $10, $12\n"
                        "sq $9, 0(%1)\n"
                        "pmfhi $9\n"
                        "pmflo $11\n"
                        "psraw $9, $9, 15\n"
                        "psraw $11, $11, 15\n"
                        "pmthi $9\n"
                        "pmtlo $11\n"
                        "pmfhl.lh $9\n"
                        "lq $10, 32(%2)\n"
                        "pmulth $8, $10, $13\n"
                        "sq $9, 16(%1)\n"
                        "pmfhi $9\n"
                        "pmflo $11\n"
                        "psraw $9, $9, 15\n"
                        "psraw $11, $11, 15\n"
                        "pmthi $9\n"
                        "pmtlo $11\n"
                        "pmfhl.lh $9\n"
                        "sq $9, 32(%1)\n"
                        : "=r" (gp[0]) : "0" (Sgather), "r" (volumes) : "$8", "$9", "$10", "$11", "$12", "$13");

                // Adds the results to the buffers. What is too large stays at the limit
                __asm__ volatile(
                        "lw $13, 0(%2)\n"
                        "lq $14, 0(%1)\n"
                        "lq $12, 0($13)\n"
                        "paddsh $12, $14, $12\n"
                        "sq $12, 0($13)\n"
                        "lw $13, 4(%2)\n"
                        "lq $14, 16(%1)\n"
                        "lq $12, 0($13)\n"
                        "paddsh $12, $14, $12\n"
                        "sq $12, 0($13)\n"
                        "lw $13, 8(%2)\n"
                        "lq $14, 32(%1)\n"
                        "lq $12, 0($13)\n"
                        "paddsh $12, $14, $12\n"
                        "sq $12, 0($13)\n"
                        : "=r" (fmixp) : "0" (Sgather), "r" (fmixp) : "$12", "$13", "$14");

                fmix[0] += 8;
                fmix[1] += 8;
                fmix[2] += 8;
            }

            channels[ch].position = pos;
        }
    }
}

int nr_channels_to_process = 16;

/*
================
ch_comp
================
*/
int ch_comp(void *a, void *b)
{
    if (*(int *) a < *(int *) b) {
        return 1;
    }
    if (*(int *) a == *(int *) b) {
        return 0;
    }
    if (*(int *) a > *(int *) b) {
        return -1;
    }

    return 0;
}

/*
================
process_channels

The same with two buffers
================
*/
void process_channels(int nr_samples, int offset)
{
    int ch;
    short *fmix[2];
    int m;
    int x;

    if (nr_samples >= 0x2001) {
        nr_samples = 0x2000;
    }

    for (ch = 0; ch < 64; ch++) {
        if (channel_play_flags[(ch & 0x20) >> 5] & (1 << (ch & 0x1F))) {
            u_int pos;
            int pitch;
            int length;
            short *location;
            short *p;
            int flags;
            int nr_loop;
            long128 Sgather[2];
            short *volumes;

            volumes = channels[ch].routput_level[0][0];

            fmix[0] = &fx_buffer[channels[ch].mix_output[0]][offset];
            fmix[1] = &fx_buffer[channels[ch].mix_output[1]][offset];

            pos = channels[ch].position;
            pitch = channels[ch].final_pitch;

            location = channels[ch].location;
            length = channels[ch].length;
            flags = channels[ch].flags;

            if (!(flags & 2)) {
                channels[ch].flags |= 2;
            }

            nr_loop = nr_samples >> 1;

            for (m = 0; m < nr_loop; m += 4) {
                int *gp[2];
                short *fmixp;

                fmixp = (short *) fmix;

                gp[0] = (int *) Sgather;
                gp[1] = (int *) &Sgather[1];

                for (x = 0; x < 4; x++) {
                    int s;

                    if (pos >> 11 >= channels[ch].loop_end) {
                        if (!(channels[ch].flags & 1)) {
                            channels[ch].flags &= ~4;
                        }

                        pos = channels[ch].loop_start << 11;
                    }

                    p = &location[pos >> 11];

                    s = (*p * (2048 - (pos & 0x7FF)) + p[1] * (pos & 0x7FF)) >> 12;
                    pos += pitch;

                    s = (s & 0xFFFF) | (s << 16);

                    *gp[0]++ = s;
                    *gp[1]++ = s;
                }

                // Volumes times samples, eight at a time: the products are shifted by 15 bits and packed to 16 bits
                // again
                __asm__ volatile(
                        "lq $9, 0(%1)\n"
                        "lq $10, 0(%2)\n"
                        "pmulth $8, $10, $9\n"
                        "lq $12, 16(%1)\n"
                        "pmfhi $9\n"
                        "pmflo $11\n"
                        "psraw $9, $9, 15\n"
                        "psraw $11, $11, 15\n"
                        "pmthi $9\n"
                        "pmtlo $11\n"
                        "pmfhl.lh $9\n"
                        "lq $10, 16(%2)\n"
                        "pmulth $8, $10, $12\n"
                        "sq $9, 0(%1)\n"
                        "pmfhi $9\n"
                        "pmflo $11\n"
                        "psraw $9, $9, 15\n"
                        "psraw $11, $11, 15\n"
                        "pmthi $9\n"
                        "pmtlo $11\n"
                        "pmfhl.lh $9\n"
                        "sq $9, 16(%1)\n"
                        : "=r" (gp[0]) : "0" (Sgather), "r" (volumes) : "$8", "$9", "$10", "$11", "$12");

                // Adds the results to the buffers. What is too large stays at the limit
                __asm__ volatile(
                        "lw $13, 0(%2)\n"
                        "lq $14, 0(%1)\n"
                        "lq $12, 0($13)\n"
                        "paddsh $12, $14, $12\n"
                        "sq $12, 0($13)\n"
                        "lw $13, 4(%2)\n"
                        "lq $14, 16(%1)\n"
                        "lq $12, 0($13)\n"
                        "paddsh $12, $14, $12\n"
                        "sq $12, 0($13)\n"
                        : "=r" (fmixp) : "0" (Sgather), "r" (fmixp) : "$12", "$13", "$14");

                fmix[0] += 8;
                fmix[1] += 8;
            }
            channels[ch].position = pos;
        }
    }
}

/*
================
stop_all_channels
================
*/
void stop_all_channels(void)
{
    int ch;

    channel_play_flags[0] = 0;
    channel_play_flags[1] = 0;

    for (ch = 0; ch < 64; ch++) {
        memset(&channels[ch], 0, sizeof(channels[ch]));
    }
}

/*
================
process_channel_envelope

Moves the envelopes of a channel by one step, and ends the note with its volume envelope
================
*/
inline void process_channel_envelope(int ch)
{
    int volume = 0x7FFF;
    int pitch = 0;
    int pan = 0;

    if (channel_play_flags[(ch & 0x20) >> 5] & (1 << (ch & 0x1F))) {
        if (envelope_ptr[channels[ch].volume_envelope]) {
            volume = envelope_process(envelope_ptr[channels[ch].volume_envelope], &channels[ch].volume_process);
            if (channels[ch].volume_process.status == 0) {
                channels[ch].flags &= ~2;
                channels[ch].flags &= ~4;
                volume = 0;
                channel_play_flags[(ch & 0x20) >> 5] &= ~(1 << (ch & 0x1F));
            }
        }

        if (envelope_ptr[channels[ch].pan_envelope]) {
            pan = envelope_process(envelope_ptr[channels[ch].pan_envelope], &channels[ch].pan_process);
        }
        if (envelope_ptr[channels[ch].pitch_envelope]) {
            pitch = envelope_process(envelope_ptr[channels[ch].pitch_envelope], &channels[ch].pitch_process);
        }

        set_channel_levels(ch, volume, pitch, pan);
    }
}

/*
================
process_envelopes
================
*/
void process_envelopes(void)
{
    int ch;

    for (ch = 0; ch < 64; ch++) {
        process_channel_envelope(ch);
    }

    envelope_timer_count -= 1048576;
    timer100check++;
}

int ps_play_count = 0;

int timer_test = 0;

int timeramount = 6291;

/*
================
music4timer

The timer interrupt: plays the song's next notes when it is time
================
*/
int music4timer(int val)
{
    *T0_MODE |= 0x400;
    SYNC();

    alarm_count++;

    PS_play();

    timer100 += timeramount;

    if (timer100 > 0x8000) {
        timer100 &= 0x7FFF;
        process_envelopes();
        timer_test++;
    }

    return 1;
}

/*
================
music4vb
================
*/
int music4vb(int val)
{
    vb_count++;
    if (vb_count == 3000) {
        vb_count = 0;
        scePrintf("1MIN sc %d ac %d bt %d tc %d tt %d\n", second_count, alarm_count, counters[7],
                timer100check, timer_test);
        counters[7] = 0;
        alarm_count = 0;
        second_count++;
        timer100check = 0;
        timer_test = 0;
    }

    return 0;
}

/*
================
init_irq
================
*/
void init_irq(void)
{
    DisableIntc(9);
    AddIntcHandler(9, music4timer, 0);

    *T0_COMP = 17695;

    *T0_COUNT = 0;

    *T0_MODE = 449;

    SYNC();

    EnableIntc(9);

    set_bpm(130);
}

/*
================
init_audio_dma
================
*/
void init_audio_dma(void)
{
    audio_buffer = memalign(64, 0x4000);
    if (!audio_buffer) {
        scePrintf("failed to allocate buffer for audio playback!\n");
        while (1) {
        }
    }
    memset(audio_buffer, 0, 0x4000);
    comms_start_audio_dma((int) audio_buffer, 0x4000, 48000);
    return;
}

int sound_last_pos = 0;

/*
================
process_mix_buffers

Copies the mixed sound to its place in the ring buffer, in two parts at its end
================
*/
void process_mix_buffers(int audio_buf_pos, int nr)
{
    short *d;
    int x;
    short *fmix;
    int start1;
    int size1;
    int start2;
    int size2;

    fmix = fx_buffer[4];

    d = audio_buffer;
    x = audio_buf_pos;

    nr = MIN(0x2000, nr);

    if (audio_buf_pos + nr >= 0x2001) {
        start1 = audio_buf_pos;
        size1 = 0x2000 - audio_buf_pos;

        start2 = 0;
        size2 = nr - size1;

        memcpy(&d[start1], fx_buffer[4], size1 << 1);
        memcpy(&d[start2], size1 + fx_buffer[4], size2 << 1);
    } else {
        start1 = audio_buf_pos;
        size1 = nr;

        memcpy(&d[start1], fx_buffer[4], size1 << 1);
    }
}

int sound_mixer_last_status = 2;

/*
================
clear_audio_buffer
================
*/
void clear_audio_buffer(void)
{
    if (audio_buffer) {
        memset(audio_buffer, 0, 0x4000);
    }
}

/*
================
disable_sound_mixer
================
*/
void disable_sound_mixer(void)
{
    if (have_initialised_sound == 1) {
        if (sound_mixer_last_status == 1) {
            stop_all_channels();
            PS_stop_song();

            clear_fx_buffers(0x2000);

            clear_audio_buffer();

            comms_clear_iop_buffers();

            clear_comb_filters();

            scePrintf("start of sound mixer disable\n");
            sound_mixer_last_status = 2;
            disable_sound_driver = 1;
            comms_stop_audio_dma();
            scePrintf("sound mixer disabled\n");
        }
    }
}

int sound_driver_delay = 0;

/*
================
enable_sound_mixer
================
*/
void enable_sound_mixer(void)
{
    if (have_initialised_sound == 1) {
        if (sound_mixer_last_status == 2) {
            stop_all_channels();
            PS_stop_song();

            clear_fx_buffers(0x2000);

            clear_audio_buffer();

            comms_clear_iop_buffers();

            clear_comb_filters();

            scePrintf("start of sound mixer enable\n");
            sound_mixer_last_status = 1;
            disable_sound_driver = 0;
            sound_driver_delay = 0;
            sound_last_pos = 0;
            ctrl_first = 0;
            comms_start_audio_dma((int) audio_buffer, 0x4000, 48000);
            scePrintf("sound mixer enabled\n");
        }
    }
}

int SN_nr_to_mix = 0;

/*
================
ctrl_some
================
*/
void ctrl_some(void)
{
}

int sound_time = 0;

/*
================
ctrl_thread

The mixing thread: fills the ring buffer up to where the I/O processor is playing
================
*/
int ctrl_thread(void)
{
    while (1) {
        int nr;
        int x;

        if (ctrl_first) {
            int buffer_position;

            if (disable_sound_driver == 0) {
                buffer_position = comms_get_buffer_position();
                nr = buffer_position - sound_last_pos;
                if (nr < 0) {
                    nr = buffer_position - (sound_last_pos - 0x4000);
                }

                nr /= 2;
                g_numSamples = nr;
                x = sound_last_pos / 2;
                SN_nr_to_mix = nr;

                if (nr >= 2049) {
                    sound_last_pos = buffer_position;
                    continue;
                }

                clear_fx_buffers(nr);
                check_ctrl_sleep();
                if (channel_process_fn) {
                    channel_process_fn(nr, 0);
                }

                if (fx_chain_process_fn) {
                    fx_chain_process_fn(nr);
                }
                check_ctrl_sleep();
                process_mix_buffers(x, nr);
                check_ctrl_sleep();
                if (current_mode == 1) {
                    update_spectrum_buffer(fx_buffer[4], nr);
                }
                sound_last_pos = buffer_position;
            }
        }
        ctrl_first = 1;
        SleepThread();
    }
    return 0;
}

/*
================
init_ctrl_thread
================
*/
void init_ctrl_thread(void)
{
    static struct ThreadParam tp;

    ctrl_first = 0;

    tp.entry = ctrl_thread;
    tp.stack = ControlStack;
    tp.stackSize = 2048;
    tp.initPriority = 101;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    ControlThreadID = CreateThread(&tp);
    if (ControlThreadID < 0) {
        scePrintf("Failed to start Control Thread\n");
    } else {
        StartThread(ControlThreadID, NULL);
    }
}

/*
================
SimpleLoadFX

Sends a sound effect of the interface to the I/O processor
================
*/
void SimpleLoadFX(char *filename)
{
    int datasize;
    int readsize;
    char *data;

    readsize = WadPositionFile(0, filename);
    datasize = (readsize + 255) & ~0xFF;
    data = memalign(64, datasize);

    if (data) {
        memset(data, 0, datasize);

        WadReadFile(0, data, readsize);
        FlushCache(0);
        comms_send_vag_to_iop((int) (data + 48), datasize - 48);
        free(data);
    }
}

/*
================
InitSimpleFX
================
*/
void InitSimpleFX(void)
{
    SimpleLoadFX("ee/simplefx/cant.vag");
    SimpleLoadFX("ee/simplefx/click.vag");
    SimpleLoadFX("ee/simplefx/delriff.vag");
    SimpleLoadFX("ee/simplefx/dooff.vag");
    SimpleLoadFX("ee/simplefx/doon.vag");
    SimpleLoadFX("ee/simplefx/lckslid.vag");
    SimpleLoadFX("ee/simplefx/menuleft.vag");
    SimpleLoadFX("ee/simplefx/menurigh.vag");
    SimpleLoadFX("ee/simplefx/menusel.vag");
    SimpleLoadFX("ee/simplefx/message.vag");
    SimpleLoadFX("ee/simplefx/midc.vag");
    SimpleLoadFX("ee/simplefx/no.vag");
    SimpleLoadFX("ee/simplefx/qwerty.vag");
    SimpleLoadFX("ee/simplefx/rotdrum.vag");
    SimpleLoadFX("ee/simplefx/slidein.vag");
    SimpleLoadFX("ee/simplefx/slidout.vag");
    SimpleLoadFX("ee/simplefx/unslid.vag");
    SimpleLoadFX("ee/simplefx/yes.vag");
}

/*
================
InitSound

Starts everything that has to do with sound
================
*/
int InitSound(void)
{
    int i;
    static struct ThreadParam tp;

    tp.entry = comms_init;
    tp.stack = commsstack;
    tp.stackSize = 0x8000;
    tp.initPriority = 124;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    comms_thread_id = CreateThread(&tp);
    if (comms_thread_id < 0) {
        scePrintf("Failed to start comms init thread\n");
        return -1;
    }
    StartThread(comms_thread_id, NULL);

    for (i = 0; i < 10; i++) {
        sceGsSyncV(0);
    }

    channel_process_fn = process_channels;
    fx_chain_process_fn = process_fx_chain;

    DEBUG_ONLY();
    init_audio_dma();

    DEBUG_ONLY();
    initialise_fx();

    DEBUG_ONLY();
    init_channels();

    DEBUG_ONLY();
    PS_init();

    DEBUG_ONLY();
    init_irq();

    DEBUG_ONLY();
    init_ctrl_thread();

    DEBUG_ONLY();
    init_samples();

    DEBUG_ONLY();
    init_envelope();

    DEBUG_ONLY();
    init_track_envelopes();

    DEBUG_ONLY();
    new_bpm_vol_track_env(0, 1, 0x7FFF, 0x7FFF, 1, 0);
    new_bpm_vol_track_env(0, 1, 130, 130, 1, 1);

    DEBUG_ONLY();
    init_instruments();

    DEBUG_ONLY();
    InitNote();

    DEBUG_ONLY();
    init_riff();

    DEBUG_ONLY();
    init_song();

    scePrintf("-------| INITIALISING SOUND SYSTEM |-----------\n");

    have_initialised_sound = 1;
    sound_mixer_last_status = 1;

    InitSimpleFX();

    return 0;
}
