// options.c -- the options: a window with six pages current_opt_mode: 1 sound, 2 video, 3 memory, 4 interface, 5
// controller, 6 skins, 7 the screen's position (from page 4). 0 opens the window at the first page and 8 at the
// controller, -1 closes it. Skins and pointers 9 to 12 are hidden until a bit in options.hidden_skins is set. Number 13
// is the picture for one that is still hidden.

#include "common.h"

enum {
    OPT_TOP_ICON_SOUND,
    OPT_TOP_ICON_VIDEO,
    OPT_TOP_ICON_MEMORY,
    OPT_TOP_ICON_INTERFACE,
    OPT_TOP_ICON_CONTROLLER,
    OPT_TOP_ICON_SKINS,
    NUM_OPT_TOP_ICONS
};
enum {
    OPT_BG_ICON_BOARDER_CORNER_TL, OPT_BG_ICON_BOARDER_CORNER_TR, OPT_BG_ICON_BOARDER_CORNER_BL,
    OPT_BG_ICON_BOARDER_CORNER_BR, OPT_BG_ICON_BOARDER_L_1, OPT_BG_ICON_BOARDER_L_2, OPT_BG_ICON_BOARDER_L_3,
    OPT_BG_ICON_BOARDER_L_4, OPT_BG_ICON_BOARDER_L_5, OPT_BG_ICON_BOARDER_L_6, OPT_BG_ICON_BOARDER_R_1,
    OPT_BG_ICON_BOARDER_R_2, OPT_BG_ICON_BOARDER_R_3, OPT_BG_ICON_BOARDER_R_4, OPT_BG_ICON_BOARDER_R_5,
    OPT_BG_ICON_BOARDER_R_6, OPT_BG_ICON_BOARDER_LINE_L_1, OPT_BG_ICON_BOARDER_LINE_L_2, OPT_BG_ICON_BOARDER_LINE_L_3,
    OPT_BG_ICON_BOARDER_LINE_L_4, OPT_BG_ICON_BOARDER_LINE_L_5, OPT_BG_ICON_BOARDER_LINE_L_6,
    OPT_BG_ICON_BOARDER_LINE_R_1, OPT_BG_ICON_BOARDER_LINE_R_2, OPT_BG_ICON_BOARDER_LINE_R_3,
    OPT_BG_ICON_BOARDER_LINE_R_4, OPT_BG_ICON_BOARDER_LINE_R_5, OPT_BG_ICON_BOARDER_LINE_R_6,
    OPT_BG_ICON_BOARDER_LINE_T_1, OPT_BG_ICON_BOARDER_LINE_T_2, OPT_BG_ICON_BOARDER_LINE_T_3,
    OPT_BG_ICON_BOARDER_LINE_T_4, OPT_BG_ICON_BOARDER_LINE_T_5, OPT_BG_ICON_BOARDER_LINE_B_1,
    OPT_BG_ICON_BOARDER_LINE_B_2, OPT_BG_ICON_BOARDER_LINE_B_3, OPT_BG_ICON_BOARDER_LINE_B_4,
    OPT_BG_ICON_BOARDER_LINE_B_5, OPT_BG_ICON_TITLE_L, OPT_BG_ICON_TITLE_M_1, OPT_BG_ICON_TITLE_M_2,
    OPT_BG_ICON_TITLE_M_3, OPT_BG_ICON_TITLE_M_4, OPT_BG_ICON_TITLE_R, NUM_OPT_BG_ICONS
};
enum {
    OPT_SOUND_ICON_RIFFEDITOR_ON, OPT_SOUND_ICON_RIFFEDITOR_OFF, OPT_SOUND_ICON_METRONOME_ON,
    OPT_SOUND_ICON_METRONOME_LEAD, OPT_SOUND_ICON_METRONOME_OFF, OPT_SOUND_ICON_TIME_SIGNATURE_1,
    OPT_SOUND_ICON_TIME_SIGNATURE_2, OPT_SOUND_ICON_TIME_SIGNATURE_3, OPT_SOUND_ICON_TIME_SIGNATURE_4,
    OPT_SOUND_ICON_TIME_SIGNATURE_5, OPT_SOUND_ICON_TIME_SIGNATURE_6, OPT_SOUND_ICON_SOUND_LOGO, OPT_SOUND_ICON_VOLUME,
    OPT_SOUND_ICON_SFX_VOLUME, OPT_SOUND_ICON_TIME_SIGNATURE, OPT_SOUND_ICON_METRONOME, OPT_SOUND_ICON_RIFFEDITOR,
    OPT_SOUND_ICON_VOLUME_BG_L, OPT_SOUND_ICON_VOLUME_BG_M_1, OPT_SOUND_ICON_VOLUME_BG_M_2, OPT_SOUND_ICON_VOLUME_BG_R,
    OPT_SOUND_ICON_SFX_VOLUME_BG_L, OPT_SOUND_ICON_SFX_VOLUME_BG_M_1, OPT_SOUND_ICON_SFX_VOLUME_BG_M_2,
    OPT_SOUND_ICON_SFX_VOLUME_BG_R, OPT_SOUND_ICON_TIME_SIG_BG_L, OPT_SOUND_ICON_TIME_SIG_BG_M_1,
    OPT_SOUND_ICON_TIME_SIG_BG_M_2, OPT_SOUND_ICON_TIME_SIG_BG_R, OPT_SOUND_ICON_METRONOME_BG_L,
    OPT_SOUND_ICON_METRONOME_BG_M_1, OPT_SOUND_ICON_METRONOME_BG_M_2, OPT_SOUND_ICON_METRONOME_BG_R,
    OPT_SOUND_ICON_RIFFEDITOR_BG_L, OPT_SOUND_ICON_RIFFEDITOR_BG_M_1, OPT_SOUND_ICON_RIFFEDITOR_BG_M_2,
    OPT_SOUND_ICON_RIFFEDITOR_BG_R, NUM_OPT_SOUND_ICONS
};
enum {
    OPT_VIDEO_ICON_CONFIRM_1, OPT_VIDEO_ICON_CONFIRM_2, OPT_VIDEO_ICON_CONFIRM_3, OPT_VIDEO_ICON_CANCEL_1,
    OPT_VIDEO_ICON_CANCEL_2, OPT_VIDEO_ICON_CANCEL_3, OPT_VIDEO_ICON_VIDEO_LOGO, OPT_VIDEO_ICON_FULLSCREEN,
    OPT_VIDEO_ICON_VIDEO_MODE, OPT_VIDEO_ICON_VIDEO_EDITOR, OPT_VIDEO_ICON_FULLSCREEN_BG_L,
    OPT_VIDEO_ICON_FULLSCREEN_BG_M_1, OPT_VIDEO_ICON_FULLSCREEN_BG_M_2, OPT_VIDEO_ICON_FULLSCREEN_BG_M_3,
    OPT_VIDEO_ICON_FULLSCREEN_BG_R, OPT_VIDEO_ICON_VIDEO_MODE_BG_L, OPT_VIDEO_ICON_VIDEO_MODE_BG_M_1,
    OPT_VIDEO_ICON_VIDEO_MODE_BG_M_2, OPT_VIDEO_ICON_VIDEO_MODE_BG_M_3, OPT_VIDEO_ICON_VIDEO_MODE_BG_R,
    OPT_VIDEO_ICON_VIDEO_EDITOR_BG_L, OPT_VIDEO_ICON_VIDEO_EDITOR_BG_M_1, OPT_VIDEO_ICON_VIDEO_EDITOR_BG_M_2,
    OPT_VIDEO_ICON_VIDEO_EDITOR_BG_M_3, OPT_VIDEO_ICON_VIDEO_EDITOR_BG_R, NUM_OPT_VIDEO_ICONS
};
enum {
    OPT_MEMORY_ICON_CONFIRM_1, OPT_MEMORY_ICON_CONFIRM_2, OPT_MEMORY_ICON_CONFIRM_3, OPT_MEMORY_ICON_CONFIRM_4,
    OPT_MEMORY_ICON_CONFIRM_5, OPT_MEMORY_ICON_MEMORY_LOGO, OPT_MEMORY_ICON_CLEAR_SONG_TRACKS,
    OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS, OPT_MEMORY_ICON_CLEAR_SONG, OPT_MEMORY_ICON_CLEAR_VIDEO,
    OPT_MEMORY_ICON_CLEAR_ALL, OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_L, OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_M_1,
    OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_M_2, OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_M_3,
    OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_R, OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_L,
    OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_M_1, OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_M_2,
    OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_M_3, OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_R, OPT_MEMORY_ICON_CLEAR_SONG_BG_L,
    OPT_MEMORY_ICON_CLEAR_SONG_BG_M_1, OPT_MEMORY_ICON_CLEAR_SONG_BG_M_2, OPT_MEMORY_ICON_CLEAR_SONG_BG_M_3,
    OPT_MEMORY_ICON_CLEAR_SONG_BG_R, OPT_MEMORY_ICON_CLEAR_VIDEO_BG_L, OPT_MEMORY_ICON_CLEAR_VIDEO_BG_M_1,
    OPT_MEMORY_ICON_CLEAR_VIDEO_BG_M_2, OPT_MEMORY_ICON_CLEAR_VIDEO_BG_M_3, OPT_MEMORY_ICON_CLEAR_VIDEO_BG_R,
    OPT_MEMORY_ICON_CLEAR_ALL_BG_L, OPT_MEMORY_ICON_CLEAR_ALL_BG_M_1, OPT_MEMORY_ICON_CLEAR_ALL_BG_M_2,
    OPT_MEMORY_ICON_CLEAR_ALL_BG_M_3, OPT_MEMORY_ICON_CLEAR_ALL_BG_R, NUM_OPT_MEMORY_ICONS
};
enum {
    OPT_INTERFACE_ICON_SCREEN_POSITION, OPT_INTERFACE_ICON_HORIZ_1, OPT_INTERFACE_ICON_HORIZ_2,
    OPT_INTERFACE_ICON_VERT_1, OPT_INTERFACE_ICON_VERT_2, OPT_INTERFACE_ICON_POINTER_L_ARROW,
    OPT_INTERFACE_ICON_POINTER_R_ARROW, OPT_INTERFACE_ICON_INTERFACE_LOGO, OPT_INTERFACE_ICON_SCREEN_POS,
    OPT_INTERFACE_ICON_TRACKEDITOR_GRID, OPT_INTERFACE_ICON_RIFFEDITOR_GRID, OPT_INTERFACE_ICON_POINTER,
    OPT_INTERFACE_ICON_POINTER_BG_L, OPT_INTERFACE_ICON_POINTER_BG_M, OPT_INTERFACE_ICON_POINTER_BG_R,
    OPT_INTERFACE_ICON_POINTER_MAX_BG_L, OPT_INTERFACE_ICON_POINTER_MAX_BG_M, OPT_INTERFACE_ICON_POINTER_MAX_BG_R,
    OPT_INTERFACE_ICON_POINTER_ACCEL_BG_L, OPT_INTERFACE_ICON_POINTER_ACCEL_BG_M, OPT_INTERFACE_ICON_POINTER_ACCEL_BG_R,
    OPT_INTERFACE_ICON_SCREEN_POS_BG_L, OPT_INTERFACE_ICON_SCREEN_POS_BG_M_1, OPT_INTERFACE_ICON_SCREEN_POS_BG_M_2,
    OPT_INTERFACE_ICON_SCREEN_POS_BG_M_3, OPT_INTERFACE_ICON_SCREEN_POS_BG_M_4, OPT_INTERFACE_ICON_SCREEN_POS_BG_M_5,
    OPT_INTERFACE_ICON_SCREEN_POS_BG_R, OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_L,
    OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_M_1, OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_M_2,
    OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_M_3, OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_M_4,
    OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_M_5, OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_R,
    OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_L, OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_M_1,
    OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_M_2, OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_M_3,
    OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_M_4, OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_M_5,
    OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_R, OPT_INTERFACE_ICON_POINTER_GRID_BG_L,
    OPT_INTERFACE_ICON_POINTER_GRID_BG_M_1, OPT_INTERFACE_ICON_POINTER_GRID_BG_M_2,
    OPT_INTERFACE_ICON_POINTER_GRID_BG_M_3, OPT_INTERFACE_ICON_POINTER_GRID_BG_M_4,
    OPT_INTERFACE_ICON_POINTER_GRID_BG_R, NUM_OPT_INTERFACE_ICONS
};
enum {
    OPT_SCREENPOS_ICON_ARROW_T_L, OPT_SCREENPOS_ICON_ARROW_T_R, OPT_SCREENPOS_ICON_ARROW_B_L,
    OPT_SCREENPOS_ICON_ARROW_B_R, OPT_SCREENPOS_ICON_ARROW_CENTER_T, OPT_SCREENPOS_ICON_ARROW_CENTER_B,
    OPT_SCREENPOS_ICON_ARROW_CENTER_L, OPT_SCREENPOS_ICON_ARROW_CENTER_R, NUM_OPT_SCREENPOS_ICONS
};
enum {
    OPT_CONTROLLER_ICON_DEFAULT_1, OPT_CONTROLLER_ICON_DEFAULT_2, OPT_CONTROLLER_ICON_TRIANGLE_BG_M,
    OPT_CONTROLLER_ICON_CIRCLE_BG_M, OPT_CONTROLLER_ICON_CROSS_BG_M, OPT_CONTROLLER_ICON_SQUARE_BG_M,
    OPT_CONTROLLER_ICON_L3_BG_M, OPT_CONTROLLER_ICON_R3_BG_M, OPT_CONTROLLER_ICON_L_STICK_BG_M,
    OPT_CONTROLLER_ICON_R_STICK_BG_M, OPT_CONTROLLER_ICON_D_PAD_BG_M, OPT_CONTROLLER_ICON_CONTROLLER_LOGO,
    OPT_CONTROLLER_ICON_D_PAD_BG_L, OPT_CONTROLLER_ICON_D_PAD_BG_R, OPT_CONTROLLER_ICON_L3_BG_L,
    OPT_CONTROLLER_ICON_L3_BG_R, OPT_CONTROLLER_ICON_L_STICK_BG_L, OPT_CONTROLLER_ICON_L_STICK_BG_R,
    OPT_CONTROLLER_ICON_TRIANGLE_BG_L, OPT_CONTROLLER_ICON_TRIANGLE_BG_R, OPT_CONTROLLER_ICON_SQUARE_BG_L,
    OPT_CONTROLLER_ICON_SQUARE_BG_R, OPT_CONTROLLER_ICON_CIRCLE_BG_L, OPT_CONTROLLER_ICON_CIRCLE_BG_R,
    OPT_CONTROLLER_ICON_CROSS_BG_L, OPT_CONTROLLER_ICON_CROSS_BG_R, OPT_CONTROLLER_ICON_R3_BG_L,
    OPT_CONTROLLER_ICON_R3_BG_R, OPT_CONTROLLER_ICON_R_STICK_BG_L, OPT_CONTROLLER_ICON_R_STICK_BG_R,
    OPT_CONTROLLER_ICON_D_PAD, OPT_CONTROLLER_ICON_STICK_L, OPT_CONTROLLER_ICON_STICK_R, OPT_CONTROLLER_ICON_TRIANGLE,
    OPT_CONTROLLER_ICON_CIRCLE, OPT_CONTROLLER_ICON_CROSS, OPT_CONTROLLER_ICON_SQUARE, OPT_CONTROLLER_ICON_ANNOTATE_1,
    OPT_CONTROLLER_ICON_ANNOTATE_2, OPT_CONTROLLER_ICON_ANNOTATE_3, OPT_CONTROLLER_ICON_ANNOTATE_4,
    OPT_CONTROLLER_ICON_ANNOTATE_5_1, OPT_CONTROLLER_ICON_ANNOTATE_5_2, OPT_CONTROLLER_ICON_ANNOTATE_5_3,
    OPT_CONTROLLER_ICON_ANNOTATE_5_4, OPT_CONTROLLER_ICON_CONTROLLER, NUM_OPT_CONTROLLER_ICONS
};
enum {
    MOV_L_STICK,
    MOV_R_STICK,
    MOV_D_PAD,
    NUM_OPT_MOV_BUTTONS
};
enum {
    MOV_UNASSIGNED,
    MOV_POINTER,
    MOV_SCROLL,
    NUM_ASSIGNABLE_MOV_BUTTONS
};
enum {
    OPT_SKINS_ICON_LEFT_ARROW,
    OPT_SKINS_ICON_RIGHT_ARROW,
    OPT_SKINS_ICON_SKINS_LOGO,
    OPT_SKINS_ICON_BORDER_TOP,
    OPT_SKINS_ICON_BORDER_BOTTOM,
    NUM_OPT_SKINS_ICONS
};

