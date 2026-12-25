// riffedit.c -- the riff editor: a grid with the 96 keys of the piano and the time, where notes are placed, and
// recorded while the riff plays The editor works on a copy of the riff (work_riff). Time is counted in 1/32 of a beat's
// quarter; riff_edit_zoom says how many rows of the grid a quarter has, and get_riff_zoom_multiplier() how many units a
// row is. riff_selection_mode: 0 nothing, 1 an area is being selected, 2 and 3 its ring menu opens, 5 an entry is
// chosen, 4 the notes over time are being edited, 6 the copied notes are being pasted. riffedit_play_mode: 1 the riff
// plays, 2 it is being recorded. note_pasting: 1 a new note is held, 2 the length of an old one changes.

#include "common.h"

static void OnZoomClick(BUTTON *pBtn);

int DEFAULT_NOTE_WIDTH = 14;
int DEFAULT_NOTE_HEIGHT = 14;
int user_instrument_count = 0;
int g_nReallyBadInstFix = 0;
GRID *riff_grid = NULL;
GRID *keyboard_grid = NULL;
GRID *octave_count_grid = NULL;
GRID *bar_count_grid = NULL;
int riff_edit_zoom = 4;
int riff_timing = 4;
int primed_editor = 0;
unsigned char instrument_list_alpha = 128;
int current_instrument_nr = 0;
int current_riff_nr = 0;
int current_track = 0;
int current_offset = 0;
int current_max_riff_length = 0;
int preview_sample_channel = 0;
int preview_sample_mode = 0;
int start_note_offset = 0;
int end_note_offset = 0;
int max_note_length_forw = 0;
int max_note_length_back = 0;
int start_note_key = 0;
int note_pasting = 0;
int existing_pasted_note = 0;
int riff_selection_mode = 0;
int riffedit_play_mode = 0;
int exit_riff_editor = 0;
int riff_editor_made_changes = 0;
PALETTE *instrument_palette = NULL;
short *fast_index = NULL;
COPY_BUFFER *riffedit_copy_buffer = NULL;
int parameters_mode = 0;
const int keyboard[12] = { 1, 0, 2, 0, -1, 1, 0, 2, 0, 2, 0, -1 };
static icondata_t g_RiffZoomIcons[2] = {
    { ICON_RIFFSCALEARROW_UP, -1, 185, 140, NULL, -1, 0, TOOL_TIP_0473 },
    { ICON_RIFFSCALEARROW_DOWN, -1, 185, 158, NULL, -1, 0, TOOL_TIP_0474 }
};
int note_length_changed = 0;
char current_instrument_name[128];
DOUGHNUT *sample_doughnut;
int delete_instrument_palette_index;
DOUGHNUT *riffedit_doughnut_area;
DOUGHNUT *riffedit_doughnut;
SPRITE_LIST *note_sprites;
NOTE undo_redo_default_note;
NOTE undo_redo_default_note2;
int doughnut_sample_lib_index;
static STRING_ITEM bar_count_string_list[6];
static STRING_ITEM octave_count_string_list[8];
int realtimestart;
int realtimeend;

/*
================
get_keyboard_grid
================
*/
GRID *get_keyboard_grid(void)
{
    return keyboard_grid;
}

/*
================
get_riff_grid
================
*/
GRID *get_riff_grid(void)
{
    return riff_grid;
}

/*
================
get_riff_zoom_multiplier
================
*/
int get_riff_zoom_multiplier(int riff_zoom)
{
    switch (riff_zoom) {
    case 1:
        return 32;
        break;
    case 2:
        return 16;
        break;
    case 4:
        return 8;
        break;
    case 8:
        return 4;
        break;
    case 16:
        return 2;
        break;
    case 32:
        return 1;
        break;
    }

    scePrintf("---------------- ILLEGAL ZOOM MODE ---------------------\n");
    return -1;
}

/*
================
get_smallest_zoom

The coarsest grid in which all notes start and end on a row
================
*/
int get_smallest_zoom(RIFF *pRiff)
{
    if (pRiff->nr_notes == 0) {
        return 1;
    } else {
        int i = 0;
        int nDiv16;
        int nDiv8;
        int nDiv4;
        int nDiv2;

        nDiv16 = 0;
        nDiv8 = 0;
        nDiv4 = 0;
        nDiv2 = 0;

        for (; i < pRiff->nr_notes; i++) {
            if ((short) (pRiff->notes[i].offset & 1) != 0) {
                return 32;
            } else if ((short) (note_ptr[pRiff->notes[i].note_nr]->length & 1) != 0) {
                return 32;
            }
            nDiv16 += (short) (pRiff->notes[i].offset & 3);
            nDiv8 += (short) (pRiff->notes[i].offset & 7);
            nDiv4 += (short) (pRiff->notes[i].offset & 0xF);
            nDiv2 += (short) (pRiff->notes[i].offset & 0x1F);

            nDiv16 += (short) (note_ptr[pRiff->notes[i].note_nr]->length & 3);
            nDiv8 += (short) (note_ptr[pRiff->notes[i].note_nr]->length & 7);
            nDiv4 += (short) (note_ptr[pRiff->notes[i].note_nr]->length & 0xF);
            nDiv2 += (short) (note_ptr[pRiff->notes[i].note_nr]->length & 0x1F);
        }

        if (nDiv16) {
            return 16;
        } else if (nDiv8) {
            return 8;
        } else if (nDiv4) {
            return 4;
        } else if (nDiv2) {
            return 2;
        } else {
            return 1;
        }
    }
}

/*
================
create_fast_index

For each row the first note that sounds there, so that drawing needn't search
================
*/
void create_fast_index(void)
{
    int i;
    int x;
    int size;
    int scale = get_riff_zoom_multiplier(riff_edit_zoom);

    if (fast_index) {
        free(fast_index);
        fast_index = NULL;
    }

    size = riff_edit_zoom * 4 * current_max_riff_length * riff_timing * 4;

    fast_index = memalign(64, size);

    memset(fast_index, 255, size);

    for (i = 0; i < work_riff->nr_notes; i++) {
        int fi;

        fi = work_riff->notes[i].offset / scale;
        for (x = fi; x < note_ptr[work_riff->notes[i].note_nr]->length / scale + fi; x++) {
            if (fast_index[x] == -1) {
                fast_index[x] = i;
            }
        }
    }
}

/*
================
keyboard_get_data

Colours a key of the piano. The one under the pointer is bright
================
*/
void keyboard_get_data(int key_nr, int offset, int width, int height, int screen_x, int screen_y, int sprite_nr,
        struct _grid_ *grid)
{
    int kb_key = *grid->pVScroll ? keyboard[11 - key_nr % 12] : keyboard[key_nr % 12];
    int column = -1;

    if (!IsQwertyActive()) {
        if (grid->overgrid.found == 1) {
            column = grid->overgrid.column;
        } else if (current_mode == 2 && riff_grid) {
            if (riff_grid->overgrid.found == 1) {
                column = riff_grid->overgrid.column;
            }
        }
    }
    if (kb_key) {
        if (key_nr != column) {
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = 80;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = 80;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = 80;
        } else {
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = g_pCurIconCol->r;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = g_pCurIconCol->g;
            grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = g_pCurIconCol->b;
        }
    } else if (key_nr != column) {
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = (int) (g_pCurIconCol->r * 0.3f);
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = (int) (g_pCurIconCol->g * 0.3f);
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = (int) (g_pCurIconCol->b * 0.3f);
    } else {
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.r = g_pCurIconCol->r;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.g = g_pCurIconCol->g;
        grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.b = g_pCurIconCol->b;
    }

    grid->sprite->sprite_set->sprite_list[sprite_nr].rgb.a = kb_key - 128;
}

/*
================
exit_riffedit

Puts the riff back into the song, or a new one into the track
================
*/
void exit_riffedit(void)
{
    int new_riff_nr;
    int new_riff = current_riff_nr == 0;

    if (work_riff->nr_notes > 0) {
        new_riff_nr = work_buffer_to_riff(current_riff_nr, new_riff);
        if (new_riff_nr != -1) {
            if (current_riff_nr) {
                song_replace_riff_nr(current_riff_nr, new_riff_nr);
            }

            if (new_riff_nr != current_riff_nr && current_riff_nr) {
                pasting_riff_nr = current_riff_nr;
            } else {
                update_song_data(new_riff_nr);

                paste_riff_in_track(new_riff_nr, current_offset, current_track);

                add_item_to_palette(riff_palette, riff_ptr[new_riff_nr]->riff_name, (void *) new_riff_nr);

                pasting_riff_nr = new_riff_nr;
            }
        } else {
            // nothing under this test in the release
        }
    } else {
        scePrintf("nr notes in riff %d\n", work_riff->nr_notes);
        song_replace_riff_nr(current_riff_nr, 0);
    }

    if (riffedit_copy_buffer) {
        destroy_copy_buffer(riffedit_copy_buffer);
        riffedit_copy_buffer = NULL;
    }

    refresh_palette_list();

    set_gamemode(trackedit_loop);
    modecontrol_change_mode(1);
    primed_editor = 0;
    update_grid(song_grid);
}

/*
================
play_preview_sample

Plays a note of an instrument outside the song
================
*/
void play_preview_sample(int key_nr, int instrument_nr)
{
    int ch = get_free_channel();
    int sample_nr;

    sample_nr = instrument_ptr[instrument_nr]->key_assign.sample_nr;
    if (ch == -1) {
        scePrintf("channel over-run!!!\n");
    } else {
        if (!sample_ptr[sample_nr].location) {
            return;
        }
        callback_demonote();
        memset(&channels[ch], 0, sizeof(channels[ch]));

        channels[ch].location = sample_ptr[sample_nr].location;
        channels[ch].loop_start = sample_ptr[sample_nr].loop_start;
        channels[ch].loop_end = sample_ptr[sample_nr].loop_end;
        channels[ch].length = sample_ptr[sample_nr].length;
        channels[ch].pitch = key_nr << 7;
        channels[ch].volumeL = 0x7FFF;
        channels[ch].volumeR = 0x7FFF;

        channels[ch].volume_envelope = instrument_ptr[instrument_nr]->volume_envelope;
        channels[ch].pan_envelope = instrument_ptr[instrument_nr]->pan_envelope;
        channels[ch].pitch_envelope = instrument_ptr[instrument_nr]->pitch_envelope;
        channels[ch].note_length = 0x80000000;

        channels[ch].mix_output[0] = instrument_ptr[instrument_nr]->effect_chain_nr_1;
        channels[ch].mix_output[1] = instrument_ptr[instrument_nr]->effect_chain_nr_2;
        channels[ch].mix_output[2] = 0;
        channels[ch].mix_output[3] = 0;

        channels[ch].output_levelL[0] = instrument_ptr[instrument_nr]->effect_chain_vol_1L;
        channels[ch].output_levelL[1] = instrument_ptr[instrument_nr]->effect_chain_vol_2L;
        channels[ch].output_levelL[2] = 0;
        channels[ch].output_levelL[3] = 0;

        channels[ch].output_levelR[0] = instrument_ptr[instrument_nr]->effect_chain_vol_1R;
        channels[ch].output_levelR[1] = instrument_ptr[instrument_nr]->effect_chain_vol_2R;
        channels[ch].output_levelR[2] = 0;
        channels[ch].output_levelR[3] = 0;

        if (sample_ptr[sample_nr].loop_start) {
            channels[ch].flags = 5;
        } else {
            channels[ch].flags = 4;
        }
        if (current_mode == 2) {
            channels[ch].position = default_note.sample_offset << 11;
        } else {
            channels[ch].position = 0;
        }
        initialise_sound_channel(ch);

        channel_play_flags[(ch & 0x20) >> 5] |= 1 << (ch & 0x1F);

        preview_sample_channel = ch;
        preview_sample_mode = 1;
    }
}

/*
================
stop_preview_sample
================
*/
void stop_preview_sample(void)
{
    stop_a_channel(preview_sample_channel);

    preview_sample_mode = 0;
}

