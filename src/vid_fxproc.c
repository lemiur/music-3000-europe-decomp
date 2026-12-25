// vid_fxproc.c -- the video effects: works out their parameters for each frame, and draws the effects over the whole
// picture An effect riff has a set of parameters for each of the four layers. Each is a slider's value, moved by a
// wave, by the drums or by an instrument, and a fade to colours along an envelope.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define SCE_GS_CLAMP_1      0x08
#define SCE_GS_TEST_1       0x47
#define SCE_GS_ZBUF_1       0x4E

VID_Z_RANGE video_z_range[4] = {
    { 4000, 7500 },
    { 8000, 11500 },
    { 12000, 15500 },
    { 16000, 19500 }
};
int FX_video_mode = 1;
int g_bDoGlobalFX = 0;
int g_bPrevGlobalFX = 0;
VID_PARAMETER_RULES parameter_rules[] = {
    { 0, 1, 1, 1, 1, 0, -1 },
    { 1, 1, 1, 1, 1, 1, -1 },
    { 2, 1, 1, 1, 1, 2, -1 },
    { 3, 2, 2, 2, 2, 3, 4 },
    { 4, 2, 2, 2, 2, 5, 6 },
    { 5, 2, 2, 2, 2, 7, 8 },
    { 6, 2, 2, 2, 2, 9, 10 },
    { 7, 1, 1, 1, 1, 11, -1 },
    { 8, 1, 1, 1, 1, 12, -1 },
    { 9, 2, 2, 2, 2, 13, 14 }
};
VID_CONSTRAINTS vid_constraints[15] = {
    { 128.0f, 128.0f, 0.0f, 255.0f },
    { 128.0f, 128.0f, 0.0f, 255.0f },
    { 128.0f, 128.0f, 0.0f, 255.0f },
    { 640.0f, 0.0f, -640.0f, 640.0f },
    { 480.0f, 0.0f, -480.0f, 480.0f },
    { 160.0f, 160.0f, 160.0f, 320.0f },
    { 120.0f, 120.0f, 120.0f, 240.0f },
    { 16.0f, 0.0f, 0.0f, 10.0f },
    { 16.0f, 0.0f, 0.0f, 10.0f },
    { 2560.0f, 0.0f, 16.0f, 2560.0f },
    { 1920.0f, 0.0f, 16.0f, 2560.0f },
    { 360.0f, 0.0f, -360.0f, 360.0f },
    { 128.0f, 128.0f, 0.0f, 255.0f },
    { 128.0f, 0.0f, 0.0f, 255.0f },
    { 128.0f, 0.0f, 0.0f, 255.0f }
};
VID_SLIDER_VALUES vid_slider_default_values[10] = {
    { 0, 128.0f, 0.0f },
    { 1, 128.0f, 0.0f },
    { 2, 128.0f, 0.0f },
    { 3, 0.0f, 0.0f },
    { 4, 320.0f, 240.0f },
    { 5, 1.0f, 1.0f },
    { 6, 640.0f, 480.0f },
    { 7, 0.0f, 0.0f },
    { 8, 128.0f, 0.0f }
};
char *beat_library[10] = {
    "1/32 Note", "1/16 Note", "1/8 Note", "1/4 Note", "1/2 Note", "Note", "Half Beat", "Beat", "2 Beats",
    "4 Beats"
};
VID_DRAW_EFFECTS default_vid_draw_fx;
int prev_counters[16];
struct {
    int on;                                         // 0x0
    int x;                                          // 0x4
    int y;                                          // 0x8
    int w;                                          // 0xC
    int h;                                          // 0x10
    u_long128 *save_preview_pic;                    // 0x14
    int full_effect_nr;                             // 0x18
    int full_effect_param1;                         // 0x1C
    int full_effect_param2;                         // 0x20
    int buf_count;                                  // 0x24
} FX_save_video;