ICON_INFO opt_top_icon_info[NUM_OPT_TOP_ICONS] = {
    { 97, 30, ICON_OPT_MUSIC_OFF, TOOL_TIP_0374 },
    { 163, 30, ICON_OPT_VIDEO_OFF, TOOL_TIP_0375 },
    { 228, 30, ICON_OPT_MEMORY_OFF, TOOL_TIP_0376 },
    { 295, 30, ICON_OPT_INTERFACE_OFF, TOOL_TIP_0377 },
    { 361, 30, ICON_OPT_CONTROLLER_OFF, TOOL_TIP_0378 },
    { 427, 30, ICON_OPT_SKINS_OFF, TOOL_TIP_0379 }
};
ICON_INFO opt_bg_icon_info[NUM_OPT_BG_ICONS] = {
    { 80, 138, ICON_OPT_BOARDER_CORNER_TL, NO_MESSAGE },
    { 523, 138, ICON_OPT_BOARDER_CORNER_TR, NO_MESSAGE },
    { 80, 380, ICON_OPT_BOARDER_CORNER_BL, NO_MESSAGE },
    { 523, 380, ICON_OPT_BOARDER_CORNER_BR, NO_MESSAGE },
    { 54, 152, ICON_OPT_BOARDER_L_1, NO_MESSAGE },
    { 47, 192, ICON_OPT_BOARDER_L_2, NO_MESSAGE },
    { 46, 232, ICON_OPT_BOARDER_L_3, NO_MESSAGE },
    { 46, 272, ICON_OPT_BOARDER_L_3, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 47, 312, ICON_OPT_BOARDER_L_2, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 54, 352, ICON_OPT_BOARDER_L_1, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 554, 132, ICON_OPT_BOARDER_R_1, NO_MESSAGE },
    { 554, 172, ICON_OPT_BOARDER_R_2, NO_MESSAGE },
    { 554, 212, ICON_OPT_BOARDER_R_3, NO_MESSAGE },
    { 554, 252, ICON_OPT_BOARDER_R_3, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 554, 292, ICON_OPT_BOARDER_R_2, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 554, 332, ICON_OPT_BOARDER_R_1, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 79, 160, ICON_OPT_BOARDER_SMALL_V_LINE, NO_MESSAGE },
    { 79, 180, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 79, 220, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 79, 260, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 79, 300, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 79, 340, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 542, 160, ICON_OPT_BOARDER_SMALL_V_LINE, NO_MESSAGE },
    { 542, 180, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 542, 220, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 542, 260, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 542, 300, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 542, 340, ICON_OPT_BOARDER_BIG_V_LINE, NO_MESSAGE },
    { 103, 138, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 203, 138, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 303, 138, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 403, 138, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 503, 138, ICON_OPT_BOARDER_SMALL_H_LINE, NO_MESSAGE },
    { 103, 400, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 203, 400, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 303, 400, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 403, 400, ICON_OPT_BOARDER_BIG_H_LINE, NO_MESSAGE },
    { 503, 400, ICON_OPT_BOARDER_SMALL_H_LINE, NO_MESSAGE },
    { 104, 155, ICON_OPT_BIG_INFO_BG_L, NO_MESSAGE },
    { 112, 155, ICON_OPT_BIG_INFO_BG_M, NO_MESSAGE },
    { 212, 155, ICON_OPT_BIG_INFO_BG_M, NO_MESSAGE },
    { 312, 155, ICON_OPT_BIG_INFO_BG_M, NO_MESSAGE },
    { 412, 155, ICON_OPT_BIG_INFO_BG_M, NO_MESSAGE },
    { 512, 155, ICON_OPT_BIG_INFO_BG_R, NO_MESSAGE }
};
ICON_INFO opt_sound_icon_info[NUM_OPT_SOUND_ICONS] = {
    { 451, 354, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0380 },
    { 490, 354, ICON_OPT_CANCEL_OFF, TOOL_TIP_0381 },
    { 412, 317, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0382 },
    { 451, 317, ICON_OPT_SOUND_METRO_LEAD_OFF, TOOL_TIP_0383 },
    { 490, 317, ICON_OPT_CANCEL_OFF, TOOL_TIP_0384 },
    { 346, 280, ICON_OPT_SOUND_SIGNATURE_1_OFF, TOOL_TIP_0385 },
    { 376, 280, ICON_OPT_SOUND_SIGNATURE_2_OFF, TOOL_TIP_0386 },
    { 406, 280, ICON_OPT_SOUND_SIGNATURE_3_OFF, TOOL_TIP_0387 },
    { 436, 280, ICON_OPT_SOUND_SIGNATURE_4_OFF, TOOL_TIP_0388 },
    { 466, 280, ICON_OPT_SOUND_SIGNATURE_5_OFF, TOOL_TIP_0389 },
    { 496, 280, ICON_OPT_SOUND_SIGNATURE_6_OFF, TOOL_TIP_0390 },
    { 113, 154, ICON_OPT_SOUND_LOGO, NO_MESSAGE },
    { 104, 206, ICON_OPT_SOUND_VOLUME, NO_MESSAGE },
    { 104, 243, ICON_OPT_SOUND_VOLUME, NO_MESSAGE },
    { 104, 280, ICON_OPT_SOUND_TIMING_SIGNATURE, NO_MESSAGE },
    { 104, 317, ICON_OPT_SOUND_METRONOME, NO_MESSAGE },
    { 104, 354, ICON_OPT_RIFF_VIDEO_EDITOR, NO_MESSAGE },
    { 128, 208, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 208, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 243, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 243, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 243, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 243, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 282, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 282, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 319, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 319, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 356, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 356, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 356, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 356, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE }
};
int opt_sound_slider = -1;
ICON_INFO opt_sound_slider_info[3] = {
    { 356, 208, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0391 },
    { 506, 208, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0392 },
    { 365, 208, ICON_HUM_SCROLLBAR, TOOL_TIP_0393 }
};
int opt_sfx_vol_slider = -1;
ICON_INFO opt_sfx_vol_slider_info[3] = {
    { 356, 243, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0391 },
    { 506, 243, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0392 },
    { 365, 243, ICON_HUM_SCROLLBAR, TOOL_TIP_0393 }
};
ICON_INFO opt_video_icon_info[NUM_OPT_VIDEO_ICONS] = {
    { 451, 208, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0394 },
    { 451, 256, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0395 },
    { 451, 304, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0396 },
    { 490, 208, ICON_OPT_CANCEL_OFF, TOOL_TIP_0397 },
    { 490, 256, ICON_OPT_CANCEL_OFF, TOOL_TIP_0398 },
    { 490, 304, ICON_OPT_CANCEL_OFF, TOOL_TIP_0399 },
    { 113, 153, ICON_OPT_VIDEO_LOGO, NO_MESSAGE },
    { 104, 206, ICON_OPT_VIDEO_FULLSCREEN, NO_MESSAGE },
    { 104, 254, ICON_OPT_VIDEO_MODE, NO_MESSAGE },
    { 104, 304, ICON_OPT_RIFF_VIDEO_EDITOR, NO_MESSAGE },
    { 128, 208, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 208, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 256, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 256, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 256, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 256, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 256, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 304, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 304, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 304, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 304, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 304, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE }
};
ICON_INFO opt_memory_icon_info[NUM_OPT_MEMORY_ICONS] = {
    { 490, 206, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0400 },
    { 490, 245, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0401 },
    { 490, 282, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0402 },
    { 490, 319, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0403 },
    { 490, 356, ICON_OPT_CONFIRM_OFF, TOOL_TIP_0404 },
    { 113, 155, ICON_OPT_MEMORY_LOGO, NO_MESSAGE },
    { 104, 206, ICON_OPT_MEMORY_CLEAR_SONG, NO_MESSAGE },
    { 104, 243, ICON_OPT_MEMORY_CLEAR_VIDEO, NO_MESSAGE },
    { 104, 280, ICON_OPT_MEMORY_CLEAR_SONG, NO_MESSAGE },
    { 104, 317, ICON_OPT_MEMORY_CLEAR_VIDEO, NO_MESSAGE },
    { 104, 354, ICON_OPT_MEMORY_CLEAR_ALL, NO_MESSAGE },
    { 128, 208, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 208, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 245, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 245, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 282, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 282, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 319, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 319, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 356, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 356, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 356, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 356, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 356, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE }
};
ICON_INFO opt_interface_icon_info[NUM_OPT_INTERFACE_ICONS] = {
    { 490, 208, ICON_OPT_INTERFACE_SCREEN_POSITION, TOOL_TIP_0405 },
    { 451, 245, ICON_OPT_INTERFACE_H_SCROLL_OFF, TOOL_TIP_0406 },
    { 451, 282, ICON_OPT_INTERFACE_H_SCROLL_OFF, TOOL_TIP_0407 },
    { 490, 245, ICON_OPT_INTERFACE_V_SCROLL_OFF, TOOL_TIP_0408 },
    { 490, 282, ICON_OPT_INTERFACE_V_SCROLL_OFF, TOOL_TIP_0409 },
    { 138, 358, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0410 },
    { 183, 358, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0411 },
    { 113, 154, ICON_OPT_INTERFACE_LOGO, NO_MESSAGE },
    { 104, 206, ICON_OPT_VIDEO_MODE, NO_MESSAGE },
    { 104, 243, ICON_OPT_INTERFACE_GRID, NO_MESSAGE },
    { 104, 280, ICON_OPT_INTERFACE_GRID, NO_MESSAGE },
    { 104, 317, ICON_OPT_INTERFACE_POINTER, NO_MESSAGE },
    { 109, 354, ICON_OPT_BIG_INFO_BG_L, NO_MESSAGE },
    { 117, 354, ICON_OPT_BIG_INFO_BG_M, NO_MESSAGE },
    { 217, 354, ICON_OPT_BIG_INFO_BG_R, NO_MESSAGE },
    { 228, 345, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 236, 345, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 316, 345, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 228, 371, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 236, 371, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 316, 371, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 208, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 208, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 208, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 386, 208, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 396, 208, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 245, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 245, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 245, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 386, 245, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 396, 245, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 282, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 282, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 376, 282, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 386, 282, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 396, 282, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 128, 319, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 136, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 216, 319, ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 296, 319, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 306, 319, _ICON_OPT_SMALL_INFO_BG_M, NO_MESSAGE },
    { 316, 319, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE }
};
int opt_interface_slider[3] = { -1, -1, -1 };
ICON_INFO opt_interface_slider_info[3][3] = {
    {
        { 357, 319, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0412 },
        { 507, 319, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0413 },
        { 366, 320, ICON_HUM_SCROLLBAR, TOOL_TIP_0414 }
    },
    {
        { 357, 345, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0415 },
        { 507, 345, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0416 },
        { 366, 346, ICON_HUM_SCROLLBAR, TOOL_TIP_0417 }
    },
    {
        { 357, 371, ICON_HUM_SCROLLARROWLEFT, TOOL_TIP_0418 },
        { 507, 371, ICON_HUM_SCROLLARROWRIGHT, TOOL_TIP_0419 },
        { 366, 372, ICON_HUM_SCROLLBAR, TOOL_TIP_0420 }
    }
};
char *opt_interface_pointer_files[14] = {
    "ee/pointers/pntr_default%s.tm2", "ee/pointers/pntr_holo%s.tm2", "ee/pointers/pntr_organic%s.tm2",
    "ee/pointers/pntr_scifi%s.tm2", "ee/pointers/pntr_xray%s.tm2", "ee/pointers/pntr_street%s.tm2",
    "ee/pointers/pntr_Minimal%s.tm2", "ee/pointers/pntr_alloy%s.tm2", "ee/pointers/pntr_metal%s.tm2",
    "ee/pointers/pntr_alum2%s.tm2", "ee/pointers/pntr_clinic%s.tm2", "ee/pointers/pntr_smoked%s.tm2",
    "ee/pointers/pntr_celtic%s.tm2", "ee/pointers/pntr_question%s.tm2"
};
ICON_INFO opt_screenpos_icon_info[NUM_OPT_SCREENPOS_ICONS] = {
    { 0, 0, ICON_SCRPOS_TOPLEFT, NO_MESSAGE },
    { 568, 0, ICON_SCRPOS_TOPLEFT, DELETE_RIFF_ARE_YOU_SURE },
    { 0, 409, ICON_SCRPOS_BOTTOMRIGHT, DELETE_RIFF_ARE_YOU_SURE },
    { 568, 409, ICON_SCRPOS_BOTTOMRIGHT, NO_MESSAGE },
    { 283, 135, ICON_SCRPOS_UP, NO_MESSAGE },
    { 283, 307, ICON_SCRPOS_UP, DELETE_INSTRUMENT_ARE_YOU_SURE },
    { 211, 204, ICON_SCRPOS_LEFT, NO_MESSAGE },
    { 392, 204, ICON_SCRPOS_LEFT, DELETE_RIFF_ARE_YOU_SURE }
};
ICON_INFO opt_controller_icon_info[NUM_OPT_CONTROLLER_ICONS] = {
    { 105, 201, ICON_OPT_DEFAULT_CONTROL1, TOOL_TIP_0421 },
    { 105, 247, ICON_OPT_DEFAULT_CONTROL2, TOOL_TIP_0422 },
    { 433, 201, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0423 },
    { 433, 263, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0424 },
    { 433, 294, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0425 },
    { 433, 232, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0426 },
    { 112, 325, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0427 },
    { 433, 325, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0428 },
    { 112, 356, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0429 },
    { 433, 356, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0430 },
    { 112, 294, ICON_OPT_SMALL_INFO_BG_M, TOOL_TIP_0431 },
    { 113, 155, ICON_OPT_CONTROLLER_LOGO, NO_MESSAGE },
    { 104, 294, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 192, 294, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 104, 325, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 192, 325, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 104, 356, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 192, 356, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 201, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 201, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 232, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 232, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 263, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 263, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 294, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 294, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 325, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 325, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 425, 356, ICON_OPT_SMALL_INFO_BG_L, NO_MESSAGE },
    { 513, 356, ICON_OPT_SMALL_INFO_BG_R, NO_MESSAGE },
    { 232, 263, ICON_OPT_DIRECTIONAL_BUTTONS, NO_MESSAGE },
    { 268, 300, ICON_OPT_DIRECTIONAL_STICK, NO_MESSAGE },
    { 325, 300, ICON_OPT_DIRECTIONAL_STICK, NO_MESSAGE },
    { 367, 253, ICON_OPT_FACIA_BUTTON, NO_MESSAGE },
    { 385, 272, ICON_OPT_FACIA_BUTTON, NO_MESSAGE },
    { 367, 290, ICON_OPT_FACIA_BUTTON, NO_MESSAGE },
    { 349, 272, ICON_OPT_FACIA_BUTTON, NO_MESSAGE },
    { 196, 298, ICON_OPT_ANNOTATE1, NO_MESSAGE },
    { 196, 314, ICON_OPT_ANNOTATE2, NO_MESSAGE },
    { 336, 314, ICON_OPT_ANNOTATE3, NO_MESSAGE },
    { 366, 210, ICON_OPT_ANNOTATE4, NO_MESSAGE },
    { 409, 208, ICON_OPT_ANNOTATE5, NO_MESSAGE },
    { 409, 240, ICON_OPT_ANNOTATE5, NO_MESSAGE },
    { 409, 271, ICON_OPT_ANNOTATE5, NO_MESSAGE },
    { 409, 302, ICON_OPT_ANNOTATE5, NO_MESSAGE },
    { 208, 230, ICON_CONTROLLER_BIG, NO_MESSAGE }
};
char **opt_assignable_buttons[NUM_ASSIGNABLE_BUTTONS] = {
    &language[LANG_OPT_UNASSIGNED].string, &language[LANG_OPT_ACTION].string, &language[LANG_OPT_ACCEPT].string, &language[LANG_OPT_DELETE].string,
    &language[LANG_OPT_CANCEL].string
};
char **opt_mov_assignable_buttons[NUM_ASSIGNABLE_MOV_BUTTONS] = { &language[LANG_OPT_UNASSIGNED].string, &language[LANG_OPT_POINTER].string, &language[LANG_OPT_SCROLL].string };
u_int *opt_button_ptr[18] = {
    &controller1.Triangle, &controller1.ONTriangle, &controller1.OFFTriangle, &controller1.Circle,
    &controller1.ONCircle, &controller1.OFFCircle, &controller1.Cross, &controller1.ONCross, &controller1.OFFCross,
    &controller1.Square, &controller1.ONSquare, &controller1.OFFSquare, &controller1.L3, &controller1.ONL3,
    &controller1.OFFL3, &controller1.R3, &controller1.ONR3, &controller1.OFFR3
};
u_int *opt_mov_button_ptr[] = { &controller1.JOYLx, &controller1.JOYLy, &controller1.JOYRx, &controller1.JOYRy };
u_int *opt_button_ptr2[18] = {
    &controller2.Triangle, &controller2.ONTriangle, &controller2.OFFTriangle, &controller2.Circle,
    &controller2.ONCircle, &controller2.OFFCircle, &controller2.Cross, &controller2.ONCross, &controller2.OFFCross,
    &controller2.Square, &controller2.ONSquare, &controller2.OFFSquare, &controller2.L3, &controller2.ONL3,
    &controller2.OFFL3, &controller2.R3, &controller2.ONR3, &controller2.OFFR3
};
u_int *opt_mov_button_ptr2[] = { &controller2.JOYLx, &controller2.JOYLy, &controller2.JOYRx, &controller2.JOYRy };
ICON_INFO opt_skins_icon_info[NUM_OPT_SKINS_ICONS] = {
    { 97, 347, ICON_OPT_LARGE_SKIN_ARROW, TOOL_TIP_0432 },
    { 497, 347, ICON_OPT_LARGE_SKIN_ARROW, TOOL_TIP_0433 },
    { 112, 155, ICON_OPT_SKINS_LOGO, NO_MESSAGE },
    { 280, 339, ICON_OPT_SKIN_BORDER_TOP, NO_MESSAGE },
    { 280, 371, ICON_OPT_SKIN_BORDER_BOTTOM, NO_MESSAGE }
};
char *opt_skins_gfx_files[14] = {
    "ee/Interface/Skins/default%s.tm2", "ee/Interface/Skins/holographic%s.tm2", "ee/Interface/Skins/nature%s.tm2",
    "ee/Interface/Skins/SciFi%s.tm2", "ee/Interface/Skins/XRay%s.tm2", "ee/Interface/Skins/Street%s.tm2",
    "ee/Interface/Skins/Minimal%s.tm2", "ee/Interface/Skins/alloy%s.tm2", "ee/Interface/Skins/metal%s.tm2",
    "ee/Interface/Skins/alumetal%s.tm2", "ee/Interface/Skins/clinic%s.tm2", "ee/Interface/Skins/smoked%s.tm2",
    "ee/Interface/Skins/Celtic%s.tm2", "ee/Interface/Skins/question%s.tm2"
};
char *skin_name_string[14] = {
    "Generator", "Holographic", "Nature", "Sci-Fi", "X-Ray", "Da Street", "Minimal", "Alloy", "Polished",
    "Alu Metal", "Clinical", "Smoked", "Celtic", "?"
};
int opt_skins_thumb_nails_x[5] = { 138, 209, 280, 351, 422 };
float opt_pulse_counter = 0.0f;
int opt_change_skin = 0;
int return_to_intro;
TYPE_OPTIONS options;
int current_opt_mode;
TYPE_OPTIONS old_options;
int pointer_in_use;
int nSkinId;
int nPntrId;
int opt_top_icon_id[NUM_OPT_TOP_ICONS];
BUTTON *opt_top_button[NUM_OPT_TOP_ICONS];
int opt_top_cursor_over[NUM_OPT_TOP_ICONS];
int opt_bg_icon_id[NUM_OPT_BG_ICONS];
int opt_sound_icon_id[NUM_OPT_SOUND_ICONS];
BUTTON *opt_sound_button[11];
int opt_sound_cursor_over[11];
int temp_time_sig;
int opt_video_icon_id[NUM_OPT_VIDEO_ICONS];
BUTTON *opt_video_button[6];
int opt_video_cursor_over[6];
int opt_memory_icon_id[NUM_OPT_MEMORY_ICONS];
BUTTON *opt_memory_button[5];
int opt_memory_cursor_over[5];
int song_mem_used;
int video_mem_used;
int opt_interface_icon_id[NUM_OPT_INTERFACE_ICONS];
BUTTON *opt_interface_button[7];
int opt_interface_cursor_over[7];
int screen_x;
int screen_y;
SPRITE_LIST *screen_position_bg_sprite;
VRAM_ALLOCATION opt_interface_pointer_gfx[14];
SPRITE_LIST_TEX *opt_interface_pointer_sprite[14];
int opt_screenpos_icon_id[NUM_OPT_SCREENPOS_ICONS];
int opt_controller_icon_id[NUM_OPT_CONTROLLER_ICONS];
BUTTON *opt_controller_button[11];
int opt_controller_cursor_over[11];
int opt_skins_icon_id[NUM_OPT_SKINS_ICONS];
BUTTON *opt_skins_button[2];
int opt_skins_cursor_over[2];
VRAM_ALLOCATION opt_skins_gfx[14];
SPRITE_LIST_TEX *opt_skins_sprite[14];
VRAM_ALLOCATION opt_skins_preview_gfx[14];
SPRITE_LIST_TEX *opt_skins_preview_sprite[14];
TRI_LIST_SMOOTH *opt_skin_fade_tri[2];
BUTTON *opt_skins_thumbnail_button[5];
int opt_skins_thumbnail_cursor_over[5];
BUTTON *opt_skins_preview_button;
int opt_skins_preview_cursor_over;
int opt_wanky_save_icon_id;
BUTTON *opt_wanky_save_button;
int opt_wanky_save_cursor_over;