/*
================
noteoff_preview_sample
================
*/
void noteoff_preview_sample(void)
{
    channels[preview_sample_channel].note_length = 1;

    channels[preview_sample_channel].flags = 0;

    preview_sample_mode = 0;
}

/*
================
process_selection
================
*/
void process_selection(GRID *grid)
{
    switch (riff_selection_mode) {
    case 0:
        grid->selection.selection_mode = 0;
        riff_grid->selection.sprite->nr_sprites = 0;
        break;
    case 1:
        {
            int row;
            int column;

            grid->selection.selection_mode = 1;

            if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    riff_grid->selection.row_end = row;
                    riff_grid->selection.column_end = column;

                    if (*controller1.OFFcancel_btn) {
                        riff_selection_mode = 0;
                        set_pointer_bounds_to_default();
                        *controller1.OFFcancel_btn = 0;
                    }

                    if (*controller1.OFFaction_btn) {
                        riff_selection_mode = 2;
                    }
                    process_doughnut_shortcut_keys(riffedit_doughnut_area);
                }
                update_grid(riff_grid);
            }
        }
        break;
    case 2:
        reset_doughnut(riffedit_doughnut_area);
        current_doughnut = riffedit_doughnut_area;
        riff_selection_mode = 3;
        break;
    case 3:
        if (process_doughnut(riffedit_doughnut_area) != -1) {
            riff_selection_mode = 5;
        }
        break;
    case 5:
        if (process_doughnut(riffedit_doughnut_area) == -2) {
            if (riffedit_doughnut_area->chosen_opt == 6) {
                riff_selection_mode = 1;
            } else if (riffedit_doughnut_area->chosen_opt == 0 || riffedit_doughnut_area->chosen_opt == 1) {
                riff_selection_mode = 6;
            } else if (riffedit_doughnut_area->chosen_opt == 5 || riffedit_doughnut_area->chosen_opt == 4) {
                riff_selection_mode = 4;
            } else {
                riff_selection_mode = 0;
            }
            if (riffedit_doughnut_area->chosen_opt != 4 && riffedit_doughnut_area->chosen_opt
                    && riffedit_doughnut_area->chosen_opt != 1) {
                set_pointer_bounds_to_default();
            }
            current_doughnut = NULL;
        }

        break;
    case 4:
        break;
    case 6:
        update_grid(riff_grid);
        if (*controller1.OFFcancel_btn) {
            *controller1.OFFcancel_btn = 0;
            riff_selection_mode = 0;
            set_pointer_bounds_to_default();
        }
        if (riffedit_copy_buffer->total_nr_items == 0) {
            riff_selection_mode = 0;
            set_pointer_bounds_to_default();
        }
        break;
    }
}

int playoffset = 0;

/*
================
riffedit_loop
================
*/
int riffedit_loop(void)
{
    switch (riffedit_play_mode) {
    case 2:
        return riffedit_record();
        break;
    default:
        return riffedit_normal();
        break;
    }
}

/*
================
riff_edit_accept_changes
================
*/
void riff_edit_accept_changes(void)
{
    if (riff_selection_mode == 0 || riff_selection_mode == 4) {
        if (primed_editor == 2 && current_mode == 2) {
            work_riff->modified = 1;
            callback_exit();
            exit_riff_editor = 1;
            exit_riffedit();
            reactivate_all_icons_but_savesess();
            parameters_note = NULL;
        }
    }
}

/*
================
riff_edit_reject_changes
================
*/
void riff_edit_reject_changes(void)
{
    parameters_note = NULL;

    callback_exit();
    exit_riff_editor = 1;

    set_gamemode(trackedit_loop);
    modecontrol_change_mode(1);
    primed_editor = 0;
    update_grid(song_grid);
    reactivate_all_icons_but_savesess();
}

/*
================
delete_the_fuckin_note

Deletes a note, and keeps it in the copy buffer for undo
================
*/
void delete_the_fuckin_note(int row, int column, int note_nr)
{
    row = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
    row = work_riff->notes[row].offset / get_riff_zoom_multiplier(riff_edit_zoom);
    comms_play_vag(1);

    reset_undo_buffer();
    undoredo_add_item(2, row, column, row, column, 1, 0, undo_redo_delete_riff_area, NULL, NULL, NULL);

    riff_grid->selection.row_start = row;
    riff_grid->selection.row_end = row;
    riff_grid->selection.column_start = column;
    riff_grid->selection.column_end = column;

    if (riffedit_copy_buffer) {
        destroy_copy_buffer(riffedit_copy_buffer);
    }
    riffedit_copy_buffer = create_copy_buffer(NULL, NULL);

    add_item_to_copy_buffer(riffedit_copy_buffer, 0, 0, note_nr);

    if (delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1) != -1) {
        riff_editor_made_changes = 1;

        update_grid(riff_grid);

        unuse_instrument(note_ptr[note_nr]->instrument);
        UnUseNote(note_nr);

        create_fast_index();

        parameters_note = NULL;
    }
}

/*
================
ScrollAndSync

Moves the grid, and the three beside it along with it
================
*/
static void ScrollAndSync(int x, int y)
{
    scroll_grid_position(riff_grid, x, y);

    keyboard_grid->last_x_scroll = riff_grid->last_x_scroll;
    keyboard_grid->x_pos = riff_grid->x_pos;
    keyboard_grid->changed = riff_grid->changed;
    keyboard_grid->scrolled = riff_grid->scrolled;
    octave_count_grid->last_x_scroll = riff_grid->last_x_scroll;
    octave_count_grid->x_pos = riff_grid->x_pos;
    octave_count_grid->changed = riff_grid->changed;
    octave_count_grid->scrolled = riff_grid->scrolled;
    bar_count_grid->last_y_scroll = riff_grid->last_y_scroll;
    bar_count_grid->y_pos = riff_grid->y_pos;
    bar_count_grid->changed = riff_grid->changed;
    bar_count_grid->scrolled = riff_grid->scrolled;

    update_grid_sprites(riff_grid, pointer.x, pointer.y);
    update_grid_sprites(keyboard_grid, pointer.x, pointer.y);
    update_grid_sprites(bar_count_grid, pointer.x, pointer.y);
    update_grid_sprites(octave_count_grid, pointer.x, pointer.y);
}