/*
================
FX_feedback_sprite

Draws a part of the screen's memory as a texture
================
*/
void FX_feedback_sprite(int storeMode, int addr, int x0, int y0, int x1, int y1, unsigned char r, unsigned char g,
        unsigned char b, int u0, int v0, int u1, int v1, int Zval, int a0, int a1)
{
    static int width = 10;
    static int height = 9;
    sceGifPacket gif_pkt_spr;

    SYNC_PATH("vid_fxproc.c", 148);
    sceGifPkInit(&gif_pkt_spr, g_pGifPacket);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84E9800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE5353160);

    sceGifPkAddGsData(&gif_pkt_spr, 470);

    sceGifPkAddGsData(&gif_pkt_spr, addr | 0x28000 | ((long) storeMode << 20) | ((long) width << 26)
            | ((long) height << 30) | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | 0x3F80000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 28672) << 16) | ((long) Zval << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 28672) << 16) | ((long) Zval << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 0xB0110C5);
    sceGifPkTerminate(&gif_pkt_spr);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0xFFFFFFF), sceGifPkSize(&gif_pkt_spr), 186,
            "vid_fxproc.c");
}

/*
================
FX_set_sliders_to_default
================
*/
void FX_set_sliders_to_default(VID_PROC_FX *proc_fx)
{
    int i;
    int u;

    for (u = 0; u < 4; u++) {
        for (i = 0; i < 10; i++) {
            proc_fx[u].slider_values[i].screen_param = vid_slider_default_values[i].screen_param;
            proc_fx[u].slider_values[i].slider1 = vid_slider_default_values[i].slider1;
            proc_fx[u].slider_values[i].slider2 = vid_slider_default_values[i].slider2;
        }
    }
}

/*
================
FX_initialise_video_riff
================
*/
void FX_initialise_video_riff(VID_PROC_EFFECTS_RIFF *vid_fx_riff)
{
    int i;
    int j;
    int x;

    vid_fx_riff->start_frame = 0;
    vid_fx_riff->end_frame = 0;
    vid_fx_riff->frame_counter = 0;

    for (i = 0; i < 4; i++) {
        vid_fx_riff->precidence[i] = i;
    }

    vid_fx_riff->global_fx.fx_nr = 0;
    vid_fx_riff->global_fx.param_1 = 0;
    vid_fx_riff->global_fx.param_2 = 0;
    vid_fx_riff->global_fx.screen_ratio = 0;

    for (i = 0; i < 4; i++) {
        vid_fx_riff->proc_fx[i].layer_fx_number = 0;

        for (j = 0; j < 3; j++) {
            vid_fx_riff->proc_fx[i].fade_colours[j].r = 0;
            vid_fx_riff->proc_fx[i].fade_colours[j].g = 0;
            vid_fx_riff->proc_fx[i].fade_colours[j].b = 0;
            vid_fx_riff->proc_fx[i].fade_colours[j].a = 0;
        }

        vid_fx_riff->proc_fx[i].fade_envelope.delay = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.HighValue = 255;
        vid_fx_riff->proc_fx[i].fade_envelope.loop = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.LowValue = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.NrCalls = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.nrpoints = 4;
        vid_fx_riff->proc_fx[i].fade_envelope.old_envelope_nr = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.sustain = 0;

        vid_fx_riff->proc_fx[i].fade_envelope.points[0].offset = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.points[0].value = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.points[1].offset = 333;
        vid_fx_riff->proc_fx[i].fade_envelope.points[1].value = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.points[2].offset = 666;
        vid_fx_riff->proc_fx[i].fade_envelope.points[2].value = 0;
        vid_fx_riff->proc_fx[i].fade_envelope.points[3].offset = 1000;
        vid_fx_riff->proc_fx[i].fade_envelope.points[3].value = 0;

        initialise_envelope_process(&vid_fx_riff->proc_fx[i].fade_envelope, &vid_fx_riff->proc_fx[i].fade_process);

        for (x = 0; x < 15; x++) {
            vid_fx_riff->proc_fx[i].target_variable[x].function_nr = 0;
            vid_fx_riff->proc_fx[i].target_variable[x].expression_type = 0;
            vid_fx_riff->proc_fx[i].target_variable[x].freq = 0.0f;
            vid_fx_riff->proc_fx[i].target_variable[x].freq_add = 0.0f;
            vid_fx_riff->proc_fx[i].target_variable[x].result = 0.0f;
        }

        FX_set_sliders_to_default(vid_fx_riff->proc_fx);
    }
}

