// autogen.c -- "automatic video": the panel under the song, and the generator that fills the video tracks to go with
// the song

#include "common.h"

int icon_foreground_off = -1;
int icon_foreground_on = -1;
int icon_middleground_off = -1;
int icon_middleground_on = -1;
int icon_background_off = -1;
int icon_background_on = -1;
int icon_larrow = -1;
int icon_rarrow = -1;
BUTTON *btn_foreground = NULL;
BUTTON *btn_middleground = NULL;
BUTTON *btn_background = NULL;
BUTTON *btn_larrow = NULL;
BUTTON *btn_rarrow = NULL;
int current_selecta = 0;
int BACKGROUND_X = 335;
int BACKGROUND_Y = 428;
int MIDDLEGROUND_X = 382;
int MIDDLEGROUND_Y = 428;
int FOREGROUND_X = 428;
int FOREGROUND_Y = 428;
int LEFT_ARROW_X = 484;
int LEFT_ARROW_Y = 433;
int RIGHT_ARROW_X = 608;
int RIGHT_ARROW_Y = 433;
int current_catagory = 0;
int autogen_message = -1;
AUTO_GEN_INFO auto_gen_info[3];
int rand_dir;
int rand_file;
int saved_auto_spectrum_modes;
char effects_path[64];
int fx_riffs_loaded[10];
int fx_loaded_count;
char loaded_videos[1024][128];

