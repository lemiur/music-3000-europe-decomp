// library.c -- the list at the left: the library on the disc or the song's own things (the palette), for riffs,
// instruments, samples, videos and effects current_library: 0 riffs, 1 instruments, 2 samples, 3 video riffs, 4 films,
// stills and texts, 5 envelopes, 6 video effects, 7 note effects. Each has its own LIB_VARS. library_mode is 0 for the
// library and 1 for the palette. The library has three levels: the kind (current_sample_library: 3 rhythm, 1 bass, 2
// melody, 4 vocals), two rows of categories, and the items.

#include "common.h"

struct { int x; int y; } ITEM_LIST_LOCATION[] = {
    { 70, 82 },
    { 47, 107 },
    { 31, 138 },
    { 20, 170 },
    { 13, 204 },
    { 13, 239 },
    { 20, 273 },
    { 31, 305 },
    { 47, 336 },
    { 70, 361 }
};
int library_alpha = 0;
int library_transition = 0;
int library_scroll_dir = 0;
int library_hide = 0;
int library_previewing = 0;
int library_preview_riff_nr = 0;
int library_preview_instrument_nr = 0;
int library_preview_sample_nr = 0;
int library_preview_old_sample_nr = 0;
int library_video_mode;
TLIB_VARS LIB_VARS[8];
LIBRARY_ICON library_icon[LIBRARY_ICONS];
int current_library;
int old_sample_offset;
int library_hold1_mode;
int library_hold2_mode;
int library_force_mode_change;
int last_new_mode;
int library_wad_nr;
int unknown_library;
SPRITE_LIST *category_sprites;
SPRITE_LIST *sub_category_sprites;
SPRITE_LIST *item_sprites[15];

/*
================
sub_cat_prev

The tutorial points at these buttons
================
*/
BUTTON *sub_cat_prev(void)
{
    return library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle;
}

/*
================
sub_cat_next
================
*/
BUTTON *sub_cat_next(void)
{
    return library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle;
}

/*
================
cat_prev
================
*/
BUTTON *cat_prev(void)
{
    return library_icon[LIBRARY_CAT_PREV].buttonhandle;
}

/*
================
cat_next
================
*/
BUTTON *cat_next(void)
{
    return library_icon[LIBRARY_CAT_NEXT].buttonhandle;
}

/*
================
bass_button
================
*/
BUTTON *bass_button(void)
{
    return library_icon[LIBRARY_BASS].buttonhandle;
}

/*
================
melody_button
================
*/
BUTTON *melody_button(void)
{
    return library_icon[LIBRARY_MELODY].buttonhandle;
}

/*
================
vocals_button
================
*/
BUTTON *vocals_button(void)
{
    return library_icon[LIBRARY_VOCALS].buttonhandle;
}

/*
================
rhythm_button
================
*/
BUTTON *rhythm_button(void)
{
    return library_icon[LIBRARY_RHYTHM].buttonhandle;
}

/*
================
user_palette_button
================
*/
BUTTON *user_palette_button(void)
{
    return library_icon[LIBRARY_PALETTE_TOGGLE].buttonhandle;
}

/*
================
get_library_path

The path of the chosen folder, down to the kind (1), the category (2) or the subcategory (3). Also says which WAD it is
in
================
*/
void get_library_path(char *path, int depth)
{
    char s[128];

    library_video_mode = 0;

    switch (current_library) {
    case 2:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/samples/rhythm");
            break;
        case 1:
            strcpy(path, "ee/samples/bass");
            break;
        case 2:
            strcpy(path, "ee/samples/melody");
            break;
        case 4:
            strcpy(path, "ee/samples/vocals");
            break;
        }
        library_wad_nr = 0;
        break;
    case 1:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/instruments/rhythm");
            break;
        case 1:
            strcpy(path, "ee/instruments/bass");
            break;
        case 2:
            strcpy(path, "ee/instruments/melody");
            break;
        case 4:
            strcpy(path, "ee/instruments/vocals");
            break;
        }
        library_wad_nr = 0;
        break;
    case 0:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/riffs/rhythm");
            break;
        case 1:
            strcpy(path, "ee/riffs/bass");
            break;
        case 2:
            strcpy(path, "ee/riffs/melody");
            break;
        case 4:
            strcpy(path, "ee/riffs/vocals");
            break;
        }
        library_wad_nr = 0;
        break;
    case 3:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/videoriffs/movies");
            library_video_mode = 3;
            break;
        case 1:
            strcpy(path, "ee/videoriffs/stills");
            library_video_mode = 1;
            break;
        case 2:
            strcpy(path, "ee/videoriffs/videofx");
            library_video_mode = 2;
            break;
        case 4:
            strcpy(path, "ee/videoriffs/videofx");
            library_video_mode = 4;
            break;
        }
        library_wad_nr = 0;
        break;
    case 4:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "movies");
            library_video_mode = 3;
            break;
        case 1:
            strcpy(path, "stills");
            library_video_mode = 1;
            break;
        case 2:
            strcpy(path, "text");
            library_video_mode = 2;
            break;
        case 4:
            strcpy(path, "text");
            library_video_mode = 4;
            break;
        }
        library_wad_nr = 1;
        break;
    case 5:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 1:
            strcpy(path, "ee/envelopes/pitch");
            break;
        case 2:
            strcpy(path, "ee/envelopes/pan");
            break;
        case 3:
            strcpy(path, "ee/envelopes/volume");
            break;
        }
        library_wad_nr = 0;
        break;
    case 6:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/videofx/time");
            break;
        case 1:
            strcpy(path, "ee/videofx/beat");
            break;
        case 2:
            strcpy(path, "ee/videofx/instrument");
            break;
        case 4:
            strcpy(path, "ee/videofx/manual");
            break;
        }
        library_wad_nr = 0;
        if (vfx_layer_fx_flag) {
            strcpy(path, "ee/videofx/layerfx/temp/temp");
            return;
        }
        break;
    case 7:
        switch (LIB_VARS[current_library].current_sample_library) {
        case 3:
            strcpy(path, "ee/notefx");
            break;
        case 1:
            strcpy(path, "ee/notefx");
            break;
        case 2:
            strcpy(path, "ee/notefx");
            break;
        case 4:
            strcpy(path, "ee/notefx");
            break;
        }
        library_wad_nr = 0;
        break;
    }
    if (depth == 1) {
        return;
    }
    DirectoryItem(&LIB_VARS[current_library].categorylist, LIB_VARS[current_library].categoryindex, s);
    if (s[0]) {
        strcat(path, "/");
        strcat(path, s);
    }
    if (depth == 2) {
        return;
    }
    DirectoryItem(&LIB_VARS[current_library].subcategorylist, LIB_VARS[current_library].subcategoryindex, s);
    if (s[0]) {
        strcat(path, "/");
        strcat(path, s);
    }
    if (depth == 3) {
        return;
    }
}