/*
================
FX_initialise_vidfx_default

A layer without effect: the whole screen in its own colours
================
*/
void FX_initialise_vidfx_default(void)
{
    default_vid_draw_fx.x1 = 0;
    default_vid_draw_fx.y1 = 0;
    default_vid_draw_fx.x2 = 640;
    default_vid_draw_fx.y2 = 480;

    default_vid_draw_fx.r = 128;
    default_vid_draw_fx.g = 128;
    default_vid_draw_fx.b = 128;
    default_vid_draw_fx.a = 128;

    default_vid_draw_fx.tile_u = 1;
    default_vid_draw_fx.tile_v = 1;

    default_vid_draw_fx.u0 = 0;
    default_vid_draw_fx.v0 = 0;
    default_vid_draw_fx.u1 = 320;
    default_vid_draw_fx.v1 = 240;

    default_vid_draw_fx.layer_fx_nr = 0;
    default_vid_draw_fx.layer_fx_param_1 = 0.0f;
    default_vid_draw_fx.layer_fx_param_2 = 0.0f;

    default_vid_draw_fx.divisions_x = 10;
    default_vid_draw_fx.divisions_y = 10;

    default_vid_draw_fx.fade_sprite.r = 128;
    default_vid_draw_fx.fade_sprite.g = 128;
    default_vid_draw_fx.fade_sprite.b = 128;
    default_vid_draw_fx.fade_sprite.a = 0;
}

/*
================
FX_set_vidfx_default
================
*/
void FX_set_vidfx_default(int video_nr, VID_DRAW_EFFECTS *vid_draw_fx)
{
    if (video_nr != -1) {
        default_vid_draw_fx.z = video_z_range[video_nr].start;
    } else {
        default_vid_draw_fx.z = video_z_range[0].start;
    }

    if (video_nr != -1) {
        default_vid_draw_fx.fade_sprite.z = video_z_range[video_nr].end + 250;
    } else {
        default_vid_draw_fx.fade_sprite.z = video_z_range[0].end;
    }
    memcpy(vid_draw_fx, &default_vid_draw_fx, sizeof(*vid_draw_fx));
}

/*
================
FX_evaluate_target_variable

The value of a parameter. expression_type: 0 the slider alone, 1 a wave, 2 one of the drums' counters has changed, 3 the
volume of an instrument
================
*/
float FX_evaluate_target_variable(TARGET_VARIABLE *target_variable, VID_CONSTRAINTS *vid_constraint, float slider_value)
{
    int i;
    float v;

    switch (target_variable->expression_type) {
    case 0:
        target_variable->result = slider_value;
        return target_variable->result;
        break;
    case 1:
        target_variable->result = FX_function[target_variable->function_nr](target_variable->freq);
        target_variable->freq += target_variable->freq_add;
        break;
    case 2:
        if (prev_counters[target_variable->function_nr] != counters[target_variable->function_nr]) {
            target_variable->result = 1.0f;
        } else {
            target_variable->result = 0.0f;
        }
        memcpy(prev_counters, counters, sizeof(prev_counters));
        break;
    case 3:
        target_variable->result = 0.0f;
        for (i = 0; i < 64; i++) {
            if (channels[i].instrument_nr == target_variable->function_nr && channels[i].note_length > 0) {
                v = channels[i].final_volumeL + channels[i].final_volumeR;
                v /= 65534.0f;
                target_variable->result += v;
            }
        }
        break;
    }

    target_variable->result *= vid_constraint->amplitude;
    target_variable->result += vid_constraint->offset;

    target_variable->result = target_variable->result * slider_value / vid_constraint->max;

    if (target_variable->result < vid_constraint->min) {
        target_variable->result = vid_constraint->min;
    }
    if (target_variable->result > vid_constraint->max) {
        target_variable->result = vid_constraint->max;
    }
    return target_variable->result;
}

