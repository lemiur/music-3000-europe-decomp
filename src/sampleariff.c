// sampleariff.c -- "sample a riff": records over the song and cuts the recording into a riff (mode 6). The part it
// shares with "hum a tune" is in humatune.c

#include "common.h"

enum {
    SAMPLER_LOOP_TOGGLE, SAMPLER_SAMPLE_RATE, SAMPLER_NORMALIZE, SAMPLER_VOL, SAMPLER_PITCH, SAMPLER_TUBE_VOL_1,
    SAMPLER_TUBE_VOL_2_1, SAMPLER_TUBE_VOL_2_2, SAMPLER_TUBE_VOL_2_3, SAMPLER_TUBE_VOL_2_4, SAMPLER_TUBE_VOL_2_5,
    SAMPLER_TUBE_VOL_2_6, SAMPLER_TUBE_VOL_2_7, SAMPLER_TUBE_VOL_2_8, SAMPLER_TUBE_VOL_2_9, SAMPLER_TUBE_VOL_2_10,
    SAMPLER_TUBE_VOL_3, SAMPLER_TUBE_PITCH_1, SAMPLER_TUBE_PITCH_2_1, SAMPLER_TUBE_PITCH_2_2, SAMPLER_TUBE_PITCH_2_3,
    SAMPLER_TUBE_PITCH_2_4, SAMPLER_TUBE_PITCH_2_5, SAMPLER_TUBE_PITCH_2_6, SAMPLER_TUBE_PITCH_2_7,
    SAMPLER_TUBE_PITCH_2_8, SAMPLER_TUBE_PITCH_2_9, SAMPLER_TUBE_PITCH_2_10, SAMPLER_TUBE_PITCH_3,
    NUM_SAMPLER_SPECIFIC_ICONS
};
enum {
    SAMPLE_RATE_48,
    SAMPLE_RATE_24,
    SAMPLE_RATE_12,
    SAMPLE_RATE_6,
    NUM_SAMPLE_RATES
};

const XY_ETC sampler_vol_slider_xyetc[3] = {
    { 239, 289, 40, 223, 255, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0164 },
    { 313, 289, 40, 223, 255, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0165 },
    { 247, 289, 40, 223, 255, ICON_HUM_SCROLLBAR, TOOL_TIP_0166 }
};
const XY_ETC sampler_pitch_slider_xyetc[3] = {
    { 358, 289, 40, 223, 255, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0167 },
    { 432, 289, 40, 223, 255, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0168 },
    { 442, 289, 40, 223, 255, ICON_HUM_SCROLLBAR, TOOL_TIP_0169 }
};
const XY_ETC sampler_specific_icon_xyetc[NUM_SAMPLER_SPECIFIC_ICONS] = {
    { 255, 229, 40, 223, 255, ICON_SAMPLE_LOOP, TOOL_TIP_0161 },
    { 302, 229, 40, 223, 255, ICON_SAMPLE_RATE48, TOOL_TIP_0162 },
    { 349, 229, 40, 223, 255, ICON_SAMPLE_NORMALIZE, TOOL_TIP_0163 },
    { 217, 293, 40, 223, 255, ICON_HUM_VOLUME, NO_MESSAGE },
    { 340, 292, 40, 223, 255, ICON_SAMPLE_PITCH, NO_MESSAGE },
    { 214, 287, 40, 223, 255, ICON_HUM_SMALLTUBELEFT, NO_MESSAGE },
    { 222, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 232, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 242, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 252, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 262, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 272, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 282, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 292, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 302, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 312, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 322, 287, 40, 223, 255, ICON_HUM_SMALLTUBERIGHT, NO_MESSAGE },
    { 334, 287, 40, 223, 255, ICON_HUM_SMALLTUBELEFT, NO_MESSAGE },
    { 342, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 352, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 362, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 372, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 382, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 392, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 402, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 412, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 422, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 432, 287, 40, 223, 255, ICON_HUM_SMALLTUBEMID, NO_MESSAGE },
    { 442, 287, 40, 223, 255, ICON_HUM_SMALLTUBERIGHT, NO_MESSAGE }
};
int sample_rate = 0;
static int start_end_buttons_width_height = 30;
short *undo_sample_buffer_48khz = NULL;
short *undo_sample_buffer_other_rate = NULL;
int sampler_vol_slider = -1;
int sampler_pitch_slider = -1;
static int sampler_specific_icon_id[NUM_SAMPLER_SPECIFIC_ICONS];
static int sampler_sliding;
static BUTTON *sampler_buttons[NUM_SAMPLER_SPECIFIC_ICONS];
static int sampler_buttons_cursor_over[NUM_SAMPLER_SPECIFIC_ICONS];
static int sampler_x_offset;
static int sampler_y_offset;
static int sampler_z_offset;
static TRI_LIST_TEX *start_end_tri[2];
static BUTTON *start_end_buttons[2];
static int start_end_buttons_cursor_over[2];
static VRAM_ALLOCATION start_end_gfx;
int undo_sample_size_48khz;
int undo_sample_size_other_rate;

