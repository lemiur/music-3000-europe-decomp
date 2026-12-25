// layers.c -- the editor for volume layers: areas of the song grid over which the volume changes along a ramp (mode 8)

#include "common.h"

enum {
    LAYER_RAMP1,
    LAYER_RAMP2,
    LAYER_RAMP3,
    LAYER_ICONS
};

int layer_delay = 0;
int layers_displayed = 0;
int selected_layer = -1;
int resizing_selected_layer = 0;
int editing_selected_layer = 0;
int layer_volume_from = 100;
int layer_volume_to = 100;
int layer_ramp = -1;
float global_sinf = 0.0f;
float global_sinf_value = 0.0f;
float global_sinf_incr = 0.1f;
int layer_from_slider = -1;
int layer_to_slider = -1;
int r;
int r1;
int r2;
int c1;
int c2;
int layer_scroll_w;
VOLUME_LAYER original_layer;
int layer_auto_x;
int layer_auto_y;
LAYER_ICON layer_icon[LAYER_ICONS];

/*
================
empty_area

Does no layer other than ignorelayer lie in the area?
================
*/
int empty_area(int rfrom, int cfrom, int rto, int cto, int ignorelayer)
{
    int x;
    int y;

    for (x = cfrom; x <= cto; x++) {
        for (y = rfrom; y <= rto; y++) {
            if (song_data.track[x].volume_layer[y] && (song_data.track[x].volume_layer[y] & 0x3FFF) != ignorelayer) {
                return 0;
            }
        }
    }
    return 1;
}

/*
================
update_layer

Puts the present area, volumes and ramp into the selected layer, and makes one if none is selected. A change that is to
be undone goes into a copy. A falling volume takes the falling envelope of the ramp
================
*/
void update_layer(int log_changes)
{
    VOLUME_LAYER layer;
    int old_selected_layer;
    double t;

    if (selected_layer < 0) {
        memset(&layer, 0, sizeof(layer));
        layer.from_volume = 100;
        layer.to_volume = 100;
        layer.ramp_id = 1;
        selected_layer = NewLayer(&layer);
        if (selected_layer == -1) {
            selected_layer = -1;
            resizing_selected_layer = 0;
            set_pointer_bounds_to_default();
            return;
        }

        reset_undo_buffer();
        undoredo_add_item(1, selected_layer, 0, 0, 0, 0, 1, layer_undo_redo, layer_undo_redo, NULL, NULL);
    } else if (log_changes) {
        delete_layer_from_track(selected_layer);
        memcpy(&layer, layer_ptr[selected_layer], sizeof(layer));
        old_selected_layer = selected_layer;
        selected_layer = NewLayer(&layer);
        if (selected_layer == -1) {
            selected_layer = -1;
            resizing_selected_layer = 0;
            set_pointer_bounds_to_default();
            return;
        }

        reset_undo_buffer();
        undoredo_add_item(1, old_selected_layer, selected_layer, 0, 0, 0, 2, layer_undo_redo,
                layer_undo_redo, NULL, NULL);
    } else {
        delete_layer_from_track(selected_layer);
    }

    layer_ptr[selected_layer]->start_column = MIN(c2, c1);
    layer_ptr[selected_layer]->start_row = MIN(r2, r1);
    layer_ptr[selected_layer]->end_column = MAX(c2, c1);
    layer_ptr[selected_layer]->end_row = MAX(r2, r1);

    t = layer_volume_from;
    t /= 100.0;
    t *= 32767.0;
    layer_ptr[selected_layer]->from_volume = (int) t;
    t = layer_volume_to;
    t /= 100.0;
    t *= 32767.0;
    layer_ptr[selected_layer]->to_volume = (int) t;

    if (layer_volume_from >= layer_volume_to) {
        if (layer_ramp == 1) {
            layer_ptr[selected_layer]->ramp_id = 2;
            layer_ptr[selected_layer]->envelope_nr = track_env[2];
        }
        if (layer_ramp == 2) {
            layer_ptr[selected_layer]->ramp_id = 4;
            layer_ptr[selected_layer]->envelope_nr = track_env[4];
        }
        if (layer_ramp == 3) {
            layer_ptr[selected_layer]->ramp_id = 6;
            layer_ptr[selected_layer]->envelope_nr = track_env[6];
        }
    } else {
        if (layer_ramp == 1) {
            layer_ptr[selected_layer]->ramp_id = 1;
            layer_ptr[selected_layer]->envelope_nr = track_env[1];
        }
        if (layer_ramp == 2) {
            layer_ptr[selected_layer]->ramp_id = 3;
            layer_ptr[selected_layer]->envelope_nr = track_env[3];
        }
        if (layer_ramp == 3) {
            layer_ptr[selected_layer]->ramp_id = 5;
            layer_ptr[selected_layer]->envelope_nr = track_env[5];
        }
    }

    paste_layer_into_track(selected_layer);
    update_grid(song_grid);

    set_slider_value(layer_from_slider, layer_volume_from);
    set_slider_value(layer_to_slider, layer_volume_to);
}