/*
================
FX_evaluate_target
================
*/
float FX_evaluate_target(VID_PROC_FX *procfx, int target_nr, int sub_nr)
{
    float result;

    if (sub_nr == 0) {
        result = FX_evaluate_target_variable(&procfx->target_variable[parameter_rules[target_nr].target_1],
                &vid_constraints[parameter_rules[target_nr].target_1], procfx->slider_values[target_nr].slider1);
    } else {
        result = FX_evaluate_target_variable(&procfx->target_variable[parameter_rules[target_nr].target_2],
                &vid_constraints[parameter_rules[target_nr].target_2], procfx->slider_values[target_nr].slider2);
    }

    return result;
}

/*
================
FX_reset_fx

Sets the effect riff at a place of the song to its first frame there
================
*/
void FX_reset_fx(int song_pos, int preview)
{
    int x;
    int i;
    int riff_pos;
    int video_riff_nr;
    float beats_per_bar;
    float bar_time;

    video_riff_nr = video_data.Video_tracks[4].video_riff[song_pos];

    if (!vid_riff_ptr[video_riff_nr & ~0xC000]) {
        return;
    }
    if (vid_riff_ptr[video_riff_nr & ~0xC000]->effects_nr == 0) {
        scePrintf("ERROR TRYING TO PROCESS A NON-FX VIDEO RIFF IN %s LINE %d\n", "vid_fxproc.c", 439);
        while (1) {
        }
    }
    if (video_riff_nr & 0x4000) {
        int scan_back_pos = MAX(0, song_pos - 16);

        for (x = song_pos; x >= scan_back_pos; x--) {
            if ((video_data.Video_tracks[4].video_riff[x] & 0xC000) == 0x8000) {
                riff_pos = song_pos - x;
                break;
            }
        }
    } else {
        riff_pos = 0;
    }

    beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
    bar_time = beats_per_bar / (PS_get_current_bpm() / 60.0f) * 50.0f;

    effects_ptr[vid_riff_ptr[video_riff_nr
            & ~0xC000]->effects_nr]->frame_counter = effects_ptr[vid_riff_ptr[video_riff_nr
            & ~0xC000]->effects_nr]->start_frame = (int) (riff_pos * bar_time);

    if (preview) {
        effects_ptr[vid_riff_ptr[video_riff_nr & ~0xC000]->effects_nr]->end_frame = (int) ((riff_pos + 1) * bar_time);
    } else {
        effects_ptr[vid_riff_ptr[video_riff_nr & ~0xC000]->effects_nr]->end_frame = (int) (vid_riff_ptr[video_riff_nr
                & ~0xC000]->length * bar_time);
    }

    for (x = 0; x < 4; x++) {
        for (i = 0; i < 15; i++) {
            effects_ptr[vid_riff_ptr[video_riff_nr & ~0xC000]->effects_nr]->proc_fx[x].target_variable[i].freq = 0.0f;
        }
    }
}

static int FX_prev_frame = 0;

int FX_reset_fx_flag = 0;

/*
================
FX_reset_video_fx
================
*/
void FX_reset_video_fx(void)
{
    FX_reset_fx_flag = 1;
}