/*
================
set_master_volume
================
*/
void set_master_volume(int master_vol)
{
    int vol = master_vol * 16383 / 100;

    comms_set_master_volume(vol);
}

/*
================
set_sfx_volume
================
*/
void set_sfx_volume(int sfx_vol)
{
    int vol = sfx_vol * 4095 / 100;

    comms_set_sound_fx_volume(vol);
}

/*
================
set_time_sig
================
*/
void set_time_sig(int time_sig)
{
    PS_set_beats_per_bar(time_sig);
    riff_timing = time_sig;
}

/*
================
set_button_defines

Turns the table around: options.triangle and the five members behind it say what each button does, options.action and so
on which button does it
================
*/
void set_button_defines(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        int *value = &options.triangle + i;

        if (*value) {
            int *ptr = &options.D_pad + *value;    // options.action and the members behind it

            *ptr = i;
        }
    }
}

/*
================
set_controller_buttons_from_options

Points the configuration of both pads at the chosen buttons. Each button has three states in the tables: held, just
pressed and just released
================
*/
void set_controller_buttons_from_options(void)
{
    int i;

    set_button_defines();
    cconfig[0].action_btn = opt_button_ptr[options.action * 3];
    cconfig[0].ONaction_btn = opt_button_ptr[options.action * 3 + 1];
    cconfig[0].OFFaction_btn = opt_button_ptr[options.action * 3 + 2];

    cconfig[0].cancel_btn = opt_button_ptr[options.cancel * 3];
    cconfig[0].ONcancel_btn = opt_button_ptr[options.cancel * 3 + 1];
    cconfig[0].OFFcancel_btn = opt_button_ptr[options.cancel * 3 + 2];

    cconfig[0].accept_btn = opt_button_ptr[options.accept * 3];
    cconfig[0].ONaccept_btn = opt_button_ptr[options.accept * 3 + 1];
    cconfig[0].OFFaccept_btn = opt_button_ptr[options.accept * 3 + 2];

    cconfig[0].delete_btn = opt_button_ptr[options.delete * 3];
    cconfig[0].ONdelete_btn = opt_button_ptr[options.delete * 3 + 1];
    cconfig[0].OFFdelete_btn = opt_button_ptr[options.delete * 3 + 2];

    cconfig[1].action_btn = opt_button_ptr2[options.action * 3];
    cconfig[1].ONaction_btn = opt_button_ptr2[options.action * 3 + 1];
    cconfig[1].OFFaction_btn = opt_button_ptr2[options.action * 3 + 2];

    cconfig[1].cancel_btn = opt_button_ptr2[options.cancel * 3];
    cconfig[1].ONcancel_btn = opt_button_ptr2[options.cancel * 3 + 1];
    cconfig[1].OFFcancel_btn = opt_button_ptr2[options.cancel * 3 + 2];

    cconfig[1].accept_btn = opt_button_ptr2[options.accept * 3];
    cconfig[1].ONaccept_btn = opt_button_ptr2[options.accept * 3 + 1];
    cconfig[1].OFFaccept_btn = opt_button_ptr2[options.accept * 3 + 2];

    cconfig[1].delete_btn = opt_button_ptr2[options.delete * 3];
    cconfig[1].ONdelete_btn = opt_button_ptr2[options.delete * 3 + 1];
    cconfig[1].OFFdelete_btn = opt_button_ptr2[options.delete * 3 + 2];

    for (i = 0; i < 3; i++) {
        int *value = &options.L_stick + i;

        if (*value == 1) {
            options.move_pointer = i;
        }
        if (*value == 2) {
            options.scroll = i;
        }
    }

    cconfig[0].pointer = (options.move_pointer + 1) % 3 + 1;
    cconfig[0].scroll = (options.scroll + 1) % 3 + 1;

    cconfig[0].pointer_x = &controller1.JOYRx;
    cconfig[0].pointer_y = &controller1.JOYRy;

    cconfig[1].pointer = (options.move_pointer + 1) % 3 + 1;
    cconfig[1].scroll = (options.scroll + 1) % 3 + 1;

    cconfig[1].pointer_x = &controller2.JOYRx;
    cconfig[1].pointer_y = &controller2.JOYRy;
}