/*
================
refresh_category_list

Reads the categories of the chosen kind, and the lists below them
================
*/
void refresh_category_list(void)
{
    char dirname[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    list_box_items_notover(NULL);

    get_library_path(dirname, 1);
    DirectoryRead(library_wad_nr, &LIB_VARS[current_library].categorylist, dirname);
    LIB_VARS[current_library].categorycount = DirectoryCount(&LIB_VARS[current_library].categorylist);
    LIB_VARS[current_library].categoryindex = 0;
    refresh_sub_category_list();
}

/*
================
refresh_sub_category_list
================
*/
void refresh_sub_category_list(void)
{
    char dirname[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    list_box_items_notover(NULL);

    get_library_path(dirname, 2);
    DirectoryRead(library_wad_nr, &LIB_VARS[current_library].subcategorylist, dirname);
    LIB_VARS[current_library].subcategorycount = DirectoryCount(&LIB_VARS[current_library].subcategorylist);
    LIB_VARS[current_library].subcategoryindex = 0;
    refresh_items_list();
}

/*
================
refresh_items_list
================
*/
void refresh_items_list(void)
{
    char dirname[256];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char s[256];
    int i;

    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    list_box_items_notover(NULL);

    get_library_path(dirname, 3);
    DirectoryRead(library_wad_nr, &LIB_VARS[current_library].itemlist, dirname);
    LIB_VARS[current_library].itemcount = DirectoryCount(&LIB_VARS[current_library].itemlist);
    LIB_VARS[current_library].itemindex = 0;

    TL_Destroy(&LIB_VARS[current_library].item_text_list);
    LIB_VARS[current_library].item_text_list = TL_Create(256);
    LB_AddTextList(LIB_VARS[current_library].item_listbox, LIB_VARS[current_library].item_text_list);
    for (i = 0; i < LIB_VARS[current_library].itemcount; i++) {
        DirectoryItem(&LIB_VARS[current_library].itemlist, i, s);
        TL_Add(LIB_VARS[current_library].item_text_list, s);
    }

    LIB_VARS[current_library].item_listbox->nDispBase = -(LIB_VARS[current_library].item_listbox->nDispNum / 2) + 1;
}

/*
================
refresh_palette_list

Fills the lists of all libraries that show their palette. Riffs get their length in bars behind a dot
================
*/
void refresh_palette_list(void)
{
    int nr_items;
    int i;
    int j;
    int data_item;
    char palette_name[64];

    list_box_items_notover(NULL);

    for (j = 0; j < 8; j++) {
        if (LIB_VARS[j].library_mode != 1) {
            continue;
        }
        if (!LIB_VARS[j].palette) {
            continue;
        }

        TL_Destroy(&LIB_VARS[j].item_text_list);
        LIB_VARS[j].item_text_list = TL_Create(256);
        LB_AddTextList(LIB_VARS[j].item_listbox, LIB_VARS[j].item_text_list);

        nr_items = get_palette_nr_items(LIB_VARS[j].palette);
        for (i = 0; i < nr_items; i++) {
            if (j == 0) {
                data_item = (int) get_palette_item_data(LIB_VARS[j].palette, i);
                memset(palette_name, 0, sizeof(palette_name));
                strcpy(palette_name, "Not Found!");
                if (riff_ptr[data_item]) {
                    strcpy(palette_name, riff_ptr[data_item]->riff_name);
                    strcat(palette_name, ".");
                    if (riff_ptr[data_item]->nr_bars >= 10) {
                        strcat(palette_name, "1");
                    }
                    palette_name[strlen(palette_name)] = riff_ptr[data_item]->nr_bars % 10 + '0';
                }
                TL_Add(LIB_VARS[j].item_text_list, palette_name);
            } else if (j == 3) {
                data_item = (int) get_palette_item_data(LIB_VARS[j].palette, i);
                memset(palette_name, 0, sizeof(palette_name));
                strcpy(palette_name, "Not Found!");
                if (vid_riff_ptr[data_item]) {
                    strcpy(palette_name, vid_riff_ptr[data_item]->riff_name);
                    strcat(palette_name, ".");
                    if (vid_riff_ptr[data_item]->length >= 10) {
                        strcat(palette_name, "1");
                    }
                    palette_name[strlen(palette_name)] = vid_riff_ptr[data_item]->length % 10 + '0';
                }
                TL_Add(LIB_VARS[j].item_text_list, palette_name);
            } else {
                TL_Add(LIB_VARS[j].item_text_list, get_palette_item_text(LIB_VARS[j].palette, i));
            }
        }
    }
}

/*
================
process_remove_item
================
*/
void process_remove_item(void)
{
    onetext_t *text;

    if (LIB_VARS[current_library].library_mode != 1) {
        return;
    }
    if (!LIB_VARS[current_library].palette_delete) {
        return;
    }
    if (LIB_VARS[current_library].over_item_list == 0) {
        return;
    }
    text = LIB_VARS[current_library].over_text;
    LIB_VARS[current_library].palette_delete(text, LIB_VARS[current_library].palette, text->nIdx);
}

/*
================
list_box_items_click
================
*/
void list_box_items_click(BUTTON *button)
{
    char fullpath[128];
    onetext_t *text;

    text = button->data_store;

    if (LIB_VARS[current_library].library_mode == 0) {
        if (!LIB_VARS[current_library].library_click) {
            scePrintf("No function for library click\n");
        } else {
            get_library_path(fullpath, 3);
            strcat(fullpath, "/");
            strcat(fullpath, text->Text);
            LIB_VARS[current_library].library_click(fullpath, text, text->nIdx);
        }
        return;
    }
    if (LIB_VARS[current_library].library_mode == 1) {
        if (!LIB_VARS[current_library].palette_click) {
            scePrintf("No function for palette click\n");
        } else {
            LIB_VARS[current_library].palette_click(text, LIB_VARS[current_library].palette, text->nIdx);
        }
    }
}

/*
================
list_box_items_click_accept
================
*/
void list_box_items_click_accept(BUTTON *button)
{
    char fullpath[128];
    onetext_t *text;

    text = button->data_store;

    if (LIB_VARS[current_library].library_mode == 0) {
        if (!LIB_VARS[current_library].library_click_accept) {
            scePrintf("No function for library accept\n");
        } else {
            get_library_path(fullpath, 3);
            strcat(fullpath, "/");
            strcat(fullpath, text->Text);
            LIB_VARS[current_library].library_click_accept(fullpath, text, text->nIdx);
        }
        return;
    }
    if (LIB_VARS[current_library].library_mode == 1) {
        if (!LIB_VARS[current_library].palette_click_accept) {
            scePrintf("No function for palette click accept\n");
        } else {
            LIB_VARS[current_library].palette_click_accept(text, LIB_VARS[current_library].palette, text->nIdx);
        }
    }
}

/*
================
list_box_items_over
================
*/
void list_box_items_over(BUTTON *button)
{
    LIB_VARS[current_library].over_item_list = 1;
    LIB_VARS[current_library].over_text = button->data_store;
}

/*
================
list_box_items_notover
================
*/
void list_box_items_notover(BUTTON *button)
{
    LIB_VARS[current_library].over_item_list = 0;
    LIB_VARS[current_library].over_text = NULL;
    lastbtn_over = NULL;
}

/*
================
library_load_out_of_mem
================
*/
void library_load_out_of_mem(void)
{
    int m;

    Kill_Messages();
    m = Create_Message2(0, NO_MESSAGE, 3, 1, 0, NULL, NULL);
    memcardtext_failed_memory();
    sprintf(messages[m]->message_text, memcardtext);
}

/*
================
library_stop_preview

Stops the preview, and frees what was loaded for it
================
*/
void library_stop_preview(void)
{
    if (library_previewing == 0) {
        return;
    }
    library_previewing = 0;

    default_note.sample_offset = old_sample_offset;

    if (preview_video_riff != -1) {
        VS_Preview_Stop();
    }
    if (preview_video != -1) {
        VS_Preview_video_Stop();
    }
    stop_all_channels();
    PS_stop_song();

    reset_undo_buffer();

    PS_stop_demo_riff();
    clear_fx_buffers(0x2000);
    clear_audio_buffer();
    comms_clear_iop_buffers();
    clear_comb_filters();

    if (library_preview_riff_nr > 0) {
        Optimise_Riff(library_preview_riff_nr);
    }
    library_preview_riff_nr = 0;

    stop_preview_sample();
    if (library_preview_instrument_nr > 0) {
        Optimise_Instrument(library_preview_instrument_nr);
    }
    library_preview_instrument_nr = 0;

    stop_preview_sample();
    if (library_preview_old_sample_nr > 0) {
        instrument_ptr[default_note.instrument]->key_assign.sample_nr = library_preview_old_sample_nr;
    }
    if (library_preview_sample_nr > 0) {
        free_sample(library_preview_sample_nr);
    }
    library_preview_sample_nr = 0;
    library_preview_old_sample_nr = 0;

    if (current_mode != 5 && current_mode != 6) {
        return;
    }
    huma_sound_driver_disable();
}

/*
================
library_start_preview

Plays or shows an item. If it isn't in the palette, it is loaded for this
================
*/
void library_start_preview(char *filename, int item_nr)
{
    if (current_mode == 5 || current_mode == 6) {
        huma_sound_driver_enable();
    }

    library_stop_preview();

    library_previewing = 1;

    old_sample_offset = default_note.sample_offset;
    default_note.sample_offset = 0;

    switch (current_library) {
    case 0:
        if (LIB_VARS[current_library].library_mode == 0) {
            library_preview_riff_nr = load_library_riff(filename, "For Preview");
            if (library_preview_riff_nr > 0) {
                PS_demo_riff(library_preview_riff_nr);
            } else {
                library_load_out_of_mem();
                break;
            }
        } else if (item_nr > 0) {
            PS_demo_riff(item_nr);
        }
        break;
    case 6:
        if (LIB_VARS[current_library].library_mode == 1 && item_nr > 0) {
            current_instrument_nr = item_nr;
            default_note.instrument = item_nr;
            play_preview_sample(60, default_note.instrument);
        }
        break;
    case 1:
        if (LIB_VARS[current_library].library_mode == 0) {
            library_preview_instrument_nr = load_instrument(filename, "For Preview");
            if (library_preview_instrument_nr > 0) {
                use_instrument(library_preview_instrument_nr);
                play_preview_sample(60, library_preview_instrument_nr);
            } else {
                library_load_out_of_mem();
                break;
            }
        } else if (item_nr > 0) {
            current_instrument_nr = item_nr;
            default_note.instrument = item_nr;
            play_preview_sample(60, default_note.instrument);
        }
        break;
    case 2:
        library_preview_old_sample_nr = 0;
        if (LIB_VARS[current_library].library_mode == 0) {
            ASSERT(default_note.instrument == current_instrument_nr);
            library_preview_sample_nr = load_sample(filename);
            if (library_preview_sample_nr > 0 && instrument_ptr[default_note.instrument]) {
                library_preview_old_sample_nr = instrument_ptr[default_note.instrument]->key_assign.sample_nr;
                instrument_ptr[default_note.instrument]->key_assign.sample_nr = library_preview_sample_nr;
                play_preview_sample(60, default_note.instrument);
            } else {
                library_load_out_of_mem();
                break;
            }
        } else if (item_nr > 0) {
            library_preview_old_sample_nr = instrument_ptr[default_note.instrument]->key_assign.sample_nr;
            instrument_ptr[default_note.instrument]->key_assign.sample_nr = item_nr;
            play_preview_sample(60, default_note.instrument);
        }
        break;
    case 3:
        if (LIB_VARS[current_library].current_sample_library != 2) {
            VS_Preview_Riff(filename, LIB_VARS[current_library].library_mode, item_nr);
        }
        break;
    case 4:
        VS_Preview_video(filename, LIB_VARS[current_library].library_mode, item_nr);
        break;
    default:
        scePrintf("No Preview Code Defined For This Library\n");
        break;
    }
}

/*
================
process_item_scroll
================
*/
void process_item_scroll(void)
{
    char fullpath[128];    // unused in the original as well: the debug info and the stack frame have it
    onetext_t *text;
    float fAmt;
    int allowchangecat;
    int data_item;

    if (pointer.x >> 4 >= 213) {
        return;
    }
    if (pointer.y >> 4 < 82) {
        return;
    }
    if (pointer.y >> 4 >= 389) {
        return;
    }

    if (LIB_VARS[current_library].over_item_list && controller1.OFFStart) {
        if (LIB_VARS[current_library].library_mode == 1) {
            text = LIB_VARS[current_library].over_text;
            data_item = (int) get_palette_item_data(LIB_VARS[current_library].palette, text->nIdx);
            library_start_preview(NULL, data_item);
        } else {
            text = LIB_VARS[current_library].over_text;
            get_library_path(fullpath, 3);
            strcat(fullpath, "/");
            strcat(fullpath, text->Text);
            library_start_preview(fullpath, text->nIdx);
        }
    }

    library_scroll_dir = 0;
    if (library_previewing == 0) {
        allowchangecat = 1;

        if (controller1.Up) {
            fAmt = controller1.Up * 0.005f > 0.08f ? controller1.Up * 0.005f : 0.08f;
            LB_SmoothScrollPrev(LIB_VARS[current_library].item_listbox, fAmt);
            library_scroll_dir = 1;
            allowchangecat = 0;
        } else if (controller1.Down) {
            fAmt = controller1.Down * 0.005f > 0.08f ? controller1.Down * 0.005f : 0.08f;
            LB_SmoothScrollNext(LIB_VARS[current_library].item_listbox, fAmt);
            library_scroll_dir = 2;
            allowchangecat = 0;
        }

        if (controller1.ONLeft && current_library != 5 && allowchangecat) {
            comms_play_vag(1);
            sub_category_previous(NULL);
        }
        if (controller1.ONRight && current_library != 5 && allowchangecat) {
            comms_play_vag(1);
            sub_category_next(NULL);
        }

        if (controller1.ONSelect && options.video_mode && current_mode == 1) {
            comms_play_vag(1);
            library_song_video(NULL);
        }
    }
}

/*
================
musical_type_change

After another kind was chosen: keeps the category if the new kind has one of the same name in the same place
================
*/
void musical_type_change(void)
{
    char category[128];
    char subcategory[128];
    char s[128];
    int categoryindex;
    int subcategoryindex;

    category[0] = '\0';
    categoryindex = 0;
    subcategory[0] = '\0';
    subcategoryindex = 0;
    if (LIB_VARS[current_library].library_mode == 0) {
        categoryindex = LIB_VARS[current_library].categoryindex;
        DirectoryItem(&LIB_VARS[current_library].categorylist, categoryindex, category);
        subcategoryindex = LIB_VARS[current_library].subcategoryindex;
        DirectoryItem(&LIB_VARS[current_library].subcategorylist, subcategoryindex, subcategory);
    }

    LIB_VARS[current_library].library_mode = 0;
    refresh_category_list();

    if (categoryindex < LIB_VARS[current_library].categorycount) {
        DirectoryItem(&LIB_VARS[current_library].categorylist, categoryindex, s);
        if (!strcasecmp(category, s)) {
            LIB_VARS[current_library].categoryindex = categoryindex;
            refresh_sub_category_list();
        }
    }

    if (subcategoryindex < LIB_VARS[current_library].subcategorycount) {
        DirectoryItem(&LIB_VARS[current_library].subcategorylist, subcategoryindex, s);
        if (!strcasecmp(subcategory, s)) {
            LIB_VARS[current_library].subcategoryindex = subcategoryindex;
            refresh_items_list();
        }
    }
}

/*
================
rhythm_button_click
================
*/
void rhythm_button_click(struct _BUTTON_ *btn)
{
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].current_sample_library = 3;
    musical_type_change();
}

/*
================
bass_button_click
================
*/
void bass_button_click(struct _BUTTON_ *btn)
{
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].current_sample_library = 1;
    musical_type_change();
}