/*
================
riffedit_normal
================
*/
int riffedit_normal(void)
{
    int x = 0;
    int y = 0;
    int w = 0;
    int h;
    int column;
    int row;
    int doit;
    int cell_height;
    int riff_cell;
    int i;

    h = 0;
    column = 0;
    row = 0;
    doit = 0;
    cell_height = 0;
    riff_cell = 0;

    switch (riffedit_play_mode) {
    case 0:
        riff_grid->playline.on = 0;
        break;
    case 1:
        row = PS_get_riff_edit_play_position() / get_riff_zoom_multiplier(riff_edit_zoom);
        cell_height = riff_grid->columns->h + riff_grid->columns->spacing;
        riff_cell = row * cell_height;

        if (options.riff_scroll_v_h) {
            x = -riff_grid->y_pos;
            x += riff_cell - riff_grid->playline.start_row * cell_height;
        } else {
            riff_grid->y_pos = 0;
            y = riff_cell;
            y -= riff_grid->y_pos;
            y -= riff_grid->playline.start_row * cell_height;
        }
        riff_grid->playline.row = row;
        riff_grid->changed = 1;
        break;
    }

    prime_grid_scroll(riff_grid);
    prime_grid_scroll(keyboard_grid);
    prime_grid_scroll(bar_count_grid);
    prime_grid_scroll(octave_count_grid);

    edit_note_parameters_loop();

    if (message_active) {
        if (options.riff_scroll_v_h) {
            SWAP(x, y);
        }
        ScrollAndSync(x, y);
        return 0;
    }

    if (!current_doughnut && parameters_mode == 0) {
        if (over_grid(keyboard_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(bar_count_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(octave_count_grid, pointer.x >> 4, pointer.y >> 4) == 1
                || over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
            if (controller1.Left) {
                x = -(controller1.Left >> 4);
            }
            if (controller1.Right) {
                x = controller1.Right >> 4;
            }
            if (riffedit_play_mode == 0) {
                if (controller1.Up) {
                    y = -(controller1.Up >> 4);
                }
                if (controller1.Down) {
                    y = controller1.Down >> 4;
                }
            }
            if (options.riff_scroll_v_h) {
                SWAP(x, y);
            }
            primed_editor = 2;

            if (note_pasting) {
                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        if (end_note_offset != row) {
                            note_length_changed = 1;
                            end_note_offset = row;

                            if (start_note_offset < end_note_offset) {
                                if (max_note_length_forw - 1 + start_note_offset < end_note_offset) {
                                    end_note_offset = start_note_offset + (max_note_length_forw - 1);
                                }
                            } else if (note_pasting == 2) {
                                if (end_note_offset < start_note_offset) {
                                    end_note_offset = start_note_offset;
                                }
                            } else if (start_note_offset - (max_note_length_back - 1) > end_note_offset) {
                                end_note_offset = start_note_offset - (max_note_length_back - 1);
                            }

                            if (note_pasting == 2) {
                                if (end_note_offset - start_note_offset + 1 > 0) {
                                    note_ptr[work_riff->notes[existing_pasted_note].note_nr]->length = (end_note_offset
                                            - start_note_offset + 1) * get_riff_zoom_multiplier(riff_edit_zoom);
                                }
                            }
                            update_grid(riff_grid);
                            create_fast_index();
                        }
                    }
                }
            }
        } else {
            // nothing under this test in the release
        }

        for (i = 0; i < 2; i++) {
            Process_Button(g_RiffZoomIcons[i].pButton);
        }
        if (*controller1.OFFcancel_btn && message_active == 0 && riffedit_play_mode != 1) {
            if (riff_selection_mode == 0) {
                if (riff_editor_made_changes) {
                    Create_Message2(0, COMMIT_CHANGES_YES_NO, 1, 1, 1, riff_edit_accept_changes,
                            riff_edit_reject_changes);

                    *controller1.OFFcancel_btn = 0;
                    *controller1.ONcancel_btn = 0;
                } else {
                    pasting_riff_nr = current_riff_nr;
                    riff_edit_reject_changes();
                }
            }
        }

        if (riff_selection_mode == 0) {
            if (controller1.ONStart) {
                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        switch (riffedit_play_mode) {
                        case 0:
                            riffedit_play_mode = 1;
                            PS_set_loop(0);
                            PS_start_riff_edit_play(get_riff_zoom_multiplier(riff_edit_zoom) * row, -1);

                            riff_grid->playline.on = 1;
                            riff_grid->playline.r = g_pCurIconCol->r;
                            riff_grid->playline.g = g_pCurIconCol->g;
                            riff_grid->playline.b = g_pCurIconCol->b;
                            riff_grid->playline.a = 64;
                            riff_grid->playline.row = row;
                            {
                                int cell_height;

                                cell_height = riff_grid->columns->h + riff_grid->columns->spacing;
                                riff_grid->playline.start_row = row - riff_grid->y_pos / cell_height;
                                break;
                            }
                        case 1:
                            riffedit_play_mode = 0;
                            PS_stop_riff_edit_play();
                            riff_selection_mode = 0;
                            break;
                        default:
                            scePrintf("PROGRAM ERROR\n");
                            scePrintf("riffedit.c line %d\n", 983);
                            while (1) {
                            }
                            break;
                        }
                    }
                }
            } else {
                switch (riffedit_play_mode) {
                case 1:
                    if (PS_song_mode != 3) {
                        riffedit_play_mode = 0;
                    }
                    break;
                }
            }
        }
        if (*controller1.ONaccept_btn) {
            if (message_active == 0 && riff_selection_mode == 0) {
                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                            NULL, NULL)) {
                        i = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
                        if (i != -1 && primed_editor == 2) {
                            edit_note_parameters_init(work_riff->notes[i].note_nr, column,
                                    work_riff->notes[i].offset / get_riff_zoom_multiplier(riff_edit_zoom));
                            ToolTip_SetMode(2, 8);
                        }
                    }
                }
            }
        }

        if (*controller1.ONaction_btn) {
            if (riff_selection_mode == 0 || riff_selection_mode == 4) {
                if (current_instrument_nr) {
                    if (over_grid(keyboard_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                        if (grid_get_row_column_at_cursor(keyboard_grid, pointer.x, pointer.y, &row, &column, NULL,
                                NULL, NULL, NULL)) {
                            if (preview_sample_mode == 0) {
                                play_preview_sample(column, default_note.instrument);
                            }
                        }
                    }
                }

                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    doit = grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL,
                            NULL, NULL, NULL);

                    if (doit) {
                        int note_nr;

                        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);

                        if (note_nr == -1) {
                            if (current_instrument_nr) {
                                callback_startnote();
                                note_pasting = 1;
                                start_note_offset = row;
                                start_note_key = column;
                                max_note_length_forw = get_max_note_length(work_riff,
                                        get_riff_zoom_multiplier(riff_edit_zoom) * row, column)
                                        / get_riff_zoom_multiplier(riff_edit_zoom);
                                max_note_length_back = get_max_note_length_back(work_riff,
                                        get_riff_zoom_multiplier(riff_edit_zoom) * row, column)
                                        / get_riff_zoom_multiplier(riff_edit_zoom);
                            } else {
                                comms_play_vag(0);
                            }
                        } else {
                            NOTE new_note;
                            int note_index;
                            int old_note_nr;
                            int new_note_nr;
                            int head;

                            note_index = get_note_index(work_riff,
                                    get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
                            old_note_nr = work_riff->notes[note_index].note_nr;
                            new_note_nr = 0;

                            head = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
                            head = work_riff->notes[head].offset / get_riff_zoom_multiplier(riff_edit_zoom);

                            scePrintf("note already @ offset %d key %d\n", row, column);

                            reset_undo_buffer();
                            undoredo_add_item(2, head, column, note_nr, 0, 0, 0, undo_redo_resize_note,
                                    NULL, NULL, NULL);

                            memcpy(&undo_redo_default_note, note_ptr[note_nr], sizeof(undo_redo_default_note));

                            memcpy(&new_note, note_ptr[work_riff->notes[note_index].note_nr], sizeof(new_note));
                            new_note.length = -1;
                            new_note_nr = NewNote(&new_note);
                            note_ptr[new_note_nr]->length = note_ptr[old_note_nr]->length;

                            work_riff->notes[note_index].note_nr = new_note_nr;

                            callback_continuenote();
                            note_pasting = 2;
                            existing_pasted_note = note_index;
                            start_note_offset = work_riff->notes[note_index].offset
                                    / get_riff_zoom_multiplier(riff_edit_zoom);
                            start_note_key = note_ptr[work_riff->notes[note_index].note_nr]->key_nr;
                            end_note_offset = row;
                            max_note_length_forw = get_max_note_length(work_riff,
                                    get_riff_zoom_multiplier(riff_edit_zoom) * head, column)
                                    / get_riff_zoom_multiplier(riff_edit_zoom);
                            max_note_length_back = get_max_note_length_back(work_riff,
                                    get_riff_zoom_multiplier(riff_edit_zoom) * head, column)
                                    / get_riff_zoom_multiplier(riff_edit_zoom);
                        }

                        note_length_changed = 0;
                    }
                }
            } else if (riff_selection_mode == 6) {
                int cursor_offset;
                int cursor_track;

                grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &cursor_offset, &cursor_track, NULL,
                        NULL, NULL, NULL);
                if (*riff_grid->pVScroll) {
                    int nr_items;
                    int cb_width;
                    int cb_offset;
                    int cb_track;
                    int note_nr;

                    nr_items = get_copy_buffer_nr_items(riffedit_copy_buffer);
                    cb_width = 0;
                    for (i = 0; i < nr_items; i++) {
                        get_copy_buffer_item(riffedit_copy_buffer, i, &cb_offset, &cb_track, &note_nr);
                        cb_width = MAX(cb_track, cb_width);
                    }
                    cursor_track -= cb_width;
                }
                paste_area_riff(cursor_track, cursor_offset);
                update_grid(riff_grid);
            }
        }
        if (*controller1.OFFaction_btn) {
            NOTE note;
            int note_nr;

            if (preview_sample_mode == 1) {
                callback_endpreview();
                stop_preview_sample();
            }

            if (note_pasting == 2) {
                note_pasting = 0;
                callback_endnote(0, note_pasting);
                if (note_length_changed) {
                    riff_editor_made_changes = 1;
                    create_fast_index();
                    if (note_ptr[work_riff->notes[existing_pasted_note].note_nr]) {
                        PS_trigger_note(note_ptr[work_riff->notes[existing_pasted_note].note_nr], -1);
                    }
                }
                if (note_length_changed == 0) {
                    if (!current_doughnut) {
                        reset_doughnut(riffedit_doughnut);
                        current_doughnut = riffedit_doughnut;
                    }
                }
                work_riff->nr_bars = calculate_riff_nr_bars(work_riff);
            }

            if (note_pasting == 1) {
                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    doit = grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL,
                            NULL, NULL, NULL);

                    doit = !(doit == 0 || !callback_endnote(99, end_note_offset));
                    if (doit) {
                        int max_len;
                        int length;

                        note_pasting = 0;
                        end_note_offset = row;

                        if (start_note_offset < end_note_offset) {
                            if (start_note_offset + max_note_length_forw < end_note_offset) {
                                end_note_offset = start_note_offset + max_note_length_forw;
                            }
                        } else if (start_note_offset - (max_note_length_back - 1) > end_note_offset) {
                            end_note_offset = start_note_offset - (max_note_length_back - 1);
                        }

                        max_len = max_note_length_forw;
                        if (start_note_offset > end_note_offset) {
                            int temp;

                            temp = start_note_offset;
                            start_note_offset = end_note_offset;
                            end_note_offset = temp;
                            max_len = max_note_length_back;
                        }

                        length = end_note_offset - start_note_offset + 1;

                        if (length > max_len) {
                            length = max_len;
                        }

                        length *= get_riff_zoom_multiplier(riff_edit_zoom);

                        memset(&note, 0, sizeof(note));

                        note.instrument = default_note.instrument;
                        note.key_nr = start_note_key;
                        note.length = length;
                        note.volume = default_note.volume;
                        note.pitch_bend = default_note.pitch_bend;
                        note.mute = default_note.mute;
                        note.sample_offset = default_note.sample_offset;

                        note_nr = NewNote(&note);
                        if (note_nr == -1) {
                            // nothing under this test in the release
                        } else {
                            use_instrument(note.instrument);

                            PS_trigger_note(&note, -1);

                            if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * start_note_offset, note_nr)
                                    != -1) {
                                riff_editor_made_changes = 1;
                                tutpastenote();

                                UseNote(note_nr);

                                create_fast_index();
                            }

                            update_grid(riff_grid);
                        }

                        reset_undo_buffer();
                        undoredo_add_item(2, start_note_offset, column, start_note_offset, column, 0, 0,
                                undo_redo_delete_riff_area, NULL, NULL, NULL);

                        riff_grid->selection.row_start = start_note_offset;
                        riff_grid->selection.row_end = start_note_offset;
                        riff_grid->selection.column_start = column;
                        riff_grid->selection.column_end = column;
                        {
                            int note_nr;

                            if (riffedit_copy_buffer) {
                                destroy_copy_buffer(riffedit_copy_buffer);
                            }
                            riffedit_copy_buffer = create_copy_buffer(NULL, NULL);

                            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom)
                                    * start_note_offset, column, 0);
                            if (note_nr != -1) {
                                add_item_to_copy_buffer(riffedit_copy_buffer, 0, 0, note_nr);
                                riffedit_copy_buffer->items->paste_flag = 1;
                            }
                        }
                    } else {
                        callback_endnote(0, note_pasting);
                        note_pasting = 0;
                        update_grid(riff_grid);
                    }
                } else {
                    callback_endnote(0, note_pasting);
                    note_pasting = 0;
                    update_grid(riff_grid);
                }
            }
        }

        if (*controller1.ONdelete_btn) {
            if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                        NULL, NULL)) {
                    if (riff_selection_mode == 0) {
                        int note_nr;

                        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);

                        if (note_nr > 0) {
                            delete_the_fuckin_note(row, column, note_nr);
                        } else {
                            comms_play_vag(0);
                        }
                    } else if (riff_selection_mode == 1) {
                        riffedit_doughnut_area->option[0].action(2);
                        riffedit_doughnut_area->chosen_opt = 2;
                        set_pointer_bounds_to_default();
                    }
                }
            }
        }
        if (controller1.ONSelect) {
            if (riffedit_play_mode == 0) {
                if (over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4) == 1) {
                    if (riff_selection_mode == 1) {
                        riff_selection_mode = 0;
                        set_pointer_bounds_to_default();
                    } else if (riff_selection_mode == 0) {
                        if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL,
                                NULL, NULL)) {
                            reset_undo_buffer();
                            riff_selection_mode = 1;
                            riff_grid->selection.row_end = riff_grid->selection.row_start = row;
                            riff_grid->selection.column_end = riff_grid->selection.column_start = column;

                            set_pointer_bounds((riff_grid->x + 1) << 4, (riff_grid->y + 1) << 4,
                                    (riff_grid->x + riff_grid->w - 1) << 4, (riff_grid->y + riff_grid->h - 1) << 4);
                        }
                    }
                }
            }
        }
    }
    {
        char Buffer[8];
        unsigned int nColour;

        nColour = parameters_mode ? 48 : 128;

        nColour = instrument_list_alpha > nColour ? nColour : instrument_list_alpha;
        BF_IconGetSprite(g_RiffZoomIcons[0].nIdx)->rgb.a = nColour;
        BF_IconGetSprite(g_RiffZoomIcons[1].nIdx)->rgb.a = nColour;
        nColour = (nColour << 24) | 0xFFFFFF;

        switch (riff_edit_zoom) {
        case 1:
            sprintf(Buffer, "%d", 16);
            break;
        case 2:
            sprintf(Buffer, "%d", 32);
            break;
        case 4:
            sprintf(Buffer, "%d", 64);
            break;
        case 8:
            sprintf(Buffer, "%d", 128);
            break;
        case 16:
            sprintf(Buffer, "%d", 256);
            break;
        case 32:
            sprintf(Buffer, "%d", 512);
            break;
        }
        BF_FntPrintCentre(Buffer, 175, 213, 106, 1600, nColour, FONT_SIZE_NORM);
    }

    ScrollAndSync(x, y);

    if (!IsQwertyActive()) {
        process_selection(riff_grid);
    }

    if (riff_selection_mode == 0 || riff_selection_mode == 4) {
        if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL)) {
            int note_nr;

            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
            if (note_nr != -1) {
                process_doughnut_shortcut_keys(riffedit_doughnut);
            }
        }
    }

    if (current_doughnut == riffedit_doughnut) {
        if (process_doughnut(riffedit_doughnut) == -2) {
            current_doughnut = NULL;
        }
    }
    if (current_doughnut == sample_doughnut) {
        if (process_doughnut(sample_doughnut) == -2) {
            current_doughnut = NULL;
        }
    }
    if (!current_doughnut) {
        if (sample_doughnut->change_mode == 1) {
            onetext_t *text;

            sample_doughnut->change_mode = 0;

            text = LIB_VARS[current_library].over_text;

            if (LIB_VARS[current_library].library_mode == 1) {
                if (!LIB_VARS[current_library].palette_click_accept) {
                    scePrintf("No function for palette click accept\n");
                } else {
                    instrument_palette_click_action(text->Text, LIB_VARS[current_library].palette, text->nIdx);
                    prime_instrument_edit(current_instrument_nr);
                }
            }
        }
        if (riffedit_doughnut_area->change_mode == 1) {
            if (default_note.instrument && current_instrument_nr) {
                riffedit_doughnut_area->change_mode = 0;
                startrealtimerecord();
            } else {
                riffedit_doughnut_area->change_mode = 0;
                riffedit_play_mode = 0;
                riff_selection_mode = 0;
            }
        }
    }

    if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, NULL, NULL, &x, &y, &w, &h) == 1) {
        if (riff_grid->x_pos == riff_grid->snap_to_x && riff_grid->y_pos == riff_grid->snap_to_y) {
            check_gravity_point_manual(x - 27648, y - 28672, w, h);
        }
    }

    if (grid_get_row_column_at_cursor(keyboard_grid, pointer.x, pointer.y, &row, &column, &x, &y, &w, &h) == 1) {
        if (keyboard_grid->x_pos == keyboard_grid->snap_to_x && keyboard_grid->y_pos == keyboard_grid->snap_to_y) {
            if (options.riff_scroll_v_h) {
                if (keyboard[11 - column % 12] == 0) {
                    w -= 256;
                }
            } else {
                if (keyboard[column % 12] == 0) {
                    h -= 256;
                }
                if (column == keyboard_grid->nr_columns - 1) {
                    x -= 96;
                }
            }
            check_gravity_point_manual(x - 27648, y - 28672, w, h);
        }
    }

    if (g_nReallyBadInstFix) {
        g_nReallyBadInstFix--;
        BF_FntPrint("E", 10, 10, -1, 0x80FFFFFF, FONT_SIZE_NORM);
    }

    auto_chord_loop();
    not_loop();

    return 0;
}