/*
================
set_pointer_movement_from_options
================
*/
void set_pointer_movement_from_options(void)
{
    pointer.min_speed = options.pointer_min * 256 / 100;
    pointer.max_speed = options.pointer_max * 128 / 100 + 128;
    pointer.speed_point = options.pointer_accel * 256 / 100;
    Update_accel_curve(&pointer);
}

/*
================
opt_sound_vol_slider_callback
================
*/
void opt_sound_vol_slider_callback(int value)
{
    options.master_vol = value;
    set_master_volume(options.master_vol);
}

/*
================
opt_sfx_vol_slider_callback
================
*/
void opt_sfx_vol_slider_callback(int value)
{
    options.sfx_vol = value;
    set_sfx_volume(options.sfx_vol);
}

/*
================
opt_interface_min_slider_callback

Moves the other slider along, as the smallest speed may not be more than 50 above the largest
================
*/
void opt_interface_min_slider_callback(int value)
{
    options.pointer_min = value;
    if (options.pointer_min - 50 > options.pointer_max) {
        options.pointer_max = options.pointer_min - 50;
        set_slider_value(opt_interface_slider[1], options.pointer_max);
    }
    set_pointer_movement_from_options();
}

/*
================
opt_interface_max_slider_callback
================
*/
void opt_interface_max_slider_callback(int value)
{
    options.pointer_max = value;
    if (options.pointer_min - 50 > options.pointer_max) {
        options.pointer_min = options.pointer_max + 50;
        set_slider_value(opt_interface_slider[0], options.pointer_min);
    }
    set_pointer_movement_from_options();
}

/*
================
opt_interface_accel_slider_callback
================
*/
void opt_interface_accel_slider_callback(int value)
{
    options.pointer_accel = value;
    set_pointer_movement_from_options();
}

/*
================
set_memory_levels

How much of the 18 MB song and video take, in percent. Shows 1 if there is less, but something
================
*/
void set_memory_levels(void)
{
    int i;

    song_mem_used = nm_counters[1].used_mem * 100 / 0x1200000;
    video_mem_used = nm_counters[2].used_mem * 100 / 0x1200000;
    if (song_mem_used == 0) {
        for (i = 0; i < 256; i++) {
            if (sample_ptr[i].alloc_location) {
                song_mem_used = 1;
            }
        }
    }
    if (video_mem_used == 0) {
        if (Video_riff_palette->total_nr_items > 0) {
            video_mem_used = 1;
        }
    }
}

/*
================
opt_check_settings

May the page be left? Not if an action has no button, or two. Also takes back a skin or pointer that was looked at but
not chosen
================
*/
int opt_check_settings(void)
{
    int i;

    if (current_opt_mode == 5) {
        int j;
        int found;

        for (i = 1; i < NUM_ASSIGNABLE_BUTTONS; i++) {
            found = 0;
            for (j = 0; j < 6; j++) {
                int *value = &options.triangle + j;

                if (*value == i) {
                    if (found) {
                        int temp_message = Create_Message2(0, LANG_OPT_SOUND_OPTIONS, 1, 1, 0, NULL, NULL);

                        sprintf(messages[temp_message]->message_text,
                                language[LANG_OPT_BUTTON_ASSIGNED_MORE_THAN_ONCE].string, *opt_assignable_buttons[i]);
                        *controller1.OFFcancel_btn = 0;
                        return 0;
                    } else {
                        found = 1;
                    }
                }
            }
            if (found == 0) {
                int temp_message = Create_Message2(0, LANG_OPT_SOUND_OPTIONS, 1, 1, 0, NULL, NULL);

                sprintf(messages[temp_message]->message_text, language[LANG_OPT_BUTTON_UNASSIGNED].string,
                        *opt_assignable_buttons[i]);
                *controller1.OFFcancel_btn = 0;
                return 0;
            }
        }
        for (i = 1; i < NUM_ASSIGNABLE_MOV_BUTTONS; i++) {
            found = 0;
            for (j = 0; j < 3; j++) {
                int *value = &options.L_stick + j;

                if (*value == i) {
                    if (found) {
                        int temp_message = Create_Message2(0, LANG_OPT_SOUND_OPTIONS, 1, 1, 0, NULL, NULL);

                        sprintf(messages[temp_message]->message_text,
                                language[LANG_OPT_BUTTON_ASSIGNED_MORE_THAN_ONCE].string,
                                *opt_mov_assignable_buttons[i]);
                        *controller1.OFFcancel_btn = 0;
                        return 0;
                    } else {
                        found = 1;
                    }
                }
            }
            if (found == 0) {
                int temp_message = Create_Message2(0, LANG_OPT_SOUND_OPTIONS, 1, 1, 0, NULL, NULL);

                sprintf(messages[temp_message]->message_text, language[LANG_OPT_MOVEMENT_UNASSIGNED].string,
                        *opt_mov_assignable_buttons[i]);
                *controller1.OFFcancel_btn = 0;
                return 0;
            }
        }
    }
    if (current_opt_mode == 6) {
        options.skin = g_nWhichSkin;
    }

    if (current_opt_mode == 4) {
        int change_pointer = 0;

        if (options.pointer >= 9) {
            if ((options.hidden_skins >> (options.pointer - 9)) & 1) {
                change_pointer = 1;
            }
        } else {
            change_pointer = 1;
        }
        if (change_pointer == 0) {
            options.pointer = pointer_in_use;
        }
    }

    return 1;
}