/*
================
delete_area_layer
================
*/
void delete_area_layer(int row_start, int row_end, int column_start, int column_end)
{
    int col;
    int row;
    int layer_nr;
    int deletions_done = 0;

    for (row = row_start; row <= row_end; row++) {
        for (col = column_start; col <= column_end; col++) {
            layer_nr = get_layer(row, col);
            if (layer_nr) {
                if (deletions_done == 0) {
                    reset_undo_buffer();
                }
                deletions_done++;

                undoredo_add_item(2, layer_nr, 0, 0, 0, 0, 3, layer_undo_redo, layer_undo_redo, NULL, NULL);

                delete_layer_from_track(layer_nr);
            }
        }
    }

    update_grid(song_grid);
}

/*
================
paste_area_layer

Pastes the copied layers at the pointer, where the space is free
================
*/
void paste_area_layer(void)
{
    int nr_items;
    int i;
    int cb_row;
    int cb_col;
    int cb_layer_nr;
    int row;
    int col;
    int dc;
    int dr;
    int l;
    int paste_done = 0;
    VOLUME_LAYER layer;

    if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
        return;
    }
    if (!grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &col, NULL, NULL, NULL, NULL)) {
        return;
    }

    nr_items = get_copy_buffer_nr_items(trackedit_copy_buffer);
    for (i = 0; i < nr_items; i++) {
        get_copy_buffer_item(trackedit_copy_buffer, i, &cb_row, &cb_col, &cb_layer_nr);
        cb_layer_nr &= ~0xC000;

        memcpy(&layer, layer_ptr[cb_layer_nr], sizeof(layer));
        dc = col - layer.start_column;
        dr = row - layer.start_row;
        layer.start_row += dr + cb_row;
        layer.end_row += dr + cb_row;
        layer.start_column += dc + cb_col;
        layer.end_column += dc + cb_col;

        if (!empty_area(layer.start_row, layer.start_column, layer.end_row, layer.end_column, 0)) {
            continue;
        }

        l = NewLayer(&layer);
        if (l == -1) {
            continue;
        }
        paste_layer_into_track(l);

        if (paste_done == 0) {
            reset_undo_buffer();
        }
        paste_done++;

        undoredo_add_item(1, l, 0, 0, 0, 0, 1, layer_undo_redo, layer_undo_redo, NULL, NULL);
    }
}

/*
================
delete_layer
================
*/
void delete_layer(int l)
{
    callback_exit();

    reset_undo_buffer();
    undoredo_add_item(2, l, 0, 0, 0, 0, 3, layer_undo_redo, layer_undo_redo, NULL, NULL);

    delete_layer_from_track(l);
    update_grid(song_grid);
}