/*
================
riff_init_draw
================
*/
void riff_init_draw(struct _grid_ *grid)
{
    note_sprites->nr_sprites = 0;
}

/*
================
riff_get_data

Draws the part of a note that is in a cell: 1 a note of one row, 2 its start, 3 its middle, 4 its end
================
*/
void riff_get_data(int cell_x, int cell_y, int width, int height, int screen_x, int screen_y, int sprite_nr,
        struct _grid_ *grid)
{
    int i;
    int t;
    int draw_note;
    int draw_category;
    int shift;
    int cb_height;
    int cb_width;
    int startx;
    int starty;
    INSTRUMENT *draw_instrument;
    char buffer[64];

    draw_note = 0;
    shift = 0;

    draw_instrument = NULL;

    if (options.riff_scroll_v_h) {
        cell_x = 95 - cell_x;
    }

    if (*grid->pVScroll) {
        t = screen_x;
        startx = grid->x + (screen_y - grid->y);
        starty = grid->y + (t - grid->x);
    } else {
        startx = screen_x;
        starty = screen_y;
    }
    cb_height = height;
    cb_width = width;

    switch (riff_edit_zoom) {
    case 1:
        shift = 5;
        break;
    case 2:
        shift = 4;
        break;
    case 4:
        shift = 3;
        break;
    case 8:
        shift = 2;
        break;
    case 16:
        shift = 1;
        break;
    case 32:
        shift = 0;
        break;
    }

    if (fast_index[cell_y] != -1) {
        int l = work_riff->nr_notes;

        for (i = fast_index[cell_y]; i < l; i++) {
            int key = note_ptr[work_riff->notes[i].note_nr]->key_nr;
            int start = work_riff->notes[i].offset >> shift;
            int length = note_ptr[work_riff->notes[i].note_nr]->length >> shift;
            int offset = cell_y;

            if (start > cell_y) {
                break;
            }

            if (key != cell_x) {
                continue;
            }

            if (start == offset) {
                if (length == 1) {
                    draw_note = 1;
                    draw_instrument = instrument_ptr[note_ptr[work_riff->notes[i].note_nr]->instrument];
                    break;
                } else {
                    draw_note = 2;
                    draw_instrument = instrument_ptr[note_ptr[work_riff->notes[i].note_nr]->instrument];
                    break;
                }

                continue;
            }
            if (offset > start && length - 1 + start > offset) {
                draw_note = 3;
                draw_instrument = instrument_ptr[note_ptr[work_riff->notes[i].note_nr]->instrument];
                break;
            } else if (offset == start + length - 1) {
                draw_note = 4;
                draw_instrument = instrument_ptr[note_ptr[work_riff->notes[i].note_nr]->instrument];
                break;
            }
        }
    }

    if (note_pasting == 1) {
        int max_len;
        int start;
        int end;
        int length;
        int offset;
        int temp;

        start = start_note_offset;
        end = end_note_offset;

        offset = cell_y;

        max_len = max_note_length_forw;
        if (start > end) {
            temp = start;
            start = end;
            end = temp;
            max_len = max_note_length_back;
        }

        length = end - start + 1;
        if (length > max_len) {
            length = max_len;
        }
        if (start_note_key == cell_x) {
            if (start == offset) {
                if (length == 1) {
                    draw_note = 1;
                    draw_instrument = instrument_ptr[default_note.instrument];
                } else {
                    draw_note = 2;
                    draw_instrument = instrument_ptr[default_note.instrument];
                }
            } else if (offset > start && length - 1 + start > offset) {
                draw_note = 3;
                draw_instrument = instrument_ptr[default_note.instrument];
            } else if (offset == start + length - 1) {
                draw_note = 4;
                draw_instrument = instrument_ptr[default_note.instrument];
            }
        }
    }
    if (draw_note && draw_instrument) {
        strcpy(buffer, draw_instrument->filename);
        strlwr(buffer);

        draw_category = 0;
        if (strstr(buffer, "/rhythm/")) {
            draw_category = 0;
        } else if (strstr(buffer, "/bass/")) {
            draw_category = 1;
        } else if (strstr(buffer, "/melody/")) {
            draw_category = 2;
        } else if (strstr(buffer, "/vocals/")) {
            draw_category = 3;
        }

        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.x = (startx << 4) + 27648;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.y = (starty << 4) + 28672;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.x = ((startx + width) << 4) + 27648;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.y = ((starty + height) << 4) + 28672;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.z = riff_grid->default_z_value + 2;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.z = riff_grid->default_z_value + 2;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.r = riff_colour[draw_category][0].r;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.g = riff_colour[draw_category][0].g;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.b = riff_colour[draw_category][0].b;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.a = 128;
        if (draw_note == 3 || draw_note == 2) {
            if (*grid->pVScroll) {
                note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.x += 32;
            } else {
                note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.y += 32;
            }
        }
        note_sprites->nr_sprites++;
    }
}

/*
================
draw_riff_copy_buffer
================
*/
void draw_riff_copy_buffer(void)
{
    int i;
    int nr_items;
    int pointer_column;
    int pointer_row;
    int ox;
    int oy;
    int ow;
    int ows;
    int oh;
    int ohs;
    int cb_offset;
    int cb_track;
    int cb_note_nr;
    int cb_width;
    int x;
    int y;
    int w;
    int h;
    int r;
    int g;
    int b;
    int a;
    int t;
    int dw;
    int dh;

    if (riff_selection_mode != 6) {
        return;
    }
    if (!over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4)) {
        return;
    }
    if (!grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &pointer_row, &pointer_column, NULL, NULL,
            NULL, NULL)) {
        return;
    }

    grid_get_screen_coordinates(riff_grid, pointer_row, pointer_column, &ox, &oy, &x, &y);
    ox = (ox - 27648) >> 4;
    oy = (oy - 28672) >> 4;
    ow = riff_grid->columns->w;
    oh = riff_grid->rows->h;
    ows = riff_grid->columns->spacing;
    ohs = riff_grid->rows->spacing;

    nr_items = get_copy_buffer_nr_items(riffedit_copy_buffer);

    cb_width = 0;
    for (i = 0; i < nr_items; i++) {
        get_copy_buffer_item(riffedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
        cb_width = MAX(cb_track, cb_width);
    }
    for (i = 0; i < nr_items; i++) {
        get_copy_buffer_item(riffedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
        cb_offset /= get_riff_zoom_multiplier(riff_edit_zoom);

        if (*riff_grid->pVScroll) {
            x = ox + (ow + ows) * cb_offset;
            y = oy + (cb_width - cb_track) * (oh + ohs);
        } else {
            x = ox + (ow + ows) * cb_track;
            y = oy + (oh + ohs) * cb_offset;
        }

        if (x > riff_grid->x + riff_grid->w) {
            continue;
        }
        if (y > riff_grid->y + riff_grid->h) {
            continue;
        }

        dw = 1;
        dh = note_ptr[cb_note_nr]->length / get_riff_zoom_multiplier(riff_edit_zoom);
        w = (ow + ows) * dw - ows;
        h = (oh + ohs) * dh - ohs;
        if (*riff_grid->pVScroll) {
            t = w;
            w = h;
            h = t;
        }

        r = 16;
        g = 16;
        b = 64;
        a = 64;

        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.x = (x << 4) + 27648;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.y = (y << 4) + 28672;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.x = ((x + w) << 4) + 27648;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.y = ((y + h) << 4) + 28672;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz1.z = riff_grid->default_z_value + 2;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].xyz2.z = riff_grid->default_z_value + 2;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.r = r;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.g = g;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.b = b;
        note_sprites->sprite_set->sprite_list[note_sprites->nr_sprites].rgb.a = a;
        note_sprites->nr_sprites++;
    }
}

/*
================
riff_render_data
================
*/
void riff_render_data(struct _grid_ *grid)
{
    draw_riff_copy_buffer();
    render_sprite_list(note_sprites);
}

/*
================
riffedit_rename_confirmed
================
*/
void riffedit_rename_confirmed(char *the_text)
{
    strcpy(work_riff->riff_name, the_text);
    riffedit_show_riff_name();
    riff_editor_made_changes = 1;
}

/*
================
riffedit_rename
================
*/
void riffedit_rename(BUTTON *btn)
{
    qwerty_slide_out();
    qwerty_set_text(work_riff->riff_name);
    qwerty_set_confirm_callback(riffedit_rename_confirmed);
    qwerty_set_max_chars(15);
}

/*
================
riffedit_show_riff_name
================
*/
void riffedit_show_riff_name(void)
{
    set_scroll_name(work_riff->riff_name);
    set_title_click_action(riffedit_rename);
}