/*
================
Auto_Generate_Video

Replaces the video. Loads up to ten random effects, and films in turn for the back, the middle and the front from the
chosen categories until memory is full. Then each row gets an effect when a riff sounds there, and a film for the first,
the second and the third of its riffs
================
*/
void Auto_Generate_Video(void)
{
    int x;
    int y;
    char i_can_load_video;
    int ind;
    char s[128];
    char cat_name[128];
    DIRECTORYINFO dirinfo;
    int nr_vid_dirs;
    char dirname[32];
    int riff_nr;
    int AG_riff_nr;
    int found;
    int i;
    int free_slot;
    int thissize;
    int memsize;
    int fail_count;
    int h_riff_cnt;
    int counter;

    i_can_load_video = 1;
    ind = 0;

    nr_vid_dirs = 0;

    AG_riff_nr = 0;
    found = 0;

    thissize = 0;
    memsize = 0;
    fail_count = 0;
    h_riff_cnt = 0;
    counter = 0;

    memcardtext_autogenerate_wait();
    create_progress_bar(memcardtext);

    update_progress_bar_range(0.0f, 100.0f);
    update_progress_bar_value(0.0f);

    Clear_all_video();

    update_progress_bar_value(10.0f);

    auto_gen_info[0].loaded_count = 0;
    auto_gen_info[1].loaded_count = 0;
    auto_gen_info[2].loaded_count = 0;

    for (i = 0; i < 1024; i++) {
        memset(loaded_videos[i], 0, sizeof(loaded_videos[i]));
    }

    update_progress_bar_value(15.0f);

    memset(auto_gen_info[0].path, 0, sizeof(auto_gen_info[0].path));
    memset(auto_gen_info[1].path, 0, sizeof(auto_gen_info[1].path));
    memset(auto_gen_info[2].path, 0, sizeof(auto_gen_info[2].path));
    memset(effects_path, 0, sizeof(effects_path));

    DirectoryItem(&LIB_VARS[3].categorylist, auto_gen_info[0].catagory, cat_name);
    sprintf(auto_gen_info[0].path, "%s%s/Background", "ee/videoriffs/movies/", cat_name);
    DirectoryItem(&LIB_VARS[3].categorylist, auto_gen_info[1].catagory, cat_name);
    sprintf(auto_gen_info[1].path, "%s%s/Middleground", "ee/videoriffs/movies/", cat_name);
    DirectoryItem(&LIB_VARS[3].categorylist, auto_gen_info[2].catagory, cat_name);
    sprintf(auto_gen_info[2].path, "%s%s/Foreground", "ee/videoriffs/movies/", cat_name);

    sprintf(effects_path, "%s", "ee/videoriffs/videofx/video fx");

    update_progress_bar_value(20.0f);

    for (ind = 0; ind < 33; ind++) {
        auto_gen_info[0].riff_nrs[ind] = 0;
        auto_gen_info[1].riff_nrs[ind] = 0;
        auto_gen_info[2].riff_nrs[ind] = 0;
    }

    ind = 0;

    update_progress_bar_value(25.0f);

    fx_loaded_count = 0;
    i_can_load_video = 1;
    while (i_can_load_video) {
        memset(s, 0, sizeof(s));
        sprintf(s, "%s", effects_path);

        rand_file = rand();
        DirectoryRead(0, &dirinfo, effects_path);
        nr_vid_dirs = DirectoryCount(&dirinfo);

        rand_file %= nr_vid_dirs;
        DirectoryItem(&dirinfo, rand_file, dirname);
        sprintf(s, "%s/%s", s, dirname);

        rand_file = rand();
        DirectoryRead(0, &dirinfo, s);
        nr_vid_dirs = DirectoryCount(&dirinfo);

        rand_file %= nr_vid_dirs;
        DirectoryItem(&dirinfo, rand_file, dirname);
        sprintf(s, "%s/%s", s, dirname);

        *strrchr(dirname, 46) = '\0';

        riff_nr = Load_Video_Library_Riff(s, dirname, -1000);

        if (fail_count >= 50) {
            break;
        }

        if (riff_nr == -1) {
            fail_count++;
        }
        fx_riffs_loaded[fx_loaded_count] = riff_nr;
        fx_loaded_count++;

        if (fx_loaded_count == 10) {
            break;
        }
    }

    counter = 25;

    fail_count = 0;
    i_can_load_video = 1;
    while (i_can_load_video) {
        if (auto_gen_info[ind].loaded_count == 32) {
            i_can_load_video = 0;
            continue;
        }
        update_progress_bar_value(MIN(75, counter));

        if (fail_count >= 101) {
            i_can_load_video = 0;
        }
        if (auto_gen_info[0].loaded_count == 1 && auto_gen_info[1].loaded_count == 0) {
            ind = 1;
            scePrintf("SWAPPING IND %d\n", ind);
        }

        if (auto_gen_info[1].loaded_count == 1 && auto_gen_info[2].loaded_count == 0) {
            ind = 2;
            scePrintf("SWAPPING IND %d\n", ind);
        }
        rand_file = rand();

        DirectoryRead(0, &dirinfo, auto_gen_info[ind].path);
        nr_vid_dirs = DirectoryCount(&dirinfo);
        if (nr_vid_dirs == 0) {
            if (ind == 2) {
                ind = 0;
            } else {
                ind++;
            }
            fail_count++;
            continue;
        }

        sprintf(s, "%s", auto_gen_info[ind].path);
        rand_file %= nr_vid_dirs;
        DirectoryItem(&dirinfo, rand_file, dirname);
        sprintf(s, "%s/%s", s, dirname);

        found = 0;
        for (i = 0; i < 1024; i++) {
            if (!strcmp(loaded_videos[i], s)) {
                found = 1;
            }
        }

        thissize = WadGetFileLoadSize(0, s);
        memsize = NM_get_free_ram_size();
        if (thissize >= memsize || found) {
            if (ind == 2) {
                ind = 0;
            } else {
                ind++;
            }
            fail_count++;
            continue;
        }

        for (i = 0; i < 1024; i++) {
            if (!strlen(loaded_videos[i])) {
                free_slot = i;
            }
        }

        strcpy(loaded_videos[free_slot], s);

        *strrchr(dirname, 46) = '\0';
        auto_gen_info[ind].riff_nrs[auto_gen_info[ind].loaded_count] = Load_Video_Library_Riff(s, dirname, -1000);

        counter += 5;

        if (auto_gen_info[ind].riff_nrs[auto_gen_info[ind].loaded_count] == -1) {
            auto_gen_info[ind].riff_nrs[auto_gen_info[ind].loaded_count] = 0;
        } else {
            scePrintf("Loaded Video In Channel %d: %s\n", ind, s);
            auto_gen_info[ind].loaded_count++;
        }
        ind = (ind + 1) % 3;
    }

    update_progress_bar_value(75.0f);

    h_riff_cnt = 0;
    for (y = 0; y < 999; y++) {
        for (x = 0; x < 64; x++) {
            if (song_data.track[x].riff[y]) {
                riff_nr = song_data.track[x].riff[y] & ~0xC000;
                if (riff_nr) {
                    riff_nr = song_data.track[x].riff[y] & ~0xC000;
                    if (riff_nr) {
                        h_riff_cnt++;
                    }
                }
            }
        }
        // BUG: x is 64 here, one past the last song track, so the tests whether the place is free read beyond the video
        // tracks' own data
        if (h_riff_cnt > 0) {
            if (auto_gen_info[0].loaded_count) {
                if (auto_gen_info[0].loaded_count >= 2) {
                    AG_riff_nr = rand() % auto_gen_info[0].loaded_count;
                } else if (auto_gen_info[0].loaded_count == 1) {
                    AG_riff_nr = 0;
                }
                if (video_data.Video_tracks[x].video_riff[y] == 0) {
                    paste_video_riff_in_track(auto_gen_info[0].riff_nrs[AG_riff_nr], y, 0);
                }
            }
            AG_riff_nr = rand() % fx_loaded_count;
            paste_video_riff_in_track(fx_riffs_loaded[AG_riff_nr], y, 4);
        }
        if (h_riff_cnt >= 2) {
            if (auto_gen_info[1].loaded_count) {
                if (auto_gen_info[1].loaded_count >= 2) {
                    AG_riff_nr = rand() % auto_gen_info[1].loaded_count;
                } else if (auto_gen_info[1].loaded_count == 1) {
                    AG_riff_nr = 0;
                }
                if (video_data.Video_tracks[x].video_riff[y] == 0) {
                    paste_video_riff_in_track(auto_gen_info[1].riff_nrs[AG_riff_nr], y, 1);
                }
            }
        }
        if (h_riff_cnt >= 3) {
            if (auto_gen_info[2].loaded_count) {
                if (auto_gen_info[2].loaded_count >= 2) {
                    AG_riff_nr = rand() % auto_gen_info[2].loaded_count;
                } else if (auto_gen_info[2].loaded_count == 1) {
                    AG_riff_nr = 0;
                }
                if (video_data.Video_tracks[x].video_riff[y] == 0) {
                    paste_video_riff_in_track(auto_gen_info[2].riff_nrs[AG_riff_nr], y, 2);
                }
            }
        }
        h_riff_cnt = 0;
    }

    update_progress_bar_value(80.0f);

    Check_the_lengths();
    update_grid(song_grid);
    update_grid(video_grid);
    Optimise_Video_Riff_Library();
    Optimise_Video_Library();

    update_progress_bar_value(100.0f);

    destroy_progress_bar();
}