/*
================
melody_button_click
================
*/
void melody_button_click(struct _BUTTON_ *btn)
{
    if (vfx_layer_fx_flag) {
        return;
    }
    if (current_library == 6) {
        LIB_VARS[current_library].library_mode = 1;
        refresh_palette_list();
    } else {
        LIB_VARS[current_library].current_sample_library = 2;
        musical_type_change();
    }
}

/*
================
vocals_button_click
================
*/
void vocals_button_click(struct _BUTTON_ *btn)
{
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].current_sample_library = 4;
    musical_type_change();
}

/*
================
palette_button_click

Changes between library and palette. The libraries of riffs and video riffs change together
================
*/
void palette_button_click(struct _BUTTON_ *btn)
{
    if (LIB_VARS[current_library].library_mode == 0) {
        LIB_VARS[current_library].library_mode = 1;
        refresh_palette_list();

        if (current_library == 0) {
            current_library = 3;
            LIB_VARS[current_library].library_mode = 1;
            refresh_palette_list();
            current_library = 0;
        } else if (current_library == 3) {
            current_library = 0;
            LIB_VARS[current_library].library_mode = 1;
            refresh_palette_list();
            current_library = 3;
        }
        return;
    }

    LIB_VARS[current_library].library_mode = 0;
    refresh_items_list();

    if (current_library == 0) {
        current_library = 3;
        LIB_VARS[current_library].library_mode = 0;
        refresh_items_list();
        current_library = 0;
    } else if (current_library == 3) {
        current_library = 0;
        LIB_VARS[current_library].library_mode = 0;
        refresh_items_list();
        current_library = 3;
    }
}

/*
================
musical_genre_change
================
*/
void musical_genre_change(void)
{
    char subcategory[128];    // unused in the original as well: the debug info and the stack frame have it
    char s[128];
    int subcategoryindex;

    subcategoryindex = LIB_VARS[current_library].subcategoryindex;
    DirectoryItem(&LIB_VARS[current_library].subcategorylist, subcategoryindex, subcategory);

    if (LIB_VARS[current_library].categoryindex < 0) {
        LIB_VARS[current_library].categoryindex = LIB_VARS[current_library].categorycount - 1;
    }
    if (LIB_VARS[current_library].categoryindex >= LIB_VARS[current_library].categorycount) {
        LIB_VARS[current_library].categoryindex = 0;
    }
    refresh_sub_category_list();

    if (subcategoryindex < LIB_VARS[current_library].subcategorycount) {
        DirectoryItem(&LIB_VARS[current_library].subcategorylist, subcategoryindex, s);
        if (!strcasecmp(subcategory, s)) {
            LIB_VARS[current_library].subcategoryindex = subcategoryindex;
            refresh_items_list();
        }
    }
}

/*
================
category_previous
================
*/
void category_previous(struct _BUTTON_ *btn)
{
    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].categoryindex--;
    musical_genre_change();
}

/*
================
category_next
================
*/
void category_next(struct _BUTTON_ *btn)
{
    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].categoryindex++;
    musical_genre_change();
}

/*
================
sub_category_previous

At the end of the row the pad goes on to the next category. The button (btn isn't NULL) starts again
================
*/
void sub_category_previous(struct _BUTTON_ *btn)
{
    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].subcategoryindex--;
    if (LIB_VARS[current_library].subcategoryindex < 0) {
        if (!btn) {
            category_previous(NULL);
        }
        LIB_VARS[current_library].subcategoryindex = LIB_VARS[current_library].subcategorycount - 1;
    }
    refresh_items_list();
}

/*
================
sub_category_next
================
*/
void sub_category_next(struct _BUTTON_ *btn)
{
    if (LIB_VARS[current_library].library_mode) {
        return;
    }
    if (vfx_layer_fx_flag) {
        return;
    }
    LIB_VARS[current_library].subcategoryindex++;
    if (LIB_VARS[current_library].subcategoryindex >= LIB_VARS[current_library].subcategorycount) {
        if (!btn) {
            category_next(NULL);
        }
        LIB_VARS[current_library].subcategoryindex = 0;
    }
    refresh_items_list();
}