/*
================
get_sample_rate_button
================
*/
BUTTON *get_sample_rate_button(void)
{
    return sampler_buttons[1];
}

/*
================
get_maximize_button
================
*/
BUTTON *get_maximize_button(void)
{
    return sampler_buttons[2];
}

/*
================
samplea_change_sample_rate

Makes the copy of the recording in a lower rate: 0 is 48,000, each further step half of it
================
*/
void samplea_change_sample_rate(int sampling_rate, int riff_nr)
{
    int rate;

    if (sampling_rate == 0) {
        rate = 48000;
    } else if (sampling_rate == 1) {
        rate = 24000;
    } else if (sampling_rate == 2) {
        rate = 12000;
    } else if (sampling_rate == 3) {
        rate = 6000;
    }

    if (sampling_rate) {
        hummed_riff[riff_nr].sample_size[1] = get_new_size(hummed_riff[riff_nr].sample_size[0], 48000, rate);

        hummed_riff[riff_nr].sample_data[1] = NMF_alloc(hummed_riff[riff_nr].sample_size[1] * 2, 1,
                &hummed_riff[riff_nr].sample_data[1]);
        if (!hummed_riff[riff_nr].sample_data[1]) {
            Create_Message2(0, LANG_HUMA_OUT_OF_MEM, 1, 1, 0, NULL, NULL);
            hummed_riff[riff_nr].sample_size[1] = 0;
            rate = 48000;
        } else {
            convert_sample_rate(hummed_riff[riff_nr].sample_data[0], hummed_riff[riff_nr].sample_data[1],
                    hummed_riff[riff_nr].sample_size[0], 48000, rate);
        }
    }

    hummed_riff[riff_nr].sample_rate = rate;
}

/*
================
undo_redo_huma_start_end
================
*/
int undo_redo_huma_start_end(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b, hummed_riff[b].start_end[a], 0, 0, 0, undo_redo_huma_start_end, NULL, NULL, NULL);

    hummed_riff[b].start_end[a] = c;

    return 0;
}

/*
================
undo_redo_huma_normalize_destroy
================
*/
int undo_redo_huma_normalize_destroy(void)
{
    if (undo_sample_buffer_48khz) {
        NMF_free(undo_sample_buffer_48khz);
        undo_sample_buffer_48khz = NULL;
        undo_sample_size_48khz = 0;
    }
    if (undo_sample_buffer_other_rate) {
        NMF_free(undo_sample_buffer_other_rate);
        undo_sample_buffer_other_rate = NULL;
        undo_sample_size_other_rate = 0;
    }
    return 0;
}

/*
================
undo_redo_huma_normalize

Exchanges the recording with the copy from before it was normalised
================
*/
int undo_redo_huma_normalize(int a, int b, int c, int d, int e, int f)
{
    short *sample_buffer_48khz;
    short *sample_buffer_other_rate;

    undoredo_add_item(2, a, 0, 0, 0, 0, 0, undo_redo_huma_normalize, NULL, NULL, NULL);

    sample_buffer_48khz = hummed_riff[a].sample_data[0];
    NMF_update_ptr(hummed_riff[a].sample_data[0], &sample_buffer_48khz);

    hummed_riff[a].sample_data[0] = undo_sample_buffer_48khz;
    NMF_update_ptr(undo_sample_buffer_48khz, &hummed_riff[a].sample_data);

    undo_sample_buffer_48khz = sample_buffer_48khz;
    NMF_update_ptr(sample_buffer_48khz, &undo_sample_buffer_48khz);

    if (undo_sample_buffer_other_rate) {
        sample_buffer_other_rate = hummed_riff[a].sample_data[1];
        NMF_update_ptr(hummed_riff[a].sample_data[1], &sample_buffer_other_rate);
        hummed_riff[a].sample_data[1] = undo_sample_buffer_other_rate;
        NMF_update_ptr(undo_sample_buffer_other_rate, &hummed_riff[a].sample_data[1]);
        undo_sample_buffer_other_rate = sample_buffer_other_rate;
        NMF_update_ptr(sample_buffer_other_rate, &undo_sample_buffer_other_rate);
    }

    return 0;
}