/*
================
prime_riffedit

Opens the editor for a riff, or with riff_nr 0 for a new one
================
*/
void prime_riffedit(int riff_nr, int max_riff_length, int row, int column)
{
    int nr_rows = 0;
    int i;
    int nDims[2];

    current_riff_nr = riff_nr;
    current_offset = row;
    current_track = column;
    current_max_riff_length = max_riff_length;

    if (riff_nr) {
        if ((song_data.track[current_track].riff[current_offset] & 0xC000) != 0x8000) {
            for (i = current_offset; i >= 0; i--) {
                if ((song_data.track[current_track].riff[i] & 0xC000) == 0x8000) {
                    current_offset = i;
                    break;
                }
            }
        }
    }

    exit_riff_editor = 0;

    riff_to_work_buffer(riff_nr);

    riffedit_show_riff_name();

    if (riff_grid) {
        free_grid(riff_grid);
        riff_grid = NULL;
    }

    riff_edit_zoom = get_smallest_zoom(work_riff);
    create_fast_index();

    nr_rows = riff_edit_zoom * 4 * max_riff_length * riff_timing;

    riff_grid = create_grid(0, 0, 0, 0, nr_rows, 96, 92, 92, DEFAULT_NOTE_WIDTH, DEFAULT_NOTE_WIDTH, 700,
            &options.riff_scroll_v_h, "riffedit.c", 1860);

    if (options.riff_scroll_v_h) {
        riff_grid->x_pos = (DEFAULT_NOTE_WIDTH + 2) * 8;
    } else {
        riff_grid->x_pos = (DEFAULT_NOTE_WIDTH + 2) * 54;
    }
    riff_grids_setpos();

    if (riff_nr) {
        int cell_height = riff_grid->rows->h + riff_grid->rows->spacing;
        int cell_width = riff_grid->columns->h + riff_grid->columns->spacing;

        if (riff_ptr[riff_nr]->nr_notes > 0) {
            riff_grid->y_pos = cell_height * (riff_ptr[riff_nr]->notes[0].offset
                    / get_riff_zoom_multiplier(riff_edit_zoom));
            if (*riff_grid->pVScroll) {
                riff_grid->x_pos = cell_width * (96 - note_ptr[riff_ptr[riff_nr]->notes[0].note_nr]->key_nr);
                riff_grid->y_pos -= riff_grid->h / 2;
                riff_grid->y_pos = MAX(0, riff_grid->y_pos);
                riff_grid->x_pos -= riff_grid->w / 2;
                riff_grid->x_pos = MAX(0, riff_grid->x_pos);
            } else {
                riff_grid->x_pos = cell_width * note_ptr[riff_ptr[riff_nr]->notes[0].note_nr]->key_nr;
                riff_grid->y_pos -= riff_grid->h / 2;
                riff_grid->y_pos = MAX(0, riff_grid->y_pos);
                riff_grid->x_pos -= riff_grid->w / 2;
                riff_grid->x_pos = MAX(0, riff_grid->x_pos);
            }
        }
    }

    riff_grid->overgrid.update_if_changed = 1;
    riff_grid->overgrid.chain_grid = keyboard_grid;
    keyboard_grid->overgrid.chain_grid = riff_grid;

    riff_grid->initialise_data = riff_init_draw;
    riff_grid->get_data = riff_get_data;
    riff_grid->render_data = riff_render_data;
    riff_grid->snap_to_x = riff_grid->x_pos;
    keyboard_grid->snap_to_x = riff_grid->x_pos;

    for (i = 0; i < riff_grid->nr_rows; i++) {
        if (i % (riff_edit_zoom * 4) == 0) {
            riff_grid->rows[i].r = 0;
            riff_grid->rows[i].g = 0;
            riff_grid->rows[i].b = 0;
        } else {
            riff_grid->rows[i].r = 17;
            riff_grid->rows[i].g = 11;
            riff_grid->rows[i].b = 13;
        }
        riff_grid->rows[i].a = 64;
    }

    note_parameters_init();

    for (i = 0; i < 2; i++) {
        g_RiffZoomIcons[i].nIdx = BF_IconPrint(g_RiffZoomIcons[i].nIconOn, g_RiffZoomIcons[i].nPosX,
                g_RiffZoomIcons[i].nPosY, 1600, 0x80FFDF28, 0);

        BF_IconGetSize(g_RiffZoomIcons[i].nIconOn, nDims, &nDims[1]);
        g_RiffZoomIcons[i].pButton = Create_Button(g_RiffZoomIcons[i].nPosX, g_RiffZoomIcons[i].nPosY, nDims[0],
                nDims[1], OnZoomClick, NULL, NULL, NULL, 1, NULL, g_RiffZoomIcons[i].tooltip);
    }

    primed_editor = 1;

    modecontrol_change_mode(2);
    riff_editor_made_changes = 0;
}

static int bar_count_string_count = 0;

/*
================
bar_count_add_string
================
*/
void bar_count_add_string(int x, int y, char *s)
{
    if (x < 0 || x >= 641 || y < 0 || y >= 513) {
        return;
    }
    if (bar_count_string_count >= 6) {
        bar_count_string_count--;
    }
    memset(&bar_count_string_list[bar_count_string_count], 0, sizeof(bar_count_string_list[bar_count_string_count]));
    memcpy(bar_count_string_list[bar_count_string_count].string, s,
            sizeof(bar_count_string_list[bar_count_string_count].string));
    bar_count_string_list[bar_count_string_count].x = x;
    bar_count_string_list[bar_count_string_count].y = y;

    bar_count_string_count++;
}

/*
================
bar_count_reset_strings
================
*/
void bar_count_reset_strings(struct _grid_ *grid)
{
    bar_count_string_count = 0;
}

/*
================
bar_count_render_strings
================
*/
void bar_count_render_strings(struct _grid_ *grid)
{
    int i;

    BF_SetCachedPrint();

    for (i = 0; i < bar_count_string_count; i++) {
        BF_FntPrint(bar_count_string_list[i].string, bar_count_string_list[i].x + 2, bar_count_string_list[i].y,
                grid->default_z_value + 1, 0x80FFFFFF, FONT_SIZE_SMALLER);
    }

    BF_PrintCached();
}

/*
================
bar_count_numbers
================
*/
void bar_count_numbers(int cell_x, int cell_y, int cell_w, int cell_h, int physical_x, int physical_y, int sprite,
        struct _grid_ *grid)
{
    char s[8];
    int x;

    if (*grid->pVScroll) {
        x = grid->y + (physical_x - grid->x);
        physical_x = grid->x + (physical_y - grid->y);
        physical_y = x;

        sprintf(s, "%02d", cell_y + 1);
        bar_count_add_string(physical_x, physical_y, s);
    } else {
        x = (cell_y + 1) % 10;
        sprintf(s, "%01d", x);
        bar_count_add_string(physical_x, physical_y + 10, s);

        x = (cell_y + 1) / 10;
        sprintf(s, "%01d", x);
        bar_count_add_string(physical_x, physical_y, s);
    }
}

static int octave_count_string_count = 0;

/*
================
octave_count_add_string
================
*/
void octave_count_add_string(int x, int y, char *s)
{
    if (octave_count_string_count >= 8) {
        octave_count_string_count--;
    }
    memset(&octave_count_string_list[octave_count_string_count], 0,
            sizeof(octave_count_string_list[octave_count_string_count]));
    memcpy(octave_count_string_list[octave_count_string_count].string, s,
            sizeof(octave_count_string_list[octave_count_string_count].string));
    octave_count_string_list[octave_count_string_count].x = x;
    octave_count_string_list[octave_count_string_count].y = y;

    octave_count_string_count++;
}

/*
================
octave_count_reset_strings
================
*/
void octave_count_reset_strings(struct _grid_ *grid)
{
    octave_count_string_count = 0;
}

/*
================
octave_count_render_strings
================
*/
void octave_count_render_strings(struct _grid_ *grid)
{
    int i;

    BF_SetCachedPrint();

    for (i = 0; i < octave_count_string_count; i++) {
        BF_FntPrint(octave_count_string_list[i].string, octave_count_string_list[i].x + 1,
                octave_count_string_list[i].y - 3, grid->default_z_value + 1, 0x80FFFFFF, FONT_SIZE_SMALLER);
    }

    BF_PrintCached();
}

/*
================
octave_count_numbers
================
*/
void octave_count_numbers(int cell_x, int cell_y, int cell_w, int cell_h, int physical_x, int physical_y, int sprite,
        struct _grid_ *grid)
{
    char s[8];

    if (*grid->pVScroll) {
        int nTemp = grid->y + (physical_x - grid->x);

        physical_x = grid->x + (physical_y - grid->y);
        physical_y = nTemp;

        sprintf(s, "%01d", 8 - cell_x);
        octave_count_add_string(physical_x, physical_y, s);
    } else {
        sprintf(s, "%01d", cell_x + 1);
        octave_count_add_string(physical_x, physical_y, s);
    }
}

/*
================
octave_count_set_colours
================
*/
void octave_count_set_colours(GRID *grid)
{
    int i;

    grid->rows->a = 64;

    for (i = 0; i < grid->nr_columns; i++) {
        if (i & 1) {
            grid->columns[i].r = 0;
            grid->columns[i].g = 50;
            grid->columns[i].b = 0;
        } else {
            grid->columns[i].r = 10;
            grid->columns[i].g = 50;
            grid->columns[i].b = 10;
        }

        grid->columns[i].a = 64;
    }
}

/*
================
instrument_library_click_action
================
*/
void instrument_library_click_action(char *fullpath, char *name, int index)
{
    if (parameters_mode != 1 && parameters_mode != 4) {
        int instrument_nr;

        instrument_nr = load_instrument(fullpath, name);
        default_note.sample_offset = 0;
        if (instrument_nr < 0) {
            library_load_out_of_mem();
        } else {
            use_instrument(instrument_nr);
            current_instrument_nr = instrument_nr;
            default_note.instrument = current_instrument_nr;
            strncpy(current_instrument_name, name, 128);
        }
    }
}

/*
================
instrument_palette_click_action
================
*/
void instrument_palette_click_action(char *name, PALETTE *palette, int palette_index)
{
    if (parameters_mode != 1 && parameters_mode != 4) {
        int data_item;

        data_item = (int) get_palette_item_data(palette, palette_index);

        scePrintf("palette click action [%s]  [%d] data item [%d]\n", name, palette_index, data_item);

        strncpy(current_instrument_name, name, 128);

        current_instrument_nr = data_item;
        if (default_note.instrument != current_instrument_nr) {
            default_note.instrument = current_instrument_nr;
            default_note.sample_offset = 0;
        }
    }
}

/*
================
instrument_library_click_accept
================
*/
void instrument_library_click_accept(char *fullpath, char *name, int index)
{
    if (parameters_mode != 1 && parameters_mode != 4) {
        instrument_library_click_action(fullpath, name, index);

        prime_instrument_edit(current_instrument_nr);
    }
}

/*
================
instrument_palette_click_accept
================
*/
void instrument_palette_click_accept(char *name, PALETTE *palette, int palette_index)
{
    if (!current_doughnut && parameters_mode != 1 && parameters_mode != 4) {
        reset_doughnut(sample_doughnut);
        current_doughnut = sample_doughnut;
        doughnut_sample_lib_index = LIB_VARS[current_library].over_text->nIdx;
    }
}

/*
================
instrument_palette_delete_ok

Deletes an instrument, its notes in all riffs, and the riffs that are empty then
================
*/
void instrument_palette_delete_ok(void)
{
    int instrument_nr;
    int i;

    riff_editor_made_changes = 1;

    instrument_nr = (int) get_palette_item_data(instrument_palette, delete_instrument_palette_index);

    if (instrument_nr == current_instrument_nr) {
        current_instrument_nr = 0;
    }
    parameters_note = NULL;

    for (i = 0; i < 4096; i++) {
        if (note_ptr[i]) {
            if (note_ptr[i]->instrument == instrument_nr) {
                DeleteNote(i);
            }
        }
    }

    for (i = 0; i < 2048; i++) {
        if (riff_ptr[i]) {
            int x;

            for (x = 0; x < riff_ptr[i]->nr_notes; x++) {
                int note_nr = riff_ptr[i]->notes[x].note_nr;

                if (!note_ptr[note_nr]) {
                    if (delete_note_from_stored_riff(i, x) == -1) {
                        break;
                    } else {
                        x = -1;
                    }
                }
            }

            if (riff_ptr[i]->nr_notes == 0) {
                int palette_index;

                song_replace_riff_nr(i, 0);
                delete_riff(i, 1);

                palette_index = find_palette_item(riff_palette, (void *) i);
                remove_item_from_palette(riff_palette, palette_index);
            } else {
                riff_ptr[i]->nr_bars = calculate_riff_nr_bars(riff_ptr[i]);
            }
        }
    }

    for (i = 0; i < work_riff->nr_notes; i++) {
        if (!note_ptr[work_riff->notes[i].note_nr]) {
            if (delete_note_from_riff(i, -1, 0) == -1) {
                break;
            } else {
                i = -1;
            }
        }
    }

    update_grid(riff_grid);

    create_fast_index();

    Optimise_Instrument(instrument_nr);
}

/*
================
instrument_palette_delete
================
*/
void instrument_palette_delete(char *name, PALETTE *palette, int palette_index)
{
    if (parameters_mode != 1 && parameters_mode != 4) {
        delete_instrument_palette_index = palette_index;
        Create_Message2(0, DELETE_INSTRUMENT_ARE_YOU_SURE, 1, 1, 1, instrument_palette_delete_ok, NULL);
    }
}

/*
================
riffedit_mode_init
================
*/
int riffedit_mode_init(void)
{
    riffedit_init();
    return 0;
}