/*
================
set_library_click_action
================
*/
void set_library_click_action(int library_nr, void *click_action)
{
    LIB_VARS[library_nr].library_click = click_action;
}

/*
================
set_palette_click_action
================
*/
void set_palette_click_action(int library_nr, void *click_action)
{
    LIB_VARS[library_nr].palette_click = click_action;
}

/*
================
set_library_click_accept
================
*/
void set_library_click_accept(int library_nr, void *click_action)
{
    LIB_VARS[library_nr].library_click_accept = click_action;
}

/*
================
set_palette_click_accept
================
*/
void set_palette_click_accept(int library_nr, void *click_action)
{
    LIB_VARS[library_nr].palette_click_accept = click_action;
}

/*
================
set_palette_delete_action
================
*/
void set_palette_delete_action(int library_nr, void *click_action)
{
    LIB_VARS[library_nr].palette_delete = click_action;
}

/*
================
set_library_palette
================
*/
void set_library_palette(int library_nr, PALETTE *palette)
{
    LIB_VARS[library_nr].palette = palette;
}

/*
================
draw_category_scroll_bar

One small block for each category, with the chosen one in yellow
================
*/
void draw_category_scroll_bar(int a)
{
    int i;
    int x;
    int y;
    int w = 5;
    int h = 4;
    int s = 2;
    int r;
    int g;
    int b;

    category_sprites->nr_sprites = LIB_VARS[current_library].categorycount;
    x = (library_icon[LIBRARY_CAT_NEXT].buttonhandle->x
            - (library_icon[LIBRARY_CAT_PREV].buttonhandle->x + library_icon[LIBRARY_CAT_PREV].buttonhandle->width))
            >> 4;
    x -= (category_sprites->nr_sprites - 1) * (w + s) + w;
    x /= 2;
    x += (library_icon[LIBRARY_CAT_PREV].buttonhandle->x + library_icon[LIBRARY_CAT_PREV].buttonhandle->width) >> 4;
    y = (library_icon[LIBRARY_CAT_PREV].buttonhandle->y + library_icon[LIBRARY_CAT_PREV].buttonhandle->height) >> 4;
    y -= h;
    for (i = 0; i < category_sprites->nr_sprites; i++) {
        r = g = b = 64;
        if (i == LIB_VARS[current_library].categoryindex) {
            r = g = 128;
            b = 0;
        }
        category_sprites->sprite_set->sprite_list[i].xyz1.x = (x << 4) + 27648;
        category_sprites->sprite_set->sprite_list[i].xyz1.y = (y << 4) + 28672;
        category_sprites->sprite_set->sprite_list[i].xyz1.z = 3001;
        category_sprites->sprite_set->sprite_list[i].xyz2.x = ((x + w) << 4) + 27648;
        category_sprites->sprite_set->sprite_list[i].xyz2.y = ((y + h) << 4) + 28672;
        category_sprites->sprite_set->sprite_list[i].xyz2.z = 3001;
        category_sprites->sprite_set->sprite_list[i].rgb.r = r;
        category_sprites->sprite_set->sprite_list[i].rgb.g = g;
        category_sprites->sprite_set->sprite_list[i].rgb.b = b;
        category_sprites->sprite_set->sprite_list[i].rgb.a = a;
        x += w + s;
    }
    render_sprite_list(category_sprites);
}

/*
================
draw_sub_category_scroll_bar
================
*/
void draw_sub_category_scroll_bar(int a)
{
    int i;
    int x;
    int y;
    int w = 5;
    int h = 4;
    int s = 2;
    int r;
    int g;
    int b;

    sub_category_sprites->nr_sprites = LIB_VARS[current_library].subcategorycount;
    x = (library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle->x
            - (library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->x
            + library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->width)) >> 4;
    x -= (sub_category_sprites->nr_sprites - 1) * (w + s) + w;
    x /= 2;
    x += (library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->x + library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->width)
            >> 4;
    y = (library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->y + library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->height)
            >> 4;
    y -= h;
    for (i = 0; i < sub_category_sprites->nr_sprites; i++) {
        r = g = b = 64;
        if (i == LIB_VARS[current_library].subcategoryindex) {
            r = g = 128;
            b = 0;
        }
        sub_category_sprites->sprite_set->sprite_list[i].xyz1.x = (x << 4) + 27648;
        sub_category_sprites->sprite_set->sprite_list[i].xyz1.y = (y << 4) + 28672;
        sub_category_sprites->sprite_set->sprite_list[i].xyz1.z = 3001;
        sub_category_sprites->sprite_set->sprite_list[i].xyz2.x = ((x + w) << 4) + 27648;
        sub_category_sprites->sprite_set->sprite_list[i].xyz2.y = ((y + h) << 4) + 28672;
        sub_category_sprites->sprite_set->sprite_list[i].xyz2.z = 3001;
        sub_category_sprites->sprite_set->sprite_list[i].rgb.r = r;
        sub_category_sprites->sprite_set->sprite_list[i].rgb.g = g;
        sub_category_sprites->sprite_set->sprite_list[i].rgb.b = b;
        sub_category_sprites->sprite_set->sprite_list[i].rgb.a = a;
        x += w + s;
    }
    render_sprite_list(sub_category_sprites);
}

/*
================
draw_riff_lengths

Draws 16 blocks under each item, as many of them in colour as the riff has bars. The length is behind the dot in the
item's text
================
*/
void draw_riff_lengths(int a)
{
    int i;
    int j;
    int x;
    int y;
    int w = 4;
    int h = 4;
    int s = 1;
    int r;
    int g;
    int b;
    int len;
    int data_item;

    for (i = 0; i < LB_print_count; i++) {
        len = 0;
        for (j = 0; j < strlen(LB_print_t[i]); j++) {
            if (LB_print_t[i][j] == '.') {
                len = atoi(&LB_print_t[i][j + 1]);
            }
        }

        item_sprites[i]->nr_sprites = 16;
        x = LB_print_x[i];
        y = LB_print_y[i] + 20;
        for (j = 0; j < item_sprites[i]->nr_sprites; j++) {
            r = g = b = 64;
            if (j < len) {
                r = g = b = 255;
                if (LIB_VARS[current_library].library_mode == 0) {
                    if (LIB_VARS[current_library].current_sample_library == 3) {
                        r = 95;
                        g = 146;
                        b = 255;
                    }
                    if (LIB_VARS[current_library].current_sample_library == 1) {
                        r = 255;
                        g = 142;
                        b = 47;
                    }
                    if (LIB_VARS[current_library].current_sample_library == 2) {
                        r = 179;
                        g = 18;
                        b = 126;
                    }
                    if (LIB_VARS[current_library].current_sample_library == 4) {
                        r = 157;
                        g = 227;
                        b = 68;
                    }
                } else if (current_library == 0) {
                    data_item = (int) get_palette_item_data(LIB_VARS[current_library].palette, LB_print_i[i]);
                    if (riff_ptr[data_item]) {
                        if (riff_ptr[data_item]->category == 0) {
                            r = 95;
                            g = 146;
                            b = 255;
                        }
                        if (riff_ptr[data_item]->category == 1) {
                            r = 255;
                            g = 142;
                            b = 47;
                        }
                        if (riff_ptr[data_item]->category == 2) {
                            r = 179;
                            g = 18;
                            b = 126;
                        }
                        if (riff_ptr[data_item]->category == 3) {
                            r = 157;
                            g = 227;
                            b = 68;
                        }
                    }
                } else {
                    data_item = (int) get_palette_item_data(LIB_VARS[current_library].palette, LB_print_i[i]);
                    if (vid_riff_ptr[data_item]) {
                        if (vid_riff_ptr[data_item]->type == 0) {
                            if (vid_riff_ptr[data_item]->nr_frames >= 2) {
                                r = 95;
                                g = 146;
                                b = 255;
                            } else {
                                r = 255;
                                g = 142;
                                b = 47;
                            }
                        }
                        if (vid_riff_ptr[data_item]->type == 1) {
                            r = 179;
                            g = 18;
                            b = 126;
                        }
                        if (vid_riff_ptr[data_item]->type == 2) {
                            r = 157;
                            g = 227;
                            b = 68;
                        }
                    }
                }
            }

            item_sprites[i]->sprite_set->sprite_list[j].xyz1.x = (x << 4) + 27648;
            item_sprites[i]->sprite_set->sprite_list[j].xyz1.y = (y << 4) + 28672;
            item_sprites[i]->sprite_set->sprite_list[j].xyz1.z = 2201;
            item_sprites[i]->sprite_set->sprite_list[j].xyz2.x = ((x + w) << 4) + 27648;
            item_sprites[i]->sprite_set->sprite_list[j].xyz2.y = ((y + h) << 4) + 28672;
            item_sprites[i]->sprite_set->sprite_list[j].xyz2.z = 2201;
            item_sprites[i]->sprite_set->sprite_list[j].rgb.r = r;
            item_sprites[i]->sprite_set->sprite_list[j].rgb.g = g;
            item_sprites[i]->sprite_set->sprite_list[j].rgb.b = b;
            item_sprites[i]->sprite_set->sprite_list[j].rgb.a = a;
            x += w + s;
        }

        render_sprite_list(item_sprites[i]);
    }
}