/*
================
undo_redo_huma_change_sample_rate
================
*/
int undo_redo_huma_change_sample_rate(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, sample_rate, 0, 0, 0, 0, undo_redo_huma_change_sample_rate, NULL, NULL, NULL);

    if (hummed_riff[a].sample_data[0]) {
        if (hummed_riff[a].sample_data[1]) {
            NMF_free(hummed_riff[a].sample_data[1]);
            hummed_riff[a].sample_data[1] = NULL;
            hummed_riff[a].sample_size[1] = 0;
        }

        samplea_change_sample_rate(b, a);
    }

    return 0;
}

/*
================
sample_a_riff_loop

One frame of the editor
================
*/
int sample_a_riff_loop(void)
{
    if (sampler_sliding == 0) {
        huma_samplera_render(sampler_x_offset, sampler_y_offset, sampler_z_offset);
        samplea_render_specific(sampler_x_offset, sampler_y_offset, sampler_z_offset);
        samplea_start_end_markers_render(sampler_x_offset, sampler_y_offset);

        if (sampler_init == 0) {
            sampler_init = -1;
            if (huma_samplea_start_sampler() == -1) {
                return -1;
            }
            sampler_init = 1;
        } else if (sampler_init == 1) {
            if (usb_plugged_in == 0) {
                callback_nousb();
                usb_message_active = Create_Message2(0, LANG_HUMA_PLUG_IN_USB, 2, 1, 0, NULL, NULL);
            }
            sampler_init = 2;
        }
        if (huma_mode == HUMA_MODE_START_MOVE || huma_mode == HUMA_MODE_END_MOVE) {
            samplea_start_end_markers_move();
        } else if (huma_mode == HUMA_MODE_MAIN) {
            if (!IsQwertyActive()) {
                samplea_process_buttons();
            }
        } else if (huma_mode == HUMA_MODE_RECORDING) {
            if (*controller1.ONaction_btn) {
                huma_stop_recording();
            }
        }
    }

    homo_sampler_control_loop();

    sampler_sliding = 0;

    if (huma_samplea_playing == 1) {
        int flags = get_channel_status(huma_play_channel);

        if (!(flags & 4)) {
            scePrintf("sampleariff.c line %d\n", 364);
            huma_sampler_stop_playback();
        }
    }
    return 1;
}

/*
================
sampler_vol_slider_callback

Only the first frame of a slider's movement goes into the undo buffer
================
*/
void sampler_vol_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, hummed_riff[current_hummed_riff].volume, current_hummed_riff, 0, 0, 0, 0,
                undo_redo_huma_volume, NULL, NULL, NULL);
    }

    hummed_riff[current_hummed_riff].volume = value;
}

/*
================
sampler_pitch_slider_callback
================
*/
void sampler_pitch_slider_callback(int value)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    if (logit) {
        reset_undo_buffer();
        undoredo_add_item(2, hummed_riff[current_hummed_riff].octave_pitch, current_hummed_riff, 0, 0, 0, 0,
                undo_redo_huma_octave, NULL, NULL, NULL);
    }

    hummed_riff[current_hummed_riff].octave_pitch = value + 100;
}