/*
================
riffedit_close
================
*/
int riffedit_close(void)
{
    int i;

    if (exit_riff_editor) {
        if (riff_grid) {
            free_grid(riff_grid);
            riff_grid = NULL;
        }
        if (fast_index) {
            free(fast_index);
            fast_index = NULL;
        }

        for (i = 0; i < 2; i++) {
            BF_IconUnPrint(&g_RiffZoomIcons[i].nIdx);
            Destroy_Button(g_RiffZoomIcons[i].pButton);
            g_RiffZoomIcons[i].pButton = NULL;
        }

        edit_note_parameters_switch_mode(current_parameter_mode, -1);
        note_parameters_destroy();
    }

    if (new_mode == 1) {
        trackedit_show_song_name();
    }
    return 0;
}

/*
================
riffedit_can_close
================
*/
int riffedit_can_close(void)
{
    int canclose = 1;

    if (riffedit_play_mode) {
        canclose = 0;
    }
    return canclose;
}

/*
================
riffedit_xyzaoffset
================
*/
int riffedit_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    int i;

    riff_grids_setpos();

    keyboard_grid->x += x;
    riff_grid->x += x;
    octave_count_grid->x += x;
    bar_count_grid->x += x;

    keyboard_grid->y += y;
    riff_grid->y += y;
    octave_count_grid->y += y;
    bar_count_grid->y += y;

    riff_grids_resize();

    instrument_list_alpha = alpha;

    for (i = 0; i < 2; i++) {
        BF_IconEditRGBA(g_RiffZoomIcons[i].nIdx, (alpha << 24) | 0xFFDF28);
    }
    return 1;
}

/*
================
buffer_increment_note_instance
================
*/
void buffer_increment_note_instance(int item_nr)
{
}

/*
================
buffer_decrement_note_instance
================
*/
void buffer_decrement_note_instance(int item_nr)
{
}

/*
================
undo_redo_resize_note
================
*/
int undo_redo_resize_note(int a, int b, int c, int d, int e, int f)
{
    NOTE temp_note;
    int note_nr;

    note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 1);
    undoredo_add_item(2, a, b, note_nr, 0, 0, 0, undo_redo_resize_note, NULL, NULL, NULL);

    memcpy(&temp_note, note_ptr[note_nr], sizeof(temp_note));
    delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 0);

    if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, c) != -1) {
        UseNote(c);
    }

    create_fast_index();
    memcpy(&undo_redo_default_note, &temp_note, sizeof(undo_redo_default_note));
    update_grid(riff_grid);
    return 0;
}

/*
================
undo_redo_UseNoteAsDefault
================
*/
int undo_redo_UseNoteAsDefault(int a, int b, int c, int d, int e, int f)
{
    undoredo_add_item(2, a, b == 0, 0, 0, 0, 0, undo_redo_UseNoteAsDefault, NULL, NULL, NULL);

    if (b) {
        memcpy(&default_note, &undo_redo_default_note, sizeof(default_note));
    } else {
        UseNoteAsDefault(c);
    }
    return 0;
}

/*
================
undo_redo_SetNoteToDefault
================
*/
int undo_redo_SetNoteToDefault(int a, int b, int c, int d, int e, int f)
{
    int note_nr;

    undoredo_add_item(2, a, b, c == 0, 0, 0, 0, undo_redo_SetNoteToDefault, NULL, NULL, NULL);

    if (c) {
        memcpy(&default_note, &undo_redo_default_note, sizeof(default_note));

        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 0);

        delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 1);
        note_nr = ChangeNoteProperties(&undo_redo_default_note2, note_nr);

        if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, note_nr) != -1) {
            create_fast_index();
        }
    } else {
        SetNoteToDefault();
        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 0);

        delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, b, 1);
        default_note.key_nr = undo_redo_default_note2.key_nr;
        default_note.length = undo_redo_default_note2.length;
        note_nr = ChangeNoteProperties(&default_note, note_nr);

        if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * a, note_nr) != -1) {
            create_fast_index();
        }
    }
    return 0;
}

/*
================
undo_redo_delete_riff_area
================
*/
int undo_redo_delete_riff_area(int a, int b, int c, int d, int e, int f)
{
    if (e) {
        paste_area_riff(b, a);
    } else {
        delete_area_riff(a, c, b, d, 1);
    }
    update_grid(riff_grid);

    notes_check_for_unused = 0;
    reset_undo_buffer();
    undoredo_add_item(2, a, b, c, d, e == 0, 0, undo_redo_delete_riff_area, NULL, NULL, NULL);

    notes_check_for_unused = 1;

    return 0;
}

/*
================
delete_area_riff

Deletes the notes of an area. With paste_undo only those that the last pasting has added
================
*/
void delete_area_riff(int row_start, int row_end, int column_start, int column_end, int paste_undo)
{
    int col;
    int row;
    int note_nr;

    if (paste_undo == 0) {
        int found = 0;

        for (row = row_start; row <= row_end; row++) {
            for (col = column_start; col <= column_end; col++) {
                note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
                if (note_nr > 0) {
                    row_start = row;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }

        found = 0;
        for (col = column_start; col <= column_end; col++) {
            for (row = row_start; row <= row_end; row++) {
                note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
                if (note_nr > 0) {
                    column_start = col;
                    found = 1;
                    break;
                }
            }

            if (found) {
                break;
            }
        }
    }
    notes_check_for_unused = 0;
    reset_undo_buffer();
    undoredo_add_item(2, row_start, column_start, row_end, column_end, 1, 0, undo_redo_delete_riff_area,
            NULL, NULL, NULL);

    notes_check_for_unused = 1;

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
            if (note_nr != -1) {
                int delete_it = 1;

                if (paste_undo) {
                    int i;
                    int nr_items;

                    nr_items = get_copy_buffer_nr_items(riffedit_copy_buffer);
                    delete_it = 0;

                    for (i = 0; i < nr_items; i++) {
                        int cb_offset;
                        int cb_track;
                        int cb_note_nr;

                        get_copy_buffer_item(riffedit_copy_buffer, i, &cb_offset, &cb_track, &cb_note_nr);
                        if (cb_offset / get_riff_zoom_multiplier(riff_edit_zoom) + row_start == row
                                && column_start + cb_track == col) {
                            if (riffedit_copy_buffer->items[i].paste_flag == 1) {
                                delete_it = 1;
                            }
                            break;
                        }
                    }
                }
                if (delete_it) {
                    if (delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0) != -1) {
                        riff_editor_made_changes = 1;
                        UnUseNote(note_nr);
                    }
                }
            }
        }
    }
    create_fast_index();
}

/*
================
copy_area_riff

Copies the notes of an area. Empty rows and columns in front are left out
================
*/
void copy_area_riff(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int note_nr;
    int mult;
    int found;

    if (riffedit_copy_buffer) {
        destroy_copy_buffer(riffedit_copy_buffer);
    }
    riffedit_copy_buffer = create_copy_buffer(buffer_increment_note_instance, buffer_decrement_note_instance);

    found = 0;
    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
            if (note_nr > 0) {
                row_start = row;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    found = 0;
    for (col = column_start; col <= column_end; col++) {
        for (row = row_start; row <= row_end; row++) {
            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
            if (note_nr > 0) {
                column_start = col;
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }
    }

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 0);
            if (note_nr != -1) {
                mult = get_riff_zoom_multiplier(riff_edit_zoom);
                add_item_to_copy_buffer(riffedit_copy_buffer, (row - row_start) * mult, col - column_start, note_nr);
            }
        }
    }
}

/*
================
paste_area_riff
================
*/
void paste_area_riff(int col, int row)
{
    int cb_offset;
    int cb_track;
    int note_nr;
    int i;
    int nr_items;
    int column_end;
    int row_end;

    nr_items = get_copy_buffer_nr_items(riffedit_copy_buffer);

    column_end = col + abs(riff_grid->selection.column_start - riff_grid->selection.column_end);
    row_end = row + abs(riff_grid->selection.row_start - riff_grid->selection.row_end);
    notes_check_for_unused = 0;
    reset_undo_buffer();
    undoredo_add_item(2, row, col, row_end, column_end, 0, 1, undo_redo_delete_riff_area, NULL, NULL, NULL);

    notes_check_for_unused = 1;

    callback_pasteriffblock();

    for (i = 0; i < nr_items; i++) {
        NOTE note;

        get_copy_buffer_item(riffedit_copy_buffer, i, &cb_offset, &cb_track, &note_nr);

        memset(&note, 0, sizeof(note));

        note.instrument = note_ptr[note_nr]->instrument;
        note.key_nr = cb_track + col;
        note.length = note_ptr[note_nr]->length;
        note.volume = note_ptr[note_nr]->volume;
        note.pitch_bend = note_ptr[note_nr]->pitch_bend;
        note.mute = note_ptr[note_nr]->mute;
        note.sample_offset = note_ptr[note_nr]->sample_offset;

        note_nr = NewNote(&note);
        if (note_nr == -1) {
            continue;
        }
        {
            int offs;
            int create_index;

            create_index = 0;

            use_instrument(note.instrument);

            offs = cb_offset + get_riff_zoom_multiplier(riff_edit_zoom) * row;

            if (note_ptr[note_nr]->length + offs <= current_max_riff_length * PS_notes_per_bar * 32) {
                if (add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row + cb_offset, note_nr) != -1) {
                    riffedit_copy_buffer->items[i].paste_flag = 1;
                    riff_editor_made_changes = 1;
                    tutpastenote();

                    UseNote(note_nr);

                    create_index = 1;
                } else {
                    riffedit_copy_buffer->items[i].paste_flag = 0;
                }
            } else {
                riffedit_copy_buffer->items[i].paste_flag = 0;
            }
            if (create_index) {
                create_fast_index();
            }
        }
    }
}

/*
================
doughnut_instrument_action

The ring menu of an instrument: 0 edit, 1 make a copy with a new number behind #, 2 use the current instrument instead
================
*/
void doughnut_instrument_action(int action_nr)
{
    switch (action_nr) {
    case 0:
        sample_doughnut->change_mode = 1;
        break;
    case 1:
        {
            int old_instrument_nr = (int) get_palette_item_data(LIB_VARS[current_library].palette,
                    doughnut_sample_lib_index);

            if (LIB_VARS[current_library].library_mode != 1) {
                break;
            }
            if (instrument_ptr[old_instrument_nr]) {
                int instrument_nr = clone_instrument(old_instrument_nr);

                if (instrument_nr > 0) {
                    char s[64];
                    char *hash_pos;

                    hash_pos = strrchr(instrument_ptr[instrument_nr]->name, '#');

                    if (hash_pos) {
                        *hash_pos = '\0';
                        sprintf(s, "%s#%d", instrument_ptr[instrument_nr]->name, ++user_instrument_count);
                    } else {
                        int nMaxLen = 11;

                        if (nMaxLen < strlen(instrument_ptr[instrument_nr]->name)) {
                            char name_i[32];

                            strcpy(name_i, instrument_ptr[instrument_nr]->name);
                            name_i[nMaxLen] = '\0';
                            sprintf(s, "%s#%d", name_i, ++user_instrument_count);
                        } else {
                            sprintf(s, "%s#%d", instrument_ptr[instrument_nr]->name, ++user_instrument_count);
                        }
                    }
                    memset(instrument_ptr[instrument_nr]->name, 0, sizeof(instrument_ptr[instrument_nr]->name));
                    strncpy(instrument_ptr[instrument_nr]->name, s, 31);
                    add_item_to_palette(instrument_palette, instrument_ptr[instrument_nr]->name,
                            (void *) instrument_nr);
                }
            }
        }
        break;
    case 2:
        {
            int i;
            int old_instrument_nr;

            old_instrument_nr = (int) get_palette_item_data(LIB_VARS[current_library].palette,
                    doughnut_sample_lib_index);
            if (current_instrument_nr) {
                for (i = 0; i < 4096; i++) {
                    if (note_ptr[i]) {
                        if (note_ptr[i]->instrument == old_instrument_nr) {
                            note_ptr[i]->instrument = current_instrument_nr;
                        }
                    }
                }
            }

            check_sample_lengths();
        }
        break;
    }
}

