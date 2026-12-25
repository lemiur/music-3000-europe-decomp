// memcard.c -- loading and saving: the memory card window (memcard_mode 1), the jukebox (2), and the options that are
// saved on their own Each song is a directory: "BESLES-51363" and eight letters, or the eight digits 12345678 for the
// options. In it are the icon with its description, a file with a text, and "music", "video" or both. memcard_device: 1
// and 2 are the memory cards, 3 the songs on the game's disc. memcard_type 2 is a memory card for the PS2.
// memcard_context: 1 the list with the songs is chosen, 2 the song in memory. Components: 1 music, 2 video, 3 both.
// memcard_action, what happens in the next frame: 0 nothing, 1 load, 2 save, 3 delete, 4 format, 5 the jukebox plays, 6
// it waits, 7 wait and then call memcard_delay_fn. Sony's functions only start their work: sceMcSync() waits for the
// end and gives the result.

#include "common.h"

enum {
    MEMCARD_SAVECOMP, MEMCARD_CARD_1, MEMCARD_CARD_2, MEMCARD_CD, MEMCARD_LOADCOMP1, MEMCARD_LOADCOMP2,
    MEMCARD_LOADCOMP3, MEMCARD_LOADCOMP4, MEMCARD_LOADCOMP5, MEMCARD_JUKECOMP1, MEMCARD_JUKECOMP2, MEMCARD_JUKECOMP3,
    MEMCARD_JUKECOMP4, MEMCARD_JUKECOMP5, MEMCARD_COMP_LEFT, MEMCARD_COMP, MEMCARD_COMP_RIGHT, MEMCARD_LOAD,
    MEMCARD_APPEND, MEMCARD_SAVE, MEMCARD_DELETE, MEMCARD_SIDEBAR1_TOP, MEMCARD_SIDEBAR1_MID, MEMCARD_SIDEBAR1_BOT,
    MEMCARD_SIDEBAR2_TOP, MEMCARD_SIDEBAR2_MID, MEMCARD_SIDEBAR2_BOT, MEMCARD_SIDEBAR3_TOP, MEMCARD_SIDEBAR3_MID,
    MEMCARD_SIDEBAR3_BOT, MEMCARD_SIDEBAR4_TOP, MEMCARD_SIDEBAR4_MID, MEMCARD_SIDEBAR4_BOT, MEMCARD_ICONS
};

int memcard_device = 3;
int changes_made_music_flag = 0;
int changes_made_video_flag = 0;
int memcard_export_flag = 0;
int memcard_hide_library = 0;
int ignore_card_changes = 0;
sceVu0IVECTOR bgcolor[4] = {
    { 7, 39, 39, 1 },
    { 7, 39, 39, 1 },
    { 34, 99, 91, 1 },
    { 34, 99, 91, 1 }
};
sceVu0FVECTOR lightdir[3] = {
    { 0.0f, 0.5f, -0.5f },
    { 0.5f, 0.0f, 0.5f },
    { 0.0f, -0.5f, -0.5f }
};
sceVu0FVECTOR lightcol[3] = {
    { 0.9f, 0.8f, 0.8f },
    { 0.8f, 0.9f, 0.8f },
    { 0.8f, 0.8f, 0.9f }
};
sceVu0FVECTOR iambient = { 0.8f, 0.8f, 0.8f, 1.0f };
int fndelay = -1;
int memcard_slider = -1;
int jukebox_slider = -1;
char memcard_save_name[64];
int memcard_passes;
int memcard_pass;
int memcard_mode;
char memcard_subdevice[3];
int memcard_action;
int memcard_context;
int memcard_components;
int memcard_components_enabled;
int load_components;
int load_device;
char load_dir[128];
char load_name[128];
int append_flag;
int memcard_append_offset;
int ignore_are_you_sure;
int overwrite_flag;
int overwrite_index;
int memcard_save_size;
int memcard_save_components;
int memcard_anything_in_track_screen;
sceMcTblGetDir memcard_directory[100];
sceMcTblGetDir temp_directory[100];
DIRECTORYINFO cd_directory;
DIRECTORYINFO temp_cd_directory;
int memcard_type;
int memcard_space;
int memcard_format;
int memcard_frame;
DIRECTORY_ENTRY directory_list[100];
DIRECTORY_ENTRY bstemp;
int directory_count;
int directory_selected;
int directory_top;
int directory_shown;
int directory_scroll_top;
int directory_scroll_height;
JUKEBOX_ENTRY jukebox_list[100];
int jukebox_count;
int jukebox_selected;
int jukebox_top;
int jukebox_shown;
int jukebox_scroll_top;
int jukebox_scroll_height;
int jukebox_playing_track;
VID_DRAW_EFFECTS jukebox_draw_effects[4];
int jukebox_last_counter;
int jukebox_offset;
sceMcIconSys iconsys;
MEMCARD_ICON memcard_icon[MEMCARD_ICONS];
int MEM_SONGNAME_X;
int MEM_SONGNAME_Y;
int MEM_SONGNAME_H;
int MEM_SCROLLBAR_MX;
int MEM_SCROLLBAR_JX;
int MEM_FILESIZE_X;
int MEM_FILEICON_X;
int MEM_CARDICON_X;
int MEM_CARDICON_Y;
int MEM_CARDICON_H;
int MEM_CARDINFO_X1;
int MEM_CARDINFO_X2;
int MEM_CARDINFO_Y;
int MEM_MLIST_X;
int MEM_MLIST_Y;
int MEM_MLIST_H;
int MEM_MLIST_LINES;
int MEM_JLIST_X;
int MEM_JLIST_Y;
int MEM_JLIST_H;
int MEM_JLIST_LINES;
int MEM_COMP_X1;
int MEM_COMP_X2;
int MEM_COMP_X3;
int MEM_COMP_Y;
int MEM_BIGICON_X1;
int MEM_BIGICON_X2;
int MEM_BIGICON_X3;
int MEM_BIGICON_X4;
int MEM_BIGICON_Y;
int MEM_SIDEBAR1_TOP_X;
int MEM_SIDEBAR1_TOP_Y;
int MEM_SIDEBAR1_MID_X;
int MEM_SIDEBAR1_MID_Y;
int MEM_SIDEBAR1_BOT_X;
int MEM_SIDEBAR1_BOT_Y;
int MEM_SIDEBAR2_TOP_X;
int MEM_SIDEBAR2_TOP_Y;
int MEM_SIDEBAR2_MID_X;
int MEM_SIDEBAR2_MID_Y;
int MEM_SIDEBAR2_BOT_X;
int MEM_SIDEBAR2_BOT_Y;
int MEM_SIDEBAR3_TOP_X;
int MEM_SIDEBAR3_TOP_Y;
int MEM_SIDEBAR3_MID_X;
int MEM_SIDEBAR3_MID_Y;
int MEM_SIDEBAR3_BOT_X;
int MEM_SIDEBAR3_BOT_Y;
int MEM_SIDEBAR4_TOP_X;
int MEM_SIDEBAR4_TOP_Y;
int MEM_SIDEBAR4_MID_X;
int MEM_SIDEBAR4_MID_Y;
int MEM_SIDEBAR4_BOT_X;
int MEM_SIDEBAR4_BOT_Y;
int MEMCARD_TOP_Z;
int MEMCARD_BOT_Z;
int MEMCARD_BOT2_Z;
int MEMCARD_TOP_OFFSETY;
int MEMCARD_MID_OFFSETX;
int MEMCARD_BOT_OFFSETY;
int MEMCARD_TOP_UPDATE;
int MEMCARD_MID_UPDATE;
int MEMCARD_BOT_UPDATE;
char vagbuffer[32768];
int memcard_delay;
void (*memcard_delay_fn)();
char memcard_delay_message[128];
int memcard_msg;
SPRITE_LIST *memcard_blank_sprite;
int memcard_autosave_device;
int memcard_autosave_loaded;

/*
================
memcard_save_button

The tutorial points at these buttons
================
*/
BUTTON *memcard_save_button(void)
{
    return memcard_icon[MEMCARD_SAVE].buttonhandle;
}

/*
================
memcard_delete_button
================
*/
BUTTON *memcard_delete_button(void)
{
    return memcard_icon[MEMCARD_DELETE].buttonhandle;
}

/*
================
memcard_dvd_button
================
*/
BUTTON *memcard_dvd_button(void)
{
    return memcard_icon[MEMCARD_CD].buttonhandle;
}

/*
================
memcard_card1_button
================
*/
BUTTON *memcard_card1_button(void)
{
    return memcard_icon[MEMCARD_CARD_1].buttonhandle;
}

/*
================
memcard_card2_button
================
*/
BUTTON *memcard_card2_button(void)
{
    return memcard_icon[MEMCARD_CARD_2].buttonhandle;
}

/*
================
load_song_button
================
*/
BUTTON *load_song_button(void)
{
    return memcard_icon[MEMCARD_LOAD].buttonhandle;
}

/*
================
loading_song
================
*/
int loading_song(void)
{
    return memcard_action == 1;
}

/*
================
over_song_list
================
*/
int over_song_list(void)
{
    int x0;
    int x1;
    int y0;
    int y1;

    x0 = MEM_MLIST_X << 4;
    x1 = 9600;
    y0 = MEM_MLIST_Y << 4;
    y1 = (MEM_MLIST_H * MEM_MLIST_LINES + MEM_MLIST_Y) << 4;

    if (pointer.x >= x0 && pointer.x < x1 && pointer.y >= y0 && pointer.y < y1) {
        return 1;
    }
    if (pointeroverbutton(slider_button(memcard_slider, 0))) {
        return 1;
    }
    if (pointeroverbutton(slider_button(memcard_slider, 1))) {
        return 1;
    }
    return 0;
}

/*
================
over_source_list
================
*/
int over_source_list(void)
{
    if (MEM_MLIST_X << 4 <= pointer.x && pointer.x < 9600 && MEM_MLIST_Y << 4 <= pointer.y
            && (MEM_MLIST_H * MEM_MLIST_LINES + MEM_MLIST_Y) << 4 > pointer.y) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
over_play_list
================
*/
int over_play_list(void)
{
    if (MEM_JLIST_X << 4 <= pointer.x && pointer.x < 9600 && MEM_JLIST_Y << 4 <= pointer.y
            && (MEM_JLIST_H * MEM_JLIST_LINES + MEM_JLIST_Y) << 4 > pointer.y) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
memcard_unformat_card
================
*/
int memcard_unformat_card(void)
{
    int ret;
    int oldmode;

    if (memcard_device == 3) {
        return 0;
    }
    if (memcard_format == 0) {
        return 0;
    }
    if (memcard_type != 2) {
        return 0;
    }
    oldmode = memcard_mode;

    ret = sceMcUnformat(memcard_device - 1, 0);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }
    memcard_get_dir();
    memcard_mode = oldmode;
    return 1;
}

/*
================
memcard_format_card
================
*/
int memcard_format_card(void)
{
    int ret;
    int oldmode;

    if (memcard_device == 3) {
        return -1;
    }
    if (memcard_format) {
        return -1;
    }
    if (memcard_type != 2) {
        return -1;
    }
    oldmode = memcard_mode;

    update_progress_bar_range(0.0f, 100.0f);
    update_progress_bar_value(0.0f);

    ret = sceMcFormat(memcard_device - 1, 0);
    if (ret) {
        return -1;
    }
    update_progress_bar_value(25.0f);
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    update_progress_bar_value(75.0f);

    memcard_get_dir();
    memcard_mode = oldmode;

    update_progress_bar_value(100.0f);

    return 0;
}

/*
================
memcard_changed

Has the card been changed or removed?
================
*/
int memcard_changed(void)
{
    int ret;

    if (ignore_card_changes) {
        return 0;
    }
    if (memcard_device != 1 && memcard_device != 2) {
        return 0;
    }
    ret = sceMcGetInfo(memcard_device - 1, 0, NULL, NULL, NULL);
    if (ret == 0) {
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return 1;
        }
    }
    return 0;
}