/*
================
FX_process_video_fx

Works out how to draw a layer in this frame
================
*/
int FX_process_video_fx(int video_nr, int song_position, VID_DRAW_EFFECTS *vid_draw_fx)
{
    int i;
    int pointL;
    int video_riff_nr;
    int xpos;
    int ypos;
    int xscale;
    int yscale;
    int tex_size_x;
    int tex_size_y;
    int riff_length;
    int the_z_range_index;
    float beats_per_bar;
    float bar_time;
    float colour_fade;
    ENVELOPE temp_env;

    video_riff_nr = video_data.Video_tracks[4].video_riff[song_position] & ~0xC000;
    if (!vid_riff_ptr[video_riff_nr] || song_position == -1) {
        FX_set_vidfx_default(video_nr, vid_draw_fx);
        return 0;
    }

    if (FX_reset_fx_flag == 1) {
        FX_reset_fx(song_position, 0);

        FX_reset_fx_flag = 0;
    }

    if (vid_riff_ptr[video_riff_nr]->effects_nr) {
        vid_draw_fx->r =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 0,
                0);
        vid_draw_fx->g =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 1,
                0);
        vid_draw_fx->b =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 2,
                0);
        vid_draw_fx->a =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 8,
                0);

        xpos = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 3, 0);
        ypos = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 3, 1);
        xscale = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 6,
                0);
        yscale = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 6,
                1);

        vid_draw_fx->rotate_z =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 7,
                0);

        the_z_range_index = 0;
        for (i = 0; i < 4; i++) {
            if (effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->precidence[i] == video_nr) {
                the_z_range_index = i;
            }
        }
        vid_draw_fx->x1 = xpos;
        vid_draw_fx->y1 = ypos;
        vid_draw_fx->x2 = xpos + xscale;
        vid_draw_fx->y2 = ypos + yscale;
        vid_draw_fx->z = video_z_range[the_z_range_index].start;

        vid_draw_fx->tile_u =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 5,
                0);
        vid_draw_fx->tile_v =
                (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 5,
                1);

        tex_size_x = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr],
                4, 0);
        tex_size_y = (int) FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr],
                4, 1);

        tex_size_x = 320 - tex_size_x;
        tex_size_y = 240 - tex_size_y;

        vid_draw_fx->u1 = 320 - tex_size_x;
        vid_draw_fx->v1 = 240 - tex_size_y;
        vid_draw_fx->u0 = tex_size_x;
        vid_draw_fx->v0 = tex_size_y;

        vid_draw_fx->layer_fx_nr =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].layer_fx_number;
        vid_draw_fx->layer_fx_param_1 =
                FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 9, 0);
        vid_draw_fx->layer_fx_param_2 =
                FX_evaluate_target(&effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr], 9, 1);

        vid_draw_fx->divisions_x = 10;
        vid_draw_fx->divisions_y = 10;

        riff_length = vid_riff_ptr[video_riff_nr]->length;

        beats_per_bar = PS_get_notes_per_bar() / PS_notes_per_beat;
        bar_time = beats_per_bar / (PS_get_current_bpm() / 60.0f) * 50.0f;

        effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.NrCalls =
                (int) (vid_riff_ptr[video_riff_nr]->length * bar_time);

        memcpy(&temp_env, &effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope,
                sizeof(temp_env));

        temp_env.points[0].offset =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.points[0].offset;
        temp_env.points[1].offset =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.points[1].offset
                * effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.NrCalls / 1000;
        temp_env.points[2].offset =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.points[2].offset
                * effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.NrCalls / 1000;
        temp_env.points[3].offset =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.points[3].offset
                * effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.NrCalls / 1000;
        if (temp_env.points[1].offset <= temp_env.points[0].offset) {
            temp_env.points[1].offset = temp_env.points[0].offset + 1;
        }
        if (temp_env.points[2].offset <= temp_env.points[1].offset) {
            temp_env.points[2].offset = temp_env.points[1].offset + 1;
        }
        if (temp_env.points[3].offset <= temp_env.points[2].offset) {
            temp_env.points[3].offset = temp_env.points[2].offset + 1;
        }

        effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_process.position =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->frame_counter;
        effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_process.status = 2;

        colour_fade = envelope_process(&temp_env,
                &effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_process);

        pointL = effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.nrpoints - 1;
        for (i = 0; i < effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_envelope.nrpoints
                - 1; i++) {
            if (effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_process.position
                    > temp_env.points[i].offset
                    && effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_process.position
                    < temp_env.points[i + 1].offset) {
                pointL = i;
                break;
            }
        }

        vid_draw_fx->fade_sprite.z = video_z_range[the_z_range_index].end + 250;
        vid_draw_fx->fade_sprite.r =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_colours[pointL].r;
        vid_draw_fx->fade_sprite.g =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_colours[pointL].g;
        vid_draw_fx->fade_sprite.b =
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].fade_colours[pointL].b;
        vid_draw_fx->fade_sprite.a = (int) colour_fade;

        if (FX_prev_frame != frame_cnt) {
            effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->frame_counter++;
            if (effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->frame_counter
                    > effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->end_frame + 1) {
                effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->frame_counter =
                        effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->start_frame;

                for (i = 0; i < 15; i++) {
                    effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->proc_fx[video_nr].target_variable[i].freq =
                            0.0f;
                }
            }

            FX_prev_frame = frame_cnt;
        }
    }

    return 0;
}