/*
================
actual_library_loop

Draws the library, and handles the pad. Some names are shortened to fit
================
*/
void actual_library_loop(void)
{
    char s[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;
    int a;

    a = library_alpha;
    if (unknown_library || parameters_mode || trackedit_mode || playing_song || riffedit_play_mode || IsQwertyActive()
            || message_active) {
        a = MIN(48, a);
    }

    for (i = 0; i < LIBRARY_ICONS; i++) {
        if (library_icon[i].a == 128) {
            Process_Button(library_icon[i].buttonhandle);
        }
    }
    BF_SetCachedPrint();
    switch (vfx_layer_fx_flag) {
    case 0:
        if (LIB_VARS[current_library].library_mode == 0) {
            DirectoryItem(&LIB_VARS[current_library].categorylist, LIB_VARS[current_library].categoryindex, s);
            strupr(s);
            if (strcasecmp(s, "TEMP")) {
                BF_FntPrintCentre(s, library_icon[LIBRARY_CAT_PREV].buttonhandle->x >> 4,
                        (library_icon[LIBRARY_CAT_NEXT].buttonhandle->x
                        + library_icon[LIBRARY_CAT_NEXT].buttonhandle->width) >> 4,
                        (library_icon[LIBRARY_CAT_PREV].buttonhandle->y >> 4) - 3, 3001, (a << 24) | 0xFFFFFF,
                        FONT_SIZE_NORM);
                draw_category_scroll_bar(a);
            }
            DirectoryItem(&LIB_VARS[current_library].subcategorylist, LIB_VARS[current_library].subcategoryindex, s);
            strupr(s);

            if (!strcmp(s, "HORN TRIO CHORDS")) {
                strcpy(s, "HORN CHORDS");
            }
            if (!strcmp(s, "HORN TRIO MIX")) {
                strcpy(s, "HORN MIX");
            }
            if (!strcmp(s, "HORN TRIO STABS")) {
                strcpy(s, "HORN STABS");
            }
            if (!strcmp(s, "ACOUSTIC NOTES A-R")) {
                strcpy(s, "ACOUSTIC N A-R");
            }
            if (!strcmp(s, "ACOUSTIC NOTES S-Z")) {
                strcpy(s, "ACOUSTIC N S-Z");
            }
            if (!strcmp(s, "ACOUSTIC RIFFS A-E")) {
                strcpy(s, "ACOUSTIC R A-E");
            }
            if (!strcmp(s, "ACOUSTIC RIFFS F-Z")) {
                strcpy(s, "ACOUSTIC R F-Z");
            }
            if (!strcmp(s, "SOPHIELANGHAM A-E")) {
                strcpy(s, "S LANGHAM A-E");
            }
            if (!strcmp(s, "SOPHIELANGHAM F-I")) {
                strcpy(s, "S LANGHAM F-L");
            }
            if (!strcmp(s, "SOPHIELANGHAM M-R")) {
                strcpy(s, "S LANGHAM M-R");
            }
            if (!strcmp(s, "SOPHIELANGHAM S-Z")) {
                strcpy(s, "S LANGHAM S-Z");
            }
            if (strcasecmp(s, "TEMP")) {
                BF_FntPrintCentre(s, library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->x >> 4,
                        (library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle->x
                        + library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle->width) >> 4,
                        (library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->y >> 4) - 3, 3001, (a << 24) | 0xFFFFFF,
                        FONT_SIZE_NORM);
                draw_sub_category_scroll_bar(a);
            }
        } else if (LIB_VARS[current_library].library_mode == 1) {
            if (current_library == 0) {
                strcpy(s, language[LANG_SONG].string);
            } else if (current_library == 3) {
                strcpy(s, language[LANG_VIDEO].string);
            } else if (current_library == 1) {
                strcpy(s, language[LANG_INSTRUMENT].string);
            } else if (current_library == 6) {
                strcpy(s, language[LANG_INSTRUMENT].string);
            } else if (current_library == 2) {
                strcpy(s, language[LANG_SAMPLE].string);
            } else if (current_library == 4) {
                strcpy(s, language[LANG_VIDEO].string);
            } else {
                strcpy(s, "USER");
            }
            strupr(s);
            BF_FntPrintCentre(s, library_icon[LIBRARY_CAT_PREV].buttonhandle->x >> 4,
                    (library_icon[LIBRARY_CAT_NEXT].buttonhandle->x
                    + library_icon[LIBRARY_CAT_NEXT].buttonhandle->width) >> 4,
                    (library_icon[LIBRARY_CAT_PREV].buttonhandle->y >> 4) - 3, 3001, (a << 24) | 0xFFFFFF,
                    FONT_SIZE_NORM);

            strcpy(s, language[LANG_PALETTE].string);
            strupr(s);
            BF_FntPrintCentre(s, library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->x >> 4,
                    (library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle->x
                    + library_icon[LIBRARY_SUB_CAT_NEXT].buttonhandle->width) >> 4,
                    (library_icon[LIBRARY_SUB_CAT_PREV].buttonhandle->y >> 4) - 3, 3001, (a << 24) | 0xFFFFFF,
                    FONT_SIZE_NORM);
        }
    }
    LIB_VARS[current_library].item_listbox->nAlpha = a;
    LB_Print(LIB_VARS[current_library].item_listbox);
    SetScissor(0, 0, 172, 512);
    BF_PrintCached();
    SetScissor(0, 0, 640, 512);

    if (current_library == 0 || current_library == 3) {
        draw_riff_lengths(a);
    }

    if (LIB_VARS[current_library].library_mode == 1 && current_mode == 2 && LIB_VARS[current_library].over_item_list) {
        process_doughnut_shortcut_keys(sample_doughnut);
    }

    if (unknown_library == 0 && a == library_alpha) {
        LB_SmoothScrollProc(LIB_VARS[current_library].item_listbox, 0);
        LB_ButtonProc(LIB_VARS[current_library].item_listbox);

        if (pointer.x >> 4 < 212) {
            if (*controller1.OFFdelete_btn) {
                process_remove_item();
            }
        }
        process_item_scroll();
    }
}

/*
================
update_library_icon_alpha

Shows each button brightly, dimly or not at all, as the mode allows
================
*/
void update_library_icon_alpha(int the_mode)
{
    int i;
    int ignore_riff_library;

    for (i = 0; i < LIBRARY_ICONS; i++) {
        library_icon[i].a = library_alpha;
    }

    ignore_riff_library = 0;
    if (options.time_sig != 4 && current_library == 0) {
        ignore_riff_library = 1;
    }
    if (memcard_hide_library && current_library == 0) {
        ignore_riff_library = 1;
    }
    if (ignore_riff_library && LIB_VARS[current_library].library_mode != 1) {
        LIB_VARS[current_library].library_mode = 1;
        refresh_palette_list();
    }

    if (message_active || ignore_riff_library || unknown_library || playing_song || riffedit_play_mode
            || LIB_VARS[current_library].categorycount < 2 || LIB_VARS[current_library].library_mode == 1
            || parameters_mode || trackedit_mode || vfx_layer_fx_flag || IsQwertyActive()) {
        library_icon[LIBRARY_CAT_PREV].a = MIN(48, library_alpha);
        library_icon[LIBRARY_CAT_NEXT].a = MIN(48, library_alpha);
    }

    if (message_active || ignore_riff_library || unknown_library || playing_song || riffedit_play_mode
            || LIB_VARS[current_library].subcategorycount < 2 || LIB_VARS[current_library].library_mode == 1
            || parameters_mode || trackedit_mode || vfx_layer_fx_flag || IsQwertyActive()) {
        library_icon[LIBRARY_SUB_CAT_PREV].a = MIN(48, library_alpha);
        library_icon[LIBRARY_SUB_CAT_NEXT].a = MIN(48, library_alpha);
    }

    if (message_active || ignore_riff_library || unknown_library || playing_song || riffedit_play_mode
            || parameters_mode || trackedit_mode || vfx_layer_fx_flag || IsQwertyActive()
            || (the_mode == 14 && g_nPipeLineStates[0] == 0)
            || (LIB_VARS[current_library].library_mode && the_mode != 13)) {
        library_icon[LIBRARY_RHYTHM].a = MIN(48, library_alpha);
        library_icon[LIBRARY_BASS].a = MIN(48, library_alpha);
        library_icon[LIBRARY_MELODY].a = MIN(48, library_alpha);
        library_icon[LIBRARY_VOCALS].a = MIN(48, library_alpha);
    }
    switch (current_library) {
    case 0:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_RHYTHM);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_BASS);
        BF_IconEditIcon(library_icon[LIBRARY_MELODY].iconhandle, ICON_MELODY);
        BF_IconEditIcon(library_icon[LIBRARY_VOCALS].iconhandle, ICON_VOX);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 195, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 142, 217, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_MELODY].iconhandle, 142, 241, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOCALS].iconhandle, 145, 265, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3120;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = TOOL_TIP_0257;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2272;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3472;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = TOOL_TIP_0258;
        library_icon[LIBRARY_MELODY].buttonhandle->x = 2272;
        library_icon[LIBRARY_MELODY].buttonhandle->y = 3856;
        library_icon[LIBRARY_MELODY].buttonhandle->tool_tip_index = TOOL_TIP_0259;
        library_icon[LIBRARY_VOCALS].buttonhandle->x = 2320;
        library_icon[LIBRARY_VOCALS].buttonhandle->y = 4240;
        library_icon[LIBRARY_VOCALS].buttonhandle->tool_tip_index = TOOL_TIP_0260;
        break;
    case 3:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_PANE_VIDEO);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_PANE_STILL);
        BF_IconEditIcon(library_icon[LIBRARY_MELODY].iconhandle, ICON_PANE_ALPHA);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 205, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 142, 228, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_MELODY].iconhandle, 145, 255, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3296;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = TOOL_TIP_0262;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2272;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3648;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = TOOL_TIP_0263;
        library_icon[LIBRARY_MELODY].buttonhandle->x = 2320;
        library_icon[LIBRARY_MELODY].buttonhandle->y = 4080;
        library_icon[LIBRARY_MELODY].buttonhandle->tool_tip_index = TOOL_TIP_0264;
        library_icon[LIBRARY_VOCALS].a = 0;
        break;
    case 1:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_RHYTHM);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_BASS);
        BF_IconEditIcon(library_icon[LIBRARY_MELODY].iconhandle, ICON_MELODY);
        BF_IconEditIcon(library_icon[LIBRARY_VOCALS].iconhandle, ICON_VOX);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 195, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 142, 217, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_MELODY].iconhandle, 142, 241, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOCALS].iconhandle, 145, 265, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3120;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = TOOL_TIP_0273;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2272;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3472;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = TOOL_TIP_0274;
        library_icon[LIBRARY_MELODY].buttonhandle->x = 2272;
        library_icon[LIBRARY_MELODY].buttonhandle->y = 3856;
        library_icon[LIBRARY_MELODY].buttonhandle->tool_tip_index = TOOL_TIP_0275;
        library_icon[LIBRARY_VOCALS].buttonhandle->x = 2320;
        library_icon[LIBRARY_VOCALS].buttonhandle->y = 4240;
        library_icon[LIBRARY_VOCALS].buttonhandle->tool_tip_index = TOOL_TIP_0276;
        break;
    case 2:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_RHYTHM);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_BASS);
        BF_IconEditIcon(library_icon[LIBRARY_MELODY].iconhandle, ICON_MELODY);
        BF_IconEditIcon(library_icon[LIBRARY_VOCALS].iconhandle, ICON_VOX);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 195, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 142, 217, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_MELODY].iconhandle, 142, 241, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOCALS].iconhandle, 145, 265, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3120;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = TOOL_TIP_0277;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2272;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3472;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = TOOL_TIP_0278;
        library_icon[LIBRARY_MELODY].buttonhandle->x = 2272;
        library_icon[LIBRARY_MELODY].buttonhandle->y = 3856;
        library_icon[LIBRARY_MELODY].buttonhandle->tool_tip_index = TOOL_TIP_0279;
        library_icon[LIBRARY_VOCALS].buttonhandle->x = 2320;
        library_icon[LIBRARY_VOCALS].buttonhandle->y = 4240;
        library_icon[LIBRARY_VOCALS].buttonhandle->tool_tip_index = TOOL_TIP_0280;
        break;
    case 4:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_PANE_VIDEO);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_PANE_STILL);
        BF_IconEditIcon(library_icon[LIBRARY_VOCALS].iconhandle, ICON_PANE_TEXT);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 206, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 142, 228, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOCALS].iconhandle, 145, 252, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3296;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = TOOL_TIP_0270;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2272;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3648;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = TOOL_TIP_0271;
        library_icon[LIBRARY_VOCALS].buttonhandle->x = 2320;
        library_icon[LIBRARY_VOCALS].buttonhandle->y = 4032;
        library_icon[LIBRARY_VOCALS].buttonhandle->tool_tip_index = TOOL_TIP_0272;
        library_icon[LIBRARY_MELODY].a = 0;

        video_ed_btn->x = library_icon[LIBRARY_RHYTHM].buttonhandle->x;
        video_ed_btn->y = library_icon[LIBRARY_RHYTHM].buttonhandle->y;
        video_ed_btn->width = library_icon[LIBRARY_RHYTHM].buttonhandle->width;
        video_ed_btn->height = library_icon[LIBRARY_RHYTHM].buttonhandle->height;
        stills_ed_btn->x = library_icon[LIBRARY_BASS].buttonhandle->x;
        stills_ed_btn->y = library_icon[LIBRARY_BASS].buttonhandle->y;
        stills_ed_btn->width = library_icon[LIBRARY_BASS].buttonhandle->width;
        stills_ed_btn->height = library_icon[LIBRARY_BASS].buttonhandle->height;
        text_ed_btn->x = library_icon[LIBRARY_VOCALS].buttonhandle->x;
        text_ed_btn->y = library_icon[LIBRARY_VOCALS].buttonhandle->y;
        text_ed_btn->width = library_icon[LIBRARY_VOCALS].buttonhandle->width;
        text_ed_btn->height = library_icon[LIBRARY_VOCALS].buttonhandle->height;
        break;
    case 6:
        BF_IconEditIcon(library_icon[LIBRARY_RHYTHM].iconhandle, ICON_MATHS);
        BF_IconEditIcon(library_icon[LIBRARY_BASS].iconhandle, ICON_TIMESETS);
        BF_IconEditIcon(library_icon[LIBRARY_MELODY].iconhandle, ICON_INSTRUMENTS);
        BF_IconEditIcon(library_icon[LIBRARY_VOCALS].iconhandle, ICON_MANUAL);
        BF_IconEditXYZ(library_icon[LIBRARY_RHYTHM].iconhandle, 145, 195, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BASS].iconhandle, 145, 217, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_MELODY].iconhandle, 142, 241, 3001, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOCALS].iconhandle, 145, 265, 3001, 0);
        library_icon[LIBRARY_RHYTHM].buttonhandle->x = 2320;
        library_icon[LIBRARY_RHYTHM].buttonhandle->y = 3120;
        library_icon[LIBRARY_RHYTHM].buttonhandle->tool_tip_index = SELECT_TIME_EFFECTS;
        library_icon[LIBRARY_BASS].buttonhandle->x = 2320;
        library_icon[LIBRARY_BASS].buttonhandle->y = 3472;
        library_icon[LIBRARY_BASS].buttonhandle->tool_tip_index = SELECT_BEAT_EFFECTS;
        library_icon[LIBRARY_MELODY].buttonhandle->x = 2272;
        library_icon[LIBRARY_MELODY].buttonhandle->y = 3856;
        library_icon[LIBRARY_MELODY].buttonhandle->tool_tip_index = SELECT_INSTRUMENT_EFFECTS;
        library_icon[LIBRARY_VOCALS].buttonhandle->x = 2320;
        library_icon[LIBRARY_VOCALS].buttonhandle->y = 4240;
        library_icon[LIBRARY_VOCALS].buttonhandle->tool_tip_index = SELECT_MANUAL_EFFECTS;
        break;
    }

    if (track_edit_mode == 1) {
        BF_IconEditIcon(library_icon[LIBRARY_AUTOGEN_FX].iconhandle, ICON_FX);
        library_icon[LIBRARY_AUTOGEN_FX].buttonhandle->tool_tip_index = TOOL_TIP_0261;
    } else {
        BF_IconEditIcon(library_icon[LIBRARY_AUTOGEN_FX].iconhandle, ICON_VAUTOG);
        library_icon[LIBRARY_AUTOGEN_FX].buttonhandle->tool_tip_index = TOOL_TIP_0265;
    }
    if (the_mode != 1 || trackedit_mode || playing_song || riffedit_play_mode || IsQwertyActive() || message_active) {
        library_icon[LIBRARY_AUTOGEN_FX].a = MIN(48, library_alpha);
    }

    if (the_mode == 16 || playing_song || riffedit_play_mode || IsQwertyActive() || message_active) {
        library_icon[LIBRARY_UNDO_REDO].a = MIN(48, library_alpha);
    }
    if (!undo_buffer && !redo_buffer) {
        library_icon[LIBRARY_UNDO_REDO].a = MIN(48, library_alpha);
    }

    if (LIB_VARS[current_library].library_mode == 1) {
        BF_IconEditIcon(library_icon[LIBRARY_PALETTE_TOGGLE].iconhandle, ICON_LIBRARY);
        library_icon[LIBRARY_PALETTE_TOGGLE].buttonhandle->tool_tip_index = VIEW_LIBRARY;
    } else {
        BF_IconEditIcon(library_icon[LIBRARY_PALETTE_TOGGLE].iconhandle, ICON_PALETTE);
        library_icon[LIBRARY_PALETTE_TOGGLE].buttonhandle->tool_tip_index = VIEW_PALETTE;
        library_icon[LIBRARY_OPT_PALETTE].a = MIN(48, library_alpha);
    }
    if ((the_mode != 1 && the_mode != 2 && the_mode != 5 && the_mode != 3 && the_mode != 14) || parameters_mode
            || trackedit_mode || playing_song || riffedit_play_mode || IsQwertyActive() || message_active
            || (the_mode == 14 && g_nPipeLineStates[0] == 0)) {
        library_icon[LIBRARY_PALETTE_TOGGLE].a = MIN(48, library_alpha);
        library_icon[LIBRARY_OPT_PALETTE].a = MIN(48, library_alpha);
    }
    if (ignore_riff_library) {
        library_icon[LIBRARY_PALETTE_TOGGLE].a = MIN(48, library_alpha);
    }
    if (the_mode == 5) {
        library_icon[LIBRARY_OPT_PALETTE].a = MIN(48, library_alpha);
    }

    if (track_edit_mode == 1) {
        BF_IconEditIcon(library_icon[LIBRARY_SONG_VIDEO].iconhandle, ICON_VIDEOMODE);
        library_icon[LIBRARY_SONG_VIDEO].buttonhandle->tool_tip_index = TOOL_TIP_0049;
    } else {
        BF_IconEditIcon(library_icon[LIBRARY_SONG_VIDEO].iconhandle, ICON_TRACKEDITOR);
        library_icon[LIBRARY_SONG_VIDEO].buttonhandle->tool_tip_index = TOOL_TIP_0048;
    }
    if (the_mode != 1 || trackedit_mode || playing_song || riffedit_play_mode || IsQwertyActive() || message_active) {
        library_icon[LIBRARY_MAIN_MENU].a = MIN(48, library_alpha);
        library_icon[LIBRARY_OPTIONS].a = MIN(48, library_alpha);
        library_icon[LIBRARY_MEMCARD].a = MIN(48, library_alpha);
        library_icon[LIBRARY_SONG_VIDEO].a = MIN(48, library_alpha);
    }
    if (options.video_mode == 0) {
        track_edit_mode = 1;
        library_icon[LIBRARY_SONG_VIDEO].a = MIN(48, library_alpha);
    }

    if (the_mode == 1) {
        if (trackedit_mode || playing_song || riffedit_play_mode || IsQwertyActive() || message_active) {
            library_icon[LIBRARY_V2M].a = MIN(48, library_alpha);
            library_icon[LIBRARY_SAMPLER].a = MIN(48, library_alpha);
            library_icon[LIBRARY_VOLUME_LAYER].a = MIN(48, library_alpha);
            library_icon[LIBRARY_BLOCK_SIZE].a = MIN(48, library_alpha);
        }
    } else if (the_mode == 2) {
        library_icon[LIBRARY_V2M].a = 0;
        library_icon[LIBRARY_SAMPLER].a = 0;
        library_icon[LIBRARY_VOLUME_LAYER].a = MIN(48, library_alpha);
        if (riffedit_play_mode || IsQwertyActive() || message_active || parameters_mode) {
            library_icon[LIBRARY_BLOCK_SIZE].a = MIN(48, library_alpha);
        }
    } else if (the_mode == 5 || the_mode == 6 || the_mode == 8 || the_mode == 7) {
        library_icon[LIBRARY_V2M].a = MIN(48, library_alpha);
        library_icon[LIBRARY_SAMPLER].a = MIN(48, library_alpha);
        library_icon[LIBRARY_VOLUME_LAYER].a = MIN(48, library_alpha);
        library_icon[LIBRARY_BLOCK_SIZE].a = MIN(48, library_alpha);
    } else {
        library_icon[LIBRARY_V2M].a = 0;
        library_icon[LIBRARY_SAMPLER].a = 0;
        library_icon[LIBRARY_VOLUME_LAYER].a = 0;
        library_icon[LIBRARY_BLOCK_SIZE].a = 0;
    }
    for (i = 0; i < LIBRARY_ICONS; i++) {
        BF_IconEditRGBA(library_icon[i].iconhandle, library_icon[i].r | (library_icon[i].g << 8)
                | (library_icon[i].b << 16) | (library_icon[i].a << 24));
    }
}