/*
================
update_layer_icon_alpha

The controls are gone at 0, visible at 64 and can be used at 128
================
*/
void update_layer_icon_alpha(int a)
{
    int i;

    for (i = 0; i < LAYER_ICONS; i++) {
        BF_IconEditRGBA(layer_icon[i].iconhandle, (a << 24) | 0xFFDF28);
    }

    if (a == 0) {
        set_slider_visibleyn(layer_from_slider, 0);
        set_slider_visibleyn(layer_to_slider, 0);
    } else if (a == 128) {
        set_slider_visibleyn(layer_from_slider, 1);
        set_slider_visibleyn(layer_to_slider, 1);
        set_slider_enabledyn(layer_from_slider, 1);
        set_slider_enabledyn(layer_to_slider, 1);
    } else {
        set_slider_visibleyn(layer_from_slider, 1);
        set_slider_visibleyn(layer_to_slider, 1);
        set_slider_enabledyn(layer_from_slider, 0);
        set_slider_enabledyn(layer_to_slider, 0);
    }

    if (layer_ramp == 1) {
        BF_IconEditIcon(layer_icon[LAYER_RAMP1].iconhandle, ICON_BPMRAMP0_ON);
    } else {
        BF_IconEditIcon(layer_icon[LAYER_RAMP1].iconhandle, ICON_BPMRAMP0_OFF);
    }
    if (layer_ramp == 2) {
        BF_IconEditIcon(layer_icon[LAYER_RAMP2].iconhandle, ICON_BPMRAMP1_ON);
    } else {
        BF_IconEditIcon(layer_icon[LAYER_RAMP2].iconhandle, ICON_BPMRAMP1_OFF);
    }
    if (layer_ramp == 3) {
        BF_IconEditIcon(layer_icon[LAYER_RAMP3].iconhandle, ICON_BPMRAMP2_ON);
    } else {
        BF_IconEditIcon(layer_icon[LAYER_RAMP3].iconhandle, ICON_BPMRAMP2_OFF);
    }
}

/*
================
over_layer_icon

Is the pointer over the icon? The icon attracts it
================
*/
int over_layer_icon(int icon)
{
    int px;
    int py;

    px = pointer.x >> 4;
    py = pointer.y >> 4;
    if (px >= layer_icon[icon].x && px <= layer_icon[icon].x + layer_icon[icon].w && py >= layer_icon[icon].y
            && py <= layer_icon[icon].y + layer_icon[icon].h) {
        check_gravity_point_manual(layer_icon[icon].x << 4, layer_icon[icon].y << 4, layer_icon[icon].w << 4,
                layer_icon[icon].h << 4);
        return 1;
    }
    return 0;
}

/*
================
get_layer_params

Takes the volumes and the ramp from a layer
================
*/
void get_layer_params(int l)
{
    layer_volume_from = layer_ptr[l]->from_volume / 327;
    layer_volume_to = layer_ptr[l]->to_volume / 327;
    switch (layer_ptr[l]->ramp_id) {
    case 1:
    case 2:
        layer_ramp = 1;
        break;
    case 3:
    case 4:
        layer_ramp = 2;
        break;
    case 5:
    case 6:
        layer_ramp = 3;
        break;
    }
}

/*
================
layer_undo_redo

f is what to undo: 1 a new layer, 2 a change from layer a to layer b, 3 a deleted layer
================
*/
int layer_undo_redo(int a, int b, int c, int d, int e, int f)
{
    switch (f) {
    case 1:
        delete_layer_from_track(a);

        undoredo_add_item(2, a, 0, 0, 0, 0, 3, layer_undo_redo, layer_undo_redo, NULL, NULL);
        break;
    case 3:
        paste_layer_into_track(a);

        undoredo_add_item(1, a, 0, 0, 0, 0, 1, layer_undo_redo, layer_undo_redo, NULL, NULL);
        break;
    case 2:
        delete_layer_from_track(b);

        paste_layer_into_track(a);

        if (selected_layer == b) {
            selected_layer = a;
            get_layer_params(a);
            r1 = layer_ptr[a]->start_row;
            r2 = layer_ptr[a]->end_row;
            c1 = layer_ptr[a]->start_column;
            c2 = layer_ptr[a]->end_column;
            update_layer(0);
        }

        undoredo_add_item(1, b, a, 0, 0, 0, 2, layer_undo_redo, layer_undo_redo, NULL, NULL);
        break;
    }

    update_grid(song_grid);
    return 0;
}

/*
================
layer_slider_callback

Only the first frame of a slider's movement goes into the undo buffer
================
*/
void layer_slider_callback(void)
{
    int logit = 0;

    if (*controller1.ONaction_btn) {
        logit = 1;
    }
    update_layer(logit);
}

/*
================
layer_from_slider_callback
================
*/
void layer_from_slider_callback(int value)
{
    layer_volume_from = value;
    layer_slider_callback();
}

/*
================
layer_to_slider_callback
================
*/
void layer_to_slider_callback(int value)
{
    layer_volume_to = value;
    layer_slider_callback();
}

/*
================
layer_change_done
================
*/
void layer_change_done(void)
{
    reset_undo_buffer();
    pointer_auto_move_back();
    resizing_selected_layer = 0;
    editing_selected_layer = 0;
}