/*
================
FX_reset_clamp
================
*/
void FX_reset_clamp(void)
{
    SetGsRegister(SCE_GS_CLAMP_1, 0);
}

/*
================
Kaleidoscope

Draws the picture as eight triangles around its centre, every other one mirrored
================
*/
void Kaleidoscope(int storeMode, int texLoc, int xpos, int ypos, int w, int h, int Zval)
{
    static float spin = 0.0f;
    int cx = w / 2;
    int cy = h / 2;
    int nrpoints;
    int px0;
    int py0;
    int px1;
    int py1;
    int px2;
    int py2;
    int ppx;
    int ppy;
    float x;
    int i;
    int px;
    int py;
    int u0;
    int v0;
    int u1;
    int v1;
    int u2;
    int v2;
    int r;
    int g;
    int b;
    int a0;

    px0 = 0;
    py0 = 0;
    px1 = 0;
    py1 = 0;
    px2 = 0;
    py2 = 0;
    ppx = 0;
    ppy = 0;

    u0 = 0;
    v0 = 0;
    u1 = 0;
    v1 = 0;
    u2 = 0;
    v2 = 0;

    r = g = b = 128;
    a0 = 127;

    nrpoints = 8;
    x = spin;
    for (i = 0; i <= nrpoints; i++) {
        x += 6.284 / nrpoints;

        px = (int) (sin(x) * cx);
        py = (int) (cos(x) * cy);

        px0 = cx;
        py0 = cy;

        px1 = cx + px;
        py1 = cy + py;
        if (px1 < cx) {
            px1 = 0;
        }
        if (px1 > cx) {
            px1 = w - 1;
        }
        if (py1 < cy) {
            py1 = 0;
        }
        if (py1 > cy) {
            py1 = h - 1;
        }
        px2 = cx + ppx;
        py2 = cy + ppy;
        if (px2 < cx) {
            px2 = 0;
        }
        if (px2 > cx) {
            px2 = w - 1;
        }
        if (py2 < cy) {
            py2 = 0;
        }
        if (py2 > cy) {
            py2 = h - 1;
        }
        if (i == 1) {
            u0 = (px0 + xpos) << 4;
            v0 = (py0 + ypos) << 4;
            u1 = (px1 + xpos) << 4;
            v1 = (py1 + ypos) << 4;
            u2 = (px2 + xpos) << 4;
            v2 = (py2 + ypos) << 4;
        } else {
            if (i) {
                sceGifPacket gif_pkt_spr;

                SYNC_PATH("vid_fxproc.c", 730);
                sceGifPkInit(&gif_pkt_spr, g_pGifPacket);
                sceGifPkReset(&gif_pkt_spr);
                sceGifPkAddGsData(&gif_pkt_spr, 0xC4E9800000008001L);
                sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);
                sceGifPkAddGsData(&gif_pkt_spr, 467);

                sceGifPkAddGsData(&gif_pkt_spr, texLoc | 0x28000 | ((long) storeMode << 20) | 0x2000000268000000L);

                sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24)
                        | 0x3F80000000000000L);
                sceGifPkAddGsData(&gif_pkt_spr, (((px0 + xpos) << 4) + 27648)
                        | ((long) (((py0 + ypos) << 4) + 28672) << 16) | ((long) (Zval << 4) << 32));

                if (i & 1) {
                    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24)
                            | 0x3F80000000000000L);
                    sceGifPkAddGsData(&gif_pkt_spr, (((px1 + xpos) << 4) + 27648)
                            | ((long) (((py1 + ypos) << 4) + 28672) << 16) | ((long) (Zval << 4) << 32));

                    sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24)
                            | 0x3F80000000000000L);
                    sceGifPkAddGsData(&gif_pkt_spr, (((px2 + xpos) << 4) + 27648)
                            | ((long) (((py2 + ypos) << 4) + 28672) << 16) | ((long) (Zval << 4) << 32));
                } else {
                    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24)
                            | 0x3F80000000000000L);
                    sceGifPkAddGsData(&gif_pkt_spr, (((px2 + xpos) << 4) + 27648)
                            | ((long) (((py2 + ypos) << 4) + 28672) << 16) | ((long) (Zval << 4) << 32));

                    sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24)
                            | 0x3F80000000000000L);
                    sceGifPkAddGsData(&gif_pkt_spr, (((px1 + xpos) << 4) + 27648)
                            | ((long) (((py1 + ypos) << 4) + 28672) << 16) | ((long) (Zval << 4) << 32));
                }

                sceGifPkAddGsData(&gif_pkt_spr, 0xB0110C5);
                DBGsceDmaSendN2(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0xFFFFFFF), sceGifPkSize(&gif_pkt_spr), 782,
                        "vid_fxproc.c");
            }
        }
        ppx = px;
        ppy = py;
    }
}