/*
================
memcard_autoload_config

When the game starts: looks for the options on both cards. Asks what to do if there is no card, or not enough space on
it
================
*/
void memcard_autoload_config(void)
{
    int i;
    int j;
    int config_size;
    int memcard_found[2];
    char s[64];
    char *buffer;
    TYPE_OPTIONS config_data;
    int autoload_yes_back;
    int autoload_yes_front;
    int autoload_yes_btn;
    int autoload_no_back;
    int autoload_no_front;
    int autoload_no_btn;

    sceMcInit();
    memset(directory_list, 0, sizeof(directory_list));
    directory_count = 0;
    directory_selected = -1;
    directory_top = 0;
    directory_shown = 0;

    autoload_yes_back = BF_IconPrint(ICON_FIRST_ICON, 150, 300, 40000, 0x80000000, 0);
    autoload_yes_front = BF_IconPrint(ICON_BUTTON_CONFIRM, 150, 300, 40001, 0x80FFDF28, 0);
    autoload_yes_btn = BF_IconPrint(ICON_CONFIRM_CROSS, 156, 307, 40002, 0x80FAB17F, 0);
    autoload_no_back = BF_IconPrint(ICON_FIRST_ICON, 350, 300, 40000, 0x80000000, 0);
    autoload_no_front = BF_IconPrint(ICON_BUTTON_CONFIRM, 350, 300, 40001, 0x80FFDF28, 0);
    autoload_no_btn = BF_IconPrint(ICON_CONFIRM_TRIANGLE, 356, 307, 40002, 0x8000FF00, 0);
    current_mode = 1;

    while (1) {
        memcard_found[0] = 0;
        memcard_found[1] = 0;
        memcard_autosave_device = 1;
        memcard_autosave_loaded = 0;

        for (i = 0; i < 2; i++) {
            memcard_found[i] = 0;

            memcard_change_device(i + 1);

            if (memcard_type != 2) {
                continue;
            }
            memcard_found[i] = 1;

            if (memcard_format == 0) {
                continue;
            }

            if (memcard_space < 32) {
                memcardtext_memcard_min_kb_required(i + 1, "", 32);
                while (1) {
                    render_sprite_list_tex(lang_sprite_tex);
                    BF_FntPrintWordWrapCentre(memcardtext, 50, 225, 40000, 0x80FFFFFF, FONT_SIZE_NORM, 540);
                    BF_FntPrint(language[LANG_YES].string, 195, 304, 40010, 0x80000000, FONT_SIZE_NORM);
                    BF_FntPrint(language[LANG_NO].string, 395, 304, 40010, 0x80000000, FONT_SIZE_NORM);
                    BF_PrintAll(1);
                    sceGsSyncV(0);
                    FrameEnd();
                    FrameBegin();

                    PadRead(&controller1, 0, 0);
                    if (controller1.OFFCross) {
                        comms_play_vag(17);
                        break;
                    }
                    if (controller1.OFFTriangle) {
                        comms_play_vag(17);
                        break;
                    }
                }
                if (controller1.OFFTriangle) {
                    i--;
                    continue;
                }
                controller1.OFFTriangle = 0;
                controller1.OFFCross = 0;
            }

            sprintf(s, "%s%s/%s%s", "BESLES-51363", "12345678", "BESLES-51363", "12345678");
            buffer = MC_read_file(i, 0, s, &config_size, NULL);

            if (buffer) {
                memcard_autosave_device = i + 1;
                memcard_autosave_loaded = 1;

                memcardtext_loadconfig_wait(i + 1, "");
                for (j = 0; j < 120; j++) {
                    render_sprite_list_tex(lang_sprite_tex);
                    BF_FntPrintWordWrapCentre(memcardtext, 50, 225, 40000, 0x80FFFFFF, FONT_SIZE_NORM, 540);
                    BF_PrintAll(0);
                    sceGsSyncV(0);
                    FrameEnd();
                    FrameBegin();
                }

                memcpy(&config_data, buffer, sizeof(config_data));
            }

            if (buffer) {
                free(buffer);
            }
            break;
        }

        if (memcard_found[0] != 0 || memcard_found[1] != 0) {
            break;
        }

        memcardtext_memcard_required(32);
        while (1) {
            render_sprite_list_tex(lang_sprite_tex);
            BF_FntPrintWordWrapCentre(memcardtext, 50, 225, 40000, 0x80FFFFFF, FONT_SIZE_NORM, 540);
            BF_FntPrint(language[LANG_YES].string, 195, 304, 40010, 0x80000000, FONT_SIZE_NORM);
            BF_FntPrint(language[LANG_NO].string, 395, 304, 40010, 0x80000000, FONT_SIZE_NORM);
            BF_PrintAll(1);
            sceGsSyncV(0);
            FrameEnd();
            FrameBegin();

            PadRead(&controller1, 0, 0);
            if (controller1.OFFCross) {
                comms_play_vag(17);
                break;
            }
            if (controller1.OFFTriangle) {
                comms_play_vag(17);
                break;
            }
        }
        if (controller1.OFFCross) {
            break;
        }
        controller1.OFFTriangle = 0;
        controller1.OFFCross = 0;
    }

    controller1.OFFTriangle = 0;
    controller1.OFFCross = 0;

    BF_IconUnPrint(&autoload_yes_back);
    BF_IconUnPrint(&autoload_yes_front);
    BF_IconUnPrint(&autoload_yes_btn);
    BF_IconUnPrint(&autoload_no_back);
    BF_IconUnPrint(&autoload_no_front);
    BF_IconUnPrint(&autoload_no_btn);
    current_mode = 0;

    if (memcard_autosave_loaded == 0) {
        init_options(NULL);
    } else {
        init_options(&config_data);
    }

    memcard_change_device(3);
}

/*
================
memcard_autosave_config_done
================
*/
void memcard_autosave_config_done(void)
{
    allow_message_cancel = 1;
}

/*
================
memcard_autosave_config_doit2

Writes the options, and first the directory with the icon if it is missing
================
*/
int memcard_autosave_config_doit2(void)
{
    int i;
    int ret;
    int pre;
    int filesize;
    int fd;
    char dname[256];
    char fname[256];
    char cname[256];
    char *iconbuffer;
    char dummybuffer[64];
    u_short sj;

    sprintf(dname, "%s%s", "BESLES-51363", "12345678");
    strcpy(cname, "Configuration");

    ret = sceMcGetDir(memcard_autosave_device - 1, 0, dname, 0, 100, memcard_directory);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    update_progress_bar_value(10.0f);

    if (ret == 0) {
        ret = sceMcMkdir(memcard_autosave_device - 1, 0, dname);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }

        memset(&iconsys, 0, sizeof(iconsys));
        strcpy((char *) iconsys.Head, "PS2D");
        iconsys.TransRate = 96;
        memcpy(iconsys.BgColor, bgcolor, sizeof(iconsys.BgColor));
        memcpy(iconsys.LightDir, lightdir, sizeof(iconsys.LightDir));
        memcpy(iconsys.LightColor, lightcol, sizeof(iconsys.LightColor));
        memcpy(iconsys.Ambient, iambient, sizeof(iconsys.Ambient));
        strcpy((char *) iconsys.FnameView, "music.ico");
        strcpy((char *) iconsys.FnameCopy, "music.ico");
        strcpy((char *) iconsys.FnameDel, "music.ico");
        pre = 0;
        for (i = 0; i < strlen("Music 3000"); i++, pre += 2) {
            sj = ascii2sjis((unsigned char) "Music 3000"[i]);
            iconsys.TitleName[pre + 1] = (unsigned int) (sj & 0xFF00) >> 8;
            iconsys.TitleName[pre] = sj;
        }
        for (i = 0; i < strlen(cname) + 1; i++, pre += 2) {
            sj = ascii2sjis((unsigned char) cname[i]);
            iconsys.TitleName[pre + 1] = (unsigned int) (sj & 0xFF00) >> 8;
            iconsys.TitleName[pre] = sj;
        }
        iconsys.OffsLF = strlen("Music 3000") * 2;

        strcpy(fname, dname);
        strcat(fname, "/icon.sys");
        ret = sceMcOpen(memcard_autosave_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, &iconsys, sizeof(sceMcIconSys));
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }

        filesize = WadPositionFile(0, "ee/memcard/music.ico");
        iconbuffer = memalign(64, filesize);
        WadReadFile(0, iconbuffer, filesize);
        strcpy(fname, dname);
        strcat(fname, "/music.ico");
        ret = sceMcOpen(memcard_autosave_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, iconbuffer, filesize);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        free(iconbuffer);

        strcpy(dummybuffer, "PAUL MCNALLY WROTE THIS");
        sprintf(fname, "%s/%s", dname, dname);
        ret = sceMcOpen(memcard_autosave_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, dummybuffer, strlen(dummybuffer));
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
    }
    update_progress_bar_value(50.0f);

    sprintf(fname, "%s%s/%s%s", "BESLES-51363", "12345678", "BESLES-51363", "12345678");
    ret = sceMcOpen(memcard_autosave_device - 1, 0, fname, 0x203);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    fd = ret;
    ret = sceMcWrite(fd, &options, sizeof(TYPE_OPTIONS));
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    ret = sceMcClose(fd);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    update_progress_bar_value(100.0f);

    return 0;
}

/*
================
memcard_autosave_config_doit
================
*/
void memcard_autosave_config_doit(void)
{
    int resultok;

    memcardtext_saveconfig_wait();
    create_progress_bar(memcardtext);
    resultok = memcard_autosave_config_doit2();
    destroy_progress_bar();

    if (resultok) {
        memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, NULL, NULL);
        memcardtext_save_failed_corrupt(memcard_autosave_device, "");
        sprintf(messages[memcard_msg]->message_text, memcardtext);
        memcard_autosave_config_done();
    } else {
        memcard_autosave_config_done();
    }
}

/*
================
memcard_autosave_format
================
*/
void memcard_autosave_format(void)
{
    int resultok;

    memcardtext_format_wait();
    create_progress_bar(memcardtext);
    resultok = memcard_format_card();
    destroy_progress_bar();

    if (resultok) {
        if (resultok == -1 && (memcard_device == 1 || memcard_device == 2)) {
            if (memcard_changed()) {
                resultok = -2;
            }
        }
        Kill_Messages();
        memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, memcard_autosave_config_done, NULL);
        if (resultok == -1) {
            memcardtext_format_failed_corrupt(memcard_device, "");
        }
        if (resultok == -2) {
            memcardtext_format_failed_removed(memcard_device, "");
        }
        strcpy(messages[memcard_msg]->message_text, memcardtext);
        memcard_autosave_config_done();
    } else {
        memcard_autosave_config_doit();
    }
}

/*
================
memcard_autosave_check_format
================
*/
void memcard_autosave_check_format(void)
{
    if (memcard_format) {
        memcard_autosave_config_doit();
    } else {
        allow_message_shutdown = 0;
        Kill_Messages();
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_autosave_format, memcard_autosave_config_done);
        memcardtext_format_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    }
}

/*
================
memcard_autosave_config

Asks whether the options should be saved
================
*/
void memcard_autosave_config(void)
{
    char config_name[64];    // unused in the original as well: the debug info and the stack frame have it
    int ret;

    allow_message_cancel = 0;

    memset(directory_list, 0, sizeof(directory_list));
    directory_count = 0;
    directory_selected = -1;
    directory_top = 0;
    directory_shown = 0;

    memcard_change_device(memcard_autosave_device);

    if (memcard_type != 2) {
        allow_message_shutdown = 0;
        Kill_Messages();
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_autosave_config_done, memcard_autosave_config);
        memcardtext_no_save_config_confirm(memcard_autosave_device, "");
        strcpy(messages[memcard_msg]->message_text, memcardtext);
    } else {
        ret = 0;
        if (memcard_format) {
            if (memcard_space < 32) {
                memcard_autosave_config_done();
                return;
            }

            sprintf(config_name, "%s%s", "BESLES-51363", "12345678");
            ret = sceMcGetDir(memcard_autosave_device - 1, 0, config_name, 0, 100, memcard_directory);
            if (ret) {
                memcard_autosave_config_done();
                return;
            }

            while (!sceMcSync(1, &fndelay, &ret)) {
            }
            fndelay = -1;

            if (ret < 0) {
                memcard_autosave_config_done();
                return;
            }
        }

        allow_message_shutdown = 0;
        Kill_Messages();
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_autosave_check_format,
                memcard_autosave_config_done);
        if (ret == 0) {
            memcardtext_save_config_confirm(memcard_autosave_device, "");
        } else {
            memcardtext_update_config_confirm(memcard_autosave_device, "");
        }
        strcpy(messages[memcard_msg]->message_text, memcardtext);
    }
}

/*
================
MC_read_file

Reads a file into new memory. Its size is rounded up to whole KB
================
*/
char *MC_read_file(int port, int slot, char *fname, int *len, void (*progress_fn)())
{
    int i;
    int blocksize;
    static int ret;
    static int fd;
    char *buffer;
    static sceMcTblGetDir info;

    *len = 0;
    ret = sceMcGetDir(port, slot, fname, 0, 1, &info);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret != 1) {
        return NULL;
    }
    *len = info.FileSizeByte;
    *len += 1023;
    *len &= ~0x3FF;

    buffer = memalign(64, *len);
    if (!buffer) {
        return NULL;
    }
    memset(buffer, 0, *len);

    if (progress_fn) {
        update_progress_bar_range(0.0f, *len);
    }

    ret = sceMcOpen(port, slot, fname, 1);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return NULL;
    }
    fd = ret;

    blocksize = *len / 8;
    for (i = 0; i < 8; i++) {
        ret = sceMcRead(fd, &buffer[i * blocksize], blocksize);
        if (ret) {
            return NULL;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return NULL;
        }
        if (progress_fn) {
            progress_fn((i + 1) * blocksize);
        }
    }

    ret = sceMcClose(fd);
    if (ret) {
        return NULL;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return NULL;
    }
    return buffer;
}

/*
================
MC_write_file
================
*/
int MC_write_file(int port, int slot, char *fname, char *data, int size)
{
    int ret;
    int fd;

    update_progress_bar_value(0.0f);

    ret = sceMcOpen(port, slot, fname, 0x203);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    fd = ret;

    update_progress_bar_value(33.0f);

    ret = sceMcWrite(fd, data, size);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    update_progress_bar_value(66.0f);

    ret = sceMcClose(fd);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    update_progress_bar_value(100.0f);

    return 0;
}

/*
================
MC_write_music_file

Writes a song. The samples that the user made go between its parts, packed into Sony's VAG format in pieces
================
*/
int MC_write_music_file(int port, int slot, char *fname, char *data, int songsize)
{
    int ret;
    int fd;
    int i;
    int songdone;
    int userdone;
    int blocksize;
    int chunkoffset;
    int chunksize;
    int donechunks;
    int sampsize;
    u_char *pcmdata;

    ret = sceMcOpen(port, slot, fname, 0x203);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    fd = ret;

    songdone = 0;
    userdone = 0;
    for (i = 0; i < usersample_count; i++) {
        blocksize = usersample_blocksize[i];
        ret = sceMcWrite(fd, data + songdone, blocksize);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        songdone += blocksize;

        update_progress_bar_value(songdone + userdone);

        sampsize = sample_ptr[usersample_ptr[i]].length + usersample_pad[i];
        chunkoffset = 0;
        donechunks = 0;
        while (donechunks == 0) {
            chunksize = 0xE000;
            if (sampsize <= chunkoffset + chunksize) {
                chunksize = sampsize - chunkoffset;
                donechunks = 1;
            }

            pcmdata = (u_char *) sample_ptr[usersample_ptr[i]].location;
            pcmdata = &pcmdata[chunkoffset * 2];
            blocksize = pcm2vag(pcmdata, vagbuffer, chunksize, donechunks);

            if (usersample_pad[i] > 0 && donechunks) {
                memset(&vagbuffer[blocksize - usersample_pad[i] / 2], 0, usersample_pad[i] / 2);
            }

            update_progress_bar_value(songdone + userdone + blocksize / 2);

            ret = sceMcWrite(fd, vagbuffer, blocksize);
            if (ret) {
                return -1;
            }
            while (!sceMcSync(1, &fndelay, &ret)) {
            }
            fndelay = -1;

            if (ret < 0) {
                return -1;
            }
            userdone += blocksize;

            chunkoffset += chunksize;

            update_progress_bar_value(songdone + userdone);
        }
    }

    if (songdone < songsize) {
        ret = sceMcWrite(fd, data + songdone, songsize - songdone);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        songdone += songsize - songdone;
    }

    update_progress_bar_value(songdone + userdone);

    ret = sceMcClose(fd);
    if (ret) {
        return -1;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return -1;
    }
    return 0;
}