/*
================
layer_change_reject
================
*/
void layer_change_reject(void)
{
    memcpy(layer_ptr[selected_layer], &original_layer, sizeof(*layer_ptr[selected_layer]));
    layer_change_done();
}

/*
================
layers_loop

One frame of the editor. While the song plays it only shows the layer under the pointer. Otherwise a layer is being
stretched, edited or neither: then action on a free place starts a layer, action on a corner stretches it from the
opposite corner, delete removes it and accept edits it
================
*/
int layers_loop(void)
{
    int logit;
    int c;
    int i;

    if (mode_coordinates[8].modecontrol_scrolling == 0 && layers_displayed == 0) {
        layers_displayed = 1;
        update_grid(song_grid);
    }

    trackedit_loop();

    if (playing_song) {
        selected_layer = -1;
        if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &r, &c, NULL, NULL, NULL, NULL)) {
                int l;

                l = get_layer(r, c);
                if (l) {
                    selected_layer = l;
                    r1 = layer_ptr[l]->start_row;
                    c1 = layer_ptr[l]->start_column;
                    r2 = layer_ptr[l]->end_row;
                    c2 = layer_ptr[l]->end_column;
                    get_layer_params(l);
                    update_layer(0);
                }
            }
        }

        if (selected_layer > 0) {
            update_layer_icon_alpha(64);
        } else {
            update_layer_icon_alpha(0);
        }
    }

    if (message_active) {
        return 1;
    }
    if (IsQwertyActive()) {
        return 1;
    }
    if (playing_song) {
        return 1;
    }
    if (layers_displayed == 0) {
        return 1;
    }

    if (selected_layer <= 0) {
        resizing_selected_layer = 0;
        editing_selected_layer = 0;
    }

    global_sinf = (sinf(global_sinf_value) + 1.0f) / 2.0f;
    global_sinf_value += global_sinf_incr;
    update_grid(song_grid);

    if (song_selection_mode) {
        update_layer_icon_alpha(0);

        if (song_selection_mode == 1030 && *controller1.ONaction_btn) {
            paste_area_layer();
        }
    } else if (resizing_selected_layer) {
        update_layer_icon_alpha(64);

        if (*controller1.OFFaction_btn || *controller1.OFFcancel_btn) {
            if (tutorialmode) {
                layer_delay = 0;
            }
            if (*controller1.OFFaction_btn && layer_delay > 0) {
                layer_delay--;
            } else {
                comms_play_vag(16);
                set_pointer_bounds_to_default();

                resizing_selected_layer = 0;
                editing_selected_layer = 0;

                r = layer_ptr[selected_layer]->end_column;
                c = layer_ptr[selected_layer]->end_row;
                if (!callback_endmix(r, c)) {
                    delete_layer(selected_layer);
                }
            }
        } else if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &r, &c, NULL, NULL, NULL, NULL)) {
                
                if (empty_area(MIN(r1, r), MIN(c1, c), MAX(r1, r), MAX(c1, c),

                        selected_layer)) {
                    r2 = r;
                    c2 = c;
                    update_layer(0);
                }
            }
        }
    } else if (editing_selected_layer) {
        update_layer_icon_alpha(128);

        for (i = 0; i < LAYER_ICONS; i++) {
            Process_Button(layer_icon[i].buttonhandle);
        }

        logit = 0;
        if (*controller1.ONaction_btn) {
            logit = 1;
        }
        if (over_layer_icon(LAYER_RAMP1) && *controller1.ONaction_btn) {
            comms_play_vag(1);
            layer_ramp = 1;
            update_layer(logit);
        } else if (over_layer_icon(LAYER_RAMP2) && *controller1.ONaction_btn) {
            comms_play_vag(1);
            layer_ramp = 2;
            update_layer(logit);
        } else if (over_layer_icon(LAYER_RAMP3) && *controller1.ONaction_btn) {
            comms_play_vag(1);
            layer_ramp = 3;
            update_layer(logit);
        } else if (*controller1.OFFcancel_btn) {
            *controller1.OFFcancel_btn = 0;

            if (original_layer.ramp_id != layer_ptr[selected_layer]->ramp_id
                    || original_layer.from_volume != layer_ptr[selected_layer]->from_volume
                    || original_layer.to_volume != layer_ptr[selected_layer]->to_volume) {
                Kill_Messages();
                Create_Message2(1, APPLY_CHANGES, 1, 1, 1, layer_change_done, layer_change_reject);
            } else {
                layer_change_done();
            }
        }
    } else {
        selected_layer = -1;

        if (over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            if (grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &r, &c, NULL, NULL, NULL, NULL)) {
                int l;

                l = get_layer(r, c);
                if (l) {
                    selected_layer = l;
                    r1 = layer_ptr[l]->start_row;
                    c1 = layer_ptr[l]->start_column;
                    r2 = layer_ptr[l]->end_row;
                    c2 = layer_ptr[l]->end_column;
                    get_layer_params(l);
                    update_layer(0);
                }

                if (*controller1.ONaction_btn) {
                    if (selected_layer == -1) {
                        callback_startmix();

                        comms_play_vag(5);
                        set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                                (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 8) << 4);
                        layer_delay = 1;
                        r1 = r;
                        c1 = c;
                        r2 = r;
                        c2 = c;
                        layer_volume_from = 100;
                        layer_volume_to = 100;
                        layer_ramp = 1;
                        update_layer(1);
                        resizing_selected_layer = 1;
                        editing_selected_layer = 0;
                    } else if (r == layer_ptr[selected_layer]->start_row
                            && c == layer_ptr[selected_layer]->start_column) {
                        comms_play_vag(5);
                        set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                                (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 8) << 4);
                        layer_delay = 1;
                        r1 = layer_ptr[selected_layer]->end_row;
                        c1 = layer_ptr[selected_layer]->end_column;
                        r2 = r;
                        c2 = c;
                        get_layer_params(selected_layer);
                        update_layer(1);
                        resizing_selected_layer = 1;
                        editing_selected_layer = 0;
                    } else if (r == layer_ptr[selected_layer]->end_row
                            && c == layer_ptr[selected_layer]->start_column) {
                        comms_play_vag(5);
                        set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                                (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 8) << 4);
                        layer_delay = 1;
                        r1 = layer_ptr[selected_layer]->start_row;
                        c1 = layer_ptr[selected_layer]->end_column;
                        r2 = r;
                        c2 = c;
                        get_layer_params(selected_layer);
                        update_layer(1);
                        resizing_selected_layer = 1;
                        editing_selected_layer = 0;
                    } else if (r == layer_ptr[selected_layer]->end_row && c == layer_ptr[selected_layer]->end_column) {
                        comms_play_vag(5);
                        set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                                (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 8) << 4);
                        layer_delay = 1;
                        r1 = layer_ptr[selected_layer]->start_row;
                        c1 = layer_ptr[selected_layer]->start_column;
                        r2 = r;
                        c2 = c;
                        get_layer_params(selected_layer);
                        update_layer(1);
                        resizing_selected_layer = 1;
                        editing_selected_layer = 0;
                    } else if (r == layer_ptr[selected_layer]->start_row
                            && c == layer_ptr[selected_layer]->end_column) {
                        comms_play_vag(5);
                        set_pointer_bounds((song_grid->x + 1) << 4, (song_grid->y + 1) << 4,
                                (song_grid->x + song_grid->w - 1) << 4, (song_grid->y + song_grid->h - 8) << 4);
                        layer_delay = 1;
                        r1 = layer_ptr[selected_layer]->end_row;
                        c1 = layer_ptr[selected_layer]->start_column;
                        r2 = r;
                        c2 = c;
                        get_layer_params(selected_layer);
                        update_layer(1);
                        resizing_selected_layer = 1;
                        editing_selected_layer = 0;
                    }
                } else if (*controller1.ONdelete_btn && selected_layer != -1) {
                    comms_play_vag(1);
                    delete_layer(selected_layer);
                } else if (*controller1.ONaccept_btn && selected_layer != -1) {
                    callback_editlayer();
                    comms_play_vag(1);
                    reset_undo_buffer();
                    pointer_auto_move_set(layer_auto_x, layer_auto_y);
                    editing_selected_layer = 1;
                    resizing_selected_layer = 0;

                    memcpy(&original_layer, layer_ptr[selected_layer], sizeof(original_layer));
                }
            }
        }
        if (selected_layer > 0) {
            update_layer_icon_alpha(64);
        } else {
            update_layer_icon_alpha(0);
        }

        if (*controller1.OFFcancel_btn) {
            modecontrol_change_mode(1);
            callback_exit();
        }
    }
    return 1;
}