/*
================
options_switch_mode

Closes one page and opens another
================
*/
int options_switch_mode(int old_opt_mode, int new_opt_mode)
{
    int i;

    switch (old_opt_mode) {
    case 1:
        for (i = 0; i < NUM_OPT_SOUND_ICONS; i++) {
            BF_IconUnPrint(&opt_sound_icon_id[i]);
        }
        for (i = 0; i < 11; i++) {
            Destroy_Button(opt_sound_button[i]);
            opt_sound_button[i] = NULL;
        }
        set_master_volume(options.master_vol);
        set_time_sig(options.time_sig);

        destroy_slider(&opt_sound_slider);
        destroy_slider(&opt_sfx_vol_slider);
        break;
    case 2:
        for (i = 0; i < NUM_OPT_VIDEO_ICONS; i++) {
            BF_IconUnPrint(&opt_video_icon_id[i]);
        }
        for (i = 0; i < 6; i++) {
            Destroy_Button(opt_video_button[i]);
            opt_video_button[i] = NULL;
        }
        break;
    case 3:
        for (i = 0; i < NUM_OPT_MEMORY_ICONS; i++) {
            BF_IconUnPrint(&opt_memory_icon_id[i]);
        }
        for (i = 0; i < 5; i++) {
            Destroy_Button(opt_memory_button[i]);
            opt_memory_button[i] = NULL;
        }
        break;
    case 4:
        for (i = 0; i < NUM_OPT_INTERFACE_ICONS; i++) {
            BF_IconUnPrint(&opt_interface_icon_id[i]);
        }
        for (i = 0; i < 7; i++) {
            Destroy_Button(opt_interface_button[i]);
            opt_interface_button[i] = NULL;
        }
        for (i = 0; i < 14; i++) {
            free_sprite_list_tex(opt_interface_pointer_sprite[i]);
            free_vram_allocation(&opt_interface_pointer_gfx[i]);
        }

        for (i = 0; i < 3; i++) {
            destroy_slider(&opt_interface_slider[i]);
        }
        break;
    case 7:
        free_sprite_list(screen_position_bg_sprite);
        enable_pointer();
        reenstate_pointer();
        for (i = 0; i < NUM_OPT_SCREENPOS_ICONS; i++) {
            BF_IconUnPrint(&opt_screenpos_icon_id[i]);
        }
        break;
    case 5:
        set_controller_buttons_from_options();

        for (i = 0; i < NUM_OPT_CONTROLLER_ICONS; i++) {
            BF_IconUnPrint(&opt_controller_icon_id[i]);
        }
        for (i = 0; i < 11; i++) {
            Destroy_Button(opt_controller_button[i]);
            opt_controller_button[i] = NULL;
        }
        break;
    case 6:
        for (i = 0; i < NUM_OPT_SKINS_ICONS; i++) {
            BF_IconUnPrint(&opt_skins_icon_id[i]);
        }
        for (i = 0; i < 2; i++) {
            Destroy_Button(opt_skins_button[i]);
            opt_skins_button[i] = NULL;
        }
        for (i = 0; i < 5; i++) {
            Destroy_Button(opt_skins_thumbnail_button[i]);
            opt_skins_thumbnail_cursor_over[i] = 0;
        }

        for (i = 0; i < 14; i++) {
            free_sprite_list_tex(opt_skins_sprite[i]);
            free_vram_allocation(&opt_skins_gfx[i]);

            free_sprite_list_tex(opt_skins_preview_sprite[i]);
            free_vram_allocation(&opt_skins_preview_gfx[i]);
        }

        free_tri_list_smooth(opt_skin_fade_tri[0]);
        free_tri_list_smooth(opt_skin_fade_tri[1]);
        break;
    }

    switch (new_opt_mode) {
    case 0:
    case 8:
        nSkinId = WadMiniInit("ee/interface/Skins/files.wad");
        nPntrId = WadMiniInit("ee/pointers/files.wad");

        memcpy(&old_options, &options, sizeof(old_options));

        for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
            opt_top_icon_id[i] = BF_IconPrint(opt_top_icon_info[i].icon, opt_top_icon_info[i].x, opt_top_icon_info[i].y,
                    3900, 0x80FFDF28, 0);
        }

        for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_top_icon_info[i].icon, &width, &height);

            opt_top_button[i] = Create_Button(opt_top_icon_info[i].x, opt_top_icon_info[i].y, width, height,
                    click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL, opt_top_icon_info[i].tool_tip);

            opt_top_button[i]->data_store = &opt_top_cursor_over[i];
            opt_top_cursor_over[i] = 0;
        }
        for (i = 0; i < NUM_OPT_BG_ICONS; i++) {
            opt_bg_icon_id[i] = BF_IconPrint(opt_bg_icon_info[i].icon, opt_bg_icon_info[i].x, opt_bg_icon_info[i].y,
                    2700, 0x80FFDF28, opt_bg_icon_info[i].tool_tip);
        }

        opt_wanky_save_icon_id = BF_IconPrint(ICON_OPTIONS_SESSSAVE_OFF, 493, 30, 3900, 0x80FFDF28, 0);
        {
            int width;
            int height;

            BF_IconGetSize(ICON_OPTIONS_SESSSAVE_OFF, &width, &height);
            opt_wanky_save_button = Create_Button(493, 30, width, height, click_fx_dummy, NULL, set_cursor_over,
                    reset_cursor_over, 1, NULL, SAVE_CONFIGURATION);

            opt_wanky_save_button->data_store = &opt_wanky_save_cursor_over;
            opt_wanky_save_cursor_over = 0;
        }
        if (new_opt_mode == 0) {
            options_switch_mode(-1, 1);
        } else {
            options_switch_mode(-1, 5);
        }
        reenstate_pointer();
        break;
    case 1:
        for (i = 0; i < NUM_OPT_SOUND_ICONS; i++) {
            opt_sound_icon_id[i] = BF_IconPrint(opt_sound_icon_info[i].icon, opt_sound_icon_info[i].x,
                    opt_sound_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < 11; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_sound_icon_info[i].icon, &width, &height);

            opt_sound_button[i] = Create_Button(opt_sound_icon_info[i].x, opt_sound_icon_info[i].y, width, height,
                    click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL, opt_sound_icon_info[i].tool_tip);

            opt_sound_button[i]->data_store = &opt_sound_cursor_over[i];
            opt_sound_cursor_over[i] = 0;
        }

        opt_sound_slider = create_slider(opt_sound_slider_info[0].x, opt_sound_slider_info[0].y,
                opt_sound_slider_info[1].x, opt_sound_slider_info[1].y, 2700, 0, 0, 100, options.master_vol,
                opt_sound_vol_slider_callback, opt_sound_slider_info[0].icon, opt_sound_slider_info[0].tool_tip,
                opt_sound_slider_info[1].icon, opt_sound_slider_info[1].tool_tip, opt_sound_slider_info[2].icon,
                opt_sound_slider_info[2].tool_tip, 3);

        opt_sfx_vol_slider = create_slider(opt_sfx_vol_slider_info[0].x, opt_sfx_vol_slider_info[0].y,
                opt_sfx_vol_slider_info[1].x, opt_sfx_vol_slider_info[1].y, 2700, 0, 0, 100, options.sfx_vol,
                opt_sfx_vol_slider_callback, opt_sfx_vol_slider_info[0].icon, opt_sfx_vol_slider_info[0].tool_tip,
                opt_sfx_vol_slider_info[1].icon, opt_sfx_vol_slider_info[1].tool_tip, opt_sfx_vol_slider_info[2].icon,
                opt_sfx_vol_slider_info[2].tool_tip, 3);

        current_opt_mode = 1;
        break;
    case 2:
        for (i = 0; i < NUM_OPT_VIDEO_ICONS; i++) {
            opt_video_icon_id[i] = BF_IconPrint(opt_video_icon_info[i].icon, opt_video_icon_info[i].x,
                    opt_video_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < 6; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_video_icon_info[i].icon, &width, &height);

            opt_video_button[i] = Create_Button(opt_video_icon_info[i].x, opt_video_icon_info[i].y, width, height,
                    click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL, opt_video_icon_info[i].tool_tip);

            opt_video_button[i]->data_store = &opt_video_cursor_over[i];
            opt_video_cursor_over[i] = 0;
        }

        current_opt_mode = 2;
        break;
    case 3:
        set_memory_levels();

        for (i = 0; i < NUM_OPT_MEMORY_ICONS; i++) {
            opt_memory_icon_id[i] = BF_IconPrint(opt_memory_icon_info[i].icon, opt_memory_icon_info[i].x,
                    opt_memory_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < 5; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_memory_icon_info[i].icon, &width, &height);

            opt_memory_button[i] = Create_Button(opt_memory_icon_info[i].x, opt_memory_icon_info[i].y, width, height,
                    click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                    opt_memory_icon_info[i].tool_tip);

            opt_memory_button[i]->data_store = &opt_memory_cursor_over[i];
            opt_memory_cursor_over[i] = 0;
        }

        current_opt_mode = 3;
        break;
    case 4:
        pointer_in_use = options.pointer;

        for (i = 0; i < NUM_OPT_INTERFACE_ICONS; i++) {
            opt_interface_icon_id[i] = BF_IconPrint(opt_interface_icon_info[i].icon, opt_interface_icon_info[i].x,
                    opt_interface_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < 7; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_interface_icon_info[i].icon, &width, &height);

            opt_interface_button[i] = Create_Button(opt_interface_icon_info[i].x, opt_interface_icon_info[i].y, width,
                    height, click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                    opt_interface_icon_info[i].tool_tip);

            opt_interface_button[i]->data_store = &opt_interface_cursor_over[i];
            opt_interface_cursor_over[i] = 0;
        }

        opt_interface_slider[0] = create_slider(opt_interface_slider_info[0][0].x, opt_interface_slider_info[0][0].y,
                opt_interface_slider_info[0][1].x, opt_interface_slider_info[0][1].y, 2700, 0, 0, 100,
                options.pointer_min, opt_interface_min_slider_callback, opt_interface_slider_info[0][0].icon,
                opt_interface_slider_info[0][0].tool_tip, opt_interface_slider_info[0][1].icon,
                opt_interface_slider_info[0][1].tool_tip, opt_interface_slider_info[0][2].icon,
                opt_interface_slider_info[0][2].tool_tip, 3);

        opt_interface_slider[1] = create_slider(opt_interface_slider_info[1][0].x, opt_interface_slider_info[1][0].y,
                opt_interface_slider_info[1][1].x, opt_interface_slider_info[1][1].y, 2700, 0, 0, 100,
                options.pointer_max, opt_interface_max_slider_callback, opt_interface_slider_info[1][0].icon,
                opt_interface_slider_info[1][0].tool_tip, opt_interface_slider_info[1][1].icon,
                opt_interface_slider_info[1][1].tool_tip, opt_interface_slider_info[1][2].icon,
                opt_interface_slider_info[1][2].tool_tip, 3);

        opt_interface_slider[2] = create_slider(opt_interface_slider_info[2][0].x, opt_interface_slider_info[2][0].y,
                opt_interface_slider_info[2][1].x, opt_interface_slider_info[2][1].y, 2700, 0, 0, 100,
                options.pointer_accel, opt_interface_accel_slider_callback, opt_interface_slider_info[2][0].icon,
                opt_interface_slider_info[2][0].tool_tip, opt_interface_slider_info[2][1].icon,
                opt_interface_slider_info[2][1].tool_tip, opt_interface_slider_info[2][2].icon,
                opt_interface_slider_info[2][2].tool_tip, 3);

        current_opt_mode = 4;

        for (i = 0; i < 14; i++) {
            char temp_string[128];

            sprintf(temp_string, opt_interface_pointer_files[i], "_sm");
            load_image(&opt_interface_pointer_gfx[i], temp_string, 2, NORM_PREP);
            opt_interface_pointer_sprite[i] = create_sprite_list_tex(&opt_interface_pointer_gfx[i].TIM2, 1);

            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz1.x = (160 << 4) + 27648;
            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz1.y = (359 << 4) + 28672;
            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz1.z = 2701;

            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz2.x = (224 << 4) + 27648;
            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz2.y = (423 << 4) + 28672;
            opt_interface_pointer_sprite[i]->sprite_set->sprite_list[0].xyz2.z = 2701;
        }

        break;
    case 7:
        disable_pointer();
        remove_pointer();

        screen_x = options.screen_x;
        screen_y = options.screen_y;

        screen_position_bg_sprite = create_sprite_list(1, 640, 480);
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz1.x = 27648;
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz1.y = 28672;
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz1.z = 30000;
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz2.y = (480 << 4) + 28672;
        screen_position_bg_sprite->sprite_set->sprite_list[0].xyz2.z = 30000;
        screen_position_bg_sprite->sprite_set->sprite_list[0].rgb.r = 0;
        screen_position_bg_sprite->sprite_set->sprite_list[0].rgb.g = 0;
        screen_position_bg_sprite->sprite_set->sprite_list[0].rgb.b = 0;
        screen_position_bg_sprite->sprite_set->sprite_list[0].rgb.a = 100;

        for (i = 0; i < NUM_OPT_SCREENPOS_ICONS; i++) {
            opt_screenpos_icon_id[i] = BF_IconPrint(opt_screenpos_icon_info[i].icon, opt_screenpos_icon_info[i].x,
                    opt_screenpos_icon_info[i].y, 30005, 0x80FFDF28, opt_screenpos_icon_info[i].tool_tip);
        }

        current_opt_mode = 7;
        break;
    case 5:
        for (i = 0; i < NUM_OPT_CONTROLLER_ICONS; i++) {
            opt_controller_icon_id[i] = BF_IconPrint(opt_controller_icon_info[i].icon, opt_controller_icon_info[i].x,
                    opt_controller_icon_info[i].y, 2700, 0x80FFDF28, 0);
        }

        for (i = 0; i < 11; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_controller_icon_info[i].icon, &width, &height);

            opt_controller_button[i] = Create_Button(opt_controller_icon_info[i].x, opt_controller_icon_info[i].y,
                    width, height, click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL,
                    opt_controller_icon_info[i].tool_tip);

            opt_controller_button[i]->data_store = &opt_controller_cursor_over[i];
            opt_controller_cursor_over[i] = 0;
        }

        current_opt_mode = 5;
        break;
    case 6:
        for (i = 0; i < NUM_OPT_SKINS_ICONS; i++) {
            opt_skins_icon_id[i] = BF_IconPrint(opt_skins_icon_info[i].icon, opt_skins_icon_info[i].x,
                    opt_skins_icon_info[i].y, 2700, 0x80FFDF28, i == 0 ? 2 : 0);
        }

        for (i = 0; i < 2; i++) {
            int width;
            int height;

            BF_IconGetSize(opt_skins_icon_info[i].icon, &width, &height);

            opt_skins_button[i] = Create_Button(opt_skins_icon_info[i].x, opt_skins_icon_info[i].y, width, height,
                    click_fx_dummy, NULL, set_cursor_over, reset_cursor_over, 1, NULL, opt_skins_icon_info[i].tool_tip);

            opt_skins_button[i]->data_store = &opt_skins_cursor_over[i];
            opt_skins_cursor_over[i] = 0;
        }

        for (i = 0; i < 5; i++) {
            opt_skins_thumbnail_button[i] = Create_Button(opt_skins_thumb_nails_x[i], 335, 64, 64, click_fx_dummy, NULL,
                    set_cursor_over, reset_cursor_over, 1, NULL, NO_MESSAGE);

            opt_skins_thumbnail_button[i]->data_store = &opt_skins_thumbnail_cursor_over[i];
            opt_skins_thumbnail_cursor_over[i] = 0;
        }

        opt_skins_preview_button = Create_Button(226, 196, 174, 128, click_fx_dummy, NULL, set_cursor_over,
                reset_cursor_over, 1, NULL, LANG_OPT_SELECT_SKIN);

        opt_skins_preview_button->data_store = &opt_skins_preview_cursor_over;
        opt_skins_preview_cursor_over = 0;

        current_opt_mode = 6;

        for (i = 0; i < 14; i++) {
            char temp_string[128];

            sprintf(temp_string, opt_skins_gfx_files[i], "_small");

            load_image(&opt_skins_gfx[i], temp_string, 2, NO_PREP);
            opt_skins_sprite[i] = create_sprite_list_tex(&opt_skins_gfx[i].TIM2, 1);

            opt_skins_sprite[i]->sprite_set->sprite_list[0].xyz1.y = (335 << 4) + 28672;
            opt_skins_sprite[i]->sprite_set->sprite_list[0].xyz1.z = 2700;

            opt_skins_sprite[i]->sprite_set->sprite_list[0].xyz2.y = (399 << 4) + 28672;
            opt_skins_sprite[i]->sprite_set->sprite_list[0].xyz2.z = 2700;

            sprintf(temp_string, opt_skins_gfx_files[i], "");

            load_image(&opt_skins_preview_gfx[i], temp_string, 3, NO_PREP);
            opt_skins_preview_sprite[i] = create_sprite_list_tex(&opt_skins_preview_gfx[i].TIM2, 1);

            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz1.x = (185 << 4) + 27648;
            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz1.y = (196 << 4) + 28672;
            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz1.z = 2700;

            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz2.x = (441 << 4) + 27648;
            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz2.y = (324 << 4) + 28672;
            opt_skins_preview_sprite[i]->sprite_set->sprite_list[0].xyz2.z = 2700;
        }
        {
            TRI_LIST_SMOOTH *pTris;

            opt_skin_fade_tri[0] = create_tri_list_smooth(2);
            pTris = opt_skin_fade_tri[0];

            pTris->tri_set->tri_list[0].xyz1.x = (opt_skins_thumb_nails_x[0] << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz1.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz1.z = 2701;
            // colour and q at once: black with alpha 128 and 1.0f
            *(long *) &pTris->tri_set->tri_list[0].rgb1 = 0x3F80000080000000L;

            pTris->tri_set->tri_list[0].xyz2.x = (opt_skins_thumb_nails_x[0] << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz2.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz2.z = 2701;
            *(long *) &pTris->tri_set->tri_list[0].rgb2 = 0x3F80000080000000L;

            pTris->tri_set->tri_list[0].xyz3.x = ((opt_skins_thumb_nails_x[1] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz3.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz3.z = 2701;
            *(long *) &pTris->tri_set->tri_list[0].rgb3 = 0x3F80000020000000L;

            pTris->tri_set->tri_list[1].xyz1.x = ((opt_skins_thumb_nails_x[1] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz1.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz1.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb1 = 0x3F80000020000000L;

            pTris->tri_set->tri_list[1].xyz2.x = ((opt_skins_thumb_nails_x[1] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz2.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz2.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb2 = 0x3F80000020000000L;

            pTris->tri_set->tri_list[1].xyz3.x = (opt_skins_thumb_nails_x[0] << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz3.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz3.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb3 = 0x3F80000080000000L;

            opt_skin_fade_tri[1] = create_tri_list_smooth(2);
            pTris = opt_skin_fade_tri[1];

            pTris->tri_set->tri_list[0].xyz1.x = (opt_skins_thumb_nails_x[3] << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz1.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz1.z = 2701;
            *(long *) &pTris->tri_set->tri_list[0].rgb1 = 0x3F80000020000000L;

            pTris->tri_set->tri_list[0].xyz2.x = (opt_skins_thumb_nails_x[3] << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz2.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz2.z = 2701;
            *(long *) &pTris->tri_set->tri_list[0].rgb2 = 0x3F80000020000000L;

            pTris->tri_set->tri_list[0].xyz3.x = ((opt_skins_thumb_nails_x[4] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[0].xyz3.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[0].xyz3.z = 2701;
            *(long *) &pTris->tri_set->tri_list[0].rgb3 = 0x3F80000080000000L;

            pTris->tri_set->tri_list[1].xyz1.x = ((opt_skins_thumb_nails_x[4] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz1.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz1.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb1 = 0x3F80000080000000L;

            pTris->tri_set->tri_list[1].xyz2.x = ((opt_skins_thumb_nails_x[4] + 64) << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz2.y = (335 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz2.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb2 = 0x3F80000080000000L;

            pTris->tri_set->tri_list[1].xyz3.x = (opt_skins_thumb_nails_x[3] << 4) + 27648;
            pTris->tri_set->tri_list[1].xyz3.y = (399 << 4) + 28672;
            pTris->tri_set->tri_list[1].xyz3.z = 2701;
            *(long *) &pTris->tri_set->tri_list[1].rgb3 = 0x3F80000020000000L;
            break;
        }
    }

    if (new_opt_mode == -1) {
        if (return_to_intro) {
            intro_init();
        } else {
            modecontrol_change_mode(1);
        }
    }
    return 1;
}

/*
================
options_mode_init
================
*/
int options_mode_init(void)
{
    current_opt_mode = 0;

    return 1;
}

/*
================
options_render
================
*/
void options_render(void)
{
    int x = 0;
    int y = 0;
    int alpha = 128;
    int offset_x = 10;
    int offset_y;
    char temp_string[128];
    int i;
    int r;
    int g;
    int b;

    offset_y = 1;

    r = 40;
    g = 223;
    b = 255;

    if (current_opt_mode == -1) {
        return;
    }
    for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
        if (current_opt_mode - 1 == i) {
            BF_IconEditIcon(opt_top_icon_id[i], opt_top_icon_info[i].icon + 6);
        } else {
            BF_IconEditIcon(opt_top_icon_id[i], opt_top_icon_info[i].icon);
        }
    }
    switch (current_opt_mode) {
    case 1:
        for (i = 0; i < 6; i++) {
            if (options.time_sig - 2 == i) {
                BF_IconEditIcon(opt_sound_icon_id[i + 5], opt_sound_icon_info[OPT_SOUND_ICON_TIME_SIGNATURE_1].icon
                        + i * 2 + 1);
            } else {
                BF_IconEditIcon(opt_sound_icon_id[i + 5], opt_sound_icon_info[OPT_SOUND_ICON_TIME_SIGNATURE_1].icon + i
                        * 2);
            }
        }
        BF_IconEditIcon(opt_sound_icon_id[OPT_SOUND_ICON_RIFFEDITOR_ON],
                opt_sound_icon_info[OPT_SOUND_ICON_RIFFEDITOR_ON].icon + options.riff_edit_on_off);
        BF_IconEditIcon(opt_sound_icon_id[OPT_SOUND_ICON_RIFFEDITOR_OFF],
                opt_sound_icon_info[OPT_SOUND_ICON_RIFFEDITOR_OFF].icon + (options.riff_edit_on_off == 0));

        BF_IconEditIcon(opt_sound_icon_id[OPT_SOUND_ICON_METRONOME_ON],
                opt_sound_icon_info[OPT_SOUND_ICON_METRONOME_ON].icon + (options.metronome == 1));
        BF_IconEditIcon(opt_sound_icon_id[OPT_SOUND_ICON_METRONOME_OFF],
                opt_sound_icon_info[OPT_SOUND_ICON_METRONOME_OFF].icon + (options.metronome == 0));
        BF_IconEditIcon(opt_sound_icon_id[OPT_SOUND_ICON_METRONOME_LEAD],
                opt_sound_icon_info[OPT_SOUND_ICON_METRONOME_LEAD].icon + (options.metronome == 2));

        BF_FntPrint(language[LANG_OPT_SOUND_OPTIONS].string,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 45,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_MASTER_VOLUME].string,
                opt_sound_icon_info[OPT_SOUND_ICON_VOLUME_BG_L].x + offset_x + x,
                opt_sound_icon_info[OPT_SOUND_ICON_VOLUME_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_SFX_VOLUME].string,
                opt_sound_icon_info[OPT_SOUND_ICON_SFX_VOLUME_BG_L].x + offset_x + x,
                opt_sound_icon_info[OPT_SOUND_ICON_SFX_VOLUME_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_TIME_SIGNATURE].string,
                opt_sound_icon_info[OPT_SOUND_ICON_TIME_SIG_BG_L].x + offset_x + x,
                opt_sound_icon_info[OPT_SOUND_ICON_TIME_SIG_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_METRONOME].string,
                opt_sound_icon_info[OPT_SOUND_ICON_METRONOME_BG_L].x + offset_x + x,
                opt_sound_icon_info[OPT_SOUND_ICON_METRONOME_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_RIFF_EDITOR].string,
                opt_sound_icon_info[OPT_SOUND_ICON_RIFFEDITOR_BG_L].x + offset_x + x,
                opt_sound_icon_info[OPT_SOUND_ICON_RIFFEDITOR_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
        break;
    case 2:
        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CONFIRM_1],
                opt_video_icon_info[OPT_VIDEO_ICON_CONFIRM_1].icon + options.video_fullscreen_info);
        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CANCEL_1],
                opt_video_icon_info[OPT_VIDEO_ICON_CANCEL_1].icon + (options.video_fullscreen_info == 0));

        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CONFIRM_2],
                opt_video_icon_info[OPT_VIDEO_ICON_CONFIRM_2].icon + options.video_mode);
        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CANCEL_2],
                opt_video_icon_info[OPT_VIDEO_ICON_CANCEL_2].icon + (options.video_mode == 0));

        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CONFIRM_3],
                opt_video_icon_info[OPT_VIDEO_ICON_CONFIRM_3].icon + options.videoeditor_on_off);
        BF_IconEditIcon(opt_video_icon_id[OPT_VIDEO_ICON_CANCEL_3],
                opt_video_icon_info[OPT_VIDEO_ICON_CANCEL_3].icon + (options.videoeditor_on_off == 0));

        BF_FntPrint(language[LANG_OPT_VIDEO_OPTIONS].string,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 45,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_FULL_SCREEN_INFO].string,
                opt_video_icon_info[OPT_VIDEO_ICON_FULLSCREEN_BG_L].x + offset_x + x,
                opt_video_icon_info[OPT_VIDEO_ICON_FULLSCREEN_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_VIDEO_MODE].string,
                opt_video_icon_info[OPT_VIDEO_ICON_VIDEO_MODE_BG_L].x + offset_x + x,
                opt_video_icon_info[OPT_VIDEO_ICON_VIDEO_MODE_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_VIDEO_EDITOR].string,
                opt_video_icon_info[OPT_VIDEO_ICON_VIDEO_EDITOR_BG_L].x + offset_x + x,
                opt_video_icon_info[OPT_VIDEO_ICON_VIDEO_EDITOR_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
        break;
    case 3:
        BF_FntPrint(language[TOOL_TIP_0376].string, opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 50,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_CLEAR_SONG_TRACKS].string,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_L].x + offset_x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_TRACKS_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_CLEAR_VIDEO_TRACKS].string,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_L].x + offset_x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_TRACKS_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_CLEAR_SONG].string,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_BG_L].x + offset_x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_CLEAR_VIDEO].string,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_BG_L].x + offset_x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_CLEAR_ALL].string,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_ALL_BG_L].x + offset_x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_ALL_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        sprintf(temp_string, "%d%%", song_mem_used);
        BF_FntPrintRight(temp_string, opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_BG_R].x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_SONG_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        sprintf(temp_string, "%d%%", video_mem_used);
        BF_FntPrintRight(temp_string, opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_BG_R].x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_VIDEO_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        sprintf(temp_string, "%d%%", song_mem_used + video_mem_used);
        BF_FntPrintRight(temp_string, opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_ALL_BG_R].x + x,
                opt_memory_icon_info[OPT_MEMORY_ICON_CLEAR_ALL_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
        break;
    case 4:
        BF_IconEditIcon(opt_interface_icon_id[OPT_INTERFACE_ICON_HORIZ_1],
                opt_interface_icon_info[OPT_INTERFACE_ICON_HORIZ_1].icon + (options.track_scroll_v_h == 0));
        BF_IconEditIcon(opt_interface_icon_id[OPT_INTERFACE_ICON_VERT_1],
                opt_interface_icon_info[OPT_INTERFACE_ICON_VERT_1].icon + options.track_scroll_v_h);

        BF_IconEditIcon(opt_interface_icon_id[OPT_INTERFACE_ICON_HORIZ_2],
                opt_interface_icon_info[OPT_INTERFACE_ICON_HORIZ_2].icon + (options.riff_scroll_v_h == 0));
        BF_IconEditIcon(opt_interface_icon_id[OPT_INTERFACE_ICON_VERT_2],
                opt_interface_icon_info[OPT_INTERFACE_ICON_VERT_2].icon + options.riff_scroll_v_h);

        BF_FntPrint(language[LANG_OPT_INTERFACE_OPTIONS].string,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 55,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_SCREEN_POSITION].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_SCREEN_POS_BG_L].x + offset_x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_SCREEN_POS_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_TRACK_EDITOR_GRID].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_L].x + offset_x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_TRACKEDITOR_GRID_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_RIFF_EDITOR_GRID].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_L].x + offset_x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_RIFFEDITOR_GRID_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrint(language[LANG_OPT_POINTER].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_GRID_BG_L].x + offset_x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_GRID_BG_L].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintRight(language[LANG_OPT_MIN].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_GRID_BG_R].x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_GRID_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintRight(language[LANG_OPT_MAX].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_MAX_BG_R].x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_MAX_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintRight(language[LANG_OPT_ACC].string,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_ACCEL_BG_R].x + x,
                opt_interface_icon_info[OPT_INTERFACE_ICON_POINTER_ACCEL_BG_R].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
        {
            int skin;

            skin = options.pointer;
            if (skin >= 9) {
                if (!((options.hidden_skins >> (skin - 9)) & 1)) {
                    skin = 13;
                }
            }
            render_sprite_list_tex(opt_interface_pointer_sprite[skin]);
            break;
        }
    case 7:
        render_sprite_list(screen_position_bg_sprite);

        BF_FntPrintCentre(language[LANG_OPT_SCREEN_POS_USE_D_PAD].string, 320, 320,
                opt_screenpos_icon_info[OPT_SCREENPOS_ICON_ARROW_CENTER_B].y + 50, 30005, (alpha << 24) | 0xFFFFFF,
                FONT_SIZE_NORM);

        for (i = 0; i < 4; i++) {
            BF_IconEditRGBA(opt_screenpos_icon_id[i + 4], (alpha << 24) | 0xFFDF28);
        }
        if (controller1.Up) {
            BF_IconEditRGBA(opt_screenpos_icon_id[OPT_SCREENPOS_ICON_ARROW_CENTER_T], (alpha << 24) | 0xFFFFFF);
        }
        if (controller1.Down) {
            BF_IconEditRGBA(opt_screenpos_icon_id[OPT_SCREENPOS_ICON_ARROW_CENTER_B], (alpha << 24) | 0xFFFFFF);
        }
        if (controller1.Left) {
            BF_IconEditRGBA(opt_screenpos_icon_id[OPT_SCREENPOS_ICON_ARROW_CENTER_L], (alpha << 24) | 0xFFFFFF);
        }
        if (controller1.Right) {
            BF_IconEditRGBA(opt_screenpos_icon_id[OPT_SCREENPOS_ICON_ARROW_CENTER_R], (alpha << 24) | 0xFFFFFF);
        }
        break;
    case 5:
        BF_FntPrint(language[LANG_OPT_CONTROLLER_OPTIONS].string,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 60,
                opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.L3],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L3_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L3_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L3_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.R3],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R3_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R3_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R3_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_mov_assignable_buttons[options.L_stick],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L_STICK_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L_STICK_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_L_STICK_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_mov_assignable_buttons[options.R_stick],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R_STICK_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R_STICK_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_R_STICK_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_mov_assignable_buttons[options.D_pad],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_D_PAD_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_D_PAD_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_D_PAD_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.triangle],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_TRIANGLE_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_TRIANGLE_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_TRIANGLE_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.circle],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CIRCLE_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CIRCLE_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CIRCLE_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.cross],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CROSS_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CROSS_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_CROSS_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);

        BF_FntPrintCentre(*opt_assignable_buttons[options.square],
                opt_controller_icon_info[OPT_CONTROLLER_ICON_SQUARE_BG_M].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_SQUARE_BG_R].x + x,
                opt_controller_icon_info[OPT_CONTROLLER_ICON_SQUARE_BG_M].y + offset_y + y, 2701,
                (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
        break;
    case 6:
        {
            int pulse_alpha;

            opt_pulse_counter += 0.1;
            pulse_alpha = (int) (sinf(opt_pulse_counter) * 32.0f + 32.0f);
            BF_IconEditRGBA(opt_skins_icon_id[OPT_SKINS_ICON_BORDER_TOP], pulse_alpha << 24);
            BF_IconEditRGBA(opt_skins_icon_id[OPT_SKINS_ICON_BORDER_BOTTOM], pulse_alpha << 24);

            BF_FntPrint(language[LANG_OPT_SKIN_SELECTION].string,
                    opt_bg_icon_info[OPT_BG_ICON_TITLE_L].x + offset_x + x + 50,
                    opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                    (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
            {
                int display_it = 0;

                if (options.skin >= 9) {
                    if ((options.hidden_skins >> (options.skin - 9)) & 1) {
                        display_it = 1;
                    }
                } else {
                    display_it = 1;
                }
                if (display_it) {
                    BF_FntPrintRight(skin_name_string[options.skin],
                            opt_bg_icon_info[OPT_BG_ICON_TITLE_R].x + offset_x + x - 10,
                            opt_bg_icon_info[OPT_BG_ICON_TITLE_L].y + offset_y + y + 3, 2701,
                            (g << 8) | r | (b << 16) | (alpha << 24), FONT_SIZE_NORM);
                }
            }

            for (i = 0; i < 5; i++) {
                int skin = (i - 2 + options.skin) % 13;

                if (skin < 0) {
                    skin += 13;
                }
                if (skin >= 9) {
                    if (!((options.hidden_skins >> (skin - 9)) & 1)) {
                        skin = 13;
                    }
                }
                opt_skins_sprite[skin]->sprite_set->sprite_list[0].xyz1.x = (opt_skins_thumb_nails_x[i] << 4) + 27648;
                opt_skins_sprite[skin]->sprite_set->sprite_list[0].xyz2.x = ((opt_skins_thumb_nails_x[i] + 64) << 4)
                        + 27648;
                render_sprite_list_tex(opt_skins_sprite[skin]);
            }
            {
                int address = 0x2C00;
                int skin = options.skin;

                if (skin >= 9) {
                    if (!((options.hidden_skins >> (skin - 9)) & 1)) {
                        skin = 13;
                    }
                }
                SendTIM2toVRAM(&opt_skins_preview_gfx[skin].TIM2, (u_int *) &address, 0, 0, 0, 1);
                render_sprite_list_tex(opt_skins_preview_sprite[skin]);
            }

            render_tri_list_smooth(opt_skin_fade_tri[0]);
            render_tri_list_smooth(opt_skin_fade_tri[1]);
        }
        break;
    }
}

/*
================
clear_song_tracks
================
*/
void clear_song_tracks(void)
{
    song_clear_all();
    update_grid(song_grid);
    set_memory_levels();
}

/*
================
clear_video_tracks
================
*/
void clear_video_tracks(void)
{
    Clear_Video_Track_Data();
    update_grid(video_grid);
    update_grid(song_grid);
    set_memory_levels();
}

/*
================
clear_song
================
*/
void clear_song(void)
{
    wipe_entire_song();
    set_memory_levels();
}

/*
================
clear_video
================
*/
void clear_video(void)
{
    Clear_all_video();
    set_memory_levels();
}

/*
================
clear_song_and_video
================
*/
void clear_song_and_video(void)
{
    wipe_entire_song();
    Clear_all_video();
    set_memory_levels();
}

/*
================
default_controller1
================
*/
void default_controller1(void)
{
    options.triangle = 4;
    options.circle = 0;
    options.cross = 2;
    options.square = 3;
    options.L3 = 0;
    options.R3 = 1;

    options.L_stick = 0;
    options.R_stick = 1;
    options.D_pad = 2;
}

/*
================
default_controller2
================
*/
void default_controller2(void)
{
    options.triangle = 4;
    options.circle = 2;
    options.cross = 0;
    options.square = 3;
    options.L3 = 1;
    options.R3 = 0;

    options.L_stick = 1;
    options.R_stick = 0;
    options.D_pad = 2;
}

/*
================
opt_switch_skin_message_yes
================
*/
void opt_switch_skin_message_yes(void)
{
    char temp_string[128];    // unused in the original as well: the debug info and the stack frame have it

    g_nWhichSkin = options.skin;

    options.pointer = options.skin;
    free_vram_allocation(&pointer_gfx);
    sprintf(temp_string, opt_interface_pointer_files[options.pointer], "");
    load_image(&pointer_gfx, temp_string, 2, NORM_PREP);
}

/*
================
opt_time_sig_message_yes
================
*/
void opt_time_sig_message_yes(void)
{
    options.time_sig = temp_time_sig;

    clear_song_and_video();
}

/*
================
msg_video_mode_off_yes
================
*/
void msg_video_mode_off_yes(void)
{
    clear_video();
    options.video_mode = 0;
    track_grids_resize();
    adjust_track_grids();
}

/*
================
msg_move_screen_yes
================
*/
void msg_move_screen_yes(void)
{
    ResetDisplayDelta();
}

/*
================
msg_move_screen_no
================
*/
void msg_move_screen_no(void)
{
    options.screen_x = screen_x;
    options.screen_y = screen_y;

    ResetDisplayDelta();
}

/*
================
options_loop
================
*/
int options_loop(void)
{
    int i;

    if (current_opt_mode == 0 || current_opt_mode == 8) {
        options_switch_mode(-1, current_opt_mode);
    }

    if (message_active == 0) {
        if (*controller1.OFFcancel_btn) {
            if (current_opt_mode != 7) {
                if (opt_check_settings()) {
                    options_switch_mode(current_opt_mode, -1);
                }
                return 1;
            }
        }

        for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
            Process_Button(opt_top_button[i]);

            if (opt_top_cursor_over[i]) {
                if (*controller1.OFFaction_btn) {
                    if (current_opt_mode != i + 1) {
                        if (opt_check_settings()) {
                            options_switch_mode(current_opt_mode, i + 1);
                        }
                        return 0;
                    }
                }
            }
        }

        Process_Button(opt_wanky_save_button);
        if (opt_wanky_save_cursor_over) {
            if (*controller1.OFFaction_btn) {
                if (opt_check_settings()) {
                    memcard_autosave_config();
                }
            }
        }
        switch (current_opt_mode) {
        case 1:
            for (i = 0; i < 11; i++) {
                Process_Button(opt_sound_button[i]);
            }
            if (*controller1.OFFaction_btn) {
                for (i = 0; i < 6; i++) {
                    if (opt_sound_cursor_over[i + 5]) {
                        if (options.time_sig != i + 2) {
                            int any_track_data = 0;

                            if (get_last_song_pos(1, 1, 0) > 0) {
                                any_track_data = 1;
                            }
                            if (get_last_song_pos(0, 0, 1) >= 2) {
                                any_track_data = 1;
                            }
                            if (any_track_data) {
                                temp_time_sig = i + 2;
                                Create_Message2(1, LANG_OPT_LOSE_SONG, 1, 1, 1, opt_time_sig_message_yes, NULL);
                            } else {
                                options.time_sig = i + 2;
                            }
                        }
                    }
                }
                if (opt_sound_cursor_over[OPT_SOUND_ICON_RIFFEDITOR_ON]) {
                    options.riff_edit_on_off = 1;
                }
                if (opt_sound_cursor_over[OPT_SOUND_ICON_RIFFEDITOR_OFF]) {
                    options.riff_edit_on_off = 0;
                }
                if (opt_sound_cursor_over[OPT_SOUND_ICON_METRONOME_ON]) {
                    options.metronome = 1;
                }
                if (opt_sound_cursor_over[OPT_SOUND_ICON_METRONOME_OFF]) {
                    options.metronome = 0;
                }
                if (opt_sound_cursor_over[OPT_SOUND_ICON_METRONOME_LEAD]) {
                    options.metronome = 2;
                }
            }
            break;
        case 2:
            for (i = 0; i < 6; i++) {
                Process_Button(opt_video_button[i]);
            }
            if (*controller1.OFFaction_btn) {
                if (opt_video_cursor_over[OPT_VIDEO_ICON_CONFIRM_1]) {
                    options.video_fullscreen_info = 1;
                }
                if (opt_video_cursor_over[OPT_VIDEO_ICON_CANCEL_1]) {
                    options.video_fullscreen_info = 0;
                }

                if (opt_video_cursor_over[OPT_VIDEO_ICON_CONFIRM_2]) {
                    options.video_mode = 1;
                    track_grids_resize();
                    adjust_track_grids();
                }
                if (opt_video_cursor_over[OPT_VIDEO_ICON_CANCEL_2]) {
                    if (get_last_song_pos(0, 1, 0)) {
                        Create_Message2(0, LANG_OPT_VIDEO_MODE_OFF, 1, 1, 1, msg_video_mode_off_yes, NULL);
                    } else {
                        options.video_mode = 0;
                        track_grids_resize();
                        adjust_track_grids();
                    }
                }

                if (opt_video_cursor_over[OPT_VIDEO_ICON_CONFIRM_3]) {
                    options.videoeditor_on_off = 1;
                }
                if (opt_video_cursor_over[OPT_VIDEO_ICON_CANCEL_3]) {
                    options.videoeditor_on_off = 0;
                }
            }
            break;
        case 3:
            for (i = 0; i < 5; i++) {
                Process_Button(opt_memory_button[i]);
            }
            if (*controller1.OFFaction_btn) {
                if (opt_memory_cursor_over[OPT_MEMORY_ICON_CONFIRM_1]) {
                    if (get_last_song_pos(1, 0, 0)) {
                        Create_Message2(0, LANG_OPT_CLEAR_SONG_TRACKS_OK, 1, 1, 1, clear_song_tracks, NULL);
                    }
                }
                if (opt_memory_cursor_over[OPT_MEMORY_ICON_CONFIRM_2]) {
                    if (get_last_song_pos(0, 1, 0)) {
                        Create_Message2(0, LANG_OPT_CLEAR_VIDEO_TRACKS_OK, 1, 1, 1, clear_video_tracks, NULL);
                    }
                }
                if (opt_memory_cursor_over[OPT_MEMORY_ICON_CONFIRM_3]) {
                    if (song_mem_used) {
                        Create_Message2(0, LANG_OPT_CLEAR_SONG_OK, 1, 1, 1, clear_song, NULL);
                    }
                }
                if (opt_memory_cursor_over[OPT_MEMORY_ICON_CONFIRM_4]) {
                    if (video_mem_used) {
                        Create_Message2(0, LANG_OPT_CLEAR_VIDEO_OK, 1, 1, 1, clear_video, NULL);
                    }
                }
                if (opt_memory_cursor_over[OPT_MEMORY_ICON_CONFIRM_5]) {
                    if (song_mem_used || video_mem_used) {
                        Create_Message2(0, LANG_OPT_CLEAR_ALL_OK, 1, 1, 1, clear_song_and_video, NULL);
                    }
                }
            }
            break;
        case 4:
            for (i = 0; i < 7; i++) {
                Process_Button(opt_interface_button[i]);
            }
            if (*controller1.OFFaction_btn) {
                if (opt_interface_cursor_over[OPT_INTERFACE_ICON_HORIZ_1]) {
                    options.track_scroll_v_h = 0;
                }
                if (opt_interface_cursor_over[OPT_INTERFACE_ICON_VERT_1]) {
                    options.track_scroll_v_h = 1;
                }
                if (opt_interface_cursor_over[OPT_INTERFACE_ICON_HORIZ_2]) {
                    options.riff_scroll_v_h = 0;
                }
                if (opt_interface_cursor_over[OPT_INTERFACE_ICON_VERT_2]) {
                    options.riff_scroll_v_h = 1;
                }
                if (opt_interface_cursor_over[OPT_INTERFACE_ICON_SCREEN_POSITION]) {
                    options_switch_mode(current_opt_mode, 7);
                }
                adjust_track_grids();
                adjust_riff_grids();
            }

            if (opt_interface_cursor_over[OPT_INTERFACE_ICON_POINTER_L_ARROW]) {
                int *value = &options.pointer;

                if (*controller1.OFFaction_btn) {
                    char temp_string[128];
                    int change_pointer;

                    change_pointer = 0;
                    (*value)--;
                    if (*value < 0) {
                        *value = 12;
                    }
                    if (options.pointer >= 9) {
                        if ((options.hidden_skins >> (options.pointer - 9)) & 1) {
                            change_pointer = 1;
                        }
                    } else {
                        change_pointer = 1;
                    }
                    if (change_pointer) {
                        pointer_in_use = options.pointer;
                        free_vram_allocation(&pointer_gfx);
                        sprintf(temp_string, opt_interface_pointer_files[options.pointer], "");
                        load_image(&pointer_gfx, temp_string, 2, NORM_PREP);
                    }
                }
            }

            if (opt_interface_cursor_over[OPT_INTERFACE_ICON_POINTER_R_ARROW]) {
                int *value = &options.pointer;

                if (*controller1.OFFaction_btn) {
                    char temp_string[128];
                    int change_pointer;

                    change_pointer = 0;
                    (*value)++;
                    if (*value >= 13) {
                        *value = 0;
                    }
                    if (options.pointer >= 9) {
                        if ((options.hidden_skins >> (options.pointer - 9)) & 1) {
                            change_pointer = 1;
                        }
                    } else {
                        change_pointer = 1;
                    }
                    if (change_pointer) {
                        pointer_in_use = options.pointer;
                        free_vram_allocation(&pointer_gfx);
                        sprintf(temp_string, opt_interface_pointer_files[options.pointer], "");
                        load_image(&pointer_gfx, temp_string, 2, NORM_PREP);
                    }
                }
            }

            break;
        case 7:
            {
                int *value;

                value = &options.screen_x;
                if (controller1.Left) {
                    (*value)--;
                    if (*value < -40) {
                        *value = -40;
                    }
                }
                if (controller1.Right) {
                    (*value)++;
                    if (*value >= 281) {
                        *value = 280;
                    }
                }
                value = &options.screen_y;
                if (controller1.Up) {
                    (*value)--;
                    if (*value < -72) {
                        *value = -72;
                    }
                }
                if (controller1.Down) {
                    (*value)++;
                    if (*value >= 49) {
                        *value = 48;
                    }
                }

                if (controller1.OFFCross || controller1.OFFTriangle) {
                    controller1.OFFTriangle = 0;
                    controller1.OFFCross = 0;
                    Create_Message2(1, LANG_OPT_SCREEN_POS, 1, 1, 1, msg_move_screen_yes, msg_move_screen_no);
                    options_switch_mode(current_opt_mode, 4);
                }
                ResetDisplayDelta();
            }
            break;
        case 5:
            for (i = 0; i < 11; i++) {
                Process_Button(opt_controller_button[i]);
            }
            for (i = 0; i < 6; i++) {
                if (opt_controller_cursor_over[i + 2]) {
                    if (*controller1.OFFaction_btn) {
                        int *value = &options.triangle + i;

                        (*value)++;
                        if (*value >= 5) {
                            *value = 0;
                        }
                    }
                }
            }
            for (i = 0; i < 3; i++) {
                if (opt_controller_cursor_over[i + 8]) {
                    if (*controller1.OFFaction_btn) {
                        int *value = &options.L_stick + i;

                        (*value)++;
                        if (*value >= 3) {
                            *value = 0;
                        }
                    }
                }
            }
            if (opt_controller_cursor_over[OPT_CONTROLLER_ICON_DEFAULT_1]) {
                if (*controller1.OFFaction_btn) {
                    default_controller1();
                }
            }
            if (opt_controller_cursor_over[OPT_CONTROLLER_ICON_DEFAULT_2]) {
                if (*controller1.OFFaction_btn) {
                    default_controller2();
                }
            }
            break;
        case 6:
            for (i = 0; i < 2; i++) {
                Process_Button(opt_skins_button[i]);
            }
            if (opt_skins_cursor_over[OPT_SKINS_ICON_RIGHT_ARROW]) {
                if (*controller1.OFFaction_btn) {
                    int *value = &options.skin;

                    (*value)++;
                    if (*value >= 13) {
                        *value = 0;
                    }
                }
            }
            if (opt_skins_cursor_over[OPT_SKINS_ICON_LEFT_ARROW]) {
                if (*controller1.OFFaction_btn) {
                    int *value = &options.skin;

                    (*value)--;
                    if (*value < 0) {
                        *value = 12;
                    }
                }
            }
            {
                int width;

                BF_IconGetSize(opt_skins_icon_info[OPT_SKINS_ICON_LEFT_ARROW].icon, &width, NULL);
                if ((pointer.x >> 4 > opt_skins_icon_info[OPT_SKINS_ICON_LEFT_ARROW].x && pointer.y >> 4 >= 336
                        && pointer.x >> 4 < opt_skins_icon_info[OPT_SKINS_ICON_RIGHT_ARROW].x + width
                        && pointer.y >> 4 < 399) || (pointer.x >> 4 >= 227 && pointer.y >> 4 >= 197
                        && pointer.x >> 4 < 400 && pointer.y >> 4 < 324)) {
                    if (controller1.OFFLeft) {
                        {
                            int *value = &options.skin;

                            (*value)--;
                            if (*value < 0) {
                                *value = 12;
                            }
                        }
                        controller1.OFFLeft = 0;
                    }
                    if (controller1.OFFRight) {
                        {
                            int *value = &options.skin;

                            (*value)++;
                            if (*value >= 13) {
                                *value = 0;
                            }
                        }
                        controller1.OFFRight = 0;
                    }
                }
            }

            for (i = 0; i < 5; i++) {
                Process_Button(opt_skins_thumbnail_button[i]);
                if (opt_skins_thumbnail_cursor_over[i]) {
                    if (*controller1.OFFaction_btn) {
                        int *value = &options.skin;

                        *value = (i - 2 + options.skin) % 13;
                        if (*value < 0) {
                            *value += 13;
                        }
                    }
                }
            }

            Process_Button(opt_skins_preview_button);
            if (opt_skins_preview_cursor_over) {
                if (*controller1.OFFaction_btn) {
                    int change = 0;

                    if (options.skin != g_nWhichSkin) {
                        if (options.skin >= 9) {
                            if ((options.hidden_skins >> (options.skin - 9)) & 1) {
                                change = 1;
                            }
                        } else {
                            change = 1;
                        }
                    }
                    if (change) {
                        int temp_message = Create_Message2(1, LANG_OPT_SOUND_OPTIONS, 1, 1, 1,
                                opt_switch_skin_message_yes, NULL);

                        sprintf(messages[temp_message]->message_text, language[SWITCH_SKIN_YES_NO].string,
                                skin_name_string[options.skin]);
                        *controller1.OFFcancel_btn = 0;

                        return 0;
                    }
                }
            }

            break;
        }
    }

    if (message_active == 0) {
        if (current_opt_mode != 7) {
            int temp_new_mode;
            int switch_it;

            switch_it = 0;
            if (controller1.OFFLeft) {
                if (over_slider == 0) {
                    temp_new_mode = current_opt_mode - 1;
                    if (temp_new_mode <= 0) {
                        temp_new_mode = 6;
                    }
                    switch_it = 1;
                }
            }
            if (controller1.OFFRight) {
                if (over_slider == 0) {
                    temp_new_mode = current_opt_mode + 1;
                    if (temp_new_mode >= 7) {
                        temp_new_mode = 1;
                    }
                    switch_it = 1;
                }
            }
            if (switch_it) {
                if (opt_check_settings()) {
                    options_switch_mode(current_opt_mode, temp_new_mode);
                }
                return 0;
            }
        }
    }
    options_render();

    return 1;
}