/*
================
Switch_Foreground_ON

Chooses which of the three layers the arrows change
================
*/
void Switch_Foreground_ON(void)
{
    current_catagory = 2;

    BF_IconEditRGBA(icon_foreground_off, 0xFFDF28);
    BF_IconEditRGBA(icon_foreground_on, 0x80FFDF28);
    BF_IconEditRGBA(icon_middleground_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_middleground_on, 0xFFDF28);
    BF_IconEditRGBA(icon_background_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_background_on, 0xFFDF28);
}

/*
================
Switch_Middleground_ON
================
*/
void Switch_Middleground_ON(void)
{
    current_catagory = 1;

    BF_IconEditRGBA(icon_foreground_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_foreground_on, 0xFFDF28);
    BF_IconEditRGBA(icon_middleground_off, 0xFFDF28);
    BF_IconEditRGBA(icon_middleground_on, 0x80FFDF28);
    BF_IconEditRGBA(icon_background_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_background_on, 0xFFDF28);
}

/*
================
Switch_Background_ON
================
*/
void Switch_Background_ON(void)
{
    current_catagory = 0;

    BF_IconEditRGBA(icon_foreground_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_foreground_on, 0xFFDF28);
    BF_IconEditRGBA(icon_middleground_off, 0x80FFDF28);
    BF_IconEditRGBA(icon_middleground_on, 0xFFDF28);
    BF_IconEditRGBA(icon_background_off, 0xFFDF28);
    BF_IconEditRGBA(icon_background_on, 0x80FFDF28);
}