/*
================
memcard_cluster

Rounds up to whole KB, as files take them on the card
================
*/
int memcard_cluster(int bytes)
{
    bytes += 1023;
    bytes /= 1024;
    bytes *= 1024;
    return bytes;
}

/*
================
memcard_dim_icons
================
*/
void memcard_dim_icons(void)
{
    if (memcard_context == 1) {
        memcard_icon[MEMCARD_LOAD].a = 128;
        memcard_icon[MEMCARD_APPEND].a = 128;
        memcard_icon[MEMCARD_SAVE].a = 48;
        memcard_icon[MEMCARD_DELETE].a = 128;
        if (memcard_anything_in_track_screen == 0) {
            memcard_icon[MEMCARD_APPEND].a = 48;
        }
        if (memcard_device == 3 || (memcard_device != 3 && memcard_type != 2)) {
            memcard_icon[MEMCARD_DELETE].a = 48;
        }
    } else {
        memcard_icon[MEMCARD_LOAD].a = 48;
        memcard_icon[MEMCARD_APPEND].a = 48;
        memcard_icon[MEMCARD_SAVE].a = 128;
        memcard_icon[MEMCARD_DELETE].a = 48;
        if (memcard_device == 3 || (memcard_device != 3 && memcard_type != 2)) {
            memcard_icon[MEMCARD_SAVE].a = 48;
        }
    }
    BF_IconEditRGBA(memcard_icon[MEMCARD_LOAD].iconhandle,
            (memcard_icon[MEMCARD_LOAD].g << 8) | memcard_icon[MEMCARD_LOAD].r | (memcard_icon[MEMCARD_LOAD].b << 16)
            | (memcard_icon[MEMCARD_LOAD].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_APPEND].iconhandle,
            (memcard_icon[MEMCARD_APPEND].g << 8) | memcard_icon[MEMCARD_APPEND].r
            | (memcard_icon[MEMCARD_APPEND].b << 16) | (memcard_icon[MEMCARD_APPEND].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_SAVE].iconhandle,
            (memcard_icon[MEMCARD_SAVE].g << 8) | memcard_icon[MEMCARD_SAVE].r | (memcard_icon[MEMCARD_SAVE].b << 16)
            | (memcard_icon[MEMCARD_SAVE].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_DELETE].iconhandle,
            (memcard_icon[MEMCARD_DELETE].g << 8) | memcard_icon[MEMCARD_DELETE].r
            | (memcard_icon[MEMCARD_DELETE].b << 16) | (memcard_icon[MEMCARD_DELETE].a << 24));

    if (memcard_components_enabled) {
        memcard_icon[MEMCARD_COMP_LEFT].a = 128;
        memcard_icon[MEMCARD_COMP_RIGHT].a = 128;
    } else {
        memcard_icon[MEMCARD_COMP_LEFT].a = 48;
        memcard_icon[MEMCARD_COMP_RIGHT].a = 48;
    }
    BF_IconEditRGBA(memcard_icon[MEMCARD_COMP_LEFT].iconhandle,
            (memcard_icon[MEMCARD_COMP_LEFT].g << 8) | memcard_icon[MEMCARD_COMP_LEFT].r
            | (memcard_icon[MEMCARD_COMP_LEFT].b << 16) | (memcard_icon[MEMCARD_COMP_LEFT].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_COMP_RIGHT].iconhandle,
            (memcard_icon[MEMCARD_COMP_RIGHT].g << 8) | memcard_icon[MEMCARD_COMP_RIGHT].r
            | (memcard_icon[MEMCARD_COMP_RIGHT].b << 16) | (memcard_icon[MEMCARD_COMP_RIGHT].a << 24));

    set_slider_enabledyn(memcard_slider, directory_count >= 2);
    if (memcard_mode == 2) {
        set_slider_enabledyn(jukebox_slider, jukebox_count >= 2);
    }
}

/*
================
memcard_highlight_device
================
*/
void memcard_highlight_device(void)
{
    memcard_icon[MEMCARD_CARD_1].r = 40;
    memcard_icon[MEMCARD_CARD_1].g = 223;
    memcard_icon[MEMCARD_CARD_1].b = 255;
    memcard_icon[MEMCARD_CARD_1].a = 128;
    if (memcard_device == 1) {
        memcard_icon[MEMCARD_CARD_1].r = 255;
        memcard_icon[MEMCARD_CARD_1].g = 255;
        memcard_icon[MEMCARD_CARD_1].b = 255;
    }

    memcard_icon[MEMCARD_CARD_2].r = 40;
    memcard_icon[MEMCARD_CARD_2].g = 223;
    memcard_icon[MEMCARD_CARD_2].b = 255;
    memcard_icon[MEMCARD_CARD_2].a = 128;
    if (memcard_device == 2) {
        memcard_icon[MEMCARD_CARD_2].r = 255;
        memcard_icon[MEMCARD_CARD_2].g = 255;
        memcard_icon[MEMCARD_CARD_2].b = 255;
    }

    memcard_icon[MEMCARD_CD].r = 40;
    memcard_icon[MEMCARD_CD].g = 223;
    memcard_icon[MEMCARD_CD].b = 255;
    memcard_icon[MEMCARD_CD].a = 128;
    if (memcard_device == 3) {
        memcard_icon[MEMCARD_CD].r = 255;
        memcard_icon[MEMCARD_CD].g = 255;
        memcard_icon[MEMCARD_CD].b = 255;
    }

    BF_IconEditRGBA(memcard_icon[MEMCARD_CARD_1].iconhandle,
            (memcard_icon[MEMCARD_CARD_1].g << 8) | memcard_icon[MEMCARD_CARD_1].r
            | (memcard_icon[MEMCARD_CARD_1].b << 16) | (memcard_icon[MEMCARD_CARD_1].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_CARD_2].iconhandle,
            (memcard_icon[MEMCARD_CARD_2].g << 8) | memcard_icon[MEMCARD_CARD_2].r
            | (memcard_icon[MEMCARD_CARD_2].b << 16) | (memcard_icon[MEMCARD_CARD_2].a << 24));
    BF_IconEditRGBA(memcard_icon[MEMCARD_CD].iconhandle,
            (memcard_icon[MEMCARD_CD].g << 8) | memcard_icon[MEMCARD_CD].r | (memcard_icon[MEMCARD_CD].b << 16)
            | (memcard_icon[MEMCARD_CD].a << 24));
}

/*
================
memcard_change_device
================
*/
void memcard_change_device(int new_device)
{
    memcard_device = new_device;
    if (memcard_device >= 4) {
        memcard_device = 1;
    }
    if (memcard_device <= 0) {
        memcard_device = 3;
    }

    memcard_highlight_device();

    memcard_get_dir();
}

/*
================
memcard_change_device_card_1
================
*/
void memcard_change_device_card_1(void)
{
    memcard_change_device(1);
}

/*
================
memcard_change_device_card_2
================
*/
void memcard_change_device_card_2(void)
{
    memcard_change_device(2);
}

/*
================
memcard_change_device_cd
================
*/
void memcard_change_device_cd(void)
{
    memcard_change_device(3);
}

/*
================
memcard_delete
================
*/
int memcard_delete(void)
{
    char dname[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char searchstring[128];
    int files;
    int ret;
    int i;

    if (memcard_device == 3) {
        return 0;
    }
    if (directory_selected < 0) {
        return 0;
    }
    strcpy(dname, directory_list[directory_selected].dir);

    sprintf(searchstring, "%s/*", dname);
    ret = sceMcGetDir(memcard_device - 1, 0, searchstring, 0, 100, temp_directory);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }
    files = ret;

    for (i = 0; i < files; i++) {
        if (temp_directory[i].EntryName[0] == '.') {
            continue;
        }
        sprintf(searchstring, "%s/%s", dname, temp_directory[i].EntryName);
        ret = sceMcDelete(memcard_device - 1, 0, searchstring);
        if (ret) {
            return 0;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return 0;
        }
    }

    ret = sceMcDelete(memcard_device - 1, 0, dname);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }
    return 1;
}

/*
================
memcard_delete_confirmed
================
*/
void memcard_delete_confirmed(void)
{
    memcard_action = 3;
    callback_load_confirmed();
}

/*
================
memcard_delete_pressed
================
*/
void memcard_delete_pressed(void)
{
    if (memcard_context != 1) {
        return;
    }
    if (memcard_device == 3) {
        return;
    }
    if (memcard_type != 2) {
        return;
    }
    if (memcard_format == 0) {
        return;
    }
    Kill_Messages();
    memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_delete_confirmed, NULL);
    memcardtext_delete_confirm();
    sprintf(messages[memcard_msg]->message_text, memcardtext);
}

/*
================
memcard_save

Saves the song in memory. A new one gets a directory with a random name that isn't there yet
================
*/
int memcard_save(void)
{
    int i;
    int matching;
    int ret;
    int pre;
    int filesize;
    int fd;
    int size;
    int result;
    char dname[256];
    char fname[256];
    char *iconbuffer;
    char *buffer;
    char dummybuffer[64];
    u_short sj;

    memcard_passes = 0;
    if (!overwrite_flag) {
        memcard_passes++;
    }
    if (memcard_components & 2) {
        memcard_passes++;
    }
    if (memcard_components & 1) {
        memcard_passes++;
    }
    memcard_pass = 0;

    if (overwrite_flag) {
        strcpy(dname, directory_list[overwrite_index].dir);
    } else {
        update_progress_bar_range(0.0f, 100.0f);
        update_progress_bar_value(0.0f);

        memset(dname, 0, sizeof(dname));
        strcpy(dname, "BESLES-51363");
        while (1) {
            for (i = 0; i < 8; i++) {
                dname[i + 12] = rand() % 26 + 'A';
            }
            matching = 0;
            for (i = 0; i < directory_count; i++) {
                if (!strcmp(dname, (char *) memcard_directory[i].EntryName)) {
                    matching = 1;
                }
            }
            if (matching == 0) {
                break;
            }
        }

        ret = sceMcMkdir(memcard_device - 1, 0, dname);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        update_progress_bar_value(33.0f);

        memset(&iconsys, 0, sizeof(iconsys));
        strcpy((char *) iconsys.Head, "PS2D");
        iconsys.TransRate = 96;
        memcpy(iconsys.BgColor, bgcolor, sizeof(iconsys.BgColor));
        memcpy(iconsys.LightDir, lightdir, sizeof(iconsys.LightDir));
        memcpy(iconsys.LightColor, lightcol, sizeof(iconsys.LightColor));
        memcpy(iconsys.Ambient, iambient, sizeof(iconsys.Ambient));
        strcpy((char *) iconsys.FnameView, "music.ico");
        strcpy((char *) iconsys.FnameCopy, "music.ico");
        strcpy((char *) iconsys.FnameDel, "music.ico");
        pre = 0;
        for (i = 0; i < strlen("Music 3000"); i++, pre += 2) {
            sj = ascii2sjis((unsigned char) "Music 3000"[i]);
            iconsys.TitleName[pre + 1] = (unsigned int) (sj & 0xFF00) >> 8;
            iconsys.TitleName[pre] = sj;
        }
        for (i = 0; i < strlen(memcard_save_name) + 1; i++, pre += 2) {
            sj = ascii2sjis((unsigned char) memcard_save_name[i]);
            iconsys.TitleName[pre + 1] = (unsigned int) (sj & 0xFF00) >> 8;
            iconsys.TitleName[pre] = sj;
        }
        iconsys.OffsLF = strlen("Music 3000") * 2;

        strcpy(fname, dname);
        strcat(fname, "/icon.sys");
        ret = sceMcOpen(memcard_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, &iconsys, sizeof(sceMcIconSys));
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        update_progress_bar_value(66.0f);

        filesize = WadPositionFile(0, "ee/memcard/music.ico");
        iconbuffer = memalign(64, filesize);
        WadReadFile(0, iconbuffer, filesize);
        strcpy(fname, dname);
        strcat(fname, "/music.ico");
        ret = sceMcOpen(memcard_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, iconbuffer, filesize);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        free(iconbuffer);

        update_progress_bar_value(90.0f);

        strcpy(dummybuffer, "PAUL MCNALLY WROTE THIS");
        sprintf(fname, "%s/%s", dname, dname);
        ret = sceMcOpen(memcard_device - 1, 0, fname, 0x203);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        fd = ret;
        ret = sceMcWrite(fd, dummybuffer, strlen(dummybuffer));
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        ret = sceMcClose(fd);
        if (ret) {
            return -1;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (ret < 0) {
            return -1;
        }
        update_progress_bar_value(100.0f);
        memcard_pass++;
    }

    if (memcard_components & 2) {
        buffer = save_video_to_mem(&size, 0);
        strcpy(fname, dname);
        strcat(fname, "/video");

        update_progress_bar_range(0.0f, 100.0f);
        update_progress_bar_value(0.0f);
        result = MC_write_file(memcard_device - 1, 0, fname, buffer, size);
        free(buffer);
        if (result) {
            return result;
        }
        update_progress_bar_value(100.0f);
        memcard_pass++;

        changes_made_video_flag = 0;
    }

    if (memcard_components & 1) {
        buffer = save_song_to_mem(&size);
        strcpy(fname, dname);
        strcat(fname, "/music");

        update_progress_bar_range(0.0f, size + usersample_size);
        update_progress_bar_value(0.0f);
        result = MC_write_music_file(memcard_device - 1, 0, fname, buffer, size);
        free(buffer);
        if (result) {
            return result;
        }
        update_progress_bar_value(size + usersample_size);
        memcard_pass++;

        changes_made_music_flag = 0;
    }

    return 0;
}

/*
================
memcard_save_confirmed
================
*/
void memcard_save_confirmed(void)
{
    memcard_action = 2;
    callback_load_confirmed();
}

/*
================
memcard_save_pressed3

Is there enough space?
================
*/
void memcard_save_pressed3(void)
{
    int space_needed;

    memcard_action = 0;

    if (overwrite_flag) {
        space_needed = memcard_save_size - directory_list[overwrite_index].size;
        if (space_needed < 0) {
            space_needed = 0;
        }
    } else {
        space_needed = memcard_save_size;
    }

    if (memcard_space < space_needed) {
        Kill_Messages();
        memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, NULL, NULL);
        memcardtext_save_failed_memory();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else {
        callback_goodsave();

        if (ignore_are_you_sure == 0) {
            Kill_Messages();
            memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_save_confirmed, NULL);
            memcardtext_save_confirm();
            sprintf(messages[memcard_msg]->message_text, memcardtext);
        } else {
            memcard_save_confirmed();
        }
    }
}