/*
================
library_loop

Fades the library out and in when the mode changes, and chooses which one a mode shows
================
*/
void library_loop(void)
{
    int the_mode;
    int old_library_alpha;

    if (current_mode <= 0 || current_mode >= 21 || library_hide || current_mode == 18 || current_mode == 9
            || current_mode == 4 || current_mode == 17 || current_mode == 20 || current_mode == 19) {
        old_library_alpha = library_alpha;
        library_alpha = 0;
        update_library_icon_alpha(0);
        library_alpha = old_library_alpha;
    } else {
        if (library_force_mode_change || (new_mode != last_new_mode && new_mode > 0)) {
            if (library_transition == 0) {
                library_hold1_mode = current_mode;
            }
            if (library_transition == 1) {
                // nothing under this test in the release
            }
            if (library_transition == 2) {
                library_hold1_mode = library_hold2_mode;
            }
            library_hold2_mode = new_mode;
            if (library_force_mode_change) {
                library_hold2_mode = current_mode;
            }
            library_transition = 1;
            last_new_mode = new_mode;
            library_force_mode_change = 0;
        }

        if (library_transition == 1) {
            library_alpha -= 10;
            if (library_alpha < 0) {
                if (library_hold1_mode != 6 && library_hold2_mode == 6) {
                    LIB_VARS[0].library_mode = 0;
                    palette_button_click(NULL);
                }
                library_alpha = 0;
                library_transition = 2;
            }
        } else if (library_transition == 2) {
            library_alpha += 10;
            if (library_alpha >= 129) {
                library_alpha = 128;
                library_transition = 0;
            }
        }

        the_mode = current_mode;
        if (library_transition == 1) {
            the_mode = library_hold1_mode;
        }
        if (library_transition == 2) {
            the_mode = library_hold2_mode;
        }

        update_library_icon_alpha(the_mode);

        unknown_library = 0;
        switch (the_mode) {
        case 1:
            switch (track_edit_mode) {
            case 1:
                current_library = 0;
                break;
            case 2:
                current_library = 3;
                break;
            }
            actual_library_loop();
            break;
        case 2:
        case 5:
            current_library = 1;
            actual_library_loop();
            break;
        case 6:
            current_library = 0;
            actual_library_loop();
            break;
        case 13:
            current_library = 6;
            actual_library_loop();
            break;
        case 3:
        case 12:
            current_library = 4;
            actual_library_loop();
            break;
        case 14:
            switch (GetCurrentInstMode()) {
            case 0:
                current_library = 2;
                break;
            case 1:
                current_library = 5;
                break;
            case 2:
                current_library = 7;
                break;
            }
            actual_library_loop();
            break;
        default:
            unknown_library = 1;
            actual_library_loop();
            break;
        }
    }
}