/*
================
FX_save_video_preview
================
*/
void FX_save_video_preview(void)
{
    sceGsStoreImage pTex;    // unused in the original as well: the debug info and the stack frame have it

    if (FX_save_video.x + FX_save_video.y > 0) {
        SYNC_PATH("vid_fxproc.c", 821);
        sceGsSetDefStoreImage(&pTex, 0, 10, 0, (short) FX_save_video.x, (short) FX_save_video.y,
                (short) FX_save_video.w, (short) FX_save_video.h);

        FlushCache(0);
        sceGsExecStoreImage(&pTex, FX_save_video.save_preview_pic);
        SYNC_PATH("vid_fxproc.c", 836);
        FlushCache(0);
    }
}

/*
================
FX_load_video_preview

Draws the effect of the whole picture, 1 zoom with feedback or 2 kaleidoscope, in the preview window or on the full
screen. For the window, the picture of the frame before is copied into the GS memory first
================
*/
void FX_load_video_preview(int bFrameEnd)
{
    int storeMode;
    int texLoc;
    int u;
    int v;
    int param2;
    sceGsLoadImage lTex;

    param2 = FX_save_video.full_effect_param2;

    if (FX_save_video.x == 0 && bFrameEnd == 0 && FX_save_video.full_effect_nr == 1) {
        g_bDoGlobalFX = 1;
    }
    if ((FX_save_video.x == 0 && bFrameEnd == 0) || (FX_save_video.x && bFrameEnd)) {
        return;
    }

    FX_reset_clamp();

    if (FX_save_video.on && FX_save_video.w < 640) {
        FX_save_video.on = 0;
        sceGsSetDefLoadImage(&lTex, 0x3100, 10, 0, 0, 0, (short) FX_save_video.w, (short) FX_save_video.h);

        FlushCache(0);
        sceGsExecLoadImage(&lTex, FX_save_video.save_preview_pic);
        SYNC_PATH("vid_fxproc.c", 889);
    }
    if (FX_save_video.x) {
        storeMode = 0;
        texLoc = 0x3100;
        u = v = 0;
        param2 = FX_save_video.w * FX_save_video.full_effect_param2 / 640;
    } else {
        SetGsRegister(SCE_GS_ZBUF_1, 0x10A0001B0L);
        SetGsRegister(SCE_GS_TEST_1, 196637);

        storeMode = 10;
        texLoc = 2560;
        u = FX_save_video.x;
        v = FX_save_video.y;
    }

    switch (FX_save_video.full_effect_nr) {
    case 1:
        FX_feedback_sprite(storeMode, texLoc, (FX_save_video.x + param2) << 4, (FX_save_video.y + param2) << 4,
                (FX_save_video.x + FX_save_video.w - param2) << 4, (FX_save_video.y + FX_save_video.h - param2) << 4,
                128, 128, 128, u << 4, v << 4, (u + FX_save_video.w - 1) << 4, (v + FX_save_video.h - 1) << 4, 32700,
                FX_save_video.full_effect_param1, FX_save_video.full_effect_param1);
        break;
    case 2:
        {
            int ZVal;

            ZVal = 1024;

            SetScissor(0, 0, 640, 480);

            if (FX_save_video.x + FX_save_video.y == 0) {
                ZVal = 32700;
            }
            Kaleidoscope(0, 0, FX_save_video.x, FX_save_video.y, FX_save_video.w, FX_save_video.h, ZVal);
        }
        break;
    }

    if (FX_save_video.x == 0) {
        SetGsRegister(SCE_GS_ZBUF_1, 0xA0001B0);
        SetGsRegister(SCE_GS_TEST_1, 327709);
    }
}