/*
================
doughnut_area_action

The ring menu of an area: 0 copy, 1 cut, 2 delete, 3 change the notes' parameters, 4 the notes over time, 5 record
================
*/
void doughnut_area_action(int action_nr)
{
    int column_start;
    int column_end;
    int row_start;
    int row_end;

    column_start = MIN(riff_grid->selection.column_end, riff_grid->selection.column_start);
    column_end = MAX(riff_grid->selection.column_end, riff_grid->selection.column_start);
    row_start = MIN(riff_grid->selection.row_end, riff_grid->selection.row_start);
    row_end = MAX(riff_grid->selection.row_end, riff_grid->selection.row_start);

    switch (action_nr) {
    case 0:
        copy_area_riff(row_start, row_end, column_start, column_end);

        riff_grid->selection.selection_mode = 4;
        riff_grid->selection.sprite->nr_sprites = 0;
        riff_selection_mode = 6;
        break;
    case 1:
        if (riffedit_copy_buffer) {
            destroy_copy_buffer(riffedit_copy_buffer);
        }
        riffedit_copy_buffer = create_copy_buffer(buffer_increment_note_instance, buffer_decrement_note_instance);

        copy_area_riff(row_start, row_end, column_start, column_end);
        delete_area_riff(row_start, row_end, column_start, column_end, 0);

        update_grid(riff_grid);
        create_fast_index();

        riff_grid->selection.selection_mode = 4;
        riff_grid->selection.sprite->nr_sprites = 0;
        riff_selection_mode = 6;
        break;
    case 2:
        copy_area_riff(row_start, row_end, column_start, column_end);
        delete_area_riff(row_start, row_end, column_start, column_end, 0);

        update_grid(riff_grid);
        create_fast_index();

        riff_grid->selection.selection_mode = 0;
        riff_grid->selection.sprite->nr_sprites = 0;
        riff_selection_mode = 0;
        break;
    case 3:
        edit_note_parameters_area_init();
        break;
    case 4:
        not_init(column_start, row_start, column_end, row_end);
        riff_selection_mode = 4;
        break;
    case 5:
        reset_undo_buffer();

        riffedit_doughnut_area->change_mode = 1;
        break;
    }
}

/*
================
doughnut_action

The ring menu of a note: 0 move, 1 give it the parameters for new notes, 2 delete, 3 take its parameters for new notes,
4 change its parameters, 5 make a chord
================
*/
void doughnut_action(int action_nr)
{
    int i;
    int row;
    int col;
    int note_nr;

    if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
        note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
    }
    if (note_nr != -1) {
        switch (action_nr) {
        case 0:
            if (riffedit_copy_buffer) {
                destroy_copy_buffer(riffedit_copy_buffer);
            }
            riffedit_copy_buffer = create_copy_buffer(buffer_increment_note_instance, buffer_decrement_note_instance);

            grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL);
            row = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
            row = work_riff->notes[row].offset / get_riff_zoom_multiplier(riff_edit_zoom);

            copy_area_riff(row, row, col, col);
            delete_area_riff(row, row, col, col, 0);

            update_grid(riff_grid);
            create_fast_index();

            riff_grid->selection.selection_mode = 4;
            riff_grid->selection.sprite->nr_sprites = 0;
            riff_selection_mode = 6;

            parameters_note = NULL;
            break;
        case 1:
            grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL);
            row = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
            row = work_riff->notes[row].offset / get_riff_zoom_multiplier(riff_edit_zoom);
            reset_undo_buffer();
            undoredo_add_item(2, row, col, 1, 0, 0, 0, undo_redo_SetNoteToDefault, NULL, NULL, NULL);

            memcpy(&undo_redo_default_note, &default_note, sizeof(undo_redo_default_note));
            SetNoteToDefault();

            note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
            memcpy(&undo_redo_default_note2, note_ptr[note_nr], sizeof(undo_redo_default_note2));

            delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
            default_note.key_nr = undo_redo_default_note2.key_nr;
            default_note.length = undo_redo_default_note2.length;
            note_nr = ChangeNoteProperties(&default_note, note_nr);

            add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, note_nr);
            create_fast_index();
            break;
        case 2:
            if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
                note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
                if (note_nr > 0) {
                    delete_the_fuckin_note(row, col, note_nr);
                }
            }
            break;
        case 3:
            if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
                note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
                if (note_nr > 0) {
                    reset_undo_buffer();
                    undoredo_add_item(2, note_nr, 1, 0, 0, 0, 0, undo_redo_UseNoteAsDefault, NULL, NULL, NULL);

                    memcpy(&undo_redo_default_note, &default_note, sizeof(undo_redo_default_note));
                    UseNoteAsDefault(note_nr);
                }
            }
            break;
        case 4:
            if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
                i = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
                if (i != -1) {
                    edit_note_parameters_init(work_riff->notes[i].note_nr, col,
                            work_riff->notes[i].offset / get_riff_zoom_multiplier(riff_edit_zoom));
                }
            }
            break;
        case 5:
            if (grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
                i = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, col, 1);
                if (i != -1) {
                    auto_chord_init(work_riff->notes[i].note_nr, col,
                            work_riff->notes[i].offset / get_riff_zoom_multiplier(riff_edit_zoom));
                }
            }
            break;
        }
    }
}

/*
================
riffedit_init
================
*/
void riffedit_init(void)
{
    int i;

    keyboard_grid = create_grid(226, 94, 372, 38, 1, 96, 1, 48, DEFAULT_NOTE_WIDTH, 25, 1159, &options.riff_scroll_v_h,
            "riffedit.c", 3075);

    keyboard_grid->precidence = 1;
    keyboard_grid->rows->r = 0;
    keyboard_grid->rows->g = 0;
    keyboard_grid->rows->b = 0;
    keyboard_grid->overgrid.update_if_changed = 1;
    keyboard_grid->get_data = keyboard_get_data;
    keyboard_grid->bDrawMainSpr = 0;

    riff_grid = create_grid(0, 0, 0, 0, 1792, 96, DEFAULT_NOTE_WIDTH, 34, DEFAULT_NOTE_WIDTH, DEFAULT_NOTE_WIDTH, 700,
            &options.riff_scroll_v_h, "riffedit.c", 3088);

    riff_grid->x_pos = (DEFAULT_NOTE_WIDTH + 2) * 8;
    riff_grid->snap_to_x = riff_grid->x_pos;
    keyboard_grid->snap_to_x = riff_grid->x_pos;
    riff_grid->overgrid.update_if_changed = 1;
    riff_grid->initialise_data = riff_init_draw;
    riff_grid->get_data = riff_get_data;
    riff_grid->render_data = riff_render_data;

    keyboard_grid->overgrid.chain_grid = riff_grid;
    riff_grid->overgrid.chain_grid = keyboard_grid;

    bar_count_grid = create_grid(0, 0, 0, 0, 16, 1, 3, 1, 12, (DEFAULT_NOTE_WIDTH + 2) * PS_get_notes_per_bar() - 2,
            700, &options.riff_scroll_v_h, "riffedit.c", 3106);

    bar_count_grid->initialise_data = bar_count_reset_strings;
    bar_count_grid->get_data = bar_count_numbers;
    bar_count_grid->render_data = bar_count_render_strings;
    bar_count_grid->columns->r = 30;
    bar_count_grid->columns->g = 30;
    bar_count_grid->columns->b = 30;
    bar_count_grid->columns->a = 64;
    for (i = 0; i < 16; i++) {
        if (i & 1) {
            bar_count_grid->rows[i].r = 0;
            bar_count_grid->rows[i].g = 0;
            bar_count_grid->rows[i].b = 100;
        } else {
            bar_count_grid->rows[i].r = 30;
            bar_count_grid->rows[i].g = 30;
            bar_count_grid->rows[i].b = 100;
        }

        bar_count_grid->rows[i].a = 64;
    }

    octave_count_grid = create_grid(226, 82, 372, 12, 1, 8, 1, 3, (DEFAULT_NOTE_WIDTH + 2) * 12 - 2, 8, 1159,
            &options.riff_scroll_v_h, "riffedit.c", 3140);

    octave_count_grid->initialise_data = octave_count_reset_strings;
    octave_count_grid->get_data = octave_count_numbers;
    octave_count_grid->render_data = octave_count_render_strings;
    octave_count_set_colours(octave_count_grid);

    instrument_palette = create_palette();
    set_library_palette(1, instrument_palette);
    set_library_click_action(1, instrument_library_click_action);
    set_palette_click_action(1, instrument_palette_click_action);
    set_library_click_accept(1, instrument_library_click_accept);
    set_palette_click_accept(1, instrument_palette_click_accept);
    set_palette_delete_action(1, instrument_palette_delete);

    if (riffedit_copy_buffer) {
        destroy_copy_buffer(riffedit_copy_buffer);
    }
    riffedit_copy_buffer = create_copy_buffer(buffer_increment_note_instance, buffer_decrement_note_instance);

    note_sprites = create_sprite_list(8648, DEFAULT_NOTE_WIDTH, DEFAULT_NOTE_HEIGHT);

    current_doughnut = NULL;
    riffedit_doughnut_area = create_doughnut6(ICON_DONUT_COPY, doughnut_area_action, ICON_DONUT_CUT,
            doughnut_area_action, ICON_DONUT_DELETE, doughnut_area_action, ICON_DONUT_EDIT_NOTE_PARAMS,
            doughnut_area_action, ICON_DONUT_TIME_BASED_EFFECTS, doughnut_area_action, ICON_DONUT_REALTIME_RECORD,
            doughnut_area_action);

    riffedit_doughnut = create_doughnut6(ICON_DONUT_MOVE, doughnut_action, ICON_DONUT_ACCEPT, doughnut_action,
            ICON_DONUT_DELETE, doughnut_action, ICON_DONUT_DEF_NOTE_PARAMS, doughnut_action,
            ICON_DONUT_EDIT_NOTE_PARAMS, doughnut_action, ICON_DONUT_AUTOCHORD, doughnut_action);

    sample_doughnut = create_doughnut6(ICON_DONUT_EDIT_INSTRUMENT, doughnut_instrument_action,
            ICON_DONUT_CLONE_INSTRUMENT, doughnut_instrument_action, ICON_DONUT_REPLACE_INSTRUMENT,
            doughnut_instrument_action, 0, doughnut_instrument_action, 0, doughnut_instrument_action, 0,
            doughnut_instrument_action);

    initialise_envelope_edit();
    note_parameters_keyboard_init();
}

/*
================
startrealtimerecord
================
*/
void startrealtimerecord(void)
{
    int row;
    int endrow;
    int zoom;

    realtimestart = riff_grid->selection.row_start;
    realtimeend = riff_grid->selection.row_end;

    riffedit_play_mode = 2;

    switch (riff_edit_zoom) {
    case 1:
        zoom = 32;
        break;
    case 2:
        zoom = 16;
        break;
    case 4:
        zoom = 8;
        break;
    case 8:
        zoom = 4;
        break;
    case 16:
        zoom = 2;
        break;
    case 32:
        zoom = 1;
        break;
    }
    row = riff_grid->selection.row_start * zoom;
    endrow = riff_grid->selection.row_end * zoom;

    if (row > endrow) {
        SWAP(row, endrow);
    }
    endrow++;
    PS_set_loop(1);
    PS_start_riff_edit_play(row, endrow);

    riff_grid->playline.on = 1;
    riff_grid->playline.r = 255;
    riff_grid->playline.g = 255;
    riff_grid->playline.b = 255;
    riff_grid->playline.a = 92;
    riff_grid->playline.row = row;
    riff_grid->playline.start_row = 0;

    set_pointer_bounds_to_default();
    riff_grid->selection.selection_mode = 0;
    riff_grid->selection.sprite->nr_sprites = 0;
}

/*
================
record_position
================
*/
void record_position(int *row, int *column)
{
    *row = (PS_get_riff_edit_play_position() * riff_edit_zoom) >> 5;
    grid_get_row_column_at_cursor(keyboard_grid, pointer.x, pointer.y, NULL, column, NULL, NULL, NULL, NULL);
}