/*
================
sample_a_riff_init
================
*/
void sample_a_riff_init(struct _BUTTON_ *btn)
{
    int c1;

    if (!modecontrol_change_mode(6)) {
        return;
    }
    huma_samplea_init();

    for (c1 = 0; c1 < NUM_SAMPLER_SPECIFIC_ICONS; c1++) {
        sampler_specific_icon_id[c1] = BF_IconPrint(sampler_specific_icon_xyetc[c1].icon, 0, 0, 0,
                sampler_specific_icon_xyetc[c1].r | (sampler_specific_icon_xyetc[c1].g << 8)
                | (sampler_specific_icon_xyetc[c1].b << 16) | 0x80000000, 0);
    }

    for (c1 = 0; c1 < 3; c1++) {
        int width;
        int height;

        BF_IconGetSize(sampler_specific_icon_xyetc[c1].icon, &width, &height);

        sampler_buttons[c1] = Create_Button(sampler_specific_icon_xyetc[c1].x, sampler_specific_icon_xyetc[c1].y, width,
                height, click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                sampler_specific_icon_xyetc[c1].tooltip);

        sampler_buttons[c1]->data_store = &sampler_buttons_cursor_over[c1];
        sampler_buttons_cursor_over[c1] = 0;
    }

    sampler_vol_slider = create_slider(sampler_vol_slider_xyetc[0].x, sampler_vol_slider_xyetc[0].y,
            sampler_vol_slider_xyetc[1].x, sampler_vol_slider_xyetc[0].y, 1700, 0, 0, 100,
            hummed_riff[current_hummed_riff].volume, sampler_vol_slider_callback, sampler_vol_slider_xyetc[0].icon,
            sampler_vol_slider_xyetc[0].tooltip, sampler_vol_slider_xyetc[1].icon, sampler_vol_slider_xyetc[1].tooltip,
            sampler_vol_slider_xyetc[2].icon, sampler_vol_slider_xyetc[2].tooltip, 3);

    sampler_pitch_slider = create_slider(sampler_pitch_slider_xyetc[0].x, sampler_pitch_slider_xyetc[0].y,
            sampler_pitch_slider_xyetc[1].x, sampler_pitch_slider_xyetc[0].y, 1700, 0, -100, 100,
            hummed_riff[current_hummed_riff].octave_pitch - 100, sampler_pitch_slider_callback,
            sampler_pitch_slider_xyetc[0].icon, sampler_pitch_slider_xyetc[0].tooltip,
            sampler_pitch_slider_xyetc[1].icon, sampler_pitch_slider_xyetc[1].tooltip,
            sampler_pitch_slider_xyetc[2].icon, sampler_pitch_slider_xyetc[2].tooltip, 1);

    samplea_start_end_markers_init();

    huma_mode = HUMA_MODE_MAIN;

    ToolTip_SetMode(2, 5);
}

/*
================
sample_a_riff_close
================
*/
int sample_a_riff_close(void)
{
    int c1;
    int c2;

    scePrintf("closing sample a riff\n");
    huma_samplea_destroy();

    for (c1 = 0; c1 < NUM_SAMPLER_SPECIFIC_ICONS; c1++) {
        BF_IconUnPrint(&sampler_specific_icon_id[c1]);
    }
    for (c1 = 0; c1 < NUM_SAMPLER_SPECIFIC_ICONS; c1++) {
        Destroy_Button(sampler_buttons[c1]);
        sampler_buttons[c1] = NULL;
    }

    samplea_start_end_markers_destroy();

    for (c1 = 0; c1 < 8; c1++) {
        for (c2 = 0; c2 < 2; c2++) {
            if (hummed_riff[c1].sample_data[c2]) {
                NMF_free(hummed_riff[c1].sample_data[c2]);
                hummed_riff[c1].sample_data[c2] = NULL;
                hummed_riff[c1].sample_size[c2] = 0;
            }
        }
    }

    if (usb_or_cd == 0) {
        comms_usbsampler_close();
    }

    NMF_free(hum_sample_data);
    hum_sample_data = NULL;

    enable_sound_mixer();

    trackedit_show_song_name();

    destroy_slider(&sampler_vol_slider);
    destroy_slider(&sampler_pitch_slider);
    undo_redo_huma_normalize_destroy();
    return 1;
}

/*
================
sample_a_riff_can_close
================
*/
int sample_a_riff_can_close(void)
{
    return 1;
}

/*
================
sample_a_riff_xyzaoffset

Draws the editor at another place while it slides in or out
================
*/
int sample_a_riff_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    sampler_sliding = 1;

    sampler_x_offset = x;
    sampler_y_offset = y;
    sampler_z_offset = z;
    huma_alpha = 128;

    set_slider_pos(sampler_vol_slider, x + sampler_vol_slider_xyetc[0].x, y + sampler_vol_slider_xyetc[0].y,
            x + sampler_vol_slider_xyetc[1].x, y + sampler_vol_slider_xyetc[1].y);
    set_slider_pos(sampler_pitch_slider, x + sampler_pitch_slider_xyetc[0].x, y + sampler_pitch_slider_xyetc[0].y,
            x + sampler_pitch_slider_xyetc[1].x, y + sampler_pitch_slider_xyetc[1].y);
    if (new_mode && mode_coordinates[new_mode].scroll_out_count == 0) {
        return 1;
    }
    if (alpha) {
        huma_samplera_render(sampler_x_offset, sampler_y_offset, sampler_z_offset);
        samplea_render_specific(sampler_x_offset, sampler_y_offset, sampler_z_offset);
        samplea_start_end_markers_render(sampler_x_offset, sampler_y_offset);
    }
    instrument_list_alpha = alpha;

    return 1;
}