/*
================
options_close
================
*/
int options_close(void)
{
    int i;

    WadMiniExit(&nPntrId);
    WadMiniExit(&nSkinId);

    for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
        BF_IconUnPrint(&opt_top_icon_id[i]);
    }
    for (i = 0; i < NUM_OPT_TOP_ICONS; i++) {
        Destroy_Button(opt_top_button[i]);
        opt_top_button[i] = NULL;
    }
    for (i = 0; i < NUM_OPT_BG_ICONS; i++) {
        BF_IconUnPrint(&opt_bg_icon_id[i]);
    }
    BF_IconUnPrint(&opt_wanky_save_icon_id);
    Destroy_Button(opt_wanky_save_button);
    opt_wanky_save_button = NULL;

    current_opt_mode = 0;

    return 1;
}

/*
================
options_canclose
================
*/
int options_canclose(void)
{
    return 1;
}

/*
================
options_xyzaoffset
================
*/
int options_xyzaoffset(void)
{
    return 1;
}

/*
================
init_options

Sets the options to those that were loaded, or to the defaults
================
*/
void init_options(TYPE_OPTIONS *loaded_options)
{
    if (!loaded_options) {
        options.time_sig = 4;
        options.master_vol = 100;
        options.sfx_vol = 100;
        options.riff_edit_on_off = 1;
        options.metronome = 1;

        options.video_fullscreen_info = 0;
        options.video_mode = 1;
        options.videoeditor_on_off = 1;

        options.track_scroll_v_h = 0;
        options.riff_scroll_v_h = 0;
        options.screen_x = 0;
        options.screen_y = 0;

        options.pointer_min = 0;
        options.pointer_max = 63;
        options.pointer_accel = options.pointer_min + options.pointer_max / 2;
        options.pointer = 0;

        default_controller1();

        options.skin = 0;
        options.hidden_skins = 0;
    } else {
        memcpy(&options, loaded_options, sizeof(options));
        options.time_sig = 4;
    }

    if (song_grid) {
        track_grids_resize();
        adjust_track_grids();
    }

    if (riff_grid) {
        adjust_riff_grids();
    }
    set_master_volume(options.master_vol);
    set_sfx_volume(options.sfx_vol);
    set_time_sig(options.time_sig);
    set_button_defines();
    set_controller_buttons_from_options();
    ResetDisplayDelta();
    set_pointer_movement_from_options();
    g_nWhichSkin = options.skin;
}