/*
================
memcard_format_confirmed
================
*/
void memcard_format_confirmed(void)
{
    memcard_action = 4;
    callback_load_confirmed();
}

/*
================
memcard_overwrite_confirmed
================
*/
void memcard_overwrite_confirmed(void)
{
    memcard_action = 7;
    memcard_delay = 3;
    memcard_delay_fn = memcard_save_pressed3;
}

/*
================
memcard_format_aborted
================
*/
void memcard_format_aborted(void)
{
    callback_cancelformat();
}

/*
================
memcard_save_pressed2

Is the card formatted, and is there a song of that name?
================
*/
void memcard_save_pressed2(void)
{
    int i;

    memcard_action = 0;

    if (memcard_format == 0) {
        Kill_Messages();
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_format_confirmed, memcard_format_aborted);
        memcardtext_format_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else {
        for (i = 0; i < directory_count; i++) {
            if (!strcasecmp(directory_list[i].name, memcard_save_name)) {
                overwrite_flag = 1;
                overwrite_index = i;
                ignore_are_you_sure = 1;
                Kill_Messages();
                memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_overwrite_confirmed, NULL);
                memcardtext_overwrite_confirm();
                sprintf(messages[memcard_msg]->message_text, memcardtext);
                return;
            }
        }

        memcard_save_pressed3();
    }
}

/*
================
memcard_different_components_confirmed
================
*/
void memcard_different_components_confirmed(void)
{
    memcard_action = 7;
    memcard_delay = 3;
    memcard_delay_fn = memcard_save_pressed2;
}

/*
================
memcard_save_pressed

Asks first if only a part of the song would be saved
================
*/
void memcard_save_pressed(void)
{
    if (memcard_context != 2) {
        return;
    }
    if (memcard_device == 3) {
        return;
    }
    if (memcard_type != 2) {
        return;
    }
    memcard_passes = 0;
    memcard_pass = 0;

    overwrite_flag = 0;
    ignore_are_you_sure = 0;

    if ((get_last_song_pos(1, 0, 0) > 0 && !(memcard_save_components & 1))
            || (get_last_song_pos(0, 1, 0) > 0 && !(memcard_save_components & 2))) {
        ignore_are_you_sure = 1;
        Kill_Messages();
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_different_components_confirmed, NULL);
        memcardtext_save_different_components_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else {
        memcard_save_pressed2();
    }
}

/*
================
load_progress_fn
================
*/
void load_progress_fn(int value)
{
    update_progress_bar_value(value);
}

/*
================
memcard_load_video
================
*/
int memcard_load_video(char *filename)
{
    char *buffer = NULL;
    int size;
    int ret;

    if (load_device == 3) {
        size = WadPositionFile(0, filename);
        if (size > 0) {
            buffer = WadReadAlloc(0, filename);
        }
    } else {
        buffer = MC_read_file(load_device - 1, 0, filename, &size, NULL);
    }
    if (!buffer) {
        return -1;
    }

    ret = load_video_from_mem(size, buffer, memcard_append_offset);
    free(buffer);

    return ret;
}

/*
================
memcard_load
================
*/
int memcard_load(void)
{
    char fname[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int result;

    if (!append_flag) {
        if (((load_components & 1) && (load_components & 2)) || memcard_mode == 2) {
            wipe_entire_song();
            Clear_all_video();
        } else if (load_components & 2) {
            Clear_all_video();
        } else if (load_components & 1) {
            wipe_entire_song();
        }
        strcpy(memcard_save_name, load_name);
        trackedit_show_song_name();
    }

    update_grid(song_grid);
    update_grid(fx_grid);
    update_grid(number_grid);
    update_grid(video_grid);

    if ((load_components & 2) && (load_components & 1)) {
        memcard_passes = 3;
    } else if (load_components & 2) {
        memcard_passes = 2;
    } else {
        memcard_passes = 1;
    }
    memcard_pass = 0;

    if (load_components & 2) {
        sprintf(fname, "%s/video", load_dir);
        result = memcard_load_video(fname);
        changes_made_video_flag = 0;
        if (result) {
            return result;
        }
        memcard_pass++;
    }

    if (load_components & 1) {
        sprintf(fname, "%s/music", load_dir);
        result = load_song_from_device(load_device, fname, memcard_append_offset, 1);
        changes_made_music_flag = 0;
        if (result) {
            return result;
        }
        memcard_pass++;
    }

    return 0;
}

/*
================
memcard_load_confirmed
================
*/
void memcard_load_confirmed(void)
{
    memcard_action = 1;
    callback_load_confirmed();
}

/*
================
memcard_load_append_pressed
================
*/
void memcard_load_append_pressed(void)
{
    if (memcard_context != 1) {
        return;
    }
    if (memcard_device != 3 && memcard_type != 2) {
        return;
    }
    if (memcard_device != 3 && memcard_format == 0) {
        return;
    }
    if (directory_selected < 0) {
        return;
    }
    memcard_passes = 0;
    memcard_pass = 0;

    Kill_Messages();
    if (!append_flag && changes_made_music_flag && (memcard_components & 1) && changes_made_video_flag
            && (memcard_components & 2)) {
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_load_confirmed, NULL);
        memcardtext_load_song_video_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else if (!append_flag && changes_made_music_flag && (memcard_components & 1)) {
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_load_confirmed, NULL);
        memcardtext_load_song_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else if (!append_flag && changes_made_video_flag && (memcard_components & 2)) {
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_load_confirmed, NULL);
        memcardtext_load_video_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    } else {
        memcard_msg = Create_Message2(1, NO_MESSAGE, 1, 1, 1, memcard_load_confirmed, NULL);
        memcardtext_load_confirm();
        sprintf(messages[memcard_msg]->message_text, memcardtext);
    }
}

/*
================
memcard_load_pressed
================
*/
void memcard_load_pressed(void)
{
    append_flag = 0;
    memcard_append_offset = 0;
    memcard_load_append_pressed();
}

/*
================
memcard_append_pressed
================
*/
void memcard_append_pressed(void)
{
    if (memcard_anything_in_track_screen == 0) {
        return;
    }
    append_flag = 1;
    memcard_append_offset = get_last_song_pos(1, 1, 1) + 1;
    memcard_load_append_pressed();
}

/*
================
memcard_get_ascii_name

Reads the song's name from the second line of the icon's description
================
*/
int memcard_get_ascii_name(char *dname, char *asciiname)
{
    int i;
    int j;
    int ret;
    int fd;
    char fname[128];
    u_short c;

    strcpy(asciiname, "Corrupted File");

    strcpy(fname, dname);
    strcat(fname, "/icon.sys");
    ret = sceMcOpen(memcard_device - 1, 0, fname, 3);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }
    fd = ret;
    ret = sceMcRead(fd, &iconsys, sizeof(sceMcIconSys));
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }
    ret = sceMcClose(fd);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }

    j = 0;
    for (i = iconsys.OffsLF; i < strlen((char *) iconsys.TitleName); i += 2) {
        c = iconsys.TitleName[i + 1] << 8;
        c |= iconsys.TitleName[i];
        asciiname[j] = sjis2asc(c);
        j++;
    }
    asciiname[j] = '\0';

    return 1;
}

/*
================
memcard_cd_get_components_and_size

What a song on the disc consists of, and how much space it would take on a card
================
*/
int memcard_cd_get_components_and_size(char *dname, int *components, int *size)
{
    char name[128];
    char fullname[128];
    int i;
    int files;

    *size = 0;
    *components = 0;
    files = 0;

    DirectoryRead(0, &temp_cd_directory, dname);

    files = DirectoryCount(&temp_cd_directory);
    for (i = 0; i < files; i++) {
        DirectoryItem(&temp_cd_directory, i, name);
        if (!strcasecmp(name, "music")) {
            *components |= 1;
        }
        if (!strcasecmp(name, "video")) {
            *components |= 2;
        }
        sprintf(fullname, "%s/%s", dname, name);
        *size += memcard_cluster(WadFileLen(0, fullname));
    }

    *size += memcard_cluster(WadFileLen(0, "ee/memcard/music.ico"));
    files++;
    *size += memcard_cluster(964);
    files++;
    *size += 2048;
    *size += (files + 1) / 2 * 1024;
    *size /= 1024;

    return 1;
}

/*
================
memcard_get_components_and_size
================
*/
int memcard_get_components_and_size(char *dname, int *components, int *size)
{
    char searchstring[128];
    int ret;
    int i;
    int files;

    *size = 0;
    *components = 0;
    files = 0;

    strcpy(searchstring, dname);
    strcat(searchstring, "/*");
    ret = sceMcGetDir(memcard_device - 1, 0, searchstring, 0, 100, temp_directory);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(1, &fndelay, &ret)) {
    }
    fndelay = -1;

    if (ret < 0) {
        return 0;
    }

    for (i = 0; i < ret; i++) {
        if (temp_directory[i].EntryName[0] == '.') {
            continue;
        }
        if (!strcasecmp((char *) temp_directory[i].EntryName, "music")) {
            *components |= 1;
        }
        if (!strcasecmp((char *) temp_directory[i].EntryName, "video")) {
            *components |= 2;
        }
        *size += memcard_cluster((temp_directory + i)->FileSizeByte);
        files++;
    }

    *size += 2048;
    *size += (files + 1) / 2 * 1024;
    *size /= 1024;

    return 1;
}