/*
================
Change_Cat_Left

The previous category of films for the chosen layer
================
*/
void Change_Cat_Left(void)
{
    auto_gen_info[current_catagory].catagory--;
    if (auto_gen_info[current_catagory].catagory < 0) {
        auto_gen_info[current_catagory].catagory = LIB_VARS[3].categorycount - 1;
    }
}

/*
================
Change_Cat_Right
================
*/
void Change_Cat_Right(void)
{
    auto_gen_info[current_catagory].catagory++;
    if (auto_gen_info[current_catagory].catagory >= LIB_VARS[3].categorycount) {
        auto_gen_info[current_catagory].catagory = 0;
    }
}

/*
================
init_autogen_icons
================
*/
void init_autogen_icons(void)
{
    int width;
    int height;

    current_selecta = 0;

    icon_background_off = BF_IconPrint(ICON_BACKGROUND_OFF, BACKGROUND_X, BACKGROUND_Y, 2900, 0xFFDF28, 0);
    icon_background_on = BF_IconPrint(ICON_BACKGROUND_ON, BACKGROUND_X, BACKGROUND_Y, 2900, 0x80FFDF28, 0);
    icon_middleground_off = BF_IconPrint(ICON_MIDDLEGROUND_OFF, MIDDLEGROUND_X, MIDDLEGROUND_Y, 2900, 0x80FFDF28, 0);
    icon_middleground_on = BF_IconPrint(ICON_MIDDLEGROUND_ON, MIDDLEGROUND_X, MIDDLEGROUND_Y, 2900, 0xFFDF28, 0);
    icon_foreground_off = BF_IconPrint(ICON_FOREGROUND_OFF, FOREGROUND_X, FOREGROUND_Y, 2900, 0x80FFDF28, 0);
    icon_foreground_on = BF_IconPrint(ICON_FOREGROUND_ON, FOREGROUND_X, FOREGROUND_Y, 2900, 0xFFDF28, 0);

    icon_larrow = BF_IconPrint(ICON_LARROW, LEFT_ARROW_X, LEFT_ARROW_Y, 2900, 0x80FFDF28, 0);
    icon_rarrow = BF_IconPrint(ICON_RARROW, RIGHT_ARROW_X, RIGHT_ARROW_Y, 2900, 0x80FFDF28, 0);

    BF_IconGetSize(ICON_FOREGROUND_ON, &width, &height);
    btn_foreground = Create_Button(FOREGROUND_X, FOREGROUND_Y, width, height, Switch_Foreground_ON, NULL, NULL, NULL, 1,
            NULL, TOOL_TIP_0438);

    BF_IconGetSize(ICON_MIDDLEGROUND_ON, &width, &height);
    btn_middleground = Create_Button(MIDDLEGROUND_X, MIDDLEGROUND_Y, width, height, Switch_Middleground_ON, NULL, NULL,
            NULL, 1, NULL, TOOL_TIP_0439);

    BF_IconGetSize(ICON_BACKGROUND_ON, &width, &height);
    btn_background = Create_Button(BACKGROUND_X, BACKGROUND_Y, width, height, Switch_Background_ON, NULL, NULL, NULL, 1,
            NULL, TOOL_TIP_0440);
    pointer_auto_move_set(width / 2 + BACKGROUND_X, height / 2 + BACKGROUND_Y);

    BF_IconGetSize(ICON_LARROW, &width, &height);
    btn_larrow = Create_Button(LEFT_ARROW_X, LEFT_ARROW_Y, width, height, Change_Cat_Left, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0441);

    BF_IconGetSize(ICON_RARROW, &width, &height);
    btn_rarrow = Create_Button(RIGHT_ARROW_X, RIGHT_ARROW_Y, width, height, Change_Cat_Right, NULL, NULL, NULL, 1, NULL,
            TOOL_TIP_0442);
}

