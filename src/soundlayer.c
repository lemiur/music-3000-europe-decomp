// soundlayer.c -- the volume layers of the song: the table of layers, and their marks in the tracks A mark has the
// number of the layer, and 0x8000 in the first cell, 0xC000 at the right and lower edge and 0x4000 in the others.

#include "common.h"

VOLUME_LAYER *layer_ptr[1024];

/*
================
InitLayer
================
*/
void InitLayer(void)
{
    int i;

    for (i = 0; i < 1024; i++) {
        layer_ptr[i] = NULL;
    }
}

/*
================
get_free_layer_nr
================
*/
int get_free_layer_nr(void)
{
    int i;

    for (i = 1; i < 1024; i++) {
        if (!layer_ptr[i]) {
            return i;
        }
    }

    return -1;
}

/*
================
NewLayer

Copies a layer into a free place of the table. Returns its number, or -1
================
*/
int NewLayer(VOLUME_LAYER *layer)
{
    VOLUME_LAYER *new_layer;
    int layer_nr;

    layer_nr = get_free_layer_nr();
    if (layer_nr == -1) {
        return layer_nr;
    }

    new_layer = memalign(64, sizeof(VOLUME_LAYER));
    if (!new_layer) {
        return -1;
    }
    memcpy(new_layer, layer, sizeof(*new_layer));
    new_layer->envelope_nr = track_env[layer->ramp_id];
    new_layer->instance = 0;

    layer_ptr[layer_nr] = new_layer;
    return layer_nr;
}

/*
================
OptimiseLayers

Frees the layers that are in no track
================
*/
void OptimiseLayers(void)
{
    int l;
    int t;

    for (l = 1; l < 1024; l++) {
        if (!layer_ptr[l]) {
            continue;
        }
        if (layer_ptr[l]->instance > 0) {
            continue;
        }

        for (t = 0; t < 64; t++) {
            if (song_data.track_header[t].current_layer_nr == l) {
                song_data.track_header[t].current_layer_nr = 0;
            }
        }
        free(layer_ptr[l]);
        layer_ptr[l] = NULL;
    }
}

/*
================
LayerClearAll
================
*/
void LayerClearAll(void)
{
    int l;
    int t;

    for (l = 0; l < 1024; l++) {
        if (!layer_ptr[l]) {
            continue;
        }

        for (t = 0; t < 64; t++) {
            if (song_data.track_header[t].current_layer_nr == l) {
                song_data.track_header[t].current_layer_nr = 0;
            }
        }
        free(layer_ptr[l]);
        layer_ptr[l] = NULL;
    }
}

/*
================
paste_layer_into_track
================
*/
int paste_layer_into_track(int layer_nr)
{
    int x;
    int y;

    if (!layer_ptr[layer_nr]) {
        return -1;
    }
    for (x = layer_ptr[layer_nr]->start_column; x <= layer_ptr[layer_nr]->end_column; x++) {
        for (y = layer_ptr[layer_nr]->start_row; y <= layer_ptr[layer_nr]->end_row; y++) {
            if (x == layer_ptr[layer_nr]->start_column && y == layer_ptr[layer_nr]->start_row) {
                song_data.track[x].volume_layer[y] = layer_nr | 0x8000;
            } else if (x == layer_ptr[layer_nr]->end_column || y == layer_ptr[layer_nr]->end_row) {
                song_data.track[x].volume_layer[y] = layer_nr | 0xC000;
            } else {
                song_data.track[x].volume_layer[y] = layer_nr | 0x4000;
            }
        }
    }
    layer_ptr[layer_nr]->instance++;

    return 0;
}

/*
================
delete_layer_from_track
================
*/
int delete_layer_from_track(int layer_nr)
{
    int x;
    int y;

    if (!layer_ptr[layer_nr]) {
        return -1;
    }
    for (x = layer_ptr[layer_nr]->start_column; x <= layer_ptr[layer_nr]->end_column; x++) {
        for (y = layer_ptr[layer_nr]->start_row; y <= layer_ptr[layer_nr]->end_row; y++) {
            song_data.track[x].volume_layer[y] = 0;
        }
    }

    layer_ptr[layer_nr]->instance--;

    return 0;
}

/*
================
get_layer_pos
================
*/
int get_layer_pos(int layer_nr, int *row, int *col)
{
    int track;
    int offset;
    int l;

    for (offset = 0; offset < 999; offset++) {
        for (track = 0; track < 64; track++) {
            l = song_data.track[track].volume_layer[offset] & ~0xC000;
            // BUG: finds the first cell without this layer
            if (l != layer_nr) {
                *row = offset;
                *col = track;
                return 1;
            }
        }
    }

    return 0;
}

/*
================
get_layer
================
*/
int get_layer(int row, int column)
{
    return song_data.track[column].volume_layer[row] & ~0xC000;
}

/*
================
get_layer_info

How a cell of a layer is joined to its neighbours: 1 to none, 2 to the right, 3 downwards, 4 both. 0 is no layer
================
*/
inline int get_layer_info(int row, int col)
{
    int layer_nr;

    layer_nr = song_data.track[col].volume_layer[row] & ~0xC000;
    if (layer_nr == 0) {
        return 0;
    }

    if (row == layer_ptr[layer_nr]->start_row && row == layer_ptr[layer_nr]->end_row
            && col == layer_ptr[layer_nr]->start_column && col == layer_ptr[layer_nr]->end_column) {
        return 1;
    } else if (row == layer_ptr[layer_nr]->start_row && row == layer_ptr[layer_nr]->end_row) {
        if (col == layer_ptr[layer_nr]->start_column) {
            return 2;
        } else if (col == layer_ptr[layer_nr]->end_column) {
            return 1;
        } else {
            return 2;
        }
    } else if (col == layer_ptr[layer_nr]->start_column && col == layer_ptr[layer_nr]->end_column) {
        if (row == layer_ptr[layer_nr]->start_row) {
            return 3;
        } else if (row == layer_ptr[layer_nr]->end_row) {
            return 1;
        } else {
            return 3;
        }
    } else if (row == layer_ptr[layer_nr]->start_row) {
        if (col == layer_ptr[layer_nr]->start_column) {
            return 4;
        } else if (col == layer_ptr[layer_nr]->end_column) {
            return 3;
        } else {
            return 4;
        }
    } else if (row == layer_ptr[layer_nr]->end_row) {
        if (col == layer_ptr[layer_nr]->start_column) {
            return 2;
        } else if (col == layer_ptr[layer_nr]->end_column) {
            return 1;
        } else {
            return 2;
        }
    } else if (col == layer_ptr[layer_nr]->start_column) {
        return 4;
    } else if (col == layer_ptr[layer_nr]->end_column) {
        return 3;
    } else {
        return 4;
    }
    return 0;
}