/*
================
memcard_get_dir

Fills the list with the songs of the device, those of a card sorted by name. "Muddy" is only listed once a hidden skin
is found
================
*/
int memcard_get_dir(void)
{
    char name[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    int i;
    int j;

    memcard_action = 0;

    memcard_subdevice[0] = '\0';

    memset(directory_list, 0, sizeof(directory_list));
    directory_count = 0;
    directory_selected = -1;
    directory_top = 0;

    if (memcard_device == 3) {
        DirectoryRead(0, &cd_directory, "ee/songs");
        j = DirectoryCount(&cd_directory);
        for (i = 0; i < j; i++) {
            DirectoryItem(&cd_directory, i, directory_list[directory_count].name);
            sprintf(directory_list[directory_count].dir, "%s/%s", "ee/songs", directory_list[directory_count].name);
            memcard_cd_get_components_and_size(directory_list[directory_count].dir,
                    &directory_list[directory_count].components, &directory_list[directory_count].size);

            if (!(options.hidden_skins & 0x80) && !strcasecmp(directory_list[directory_count].name, "MUDDY")) {
                continue;
            }

            if (memcard_mode == 1 && options.video_mode == 0 && directory_list[directory_count].components == 2) {
                continue;
            }

            if (memcard_mode == 2 && !(directory_list[directory_count].components & 1)) {
                continue;
            }

            directory_count++;
        }
    } else {
        ret = sceMcGetInfo(memcard_device - 1, 0, &memcard_type, &memcard_space, &memcard_format);
        if (ret) {
            return 0;
        }
        while (!sceMcSync(1, &fndelay, &ret)) {
        }
        fndelay = -1;

        if (memcard_type != 2) {
            return 1;
        }

        if (memcard_format) {
            strcpy(name, "BESLES-51363");
            strcat(name, "*");

            ret = sceMcGetDir(memcard_device - 1, 0, name, 0, 100, memcard_directory);
            if (ret) {
                return 0;
            }
            while (!sceMcSync(1, &fndelay, &ret)) {
            }
            fndelay = -1;

            if (ret < 0) {
                return 0;
            }
            j = ret;
            for (i = 0; i < j; i++) {
                strcpy(directory_list[directory_count].dir, (char *) memcard_directory[i].EntryName);
                memcard_get_ascii_name(directory_list[directory_count].dir, directory_list[directory_count].name);
                memcard_get_components_and_size(directory_list[directory_count].dir,
                        &directory_list[directory_count].components, &directory_list[directory_count].size);

                if (!strcasecmp(&memcard_directory[i].EntryName[12], "12345678")) {
                    continue;
                }

                if (memcard_mode == 1 && options.video_mode == 0 && directory_list[directory_count].components == 2) {
                    continue;
                }

                if (memcard_mode == 2 && !(directory_list[directory_count].components & 1)) {
                    continue;
                }

                directory_count++;
            }

            while (1) {
                j = 0;
                for (i = 0; i < directory_count - 1; i++) {
                    if (strcmp(directory_list[i].name, directory_list[i + 1].name) <= 0) {
                        continue;
                    }
                    memcpy(&bstemp, &directory_list[i], sizeof(bstemp));
                    memcpy(&directory_list[i], &directory_list[i + 1], sizeof(directory_list[i]));
                    memcpy(&directory_list[i + 1], &bstemp, sizeof(directory_list[i + 1]));
                    j++;
                }
                if (j == 0) {
                    break;
                }
            }
        }
    }

    if (directory_count == 0) {
        set_slider_min_max_value(memcard_slider, 0, 0, 0);
    } else {
        set_slider_min_max_value(memcard_slider, 0, directory_count - 1, 0);
    }

    if (memcard_mode == 1 && memcard_context == 1) {
        if (directory_count > 0) {
            memcard_select(0);
        } else {
            current_song_select();
        }
    }

    memcard_action = 0;
    return 1;
}

/*
================
memcard_get_save_size

The space in KB that the song in memory needs. Leaves out parts that are empty: a song without anything has fewer than
1197 bytes
================
*/
int memcard_get_save_size(int components)
{
    int files = 0;
    int the_size;

    memcard_save_size = 0;
    memcard_save_components = 0;

    memcard_save_size += memcard_cluster(964);
    memcard_save_size += memcard_cluster(WadFileLen(0, "ee/memcard/music.ico"));
    memcard_save_size += memcard_cluster(20);
    files += 3;

    if (components & 1) {
        the_size = 0;
        _save_song_to_mem(&the_size, 1);
        if (the_size >= 1197) {
            memcard_save_size += memcard_cluster(the_size + usersample_size);
            memcard_save_components |= 1;
            files++;
        }
    }

    if ((components & 2) && options.video_mode) {
        the_size = 0;
        save_video_to_mem(&the_size, 1);
        if (the_size > 0) {
            memcard_save_size += memcard_cluster(the_size);
            memcard_save_components |= 2;
            files++;
        }
    }

    if (memcard_save_components == 0) {
        scePrintf("####### NOTHING TO SAVE - DEFAULTING TO A BLANK SONG\n");

        the_size = 0;
        _save_song_to_mem(&the_size, 1);
        memcard_save_size += memcard_cluster(the_size + usersample_size);
        memcard_save_components |= 1;
        files++;
    }

    memcard_save_size += 2048;
    memcard_save_size += (files + 1) / 2 * 1024;
    memcard_save_size /= 1024;

    switch (memcard_save_components) {
    case 1:
        BF_IconEditIcon(memcard_icon[MEMCARD_SAVECOMP].iconhandle, ICON_LOAD_MUSIC);
        break;
    case 2:
        BF_IconEditIcon(memcard_icon[MEMCARD_SAVECOMP].iconhandle, ICON_LOAD_VIDEO);
        break;
    case 3:
        BF_IconEditIcon(memcard_icon[MEMCARD_SAVECOMP].iconhandle, ICON_LOAD_BOTH);
        break;
    }
    return memcard_save_size;
}

/*
================
memcard_components_icon_update
================
*/
void memcard_components_icon_update(void)
{
    switch (memcard_components) {
    case 1:
        BF_IconEditIcon(memcard_icon[MEMCARD_COMP].iconhandle, ICON_LOAD_MUSIC);
        break;
    case 2:
        BF_IconEditIcon(memcard_icon[MEMCARD_COMP].iconhandle, ICON_LOAD_VIDEO);
        break;
    case 3:
        BF_IconEditIcon(memcard_icon[MEMCARD_COMP].iconhandle, ICON_LOAD_BOTH);
        break;
    }
}

/*
================
memcard_components_left
================
*/
void memcard_components_left(void)
{
    if (memcard_components_enabled == 0) {
        return;
    }

    switch (memcard_components) {
    case 1:
        memcard_components = 3;
        break;
    case 2:
        memcard_components = 1;
        break;
    case 3:
        memcard_components = 2;
        break;
    }
    memcard_components_icon_update();

    if (memcard_context == 2) {
        memcard_get_save_size(memcard_components);
    }
}

/*
================
memcard_components_right
================
*/
void memcard_components_right(void)
{
    if (memcard_components_enabled == 0) {
        return;
    }

    switch (memcard_components) {
    case 1:
        memcard_components = 2;
        break;
    case 2:
        memcard_components = 3;
        break;
    case 3:
        memcard_components = 1;
        break;
    }
    memcard_components_icon_update();

    if (memcard_context == 2) {
        memcard_get_save_size(memcard_components);
    }
}

/*
================
memcard_set_context_and_components
================
*/
void memcard_set_context_and_components(int context)
{
    memcard_context = context;

    if (memcard_context == 1) {
        memcard_components = directory_list[directory_selected].components;
        if (options.video_mode == 0) {
            memcard_components &= ~2;
        }
    } else {
        memcard_get_save_size(3);
        memcard_components = memcard_save_components;
    }

    if (memcard_components == 3) {
        memcard_components_enabled = 1;
    } else {
        memcard_components_enabled = 0;
    }
    memcard_components_icon_update();
}

/*
================
current_song_select
================
*/
void current_song_select(void)
{
    if (memcard_mode != 1) {
        return;
    }
    comms_play_vag(1);

    directory_selected = -1;
    jukebox_selected = -1;

    memcard_set_context_and_components(2);
}

/*
================
memcard_select

Chooses a song. In the jukebox this adds it to the list
================
*/
void memcard_select(int selection)
{
    if (directory_count <= 0) {
        return;
    }

    if (selection < 0 || selection >= directory_count) {
        return;
    }

    if (!callback_jukebox_select(directory_list[selection].name, selection)) {
        scePrintf("NO MATCH!!\n");
    } else {
        comms_play_vag(1);

        directory_selected = -1;
        jukebox_selected = -1;

        directory_selected = selection;

        memcard_set_context_and_components(1);

        if (memcard_mode == 2) {
            if (jukebox_count < 100) {
                jukebox_list[jukebox_count].memcard_device = memcard_device;
                memcpy(&jukebox_list[jukebox_count].entry, &directory_list[directory_selected],
                        sizeof(DIRECTORY_ENTRY));
                jukebox_count++;

                if (jukebox_count - MEM_JLIST_LINES > jukebox_top) {
                    jukebox_top = jukebox_count - MEM_JLIST_LINES;
                }

                if (jukebox_count == 0) {
                    set_slider_min_max_value(jukebox_slider, 0, 0, jukebox_top);
                } else {
                    set_slider_min_max_value(jukebox_slider, 0, jukebox_count - 1, jukebox_top);
                }
            }
        }
    }
}

/*
================
jukebox_select

Removes a song from the jukebox's list
================
*/
void jukebox_select(int selection)
{
    int i;

    if (!callback_playlist_select(selection)) {
        return;
    }

    if (memcard_mode != 2) {
        return;
    }

    if (jukebox_count <= 0) {
        return;
    }

    if (selection < 0 || selection >= jukebox_count) {
        return;
    }
    comms_play_vag(1);

    directory_selected = -1;
    jukebox_selected = -1;

    jukebox_selected = selection;

    for (i = jukebox_selected; i < jukebox_count - 1; i++) {
        memcpy(&jukebox_list[i], &jukebox_list[i + 1], sizeof(JUKEBOX_ENTRY));
    }
    jukebox_count--;

    jukebox_selected = -1;

    while (jukebox_top >= jukebox_count) {
        if (jukebox_top == 0) {
            break;
        }
        jukebox_top--;
    }

    if (jukebox_count == 0) {
        set_slider_min_max_value(jukebox_slider, 0, 0, jukebox_top);
    } else {
        set_slider_min_max_value(jukebox_slider, 0, jukebox_count - 1, jukebox_top);
    }
}

/*
================
jukebox_stop_after_delay
================
*/
void jukebox_stop_after_delay(void)
{
    wipe_entire_song();
    memcard_action = 0;

    pointer_removed = 0;
    pointer_disabled = 0;
}

/*
================
jukebox_stop
================
*/
void jukebox_stop(void)
{
    callback_jukebox_stop();
    stop_song_play(1);
    memcard_action = 6;
    memcard_delay = 60;
    memcard_delay_fn = jukebox_stop_after_delay;
    memcardtext_closejukebox_wait();
    strcpy(memcard_delay_message, memcardtext);
}

/*
================
jukebox_play_track_after_delay

Loads and starts a song. If it has no video, one is made up
================
*/
void jukebox_play_track_after_delay(void)
{
    int resultok;

    load_device = jukebox_list[jukebox_playing_track].memcard_device;
    load_components = jukebox_list[jukebox_playing_track].entry.components;
    strcpy(load_dir, jukebox_list[jukebox_playing_track].entry.dir);
    strcpy(load_name, jukebox_list[jukebox_playing_track].entry.name);

    memcard_passes = 0;
    memcard_pass = 0;

    memcardtext_load_wait();
    create_progress_bar(memcardtext);
    resultok = memcard_load();
    destroy_progress_bar();

    if (resultok) {
        Kill_Messages();
        ignore_card_changes = 1;
        memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, jukebox_play_next, NULL);
        memcardtext_jukebox_load_failed(memcard_device, "");
        sprintf(messages[memcard_msg]->message_text, memcardtext);
        memcard_action = 0;
    } else {
        if (!(load_components & 2)) {
            auto_gen_info[0].catagory = rand() % 5;
            auto_gen_info[1].catagory = rand() % 5;
            auto_gen_info[2].catagory = rand() % 5;
            Auto_Generate_Video();
        }

        Kill_Messages();

        PS_reset_timer_counters();
        jukebox_offset = 0;
        jukebox_last_counter = counters[9];
        init_song_play(0);
        init_video_play(0);

        memcard_action = 5;
    }
}

/*
================
jukebox_play_track
================
*/
void jukebox_play_track(void)
{
    stop_song_play(1);

    memcard_action = 6;
    memcard_delay = 60;
    memcard_delay_fn = jukebox_play_track_after_delay;
    memcard_delay_message[0] = '\0';

    ignore_card_changes = 0;
}

/*
================
jukebox_play_next
================
*/
void jukebox_play_next(void)
{
    jukebox_playing_track++;
    if (jukebox_playing_track >= jukebox_count) {
        jukebox_playing_track = 0;
    }
    jukebox_play_track();
}

/*
================
jukebox_play_prev
================
*/
void jukebox_play_prev(void)
{
    jukebox_playing_track--;
    if (jukebox_playing_track < 0) {
        jukebox_playing_track = jukebox_count - 1;
    }
    jukebox_play_track();
}

/*
================
jukebox_play
================
*/
void jukebox_play(void)
{
    callback_jukebox_play();

    if (memcard_mode != 2) {
        return;
    }

    if (jukebox_count <= 0) {
        return;
    }

    jukebox_playing_track = 0;
    jukebox_play_track();

    pointer_removed = 1;
    pointer_disabled = 1;

    render_sprite_list(memcard_blank_sprite);
}

/*
================
memcard_loadcomponents_icon_update
================
*/
void memcard_loadcomponents_icon_update(int listindex, int status, int components)
{
    int i;

    i = MEMCARD_LOADCOMP1 + listindex;
    switch (components) {
    case 1:
        BF_IconEditIcon(memcard_icon[i].iconhandle, ICON_LOAD_MUSIC);
        break;
    case 2:
        BF_IconEditIcon(memcard_icon[i].iconhandle, ICON_LOAD_VIDEO);
        break;
    case 3:
        BF_IconEditIcon(memcard_icon[i].iconhandle, ICON_LOAD_BOTH);
        break;
    }
    if (status == 0) {
        memcard_icon[i].r = 0;
        memcard_icon[i].g = 0;
        memcard_icon[i].b = 0;
        memcard_icon[i].a = 0;
    } else if (status == 1) {
        memcard_icon[i].r = 40;
        memcard_icon[i].g = 223;
        memcard_icon[i].b = 255;
        memcard_icon[i].a = 128;
    } else {
        memcard_icon[i].r = 255;
        memcard_icon[i].g = 255;
        memcard_icon[i].b = 255;
        memcard_icon[i].a = 128;
    }
    BF_IconEditRGBA(memcard_icon[i].iconhandle, memcard_icon[i].r | (memcard_icon[i].g << 8) | (memcard_icon[i].b << 16)
            | (memcard_icon[i].a << 24));
}

/*
================
memcard_jukecomponents_icon_update
================
*/
void memcard_jukecomponents_icon_update(int listindex, int status, int components)
{
    int i;

    i = MEMCARD_JUKECOMP1 + listindex;
    if (components == 3) {
        BF_IconEditIcon(memcard_icon[i].iconhandle, ICON_LOAD_VIDEO);
    } else {
        BF_IconEditIcon(memcard_icon[i].iconhandle, ICON_LOAD_VIDEOAUTOG);
    }
    if (status == 0) {
        memcard_icon[i].r = 0;
        memcard_icon[i].g = 0;
        memcard_icon[i].b = 0;
        memcard_icon[i].a = 0;
    } else {
        memcard_icon[i].r = 40;
        memcard_icon[i].g = 223;
        memcard_icon[i].b = 255;
        memcard_icon[i].a = 128;
    }
    BF_IconEditRGBA(memcard_icon[i].iconhandle, memcard_icon[i].r | (memcard_icon[i].g << 8) | (memcard_icon[i].b << 16)
            | (memcard_icon[i].a << 24));
}