/*
================
Exit_AutoGen_Mode
================
*/
void Exit_AutoGen_Mode(void)
{
    Destroy_Button(btn_foreground);
    btn_foreground = NULL;
    Destroy_Button(btn_middleground);
    btn_middleground = NULL;
    Destroy_Button(btn_background);
    btn_background = NULL;
    Destroy_Button(btn_larrow);
    btn_larrow = NULL;
    Destroy_Button(btn_rarrow);
    btn_rarrow = NULL;

    BF_IconUnPrint(&icon_background_off);
    BF_IconUnPrint(&icon_background_on);
    BF_IconUnPrint(&icon_middleground_off);
    BF_IconUnPrint(&icon_middleground_on);
    BF_IconUnPrint(&icon_foreground_off);
    BF_IconUnPrint(&icon_foreground_on);
    BF_IconUnPrint(&icon_larrow);
    BF_IconUnPrint(&icon_rarrow);

    spectrum_modes = saved_auto_spectrum_modes;
    Reenstate_icon(1, 0);
    Reenstate_icon(2, 0);
    Reenstate_icon(0, 0);

    trackedit_mode = 0;
    ToolTip_SetMode(2, 0);
    reactivate_all_icons_but_savesess();
}

/*
================
Auto_Gen_ok
================
*/
void Auto_Gen_ok(void)
{
    strcpy(messages[autogen_message]->message_text, language[AUTO_GEN_VIDEO].string);

    Auto_Generate_Video();
    Exit_AutoGen_Mode();
}

/*
================
Auto_Gen_Notok
================
*/
void Auto_Gen_Notok(void)
{
    Exit_AutoGen_Mode();
}

/*
================
process_Autogen_pad

Cancel asks whether to generate the video or to leave without it
================
*/
void process_Autogen_pad(void)
{
    if (message_active) {
        return;
    }

    if (*controller1.OFFcancel_btn) {
        *controller1.OFFcancel_btn = 0;
        autogen_message = Create_Message2(1, CONFIRM_AUTO_GEN, 1, 1, 1, Auto_Gen_ok, Auto_Gen_Notok);
    }
}

/*
================
process_Autogen_buttons
================
*/
void process_Autogen_buttons(void)
{
    Process_Button(btn_foreground);
    Process_Button(btn_middleground);
    Process_Button(btn_background);
    Process_Button(btn_larrow);
    Process_Button(btn_rarrow);
}

/*
================
Autogen_Param_Loop

One frame of the panel
================
*/
void Autogen_Param_Loop(void)
{
    char s[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    DirectoryItem(&LIB_VARS[3].categorylist, auto_gen_info[current_catagory].catagory, s);
    strupr(s);
    BF_FntPrintCentre(s, LEFT_ARROW_X, RIGHT_ARROW_X + 16, LEFT_ARROW_Y, 30000, 0x80FFFFFF, FONT_SIZE_NORM);

    process_Autogen_buttons();
    process_Autogen_pad();
}

/*
================
no_video_to_auto_ok
================
*/
void no_video_to_auto_ok(void)
{
    *controller1.OFFcancel_btn = 0;
    *controller1.OFFaccept_btn = 0;
    trackedit_mode = 0;
}

/*
================
Init_AutoGen_Params

Opens the panel, or says that there is no song. Returns whether it opened
================
*/
int Init_AutoGen_Params(void)
{
    if (song_any_data() == -1) {
        Create_Message2(3, NO_SONG_TO_AUTOGEN, 1, 1, 0, no_video_to_auto_ok, NULL);
        trackedit_mode = 0;
        return 0;
    }

    current_library = 3;
    refresh_items_list();
    rhythm_button_click(NULL);

    saved_auto_spectrum_modes = spectrum_modes;
    spectrum_modes = 0;
    Remove_icon(1, 0);
    Remove_icon(2, 0);
    Remove_icon(0, 0);

    deactivate_all_icons_but_savesess();

    init_autogen_icons();

    Switch_Background_ON();
    return 1;
}