/*
================
library_set_icon
================
*/
void library_set_icon(int icon_nr, int x, int y, int z, int r, int g, int b, int a, int icon_id, void *on_click,
        int tool_tip)
{
    library_icon[icon_nr].x = x;
    library_icon[icon_nr].y = y;
    library_icon[icon_nr].z = z;
    BF_IconGetSize(icon_id, &library_icon[icon_nr].w, &library_icon[icon_nr].h);
    library_icon[icon_nr].r = r;
    library_icon[icon_nr].g = g;
    library_icon[icon_nr].b = b;
    library_icon[icon_nr].a = a;
    library_icon[icon_nr].icon_id = icon_id;
    library_icon[icon_nr].tool_tip = tool_tip;
    library_icon[icon_nr].on_click = on_click;
}

/*
================
library_main_menu
================
*/
void library_main_menu(void)
{
    intro_click(NULL);
}

/*
================
library_options
================
*/
void library_options(void)
{
    return_to_intro = 0;
    modecontrol_change_mode(19);
}

/*
================
library_memcard
================
*/
void library_memcard(void)
{
    memcard_init();
}

/*
================
library_song_video
================
*/
void library_song_video(BUTTON *btn)
{
    if (track_edit_mode == 1) {
        track_edit_mode = 2;
    } else {
        track_edit_mode = 1;
    }
}

/*
================
set_default_library
================
*/
void set_default_library(void)
{
    current_library = 1;
    LIB_VARS[current_library].library_mode = 0;
    LIB_VARS[current_library].current_sample_library = 3;
    refresh_category_list();
    LIB_VARS[current_library].categoryindex = 0;
    refresh_sub_category_list();
    LIB_VARS[current_library].subcategoryindex = 0;
    refresh_items_list();

    current_library = 3;
    LIB_VARS[current_library].library_mode = 0;
    LIB_VARS[current_library].current_sample_library = 3;
    refresh_category_list();
    LIB_VARS[current_library].categoryindex = 0;
    refresh_sub_category_list();
    LIB_VARS[current_library].subcategoryindex = 0;
    refresh_items_list();

    current_library = 0;
    LIB_VARS[current_library].library_mode = 0;
    LIB_VARS[current_library].current_sample_library = 3;
    refresh_category_list();
    LIB_VARS[current_library].categoryindex = 0;
    refresh_sub_category_list();
    LIB_VARS[current_library].subcategoryindex = 1;
    refresh_items_list();

    track_edit_mode = 1;
}