/*
================
samplea_process_buttons
================
*/
void samplea_process_buttons(void)
{
    int c1;

    huma_samplea_process_buttons();

    for (c1 = 0; c1 < 3; c1++) {
        if (hummed_riff[current_hummed_riff].riff.nr_bars) {
            Process_Button(sampler_buttons[c1]);
        }
    }
    if (hummed_riff[current_hummed_riff].sample_data[0]) {
        for (c1 = 0; c1 < 2; c1++) {
            Process_Button(start_end_buttons[c1]);
        }
    }
    if (message_active == 0) {
        if (hummed_riff[current_hummed_riff].riff.nr_bars) {
            if (*controller1.ONaction_btn) {
                scePrintf("sampleariff.c line %d\n", 580);
                huma_sampler_stop_playback();
                if (sampler_buttons_cursor_over[SAMPLER_SAMPLE_RATE]) {
                    if (hummed_riff[current_hummed_riff].sample_data[0]) {
                        reset_undo_buffer();
                        undoredo_add_item(2, current_hummed_riff, sample_rate, 0, 0, 0, 0,
                                undo_redo_huma_change_sample_rate, NULL, NULL, NULL);

                        sample_rate++;
                        if (sample_rate >= 4) {
                            sample_rate = 0;
                        }

                        if (hummed_riff[current_hummed_riff].sample_data[0]) {
                            if (hummed_riff[current_hummed_riff].sample_data[1]) {
                                NMF_free(hummed_riff[current_hummed_riff].sample_data[1]);
                                hummed_riff[current_hummed_riff].sample_data[1] = NULL;
                                hummed_riff[current_hummed_riff].sample_size[1] = 0;
                            }

                            samplea_change_sample_rate(sample_rate, current_hummed_riff);
                        }
                    }
                }

                if (sampler_buttons_cursor_over[SAMPLER_LOOP_TOGGLE]) {
                    hummed_riff[current_hummed_riff].loop = !hummed_riff[current_hummed_riff].loop;
                }

                if (sampler_buttons_cursor_over[SAMPLER_NORMALIZE]) {
                    SE_RETURN se_new_sample;

                    reset_undo_buffer();
                    undoredo_add_item(2, current_hummed_riff, 0, 0, 0, 0, 0, undo_redo_huma_normalize,
                            NULL, NULL, NULL);

                    undo_redo_huma_normalize_destroy();

                    if (hummed_riff[current_hummed_riff].sample_data[1]) {
                        undo_sample_buffer_other_rate = hummed_riff[current_hummed_riff].sample_data[1];
                        NMF_update_ptr(hummed_riff[current_hummed_riff].sample_data[1], &undo_sample_buffer_other_rate);
                        undo_sample_size_other_rate = hummed_riff[current_hummed_riff].sample_size[1];

                        hummed_riff[current_hummed_riff].sample_data[1] = NULL;
                        hummed_riff[current_hummed_riff].sample_size[1] = 0;
                    }

                    if (SE_normalise(&se_new_sample, hummed_riff[current_hummed_riff].sample_data[0],
                            hummed_riff[current_hummed_riff].sample_size[0], 0,
                            hummed_riff[current_hummed_riff].sample_size[0])) {
                        undo_sample_buffer_48khz = hummed_riff[current_hummed_riff].sample_data[0];
                        NMF_update_ptr(hummed_riff[current_hummed_riff].sample_data[0], &undo_sample_buffer_48khz);

                        undo_sample_size_48khz = hummed_riff[current_hummed_riff].sample_size[0];

                        hummed_riff[current_hummed_riff].sample_data[0] = se_new_sample.sample;

                        NMF_update_ptr(se_new_sample.sample, &hummed_riff[current_hummed_riff].sample_data);

                        samplea_change_sample_rate(sample_rate, current_hummed_riff);
                    } else {
                        reset_undo_buffer();
                    }
                }
                if (start_end_buttons_cursor_over[0]) {
                    reset_undo_buffer();
                    undoredo_add_item(2, 0, current_hummed_riff, hummed_riff[current_hummed_riff].start_end[0], 0, 0, 0,
                            undo_redo_huma_start_end, NULL, NULL, NULL);

                    huma_mode = HUMA_MODE_START_MOVE;
                }
                if (start_end_buttons_cursor_over[1]) {
                    reset_undo_buffer();
                    undoredo_add_item(2, 1, current_hummed_riff, hummed_riff[current_hummed_riff].start_end[1], 0, 0, 0,
                            undo_redo_huma_start_end, NULL, NULL, NULL);

                    huma_mode = HUMA_MODE_END_MOVE;
                }
            }
        }
    }
}