/*
================
layers_xyzaoffset
================
*/
int layers_xyzaoffset(int x, int y, int z, unsigned char alpha)
{
    return 0;
}

/*
================
layers_close
================
*/
int layers_close(void)
{
    int i;

    for (i = 0; i < LAYER_ICONS; i++) {
        BF_IconUnPrint(&layer_icon[i].iconhandle);
        Destroy_Button(layer_icon[i].buttonhandle);
    }

    destroy_slider(&layer_from_slider);
    destroy_slider(&layer_to_slider);

    OptimiseLayers();

    selected_layer = -1;
    layers_displayed = 0;
    update_grid(song_grid);

    return 1;
}

/*
================
layers_can_close
================
*/
int layers_can_close(void)
{
    selected_layer = -1;
    layers_displayed = 0;
    update_grid(song_grid);

    return 1;
}

/*
================
layer_set_icon
================
*/
void layer_set_icon(int icon_nr, int x, int y, int z, int r, int g, int b, int a, int icon_id, int tool_tip)
{
    layer_icon[icon_nr].x = x;
    layer_icon[icon_nr].y = y;
    layer_icon[icon_nr].z = z;
    BF_IconGetSize(icon_id, &layer_icon[icon_nr].w, &layer_icon[icon_nr].h);
    layer_icon[icon_nr].r = r;
    layer_icon[icon_nr].g = g;
    layer_icon[icon_nr].b = b;
    layer_icon[icon_nr].a = a;
    layer_icon[icon_nr].icon_id = icon_id;
    layer_icon[icon_nr].tool_tip = tool_tip;
}