/*
================
FX_process_global_fx
================
*/
void FX_process_global_fx(int song_pos, int x, int y, int w, int h)
{
    int video_riff_nr = video_data.Video_tracks[4].video_riff[song_pos] & ~0xC000;

    if (vid_riff_ptr[video_riff_nr]) {
        FX_save_video.full_effect_nr = effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->global_fx.fx_nr;
        FX_save_video.full_effect_param1 = effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->global_fx.param_1;
        FX_save_video.full_effect_param2 = effects_ptr[vid_riff_ptr[video_riff_nr]->effects_nr]->global_fx.param_2;
        FX_save_video.x = x;
        FX_save_video.y = y;
        FX_save_video.w = w;
        FX_save_video.h = h;

        if (x + y > 0) {
            FX_save_video.on = 1;
        }
        FX_load_video_preview(0);
    }
}

/*
================
FX_save_fx
================
*/
void FX_save_fx(VIDEO_RIFF *riff)
{
    int file;

    file = FileOpenWrite(riff->riff_name);

    FileWrite(file, (char *) effects_ptr[riff->effects_nr], sizeof(VID_PROC_EFFECTS_RIFF));

    FlushCache(0);

    FileClose(file);
}

/*
================
FX_load_fx
================
*/
int FX_load_fx(char *filename)
{
    int riff_nr;
    char *riff_data;

    riff_data = WadReadAlloc(0, filename);

    riff_nr = New_video_Riff(1);

    memcpy(effects_ptr[vid_riff_ptr[riff_nr]->effects_nr], riff_data,
            sizeof(*effects_ptr[vid_riff_ptr[riff_nr]->effects_nr]));

    return riff_nr;
}

/*
================
FX_initialise
================
*/
void FX_initialise(void)
{
    memset(&FX_save_video, 0, sizeof(FX_save_video));
    FX_save_video.save_preview_pic = memalign(16, VIDEO_ED_PREVIEW_W * VIDEO_ED_PREVIEW_H * 4);

    memset(FX_save_video.save_preview_pic, 0, VIDEO_ED_PREVIEW_W * VIDEO_ED_PREVIEW_H * 4);

    initialise_fx_func();

    FX_initialise_vidfx_default();

    memset(prev_counters, 0, sizeof(prev_counters));
}