/*
================
library_pos_update

Moves the four buttons at the side together with the windows of some modes
================
*/
void library_pos_update(int mode)
{
    int x;
    int z;

    x = mode_coordinates[mode].cur[0].X;
    z = mode_coordinates[mode].def[0].constZ;

    switch (mode) {
    case 5:
        BF_IconEditXYZ(library_icon[LIBRARY_V2M].iconhandle, x + 610, 105, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_SAMPLER].iconhandle, x + 609, 145, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOLUME_LAYER].iconhandle, x + 606, 320, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BLOCK_SIZE].iconhandle, x + 608, 355, z, 0);
        break;
    case 6:
        BF_IconEditXYZ(library_icon[LIBRARY_V2M].iconhandle, x + 610, 105, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_SAMPLER].iconhandle, x + 609, 145, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOLUME_LAYER].iconhandle, x + 606, 320, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BLOCK_SIZE].iconhandle, x + 608, 355, z, 0);
        break;
    case 8:
        BF_IconEditXYZ(library_icon[LIBRARY_V2M].iconhandle, x + 610, 105, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_SAMPLER].iconhandle, x + 609, 145, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOLUME_LAYER].iconhandle, x + 606, 320, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BLOCK_SIZE].iconhandle, x + 608, 355, z, 0);
        break;
    case 7:
        BF_IconEditXYZ(library_icon[LIBRARY_V2M].iconhandle, x + 253, 105, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_SAMPLER].iconhandle, x + 254, 145, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_VOLUME_LAYER].iconhandle, x + 249, 320, z, 0);
        BF_IconEditXYZ(library_icon[LIBRARY_BLOCK_SIZE].iconhandle, x + 251, 355, z, 0);
        break;
    }
}

/*
================
library_pos_in
================
*/
void library_pos_in(void)
{
    library_pos_update(current_mode);
}

/*
================
library_pos_out
================
*/
void library_pos_out(void)
{
    library_pos_update(new_mode);
}

/*
================
initialise_library
================
*/
void initialise_library(void)
{
    int i;
    int j;

    category_sprites = create_sprite_list(20, 0, 0);
    sub_category_sprites = create_sprite_list(20, 0, 0);
    for (i = 0; i < 15; i++) {
        item_sprites[i] = create_sprite_list(16, 0, 0);
    }

    library_set_icon(LIBRARY_CAT_PREV, 12, 21, 3001, 40, 223, 255, 0, ICON_FX_SLIDER_LEFT, category_previous,
            TOOL_TIP_0062);
    library_set_icon(LIBRARY_CAT_NEXT, 145, 21, 3001, 40, 223, 255, 0, ICON_FX_SLIDER_RIGHT, category_next,
            TOOL_TIP_0063);
    library_set_icon(LIBRARY_SUB_CAT_PREV, 12, 42, 3001, 40, 223, 255, 0, ICON_FX_SLIDER_LEFT, sub_category_previous,
            TOOL_TIP_0064);
    library_set_icon(LIBRARY_SUB_CAT_NEXT, 145, 42, 3001, 40, 223, 255, 0, ICON_FX_SLIDER_RIGHT, sub_category_next,
            TOOL_TIP_0065);
    library_set_icon(LIBRARY_RHYTHM, 145, 195, 3001, 95, 146, 255, 0, ICON_RHYTHM, rhythm_button_click, TOOL_TIP_0041);
    library_set_icon(LIBRARY_BASS, 142, 217, 3001, 255, 142, 47, 0, ICON_BASS, bass_button_click, TOOL_TIP_0042);
    library_set_icon(LIBRARY_MELODY, 142, 241, 3001, 179, 18, 126, 0, ICON_MELODY, melody_button_click, TOOL_TIP_0043);
    library_set_icon(LIBRARY_VOCALS, 145, 265, 3001, 157, 227, 68, 0, ICON_VOX, vocals_button_click, TOOL_TIP_0044);
    library_set_icon(LIBRARY_PALETTE_TOGGLE, 13, 90, 3001, 40, 223, 255, 0, ICON_PALETTE,
            palette_button_click, NO_MESSAGE);
    library_set_icon(LIBRARY_OPT_PALETTE, 13, 375, 3001, 40, 223, 255, 0, ICON_OPTIMISE, palette_optimise,
            TOOL_TIP_0047);
    library_set_icon(LIBRARY_MAIN_MENU, 15, 430, 3001, 40, 223, 255, 0, ICON_EXIT, library_main_menu, TOOL_TIP_0055);
    library_set_icon(LIBRARY_OPTIONS, 50, 430, 3001, 40, 223, 255, 0, ICON_OPTIONS, library_options, TOOL_TIP_0056);
    library_set_icon(LIBRARY_MEMCARD, 85, 430, 3001, 40, 223, 255, 0, ICON_MEMCARD, library_memcard,
            MODE_MEMORY_CARD_MANAGER);
    library_set_icon(LIBRARY_SONG_VIDEO, 120, 430, 3001, 40, 223, 255, 0, ICON_VIDEOMODE,
            library_song_video, NO_MESSAGE);
    library_set_icon(LIBRARY_AUTOGEN_FX, 168, 219, 3001, 40, 223, 255, 0, ICON_VAUTOG, Video_Auto_Generate,
            TOOL_TIP_0045);
    library_set_icon(LIBRARY_UNDO_REDO, 168, 244, 3001, 40, 223, 255, 0, ICON_UNDOREDO, Undo_Redo, TOOL_TIP_0050);
    library_set_icon(LIBRARY_V2M, 183, 105, 1600, 40, 223, 255, 0, ICON_HUMARIFF, Hum_a_riff_init, TOOL_TIP_0051);
    library_set_icon(LIBRARY_SAMPLER, 184, 145, 1600, 40, 223, 255, 0, ICON_USBSAMPLER, sample_a_riff_init,
            TOOL_TIP_0052);
    library_set_icon(LIBRARY_VOLUME_LAYER, 179, 320, 1600, 40, 223, 255, 0, ICON_LAYERS, layers_init, TOOL_TIP_0053);
    library_set_icon(LIBRARY_BLOCK_SIZE, 184, 355, 1600, 40, 223, 255, 0, ICON_RIFFVIEWSIZE, scaler_init,
            TOOL_TIP_0054);
    for (i = 0; i < LIBRARY_ICONS; i++) {
        library_icon[i].iconhandle = BF_IconPrint(library_icon[i].icon_id, library_icon[i].x, library_icon[i].y,
                library_icon[i].z, library_icon[i].r | (library_icon[i].g << 8) | (library_icon[i].b << 16)
                | (library_icon[i].a << 24), 0);
        library_icon[i].buttonhandle = Create_Button(library_icon[i].x, library_icon[i].y, library_icon[i].w,
                library_icon[i].h, library_icon[i].on_click, NULL, NULL, NULL, 1, NULL, library_icon[i].tool_tip);
    }

    memset(LIB_VARS, 0, sizeof(LIB_VARS));
    for (i = 0; i < 8; i++) {
        current_library = i;
        LIB_VARS[i].current_sample_library = 3;
        LIB_VARS[i].item_text_list = TL_Create(256);
        LIB_VARS[i].item_listbox = LB_Create(LIB_VARS[i].item_text_list, ITEM_LIST_LOCATION[0].x,
                ITEM_LIST_LOCATION[0].y, FONT_SIZE_NORM, 10, 20, 80, 2201);
        LIB_VARS[i].item_listbox->nDispBase = -(LIB_VARS[i].item_listbox->nDispNum / 2) + 1;
        LIB_VARS[i].item_listbox->nOptions |= 0x700;
        if (current_library == 0 || current_library == 3 || current_library == 1 || current_library == 2
                || current_library == 4 || current_library == 5) {
            LIB_VARS[i].item_listbox->nOptions |= 0x800;
        }
        if (current_library == 0 || current_library == 3 || current_library == 1 || current_library == 2
                || current_library == 4) {
            LIB_VARS[i].item_listbox->nOptions |= 0x1000;
        }
        refresh_category_list();

        for (j = 0; j < 10; j++) {
            LB_EditOffset(LIB_VARS[i].item_listbox, j, ITEM_LIST_LOCATION[j].x - ITEM_LIST_LOCATION[0].x);
        }

        LB_ButtonInit(LIB_VARS[i].item_listbox, list_box_items_click, NULL, list_box_items_over, list_box_items_notover,
                list_box_items_click_accept, TOOL_TIP_0077);
    }

    set_default_library();

    library_force_mode_change = 1;
}