/*
================
samplea_render_specific
================
*/
void samplea_render_specific(int x_offset, int y_offset, int z_offset)
{
    int c1;

    for (c1 = 0; c1 < NUM_SAMPLER_SPECIFIC_ICONS; c1++) {
        BF_IconEditXYZ(sampler_specific_icon_id[c1], sampler_specific_icon_xyetc[c1].x + x_offset,
                sampler_specific_icon_xyetc[c1].y + y_offset, z_offset, 0);
    }

    if (hummed_riff[current_hummed_riff].sample_rate == 48000) {
        sample_rate = 0;
    } else if (hummed_riff[current_hummed_riff].sample_rate == 24000) {
        sample_rate = 1;
    } else if (hummed_riff[current_hummed_riff].sample_rate == 12000) {
        sample_rate = 2;
    } else if (hummed_riff[current_hummed_riff].sample_rate == 6000) {
        sample_rate = 3;
    }
    BF_IconEditIcon(sampler_specific_icon_id[SAMPLER_SAMPLE_RATE], sample_rate + ICON_SAMPLE_RATE48);

    sampler_alpha_out_buttons();
}

/*
================
sampler_alpha_out_buttons

Half transparent while there is no recording
================
*/
void sampler_alpha_out_buttons(void)
{
    int c1;
    int alpha;

    if (hummed_riff[current_hummed_riff].riff.nr_bars) {
        alpha = huma_alpha;
        set_slider_enabledyn(sampler_vol_slider, 1);
        set_slider_enabledyn(sampler_pitch_slider, 1);
    } else {
        alpha = huma_alpha / 2;
        set_slider_enabledyn(sampler_vol_slider, 0);
        set_slider_enabledyn(sampler_pitch_slider, 0);
    }

    for (c1 = 3; c1 < 5; c1++) {
        BF_IconEditRGBA(sampler_specific_icon_id[c1],
                sampler_specific_icon_xyetc[c1].r | (sampler_specific_icon_xyetc[c1].g << 8)
                | (sampler_specific_icon_xyetc[c1].b << 16) | (alpha << 24));
    }

    BF_IconEditRGBA(sampler_specific_icon_id[SAMPLER_SAMPLE_RATE],
            sampler_specific_icon_xyetc[SAMPLER_SAMPLE_RATE].r
            | (sampler_specific_icon_xyetc[SAMPLER_SAMPLE_RATE].g << 8)
            | (sampler_specific_icon_xyetc[SAMPLER_SAMPLE_RATE].b << 16) | (alpha << 24));

    BF_IconEditRGBA(sampler_specific_icon_id[SAMPLER_LOOP_TOGGLE],
            sampler_specific_icon_xyetc[SAMPLER_LOOP_TOGGLE].r
            | (sampler_specific_icon_xyetc[SAMPLER_LOOP_TOGGLE].g << 8)
            | (sampler_specific_icon_xyetc[SAMPLER_LOOP_TOGGLE].b << 16)
            | ((alpha / 2 + alpha / 2 * hummed_riff[current_hummed_riff].loop) << 24));

    BF_IconEditRGBA(sampler_specific_icon_id[SAMPLER_NORMALIZE],
            sampler_specific_icon_xyetc[SAMPLER_NORMALIZE].r | (sampler_specific_icon_xyetc[SAMPLER_NORMALIZE].g << 8)
            | (sampler_specific_icon_xyetc[SAMPLER_NORMALIZE].b << 16) | (alpha << 24));
}

int start_end_markers_tool_tip[] = { TOOL_TIP_0170, TOOL_TIP_0171 };

/*
================
samplea_start_end_markers_pulse
================
*/
int samplea_start_end_markers_pulse(void)
{
    static float pulse_counter = 0.0f;
    int alpha = (int) (sinf(pulse_counter) * 32.0f + 96.0f);

    pulse_counter += 0.1;
    return alpha;
}