/*
================
memcard_draw_screen
================
*/
void memcard_draw_screen(void)
{
    int i;
    int x;
    int y;
    int r;
    int g;
    int b;
    int a;
    int yoffset;
    char s[128];
    char t[128];

    s[0] = '\0';
    t[0] = '\0';
    if (memcard_device == 3) {
        memcardtext_game_disc();
        strcpy(s, memcardtext);
    } else if (memcard_type != 2) {
        memcardtext_insert_card();
        strcpy(s, memcardtext);
    } else if (memcard_format) {
        sprintf(s, "Memory Card (PS2)");
        memcardtext_kb();
        sprintf(t, "%d%s", memcard_space, memcardtext);
    } else {
        memcardtext_unformatted_card();
        strcpy(s, memcardtext);
    }
    y = MEM_CARDINFO_Y;
    if (memcard_mode == 1) {
        y += MEMCARD_BOT_OFFSETY;
    } else {
        y += MEMCARD_TOP_OFFSETY;
    }
    BF_FntPrint(s, MEM_CARDINFO_X1, y, MEMCARD_BOT_Z, 0x80FFDF28, FONT_SIZE_NORM);
    BF_FntPrintRight(t, MEM_CARDINFO_X2, y, MEMCARD_BOT_Z, 0x80FFDF28, FONT_SIZE_NORM);

    if (memcard_mode == 1) {
        x = MEM_SONGNAME_X;
        y = MEM_SONGNAME_Y;

        if (memcard_context == 2) {
            r = 255;
            g = 255;
            b = 255;
            a = 128;
        } else {
            r = 40;
            g = 223;
            b = 255;
            a = 128;
        }

        strcpy(s, memcard_save_name);

        if (memcard_export_flag) {
            strcat(s, " (EXPORT)");
        }
        BF_FntPrint(s, x, y + MEMCARD_TOP_OFFSETY, MEMCARD_TOP_Z, (g << 8) | r | (b << 16) | (a << 24), FONT_SIZE_NORM);

        memcardtext_kb();
        sprintf(s, "%d%s", memcard_save_size, memcardtext);
        BF_FntPrintRight(s, MEM_FILESIZE_X, y + MEMCARD_TOP_OFFSETY, MEMCARD_TOP_Z,
                (g << 8) | r | (b << 16) | (a << 24), FONT_SIZE_NORM);

        BF_IconEditRGBA(memcard_icon[MEMCARD_SAVECOMP].iconhandle, (g << 8) | r | (b << 16) | (a << 24));
    }

    for (i = 0; i < MEM_MLIST_LINES; i++) {
        memcard_loadcomponents_icon_update(i, 0, 0);
    }
    directory_shown = 0;
    x = MEM_MLIST_X;
    y = MEM_MLIST_Y;
    for (i = directory_top; i < directory_top + MEM_MLIST_LINES; i++) {
        if (i >= directory_count) {
            break;
        }
        if (memcard_mode == 1 && i == directory_selected) {
            r = 255;
            g = 255;
            b = 255;
            a = 128;
            memcard_loadcomponents_icon_update(directory_shown, 2, directory_list[i].components);
        } else {
            r = 40;
            g = 223;
            b = 255;
            a = 128;
            memcard_loadcomponents_icon_update(directory_shown, 1, directory_list[i].components);
        }
        directory_shown++;

        yoffset = 0;
        if (memcard_mode == 1) {
            yoffset = MEMCARD_BOT_OFFSETY;
        }
        strcpy(s, directory_list[i].name);
        BF_FntPrint(s, x, y + yoffset, MEMCARD_BOT_Z, (g << 8) | r | (b << 16) | (a << 24), FONT_SIZE_NORM);

        memcardtext_kb();
        sprintf(s, "%d%s", directory_list[i].size, memcardtext);
        BF_FntPrintRight(s, MEM_FILESIZE_X, y + yoffset, MEMCARD_BOT_Z, (g << 8) | r | (b << 16) | (a << 24),
                FONT_SIZE_NORM);

        y += MEM_MLIST_H;
    }

    if (memcard_mode == 2) {
        for (i = 0; i < MEM_JLIST_LINES; i++) {
            memcard_jukecomponents_icon_update(i, 0, 0);
        }
        jukebox_shown = 0;
        x = MEM_JLIST_X;
        y = MEM_JLIST_Y;
        for (i = jukebox_top; i < jukebox_top + MEM_JLIST_LINES; i++) {
            if (i >= jukebox_count) {
                break;
            }
            memcard_jukecomponents_icon_update(jukebox_shown, 1, jukebox_list[i].entry.components);
            jukebox_shown++;

            strcpy(s, jukebox_list[i].entry.name);
            BF_FntPrint(s, x, y, MEMCARD_BOT_Z, 0x80FFDF28, FONT_SIZE_NORM);

            memcardtext_kb();
            sprintf(s, "%d%s", jukebox_list[i].entry.size, memcardtext);
            BF_FntPrintRight(s, MEM_FILESIZE_X, y, MEMCARD_BOT_Z, 0x80FFDF28, FONT_SIZE_NORM);

            y += MEM_JLIST_H;
        }
    }
}

/*
================
memcard_list_up
================
*/
void memcard_list_up(void)
{
    if (directory_top > 0) {
        directory_top--;
        set_slider_value(memcard_slider, directory_top);
        comms_play_vag(1);
    }
}

/*
================
memcard_list_down
================
*/
void memcard_list_down(void)
{
    if (directory_count - 1 > directory_top) {
        directory_top++;
        set_slider_value(memcard_slider, directory_top);
        comms_play_vag(1);
    }
}

/*
================
jukebox_list_up
================
*/
void jukebox_list_up(void)
{
    if (jukebox_top > 0) {
        jukebox_top--;
        set_slider_value(jukebox_slider, jukebox_top);
        comms_play_vag(1);
    }
}

/*
================
jukebox_list_down
================
*/
void jukebox_list_down(void)
{
    if (jukebox_count - 1 > jukebox_top) {
        jukebox_top++;
        set_slider_value(jukebox_slider, jukebox_top);
        comms_play_vag(1);
    }
}

/*
================
jukebox_set_icon_alpha
================
*/
void jukebox_set_icon_alpha(int icon_nr, int alpha)
{
    memcard_icon[icon_nr].a = alpha;
    BF_IconEditRGBA(memcard_icon[icon_nr].iconhandle,
            memcard_icon[icon_nr].r | (memcard_icon[icon_nr].g << 8) | (memcard_icon[icon_nr].b << 16)
            | (memcard_icon[icon_nr].a << 24));
}

/*
================
jukebox_show_icons
================
*/
void jukebox_show_icons(int alpha)
{
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR1_TOP, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR1_MID, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR1_BOT, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR2_TOP, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR2_MID, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR2_BOT, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR3_TOP, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR3_MID, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR3_BOT, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR4_TOP, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR4_MID, alpha);
    jukebox_set_icon_alpha(MEMCARD_SIDEBAR4_BOT, alpha);
    jukebox_set_icon_alpha(MEMCARD_CARD_1, alpha);
    jukebox_set_icon_alpha(MEMCARD_CARD_2, alpha);
    jukebox_set_icon_alpha(MEMCARD_CD, alpha);
    jukebox_set_icon_alpha(MEMCARD_LOADCOMP1, alpha);
    jukebox_set_icon_alpha(MEMCARD_LOADCOMP2, alpha);
    jukebox_set_icon_alpha(MEMCARD_LOADCOMP3, alpha);
    jukebox_set_icon_alpha(MEMCARD_LOADCOMP4, alpha);
    jukebox_set_icon_alpha(MEMCARD_LOADCOMP5, alpha);
    jukebox_set_icon_alpha(MEMCARD_JUKECOMP1, alpha);
    jukebox_set_icon_alpha(MEMCARD_JUKECOMP2, alpha);
    jukebox_set_icon_alpha(MEMCARD_JUKECOMP3, alpha);
    jukebox_set_icon_alpha(MEMCARD_JUKECOMP4, alpha);
    jukebox_set_icon_alpha(MEMCARD_JUKECOMP5, alpha);

    if (alpha > 0) {
        memcard_highlight_device();
    }
    set_slider_visibleyn(memcard_slider, alpha >= 1);
    set_slider_visibleyn(jukebox_slider, alpha >= 1);
}

/*
================
memcard_allow_card_changes
================
*/
void memcard_allow_card_changes(void)
{
    ignore_card_changes = 0;
}

/*
================
memcard_up_delay

Is the button pressed, or repeating? It repeats faster and faster
================
*/
int memcard_up_delay(void)
{
    static int up_button_frame = 0;
    static int up_button_wait = 10;

    if (controller1.Up) {
        up_button_frame++;
    } else {
        up_button_frame = 0;
        up_button_wait = 10;
    }
    if ((up_button_frame % up_button_wait == 0 && controller1.Up) || controller1.ONUp) {
        if (up_button_wait >= 2) {
            up_button_wait--;
        }
        return 1;
    }
    return 0;
}

/*
================
memcard_down_delay
================
*/
int memcard_down_delay(void)
{
    static int down_button_frame = 0;
    static int down_button_wait = 10;

    if (controller1.Down) {
        down_button_frame++;
    } else {
        down_button_frame = 0;
        down_button_wait = 10;
    }
    if ((down_button_frame % down_button_wait == 0 && controller1.Down) || controller1.ONDown) {
        if (down_button_wait >= 2) {
            down_button_wait--;
        }
        return 1;
    }
    return 0;
}

/*
================
memcard_anything_there
================
*/
void memcard_anything_there(void)
{
    memcard_anything_in_track_screen = 0;
    if (get_last_song_pos(1, 1, 0) > 0) {
        memcard_anything_in_track_screen = 1;
    }
    if (get_last_song_pos(0, 0, 1) >= 2) {
        memcard_anything_in_track_screen = 1;
    }
}