/*
================
record_stop

Ends the note that is being recorded and adds it to the riff
================
*/
void record_stop(void)
{
    int row;
    int column;
    int length;
    int max_len;
    NOTE note;
    int note_nr;
    int j;

    scePrintf("record_stop():entry\n");
    if (note_pasting == 0) {
        return;
    }
    if (preview_sample_mode == 1) {
        stop_preview_sample();
    }
    if (note_pasting != 1) {
        scePrintf("Stuff went wrong!!\n");
        scePrintf("riffedit.c line %d\n", 3273);
        while (1) {
        }
        note_pasting = 0;
    }
    record_position(&row, &column);

    note_pasting = 0;
    end_note_offset = row;

    if (start_note_offset < end_note_offset) {
        if (start_note_offset + max_note_length_forw < end_note_offset) {
            end_note_offset = start_note_offset + max_note_length_forw;
        }
    } else if (start_note_offset - (max_note_length_back - 1) > end_note_offset) {
        end_note_offset = start_note_offset - (max_note_length_back - 1);
    }

    max_len = max_note_length_forw;
    if (start_note_offset > end_note_offset) {
        int temp;

        temp = start_note_offset;
        start_note_offset = end_note_offset;
        end_note_offset = temp;
        max_len = max_note_length_back;
    }

    length = end_note_offset - start_note_offset + 1;

    if (length > max_len) {
        length = max_len;
    }

    length *= get_riff_zoom_multiplier(riff_edit_zoom);

    memset(&note, 0, sizeof(note));

    note.instrument = default_note.instrument;
    note.key_nr = start_note_key;
    note.length = length;
    note.volume = default_note.volume;
    note.pitch_bend = default_note.pitch_bend;
    note.mute = default_note.mute;

    note_nr = NewNote(&note);
    if (note_nr == -1) {
        return;
    }

    use_instrument(note.instrument);

    DI2();
    j = add_note_to_riff(get_riff_zoom_multiplier(riff_edit_zoom) * start_note_offset, note_nr);
    EI2();
    if (j != -1) {
        riff_editor_made_changes = 1;
        UseNote(note_nr);
        create_fast_index();
    }
    update_grid(riff_grid);
}

/*
================
record_startnote
================
*/
void record_startnote(void)
{
    int column;
    int row;

    record_position(&row, &column);

    play_preview_sample(column, default_note.instrument);
    note_pasting = 1;
    start_note_offset = row;
    start_note_key = column;
    max_note_length_forw = get_max_note_length(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column)
            / get_riff_zoom_multiplier(riff_edit_zoom);
    max_note_length_back = get_max_note_length_back(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column)
            / get_riff_zoom_multiplier(riff_edit_zoom);
}

/*
================
riffedit_record

Recording: the riff plays and goes round, and the keys under the pointer add notes
================
*/
int riffedit_record(void)
{
    int x = 0;
    int y = 0;
    int column = 0;
    int row = 0;
    int cell_height = 0;
    int riff_cell;
    int gx1;
    int gy1;
    int gx2;
    int gy2;

    riff_cell = 0;
    gx1 = keyboard_grid->x << 4;
    gy1 = keyboard_grid->y << 4;
    gx2 = (keyboard_grid->x + keyboard_grid->w) << 4;
    gy2 = (keyboard_grid->y + keyboard_grid->h) << 4;

    if (note_pasting == 2) {
        scePrintf("Stuff went wrong!!\n");
        scePrintf("riffedit.c line %d\n", 3412);
        while (1) {
        }
    }
    if (current_doughnut) {
        if (process_doughnut(current_doughnut) == -2) {
            current_doughnut = NULL;
        }
        return 0;
    }

    if (pointer.x >= gx2) {
        pointer.x = gx2 - 1;
    }
    if (pointer.x <= gx1) {
        pointer.x = gx1 + 1;
    }
    if (pointer.y >= gy2) {
        pointer.y = gy2 - 1;
    }
    if (pointer.y <= gy1) {
        pointer.y = gy1 + 1;
    }
    record_position(&row, &column);

    x = y = 0;
    cell_height = riff_grid->columns->h + riff_grid->columns->spacing;
    riff_cell = row * cell_height;
    y = -riff_grid->y_pos;
    y += riff_cell - riff_grid->playline.start_row * cell_height;
    riff_grid->playline.row = row;
    riff_grid->changed = 1;

    prime_grid_scroll(riff_grid);
    prime_grid_scroll(keyboard_grid);
    prime_grid_scroll(bar_count_grid);
    prime_grid_scroll(octave_count_grid);
    {
        static int lastrow = -1;

        if (row != lastrow) {
            lastrow = row;
        }
    }

    if (note_pasting) {
        if (end_note_offset != row) {
            end_note_offset = row;
            if (start_note_offset < end_note_offset) {
                if (start_note_offset + max_note_length_forw < end_note_offset) {
                    end_note_offset = start_note_offset + max_note_length_forw;
                }
            } else if (start_note_offset - (max_note_length_back - 1) > end_note_offset) {
                end_note_offset = start_note_offset - (max_note_length_back - 1);
            }
            if (note_pasting == 2) {
                scePrintf("Stuff went wrong!!\n");
                scePrintf("riffedit.c line %d\n", 3473);
                while (1) {
                }
                if (end_note_offset - start_note_offset + 1 > 0) {
                    note_ptr[work_riff->notes[existing_pasted_note].note_nr]->length = (end_note_offset
                            - start_note_offset + 1) * get_riff_zoom_multiplier(riff_edit_zoom);
                }
            }

            update_grid(riff_grid);
            create_fast_index();
        }
    }
    if (row == realtimeend - 1) {
        record_stop();
    }

    if (controller1.Left) {
        x = -(controller1.Left >> 4);
    }
    if (controller1.Right) {
        x = controller1.Right >> 4;
    }
    if (controller1.Up) {
        y = -(controller1.Up >> 4);
    }
    if (controller1.Down) {
        y = controller1.Down >> 4;
    }
    if (*controller1.delete_btn && note_pasting == 0) {
        int note_nr = get_note_number(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);

        if (note_nr > 0) {
            row = get_note_index(work_riff, get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1);
            row = work_riff->notes[row].offset / get_riff_zoom_multiplier(riff_edit_zoom);

            if (delete_note_from_riff(get_riff_zoom_multiplier(riff_edit_zoom) * row, column, 1) != -1) {
                riff_editor_made_changes = 1;

                update_grid(riff_grid);

                unuse_instrument(note_ptr[note_nr]->instrument);
                UnUseNote(note_nr);

                create_fast_index();

                parameters_note = NULL;
            }
        }
    }
    if (*controller1.ONaction_btn) {
        record_startnote();
        if (row == realtimeend - 1) {
            record_stop();
        }
    } else if (*controller1.OFFaction_btn) {
        record_stop();
    } else if (controller1.ONStart) {
        record_stop();

        *controller1.ONaction_btn = 0;
        *controller1.OFFaction_btn = 0;
        *controller1.action_btn = 0;
        riffedit_play_mode = 0;
        PS_stop_riff_edit_play();
        PS_set_loop(0);
        riff_selection_mode = 0;
    }

    scroll_grid_position(riff_grid, x, y);

    keyboard_grid->last_x_scroll = riff_grid->last_x_scroll;
    keyboard_grid->x_pos = riff_grid->x_pos;
    keyboard_grid->changed = riff_grid->changed;
    keyboard_grid->scrolled = riff_grid->scrolled;

    octave_count_grid->last_x_scroll = riff_grid->last_x_scroll;
    octave_count_grid->x_pos = riff_grid->x_pos;
    octave_count_grid->changed = riff_grid->changed;
    octave_count_grid->scrolled = riff_grid->scrolled;

    bar_count_grid->last_y_scroll = riff_grid->last_y_scroll;
    bar_count_grid->y_pos = riff_grid->y_pos;
    bar_count_grid->changed = riff_grid->changed;
    bar_count_grid->scrolled = riff_grid->scrolled;

    update_grid_sprites(riff_grid, pointer.x, pointer.y);
    update_grid_sprites(keyboard_grid, pointer.x, pointer.y);
    update_grid_sprites(bar_count_grid, pointer.x, pointer.y);
    update_grid_sprites(octave_count_grid, pointer.x, pointer.y);

    return 0;
}

/*
================
render_riff_grids
================
*/
void render_riff_grids(void)
{
    render_grid(riff_grid, pointer.x, pointer.y);
    render_grid(keyboard_grid, pointer.x, pointer.y);
    render_grid(bar_count_grid, pointer.x, pointer.y);
    render_grid(octave_count_grid, pointer.x, pointer.y);

    if ((new_mode != 14 && current_mode != 14) || options.riff_scroll_v_h) {
        VF_PrintKeyboard(keyboard_grid, 0);
    }
}

/*
================
OnZoomClick
================
*/
static void OnZoomClick(BUTTON *pBtn)
{
    int i;
    int nr_rows;
    int nOldRiffX;
    int nOldRiffY;
    int nOldBarX;
    int nOldBarY;
    int nOldZoom;
    static const int nVals[6] = { 1, 2, 4, 8, 16, 32 };

    nOldZoom = riff_edit_zoom;

    if (pBtn == g_RiffZoomIcons[1].pButton) {
        if (get_smallest_zoom(work_riff) >= riff_edit_zoom) {
            return;
        }
        for (i = 1; i < 6; i++) {
            if (riff_edit_zoom == nVals[i]) {
                riff_edit_zoom = nVals[i - 1];
                break;
            }
        }
    } else if (pBtn == g_RiffZoomIcons[0].pButton) {
        for (i = 0; i < 5; i++) {
            if (riff_edit_zoom == nVals[i]) {
                riff_edit_zoom = nVals[i + 1];
                break;
            }
        }
    } else {
        return;
    }
    reset_undo_buffer();

    nr_rows = riff_edit_zoom * 4 * current_max_riff_length * riff_timing;

    if (riff_grid) {
        free_grid(riff_grid);
        nOldRiffX = riff_grid->x_pos;    // BUG: the grid's memory is already free
        nOldRiffY = riff_grid->y_pos * riff_edit_zoom / nOldZoom;
    }

    nOldBarX = bar_count_grid->x_pos;
    nOldBarY = bar_count_grid->y_pos * riff_edit_zoom / nOldZoom;

    riff_grid = create_grid(0, 0, 0, 0, nr_rows, 96, 92, 92, DEFAULT_NOTE_WIDTH, DEFAULT_NOTE_WIDTH, 700,
            &options.riff_scroll_v_h, "riffedit.c", 3651);

    riff_grid->x_pos = nOldRiffX;
    riff_grid->y_pos = nOldRiffY;

    riff_grid->overgrid.update_if_changed = 1;
    riff_grid->overgrid.chain_grid = keyboard_grid;
    keyboard_grid->overgrid.chain_grid = riff_grid;

    riff_grid->initialise_data = riff_init_draw;
    riff_grid->get_data = riff_get_data;
    riff_grid->render_data = riff_render_data;
    riff_grid->snap_to_x = riff_grid->x_pos;
    riff_grid->snap_to_y = riff_grid->y_pos;
    keyboard_grid->snap_to_x = riff_grid->x_pos;

    for (i = 0; i < riff_grid->nr_columns; i++) {
        riff_grid->columns[i].r = 90;
        riff_grid->columns[i].g = 96;
        riff_grid->columns[i].b = 94;
        riff_grid->columns[i].a = 22;
    }

    for (i = 0; i < riff_grid->nr_rows; i++) {
        if (i % (riff_edit_zoom * 4) == 0) {
            riff_grid->rows[i].r = 0;
            riff_grid->rows[i].g = 0;
            riff_grid->rows[i].b = 0;
            riff_grid->rows[i].a = 64;
        } else {
            riff_grid->rows[i].r = 17;
            riff_grid->rows[i].g = 11;
            riff_grid->rows[i].b = 13;
            riff_grid->rows[i].a = 64;
        }
    }

    bar_count_grid->x_pos = nOldBarX;
    bar_count_grid->y_pos = nOldBarY;

    adjustgrids();
    create_fast_index();
    riff_grid->changed = bar_count_grid->changed = 1;
}