/*
================
samplea_start_end_markers_init

The start and end markers are two triangles each, with a picture of 32 by 44 pixels
================
*/
void samplea_start_end_markers_init(void)
{
    int c1;

    load_image(&start_end_gfx, "ee/Interface/BaseTex/sampletags.tm2", 2, NORM_PREP);

    for (c1 = 0; c1 < 2; c1++) {
        start_end_tri[c1] = create_tri_list_tex(&start_end_gfx.TIM2, 2);

        start_end_buttons[c1] = Create_Button(0, 0, start_end_buttons_width_height, start_end_buttons_width_height,
                click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL, start_end_markers_tool_tip[c1]);

        start_end_buttons[c1]->data_store = &start_end_buttons_cursor_over[c1];
        start_end_buttons_cursor_over[c1] = 0;
    }

    *(long *) &start_end_tri[0]->tri_set->tri_list[0].uv1 = 0;
    *(long *) &start_end_tri[0]->tri_set->tri_list[0].uv2 = 0x2C00000;
    *(long *) &start_end_tri[0]->tri_set->tri_list[0].uv3 = 0x2C00200;
    *(long *) &start_end_tri[0]->tri_set->tri_list[1].uv1 = 0;
    *(long *) &start_end_tri[0]->tri_set->tri_list[1].uv2 = 512;
    *(long *) &start_end_tri[0]->tri_set->tri_list[1].uv3 = 0x2C00200;

    *(long *) &start_end_tri[1]->tri_set->tri_list[0].uv1 = 512;
    *(long *) &start_end_tri[1]->tri_set->tri_list[0].uv2 = 0x2C00200;
    *(long *) &start_end_tri[1]->tri_set->tri_list[0].uv3 = 0x2C00400;
    *(long *) &start_end_tri[1]->tri_set->tri_list[1].uv1 = 512;
    *(long *) &start_end_tri[1]->tri_set->tri_list[1].uv2 = 1024;
    *(long *) &start_end_tri[1]->tri_set->tri_list[1].uv3 = 0x2C00400;
}

/*
================
samplea_start_end_markers_render

Draws the markers on the dial, turned to the place in the riff that they mark
================
*/
void samplea_start_end_markers_render(int x, int y)
{
    int c1;
    int alpha;
    int icon_width_x;
    int icon_width_y;
    float start_end_angles[2];
    float *angle;
    TRI_LIST_TEX *pTris[2];
    sceVu0FMATRIX MatZ;
    sceVu0FVECTOR point;
    sceVu0FVECTOR origin;
    sceVu0FVECTOR local;
    int height;
    int width;

    height = 44;
    width = 21;

    start_end_angles[0] = hummed_riff[current_hummed_riff].start_end[0] * 3.1415927f * 0.0078125f;
    start_end_angles[1] = hummed_riff[current_hummed_riff].start_end[1] * 3.1415927f * 0.0078125f;
    angle = start_end_angles;

    BF_IconGetSize(huma_icon_xyetc[0].icon, &icon_width_x, &icon_width_y);
    origin[0] = icon_width_x / 2 + huma_icon_xyetc[0].x + 3;
    origin[1] = icon_width_y / 2 + huma_icon_xyetc[0].y;
    local[0] = 3.0f;
    local[1] = -72.0f;

    for (c1 = 0; c1 < 2; c1++) {
        if (!hummed_riff[current_hummed_riff].sample_data[0]) {
            alpha = 0;
        } else if ((huma_mode == HUMA_MODE_START_MOVE && c1 == 0) || (huma_mode == HUMA_MODE_END_MOVE && c1 == 1)) {
            alpha = samplea_start_end_markers_pulse();
        } else {
            alpha = huma_alpha;
        }
        pTris[c1] = start_end_tri[c1];
        *(int *) &pTris[c1]->tri_set->tri_list[0].rgb  = (alpha << 24) | 0xFFFFFF;
        *(int *) &pTris[c1]->tri_set->tri_list[1].rgb = (alpha << 24) | 0xFFFFFF;

        sceVu0UnitMatrix(MatZ);
        sceVu0RotMatrixZ(MatZ, MatZ, angle[c1]);

        point[0] = local[0] - width / 2;
        point[1] = local[1] - height / 2;
        point[2] = sampler_z_offset + 5;
        point[3] = 1.0f;
        sceVu0ApplyMatrix(point, MatZ, point);
        pTris[c1]->tri_set->tri_list[0].xyz1.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz1.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz1.z = (unsigned int) point[2];
        pTris[c1]->tri_set->tri_list[1].xyz1.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[1].xyz1.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[1].xyz1.z = (unsigned int) point[2];

        point[0] = local[0] - width / 2;
        point[1] = local[1] + height / 2;
        point[2] = sampler_z_offset + 5;
        point[3] = 1.0f;
        sceVu0ApplyMatrix(point, MatZ, point);
        pTris[c1]->tri_set->tri_list[0].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz2.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz2.z = (unsigned int) point[2];

        point[0] = local[0] + width / 2;
        point[1] = local[1] + height / 2;
        point[2] = sampler_z_offset + 5;
        point[3] = 1.0f;
        sceVu0ApplyMatrix(point, MatZ, point);
        pTris[c1]->tri_set->tri_list[0].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[0].xyz3.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[0].xyz3.z = (unsigned int) point[2];
        pTris[c1]->tri_set->tri_list[1].xyz3.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[1].xyz3.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[1].xyz3.z = (unsigned int) point[2];

        point[0] = local[0] + width / 2;
        point[1] = local[1] - height / 2;
        point[2] = sampler_z_offset + 5;
        point[3] = 1.0f;
        sceVu0ApplyMatrix(point, MatZ, point);
        pTris[c1]->tri_set->tri_list[1].xyz2.x = (((int) point[0] + (int) origin[0] + x) << 4) + 27648;
        pTris[c1]->tri_set->tri_list[1].xyz2.y = (((int) point[1] + (int) origin[1] + y) << 4) + 28672;
        pTris[c1]->tri_set->tri_list[1].xyz2.z = (unsigned int) point[2];

        render_tri_list_tex(pTris[c1]);

        point[0] = local[0] - 4.0f;
        point[1] = local[1] + (c1 ? 15.0f : -15.0f);
        point[2] = sampler_z_offset + 5;
        point[3] = 1.0f;
        sceVu0ApplyMatrix(point, MatZ, point);
        Change_Button_Parameters(start_end_buttons[c1],
                (int) (point[0] + origin[0] - start_end_buttons_width_height / 2 + x),
                (int) (point[1] + origin[1] - start_end_buttons_width_height / 2 + y), start_end_buttons_width_height,
                start_end_buttons_width_height, NULL, NULL, set_cursor_over, reset_cursor_over, 1, NULL);

        if ((huma_mode == HUMA_MODE_START_MOVE && c1 == 0) || (huma_mode == HUMA_MODE_END_MOVE && c1 == 1)) {
            set_pointer_bounds((int) (point[0] + origin[0] + x) << 4, (int) (point[1] + origin[1] + y) << 4,
                    (int) (point[0] + origin[0] + x) << 4, (int) (point[1] + origin[1] + y) << 4);
        }
    }
}