/*
================
memcard_jukebox_loop
================
*/
int memcard_jukebox_loop(void)
{
    int i;
    int resultok;
    int old_action;

    memcard_frame++;

    if (memcard_mode == 1) {
        if (memcard_context == 2) {
            memcard_icon[MEMCARD_COMP_LEFT].buttonhandle->tool_tip_index = CHOOSE_WHAT_TO_SAVE;
            memcard_icon[MEMCARD_COMP_RIGHT].buttonhandle->tool_tip_index = CHOOSE_WHAT_TO_SAVE;
        } else {
            memcard_icon[MEMCARD_COMP_LEFT].buttonhandle->tool_tip_index = CHOOSE_WHAT_TO_LOAD;
            memcard_icon[MEMCARD_COMP_RIGHT].buttonhandle->tool_tip_index = CHOOSE_WHAT_TO_LOAD;
        }
        if ((memcard_components & 1) && (memcard_components & 2)) {
            memcard_icon[MEMCARD_COMP].buttonhandle->tool_tip_index = LANG_SONG_VIDEO;
        } else if (memcard_components & 1) {
            memcard_icon[MEMCARD_COMP].buttonhandle->tool_tip_index = LANG_SONG;
        } else if (memcard_components & 2) {
            memcard_icon[MEMCARD_COMP].buttonhandle->tool_tip_index = LANG_VIDEO;
        }
    }

    if (memcard_mode == 1 && MEMCARD_TOP_UPDATE) {
        BF_IconEditXYZ(memcard_icon[MEMCARD_SAVECOMP].iconhandle, memcard_icon[MEMCARD_SAVECOMP].x,
                memcard_icon[MEMCARD_SAVECOMP].y + MEMCARD_TOP_OFFSETY, memcard_icon[MEMCARD_SAVECOMP].z, 0);
    }
    if (memcard_mode == 1 && MEMCARD_BOT_UPDATE) {
        BF_IconEditXYZ(memcard_icon[MEMCARD_CARD_1].iconhandle, memcard_icon[MEMCARD_CARD_1].x,
                memcard_icon[MEMCARD_CARD_1].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_CARD_1].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_CARD_2].iconhandle, memcard_icon[MEMCARD_CARD_2].x,
                memcard_icon[MEMCARD_CARD_2].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_CARD_2].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_CD].iconhandle, memcard_icon[MEMCARD_CD].x,
                memcard_icon[MEMCARD_CD].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_CD].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_LOADCOMP1].iconhandle, memcard_icon[MEMCARD_LOADCOMP1].x,
                memcard_icon[MEMCARD_LOADCOMP1].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_LOADCOMP1].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_LOADCOMP2].iconhandle, memcard_icon[MEMCARD_LOADCOMP2].x,
                memcard_icon[MEMCARD_LOADCOMP2].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_LOADCOMP2].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_LOADCOMP3].iconhandle, memcard_icon[MEMCARD_LOADCOMP3].x,
                memcard_icon[MEMCARD_LOADCOMP3].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_LOADCOMP3].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_LOADCOMP4].iconhandle, memcard_icon[MEMCARD_LOADCOMP4].x,
                memcard_icon[MEMCARD_LOADCOMP4].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_LOADCOMP4].z, 0);
        BF_IconEditXYZ(memcard_icon[MEMCARD_LOADCOMP5].iconhandle, memcard_icon[MEMCARD_LOADCOMP5].x,
                memcard_icon[MEMCARD_LOADCOMP5].y + MEMCARD_BOT_OFFSETY, memcard_icon[MEMCARD_LOADCOMP5].z, 0);
        set_slider_pos(memcard_slider, MEM_SCROLLBAR_MX, MEM_MLIST_Y + MEMCARD_BOT_OFFSETY, MEM_SCROLLBAR_MX,
                MEM_MLIST_Y + 100 + MEMCARD_BOT_OFFSETY);
    }
    MEMCARD_TOP_UPDATE = 0;
    MEMCARD_MID_UPDATE = 0;
    MEMCARD_BOT_UPDATE = 0;

    if (memcard_mode == 1) {
        memcard_dim_icons();
        memcard_draw_screen();
    } else if (memcard_action == 5) {
        jukebox_show_icons(0);
    } else {
        jukebox_show_icons(128);
        memcard_dim_icons();
        memcard_draw_screen();
    }

    switch (memcard_action) {
    case 0:
        if (message_active) {
            break;
        }
        if (IsQwertyActive()) {
            break;
        }

        for (i = 0; i < MEMCARD_ICONS; i++) {
            if (i < MEMCARD_LOADCOMP1 || i >= MEMCARD_JUKECOMP1) {
                if (!memcard_icon[i].on_click) {
                    continue;
                }
                if (memcard_icon[i].a != 128) {
                    continue;
                }
                Process_Button(memcard_icon[i].buttonhandle);
            }
        }

        if (*controller1.OFFcancel_btn) {
            if (memcard_mode == 2) {
                if (tutorialmode) {
                    callback_lessonfinished();
                } else {
                    intro_init();
                }
            } else {
                modecontrol_change_mode(1);
            }
        }

        if (controller1.OFFLeft) {
            memcard_change_device(memcard_device - 1);
        }
        if (controller1.OFFRight) {
            memcard_change_device(memcard_device + 1);
        }

        if (memcard_mode == 1) {
            if (MEM_SONGNAME_X << 4 <= pointer.x && pointer.x < 9600 && MEM_SONGNAME_Y << 4 <= pointer.y
                    && (MEM_SONGNAME_Y + MEM_SONGNAME_H) << 4 > pointer.y) {
                if (*controller1.OFFaction_btn) {
                    current_song_select();
                }
            }
        }

        if (MEM_MLIST_X << 4 <= pointer.x && pointer.x < 9600 && MEM_MLIST_Y << 4 <= pointer.y
                && (MEM_MLIST_H * MEM_MLIST_LINES + MEM_MLIST_Y) << 4 > pointer.y) {
            if (memcard_up_delay()) {
                memcard_list_up();
            }
            if (memcard_down_delay()) {
                memcard_list_down();
            }
            if (*controller1.OFFaction_btn) {
                memcard_select(((pointer.y >> 4) - MEM_MLIST_Y) / MEM_MLIST_H + directory_top);
            }
        }

        if (memcard_mode == 2) {
            if (MEM_JLIST_X << 4 <= pointer.x && pointer.x < 9600 && MEM_JLIST_Y << 4 <= pointer.y
                    && (MEM_JLIST_H * MEM_JLIST_LINES + MEM_JLIST_Y) << 4 > pointer.y) {
                if (memcard_up_delay()) {
                    jukebox_list_up();
                }
                if (memcard_down_delay()) {
                    jukebox_list_down();
                }
                if (*controller1.OFFaction_btn) {
                    jukebox_select(((pointer.y >> 4) - MEM_JLIST_Y) / MEM_JLIST_H + jukebox_top);
                }
            }
            if (controller1.OFFStart) {
                jukebox_play();
            }
        }

        break;
    case 7:
        if (memcard_delay) {
            memcard_delay--;
            break;
        }
        memcard_delay_fn();
        break;
    case 1:
        load_device = memcard_device;
        load_components = memcard_components;
        strcpy(load_dir, directory_list[directory_selected].dir);
        strcpy(load_name, directory_list[directory_selected].name);

        if (load_device == 3) {
            if (!strcmp(load_name, "Disco Hurts")) {
                progress_license_flag = 1;
            }
            if (!strcmp(load_name, "G-House Project")) {
                progress_license_flag = 2;
            }
            if (!strcmp(load_name, "Help Me")) {
                progress_license_flag = 3;
            }
            if (!strcmp(load_name, "In And Out")) {
                progress_license_flag = 4;
            }
            if (!strcmp(load_name, "Pounding")) {
                progress_license_flag = 5;
            }
            if (!strcmp(load_name, "Ready Steady Go")) {
                progress_license_flag = 6;
            }
            if (!strcmp(load_name, "Reload")) {
                progress_license_flag = 7;
            }
            if (!strcmp(load_name, "Starry Eyed Surprise")) {
                progress_license_flag = 8;
            }
            if (!strcmp(load_name, "Muddy")) {
                progress_license_flag = 9;
            }
        }

        memcardtext_load_wait();
        create_progress_bar(memcardtext);
        resultok = memcard_load();
        destroy_progress_bar();

        memcard_hide_library = 0;

        if (resultok) {
            if (memcard_changed()) {
                resultok = -4;
            }
            Kill_Messages();
            ignore_card_changes = 1;
            memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, memcard_allow_card_changes, NULL);
            if (!append_flag && resultok == -1) {
                memcardtext_failed_memory();
            }
            if (append_flag && resultok == -1) {
                memcardtext_append_failed_memory();
            }
            if (resultok == -2) {
                memcardtext_load_failed_corrupt(memcard_device, "");
            }
            if (resultok == -3) {
                memcardtext_append_failed_timesig();
            }
            if (resultok == -4) {
                memcardtext_load_failed_removed(memcard_device, "");
            }
            sprintf(messages[memcard_msg]->message_text, memcardtext);
        } else {
            if (load_device == 3 && !strcmp(load_name, "Flower Duet")) {
                memcard_hide_library = 1;
            }
            Kill_Messages();
            memcard_msg = Create_Message2(3, NO_MESSAGE, 1, 1, 0, NULL, NULL);
            memcardtext_load_successful();
            sprintf(messages[memcard_msg]->message_text, memcardtext);
            comms_play_vag(1);
        }
        callback_songloaded();
        memcard_action = 0;
        memcard_anything_there();
        break;
    case 2:
        memcardtext_save_wait();
        create_progress_bar(memcardtext);
        resultok = memcard_save();
        destroy_progress_bar();

        if (resultok) {
            if (memcard_changed()) {
                resultok = -2;
            }
            Kill_Messages();
            ignore_card_changes = 1;
            memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, memcard_allow_card_changes, NULL);
            if (resultok == -1) {
                memcardtext_save_failed_corrupt(memcard_device, "");
            }
            if (resultok == -2) {
                memcardtext_save_failed_removed(memcard_device, "");
            }
            sprintf(messages[memcard_msg]->message_text, memcardtext);
        } else {
            Kill_Messages();
            memcard_msg = Create_Message2(3, NO_MESSAGE, 1, 1, 0, NULL, NULL);
            memcardtext_save_successful();
            sprintf(messages[memcard_msg]->message_text, memcardtext);
            comms_play_vag(1);
        }
        callback_songsaved();
        memcard_change_device(memcard_device);
        memcard_action = 0;
        break;
    case 3:
        memcardtext_delete_wait();
        create_progress_bar(memcardtext);
        resultok = memcard_delete();
        destroy_progress_bar();
        callback_songdeleted();
        memcard_change_device(memcard_device);
        memcard_action = 0;
        break;
    case 4:
        memcardtext_format_wait();
        create_progress_bar(memcardtext);
        resultok = memcard_format_card();
        destroy_progress_bar();

        if (resultok) {
            if (memcard_changed()) {
                resultok = -2;
            }
            Kill_Messages();
            ignore_card_changes = 1;
            memcard_msg = Create_Message2(0, NO_MESSAGE, 1, 1, 0, memcard_allow_card_changes, NULL);
            if (resultok == -1) {
                memcardtext_format_failed_corrupt(memcard_device, "");
            }
            if (resultok == -2) {
                memcardtext_format_failed_removed(memcard_device, "");
            }
            sprintf(messages[memcard_msg]->message_text, memcardtext);
            memcard_change_device(memcard_device);
            memcard_action = 0;
        } else {
            memcard_action = 2;
        }
        break;
    case 5:
        if (counters[9] != jukebox_last_counter) {
            jukebox_offset++;
        }
        jukebox_last_counter = counters[9];

        if (PS_get_song_mode() != 2) {
            jukebox_play_next();
        } else if (controller1.OFFLeft) {
            jukebox_play_prev();
        } else if (controller1.OFFRight) {
            jukebox_play_next();
        } else if (*controller1.OFFcancel_btn) {
            jukebox_stop();
        }

        render_sprite_list(memcard_blank_sprite);
        VS_Play_Routine(jukebox_offset, 0, 0, 640, 480, 40010, -1, 0, 0, 0, 0, 0, 0);

        g_bShowFSIcon = PS_get_song_mode() == 2;
        break;
    case 6:
        render_sprite_list(memcard_blank_sprite);
        if (memcard_delay_message[0]) {
            BF_SetCachedPrint();
            BF_FntPrintWordWrapCentre(memcard_delay_message, 50, 240, 70000, 0x80FFFFFF, FONT_SIZE_NORM, 540);
            BF_PrintCached();
        }

        if (memcard_delay) {
            memcard_delay--;
        } else {
            memcard_delay_fn();
            render_sprite_list(memcard_blank_sprite);
            break;
        }
    }

    if ((memcard_device == 1 || memcard_device == 2) && memcard_frame % 30 == 0) {
        if (memcard_changed()) {
            if (message_active) {
                Kill_Messages();
            }
            old_action = memcard_action;
            memcard_change_device(memcard_device);
            memcard_action = old_action;
        }
    }

    return 0;
}

/*
================
memcard_jukebox_mode_can_close
================
*/
int memcard_jukebox_mode_can_close(void)
{
    return 1;
}

/*
================
memcard_jukebox_mode_close
================
*/
int memcard_jukebox_mode_close(void)
{
    int i;

    for (i = 0; i < MEMCARD_ICONS; i++) {
        BF_IconUnPrint(&memcard_icon[i].iconhandle);

        if (memcard_mode != 1 || i != MEMCARD_JUKECOMP1) {
            if (memcard_mode == 1 && i == MEMCARD_JUKECOMP2) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_JUKECOMP3) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_JUKECOMP4) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_JUKECOMP5) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_TOP) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_MID) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_BOT) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_TOP) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_MID) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_BOT) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_TOP) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_MID) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_BOT) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_TOP) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_MID) {
                continue;
            }
            if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_BOT) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_LOAD) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_APPEND) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_SAVE) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_DELETE) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_COMP) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_COMP_LEFT) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_COMP_RIGHT) {
                continue;
            }
            if (memcard_mode == 2 && i == MEMCARD_SAVECOMP) {
                continue;
            }
            Destroy_Button(memcard_icon[i].buttonhandle);
        }
    }
    free_sprite_list(memcard_blank_sprite);

    destroy_slider(&memcard_slider);
    destroy_slider(&jukebox_slider);

    allow_message_cancel = 1;
    memcard_export_flag = 0;

    return 1;
}

/*
================
memcard_jukebox_top_offs
================
*/
int memcard_jukebox_top_offs(int x, int y, int z, unsigned char a)
{
    MEMCARD_TOP_OFFSETY = y;
    MEMCARD_TOP_UPDATE = 1;
    return 1;
}

/*
================
memcard_jukebox_mid_offs
================
*/
int memcard_jukebox_mid_offs(int x, int y, int z, unsigned char a)
{
    MEMCARD_MID_OFFSETX = x;
    MEMCARD_MID_UPDATE = 1;
    return 1;
}

/*
================
memcard_jukebox_bot_offs
================
*/
int memcard_jukebox_bot_offs(int x, int y, int z, unsigned char a)
{
    MEMCARD_BOT_OFFSETY = y;
    MEMCARD_BOT_UPDATE = 1;
    return 1;
}

/*
================
memcard_set_icon
================
*/
void memcard_set_icon(int icon_nr, int x, int y, int z, int w, int h, int r, int g, int b, int a, int icon_id,
        void *on_click, int tool_tip)
{
    memcard_icon[icon_nr].x = x;
    memcard_icon[icon_nr].y = y;
    memcard_icon[icon_nr].z = z;
    memcard_icon[icon_nr].w = w;
    memcard_icon[icon_nr].h = h;
    memcard_icon[icon_nr].r = r;
    memcard_icon[icon_nr].g = g;
    memcard_icon[icon_nr].b = b;
    memcard_icon[icon_nr].a = a;
    memcard_icon[icon_nr].icon_id = icon_id;
    memcard_icon[icon_nr].on_click = on_click;
    memcard_icon[icon_nr].tool_tip = tool_tip;
}

/*
================
memcard_slider_callback
================
*/
void memcard_slider_callback(int value)
{
    directory_top = value;
}

/*
================
jukebox_slider_callback
================
*/
void jukebox_slider_callback(int value)
{
    jukebox_top = value;
}

/*
================
memcard_dummy_fn
================
*/
void memcard_dummy_fn(void)
{
}