/*
================
layers_init

Opens the editor
================
*/
void layers_init(struct _BUTTON_ *btn)
{
    int i;

    if (!modecontrol_change_mode(8)) {
        return;
    }

    selected_layer = -1;
    layers_displayed = 0;

    layer_from_slider = create_slider(491, 423, 603, 423, 30000, 0, 0, 100, 100, layer_from_slider_callback,
            ICON_HUM_SCROLLARROWLEFT, OVER_TIME_TIP_009, ICON_HUM_SCROLLARROWRIGHT, OVER_TIME_TIP_010,
            ICON_HUM_SCROLLBAR, OVER_TIME_TIP_011, 3);
    layer_to_slider = create_slider(491, 444, 603, 444, 30000, 0, 0, 100, 100, layer_to_slider_callback,
            ICON_HUM_SCROLLARROWLEFT, OVER_TIME_TIP_012, ICON_HUM_SCROLLARROWRIGHT, OVER_TIME_TIP_013,
            ICON_HUM_SCROLLBAR, OVER_TIME_TIP_014, 3);
    set_slider_visibleyn(layer_from_slider, 0);
    set_slider_visibleyn(layer_to_slider, 0);

    layer_set_icon(LAYER_RAMP1, 336, 428, 30000, 40, 223, 255, 0, ICON_BPMRAMP0_OFF, OVER_TIME_TIP_015);
    layer_set_icon(LAYER_RAMP2, 388, 428, 30000, 40, 223, 255, 0, ICON_BPMRAMP1_OFF, OVER_TIME_TIP_016);
    layer_set_icon(LAYER_RAMP3, 440, 428, 30000, 40, 223, 255, 0, ICON_BPMRAMP2_OFF, OVER_TIME_TIP_017);
    for (i = 0; i < LAYER_ICONS; i++) {
        layer_icon[i].iconhandle = BF_IconPrint(layer_icon[i].icon_id, layer_icon[i].x, layer_icon[i].y,
                layer_icon[i].z, layer_icon[i].r | (layer_icon[i].g << 8) | (layer_icon[i].b << 16)
                | (layer_icon[i].a << 24), 0);
        layer_icon[i].buttonhandle = Create_Button(layer_icon[i].x, layer_icon[i].y, layer_icon[i].w, layer_icon[i].h,
                NULL, NULL, NULL, NULL, 1, NULL, layer_icon[i].tool_tip);
    }

    BF_IconGetSize(ICON_BPMRAMP0_OFF, &layer_auto_x, &layer_auto_y);
    layer_auto_x = layer_auto_x / 2 + 336;
    layer_auto_y = layer_auto_y / 2 + 428;
}