/*
================
samplea_start_end_markers_move

Moves a marker with the stick, faster the further it is pushed. The start stays in front of the end
================
*/
void samplea_start_end_markers_move(void)
{
    int y = *controller1.pointer_y - 128;

    if (*controller1.ONaccept_btn || *controller1.ONaction_btn) {
        huma_mode = HUMA_MODE_MAIN;
        set_pointer_bounds_to_default();
    } else if (huma_mode == HUMA_MODE_START_MOVE) {
        if (y >= 36) {
            hummed_riff[current_hummed_riff].start_end[0] += y >> 5;
            if (hummed_riff[current_hummed_riff].start_end[0] >= hummed_riff[current_hummed_riff].start_end[1] - 1) {
                hummed_riff[current_hummed_riff].start_end[0] = hummed_riff[current_hummed_riff].start_end[1] - 1;
            }
        }
        if (y < -35) {
            hummed_riff[current_hummed_riff].start_end[0] -= abs(y) >> 5;
            if (hummed_riff[current_hummed_riff].start_end[0] < 0) {
                hummed_riff[current_hummed_riff].start_end[0] = 0;
            }
        }
    } else if (huma_mode == HUMA_MODE_END_MOVE) {
        if (y >= 36) {
            hummed_riff[current_hummed_riff].start_end[1] += y >> 5;
            if (hummed_riff[current_hummed_riff].start_end[1] > hummed_riff[current_hummed_riff].riff.nr_bars * 16) {
                hummed_riff[current_hummed_riff].start_end[1] = hummed_riff[current_hummed_riff].riff.nr_bars * 16;
            }
        }
        if (y < -35) {
            hummed_riff[current_hummed_riff].start_end[1] -= abs(y) >> 5;
            if (hummed_riff[current_hummed_riff].start_end[1] <= hummed_riff[current_hummed_riff].start_end[0] + 1) {
                hummed_riff[current_hummed_riff].start_end[1] = hummed_riff[current_hummed_riff].start_end[0] + 1;
            }
        }
    }
    if (controller1.ONStart) {
        scePrintf("Pressed START!!\n");
        huma_sampler_start_playback();
        controller1.ONStart = 0;
    }
}

/*
================
samplea_start_end_markers_destroy
================
*/
void samplea_start_end_markers_destroy(void)
{
    int c1;

    free_vram_allocation(&start_end_gfx);
    for (c1 = 0; c1 < 2; c1++) {
        Destroy_Button(start_end_buttons[c1]);
        start_end_buttons[c1] = NULL;
        free_tri_list_tex(start_end_tri[c1]);
    }
}