/*
================
memcard_jukebox_init

Sets the positions for the window or the jukebox and makes the icons. With Select held the song is exported: all samples
are saved with it
================
*/
void memcard_jukebox_init(void)
{
    int i;
    int flip;

    memcard_export_flag = 0;
    if (memcard_mode == 1 && controller1.Select) {
        memcard_export_flag = 1;
    }

    if (memcard_mode == 1) {
        MEMCARD_TOP_Z = 1250;
        MEMCARD_BOT_Z = 1150;
        MEMCARD_BOT2_Z = 2700;

        MEM_SONGNAME_X = 245;
        MEM_SONGNAME_Y = 110;
        MEM_SONGNAME_H = 23;
        MEM_SCROLLBAR_MX = 310;
        MEM_SCROLLBAR_JX = 310;
        MEM_FILESIZE_X = 555;
        MEM_FILEICON_X = 560;
        MEM_CARDICON_X = 245;
        MEM_CARDICON_Y = 200;
        MEM_CARDICON_H = 45;
        MEM_CARDINFO_X1 = 310;
        MEM_CARDINFO_X2 = 575;
        MEM_CARDINFO_Y = 200;
        MEM_MLIST_X = 335;
        MEM_MLIST_Y = 230;
        MEM_MLIST_H = 23;
        MEM_MLIST_LINES = 5;
        MEM_JLIST_X = 150;
        MEM_JLIST_Y = 315;
        MEM_JLIST_H = 23;
        MEM_JLIST_LINES = 5;
        MEM_COMP_X1 = 225;
        MEM_COMP_X2 = 244;
        MEM_COMP_X3 = 277;
        MEM_COMP_Y = 428;
        MEM_BIGICON_X1 = 350;
        MEM_BIGICON_X2 = 418;
        MEM_BIGICON_X3 = 486;
        MEM_BIGICON_X4 = 554;
        MEM_BIGICON_Y = 424;
        MEM_SIDEBAR1_TOP_X = 109;
        MEM_SIDEBAR1_TOP_Y = 131;
        MEM_SIDEBAR1_MID_X = 108;
        MEM_SIDEBAR1_MID_Y = 171;
        MEM_SIDEBAR1_BOT_X = 109;
        MEM_SIDEBAR1_BOT_Y = 211;
        MEM_SIDEBAR2_TOP_X = 520;
        MEM_SIDEBAR2_TOP_Y = 131;
        MEM_SIDEBAR2_MID_X = 521;
        MEM_SIDEBAR2_MID_Y = 171;
        MEM_SIDEBAR2_BOT_X = 520;
        MEM_SIDEBAR2_BOT_Y = 211;
    } else {
        MEMCARD_TOP_Z = 30000;
        MEMCARD_BOT_Z = 30000;
        MEMCARD_BOT2_Z = 30000;

        MEM_SONGNAME_X = 245;
        MEM_SONGNAME_Y = 110;
        MEM_SONGNAME_H = 23;
        MEM_SCROLLBAR_MX = 177;
        MEM_SCROLLBAR_JX = 128;
        MEM_FILESIZE_X = 480;
        MEM_FILEICON_X = 487;
        MEM_CARDICON_X = 128;
        MEM_CARDICON_Y = 128;
        MEM_CARDICON_H = 42;
        MEM_CARDINFO_X1 = 128;
        MEM_CARDINFO_X2 = 515;
        MEM_CARDINFO_Y = 35;
        MEM_MLIST_X = 205;
        MEM_MLIST_Y = 133;
        MEM_MLIST_H = 23;
        MEM_MLIST_LINES = 5;
        MEM_JLIST_X = 156;
        MEM_JLIST_Y = 310;
        MEM_JLIST_H = 23;
        MEM_JLIST_LINES = 5;
        MEM_COMP_X1 = 225;
        MEM_COMP_X2 = 249;
        MEM_COMP_X3 = 277;
        MEM_COMP_Y = 428;
        MEM_BIGICON_X1 = 350;
        MEM_BIGICON_X2 = 418;
        MEM_BIGICON_X3 = 486;
        MEM_BIGICON_X4 = 554;
        MEM_BIGICON_Y = 424;
        MEM_SIDEBAR1_TOP_X = 109;
        MEM_SIDEBAR1_TOP_Y = 131;
        MEM_SIDEBAR1_MID_X = 108;
        MEM_SIDEBAR1_MID_Y = 171;
        MEM_SIDEBAR1_BOT_X = 109;
        MEM_SIDEBAR1_BOT_Y = 211;
        MEM_SIDEBAR2_TOP_X = 520;
        MEM_SIDEBAR2_TOP_Y = 131;
        MEM_SIDEBAR2_MID_X = 521;
        MEM_SIDEBAR2_MID_Y = 171;
        MEM_SIDEBAR2_BOT_X = 520;
        MEM_SIDEBAR2_BOT_Y = 211;
        MEM_SIDEBAR3_TOP_X = 100;
        MEM_SIDEBAR3_TOP_Y = 306;
        MEM_SIDEBAR3_MID_X = 99;
        MEM_SIDEBAR3_MID_Y = 346;
        MEM_SIDEBAR3_BOT_X = 100;
        MEM_SIDEBAR3_BOT_Y = 386;
        MEM_SIDEBAR4_TOP_X = 525;
        MEM_SIDEBAR4_TOP_Y = 306;
        MEM_SIDEBAR4_MID_X = 526;
        MEM_SIDEBAR4_MID_Y = 346;
        MEM_SIDEBAR4_BOT_X = 525;
        MEM_SIDEBAR4_BOT_Y = 386;
    }
    memcard_set_icon(MEMCARD_SAVECOMP, MEM_FILEICON_X, MEM_SONGNAME_Y, MEMCARD_TOP_Z, 32, 32, 40, 223, 255, 128,
            ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_CARD_1, MEM_CARDICON_X, MEM_CARDICON_Y, MEMCARD_BOT_Z, 45, 40, 40, 223, 255, 128,
            ICON_LOAD_CARD1, memcard_change_device_card_1, TOOL_TIP_0078);
    memcard_set_icon(MEMCARD_CARD_2, MEM_CARDICON_X, MEM_CARDICON_Y + MEM_CARDICON_H, MEMCARD_BOT_Z, 45, 40, 40, 223,
            255, 128, ICON_LOAD_CARD2, memcard_change_device_card_2, TOOL_TIP_0079);
    memcard_set_icon(MEMCARD_CD, MEM_CARDICON_X, MEM_CARDICON_H * 2 + MEM_CARDICON_Y, MEMCARD_BOT_Z, 45, 40, 40, 223,
            255, 128, ICON_LOAD_CD, memcard_change_device_cd, TOOL_TIP_0080);
    memcard_set_icon(MEMCARD_LOADCOMP1, MEM_FILEICON_X, MEM_MLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223, 255, 0,
            ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_LOADCOMP2, MEM_FILEICON_X, MEM_MLIST_Y + MEM_MLIST_H, MEMCARD_BOT_Z, 32, 32, 40, 223, 255,
            0, ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_LOADCOMP3, MEM_FILEICON_X, MEM_MLIST_H * 2 + MEM_MLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_LOADCOMP4, MEM_FILEICON_X, MEM_MLIST_H * 3 + MEM_MLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_LOADCOMP5, MEM_FILEICON_X, MEM_MLIST_H * 4 + MEM_MLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_BOTH, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_JUKECOMP1, MEM_FILEICON_X, MEM_JLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223, 255, 0,
            ICON_LOAD_VIDEOAUTOG, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_JUKECOMP2, MEM_FILEICON_X, MEM_JLIST_Y + MEM_JLIST_H, MEMCARD_BOT_Z, 32, 32, 40, 223, 255,
            0, ICON_LOAD_VIDEOAUTOG, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_JUKECOMP3, MEM_FILEICON_X, MEM_JLIST_H * 2 + MEM_JLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_VIDEOAUTOG, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_JUKECOMP4, MEM_FILEICON_X, MEM_JLIST_H * 3 + MEM_JLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_VIDEOAUTOG, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_JUKECOMP5, MEM_FILEICON_X, MEM_JLIST_H * 4 + MEM_JLIST_Y, MEMCARD_BOT_Z, 32, 32, 40, 223,
            255, 0, ICON_LOAD_VIDEOAUTOG, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_COMP_LEFT, MEM_COMP_X1, MEM_COMP_Y, MEMCARD_BOT2_Z, 16, 16, 40, 223, 255, 128,
            ICON_HUM_SCROLLARROWLEFT, memcard_components_left, TOOL_TIP_0085);
    memcard_set_icon(MEMCARD_COMP, MEM_COMP_X2, MEM_COMP_Y, MEMCARD_BOT2_Z, 32, 32, 40, 223, 255, 128, ICON_LOAD_BOTH,
            memcard_dummy_fn, NO_MESSAGE);
    memcard_set_icon(MEMCARD_COMP_RIGHT, MEM_COMP_X3, MEM_COMP_Y, MEMCARD_BOT2_Z, 16, 16, 40, 223, 255, 128,
            ICON_HUM_SCROLLARROWRIGHT, memcard_components_right, TOOL_TIP_0086);
    memcard_set_icon(MEMCARD_LOAD, MEM_BIGICON_X1, MEM_BIGICON_Y, MEMCARD_BOT2_Z, 56, 37, 40, 223, 255, 128,
            ICON_LOAD_LOAD, memcard_load_pressed, TOOL_TIP_0087);
    memcard_set_icon(MEMCARD_APPEND, MEM_BIGICON_X2, MEM_BIGICON_Y, MEMCARD_BOT2_Z, 56, 37, 40, 223, 255, 128,
            ICON_LOAD_COPY, memcard_append_pressed, TOOL_TIP_0088);
    memcard_set_icon(MEMCARD_SAVE, MEM_BIGICON_X3, MEM_BIGICON_Y, MEMCARD_BOT2_Z, 56, 37, 40, 223, 255, 128,
            ICON_LOAD_SAVE, memcard_save_pressed, TOOL_TIP_0089);
    memcard_set_icon(MEMCARD_DELETE, MEM_BIGICON_X4, MEM_BIGICON_Y, MEMCARD_BOT2_Z, 56, 37, 40, 223, 255, 128,
            ICON_LOAD_DELETE, memcard_delete_pressed, TOOL_TIP_0090);
    memcard_set_icon(MEMCARD_SIDEBAR1_TOP, MEM_SIDEBAR1_TOP_X, MEM_SIDEBAR1_TOP_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_TOP, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR1_MID, MEM_SIDEBAR1_MID_X, MEM_SIDEBAR1_MID_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_MID, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR1_BOT, MEM_SIDEBAR1_BOT_X, MEM_SIDEBAR1_BOT_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_BOT, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR2_TOP, MEM_SIDEBAR2_TOP_X, MEM_SIDEBAR2_TOP_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_TOP, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR2_MID, MEM_SIDEBAR2_MID_X, MEM_SIDEBAR2_MID_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_MID, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR2_BOT, MEM_SIDEBAR2_BOT_X, MEM_SIDEBAR2_BOT_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_BOT, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR3_TOP, MEM_SIDEBAR3_TOP_X, MEM_SIDEBAR3_TOP_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_TOP, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR3_MID, MEM_SIDEBAR3_MID_X, MEM_SIDEBAR3_MID_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_MID, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR3_BOT, MEM_SIDEBAR3_BOT_X, MEM_SIDEBAR3_BOT_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_BOT, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR4_TOP, MEM_SIDEBAR4_TOP_X, MEM_SIDEBAR4_TOP_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_TOP, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR4_MID, MEM_SIDEBAR4_MID_X, MEM_SIDEBAR4_MID_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_MID, NULL, NO_MESSAGE);
    memcard_set_icon(MEMCARD_SIDEBAR4_BOT, MEM_SIDEBAR4_BOT_X, MEM_SIDEBAR4_BOT_Y, MEMCARD_BOT_Z, 0, 0, 40, 223, 255,
            128, ICON_STACK_BORDER_BOT, NULL, NO_MESSAGE);

    for (i = 0; i < MEMCARD_ICONS; i++) {
        if (memcard_mode != 1 || i != MEMCARD_JUKECOMP1) {
            if (memcard_mode != 1 || i != MEMCARD_JUKECOMP2) {
                if (memcard_mode == 1 && i == MEMCARD_JUKECOMP3) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_JUKECOMP4) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_JUKECOMP5) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_TOP) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_MID) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR1_BOT) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_TOP) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_MID) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR2_BOT) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_TOP) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_MID) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR3_BOT) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_TOP) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_MID) {
                    continue;
                }
                if (memcard_mode == 1 && i == MEMCARD_SIDEBAR4_BOT) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_LOAD) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_APPEND) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_SAVE) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_DELETE) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_COMP) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_COMP_LEFT) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_COMP_RIGHT) {
                    continue;
                }
                if (memcard_mode == 2 && i == MEMCARD_SAVECOMP) {
                    continue;
                }
                flip = 0;
                if (i == MEMCARD_SIDEBAR2_TOP) {
                    flip = 2;
                }
                if (i == MEMCARD_SIDEBAR2_MID) {
                    flip = 2;
                }
                if (i == MEMCARD_SIDEBAR2_BOT) {
                    flip = 2;
                }
                if (i == MEMCARD_SIDEBAR4_TOP) {
                    flip = 2;
                }
                if (i == MEMCARD_SIDEBAR4_MID) {
                    flip = 2;
                }
                if (i == MEMCARD_SIDEBAR4_BOT) {
                    flip = 2;
                }
                memcard_icon[i].iconhandle = BF_IconPrint(memcard_icon[i].icon_id, memcard_icon[i].x, memcard_icon[i].y,
                        memcard_icon[i].z, memcard_icon[i].r | (memcard_icon[i].g << 8) | (memcard_icon[i].b << 16)
                        | (memcard_icon[i].a << 24), flip);
                memcard_icon[i].buttonhandle = Create_Button(memcard_icon[i].x - 5, memcard_icon[i].y - 5,
                        memcard_icon[i].w + 5, memcard_icon[i].h + 5, memcard_icon[i].on_click, NULL, NULL, NULL, 1,
                        NULL, memcard_icon[i].tool_tip);
            }
        }
    }
    memcard_slider = create_slider(MEM_SCROLLBAR_MX, MEM_MLIST_Y, MEM_SCROLLBAR_MX, MEM_MLIST_Y + 100, MEMCARD_BOT_Z, 1,
            0, 10, 0, memcard_slider_callback, ICON_RIFFSCALEARROW_UP, TOOL_TIP_0081, ICON_RIFFSCALEARROW_DOWN,
            TOOL_TIP_0082, ICON_RIFFSCALE_BLOB, NO_MESSAGE, 0);
    jukebox_slider = create_slider(MEM_SCROLLBAR_JX, MEM_JLIST_Y, MEM_SCROLLBAR_JX, MEM_JLIST_Y + 100, MEMCARD_BOT_Z, 1,
            0, 10, 0, jukebox_slider_callback, ICON_RIFFSCALEARROW_UP, TOOL_TIP_0083, ICON_RIFFSCALEARROW_DOWN,
            TOOL_TIP_0084, ICON_RIFFSCALE_BLOB, NO_MESSAGE, 0);
    if (memcard_mode == 1) {
        set_slider_value(memcard_slider, 0);
        set_slider_visibleyn(jukebox_slider, 0);
    }
    if (memcard_mode == 2) {
        set_slider_value(memcard_slider, 0);
        set_slider_value(jukebox_slider, 0);
    }

    memcard_blank_sprite = create_sprite_list(1, 1, 1);
    memcard_blank_sprite->nr_sprites = 1;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz1.x = 27648;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz1.y = 28672;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz2.y = (512 << 4) + 28672;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz1.z = 40000;
    memcard_blank_sprite->sprite_set->sprite_list[0].xyz2.z = 40000;
    memcard_blank_sprite->sprite_set->sprite_list[0].rgb.r = 0;
    memcard_blank_sprite->sprite_set->sprite_list[0].rgb.g = 0;
    memcard_blank_sprite->sprite_set->sprite_list[0].rgb.b = 0;
    memcard_blank_sprite->sprite_set->sprite_list[0].rgb.a = 128;

    memcard_set_context_and_components(2);

    memset(directory_list, 0, sizeof(directory_list));
    directory_count = 0;
    directory_selected = -1;
    directory_top = 0;
    directory_shown = 0;

    memset(jukebox_list, 0, sizeof(jukebox_list));
    jukebox_count = 0;
    jukebox_selected = -1;
    jukebox_top = 0;
    jukebox_shown = 0;
    jukebox_playing_track = 0;

    overwrite_flag = 0;
    overwrite_index = 0;

    memcard_change_device(memcard_device);

    memcard_delay = 0;

    memcard_anything_there();

    memcard_frame = 0;

    ignore_card_changes = 0;

    allow_message_cancel = 0;
}

/*
================
memcard_init
================
*/
void memcard_init(void)
{
    if (!modecontrol_change_mode(16)) {
        return;
    }
    memcard_mode = 1;
    memcard_jukebox_init();
}

/*
================
jukebox_init
================
*/
void jukebox_init(void)
{
    if (!modecontrol_change_mode(17)) {
        return;
    }
    memcard_mode = 2;
    memcard_jukebox_init();
    pointer.x = 320 << 4;
    pointer.y = 240 << 4;
    reenstate_pointer();
}
