// griddraw.c -- the grid of cells that the editors are made of: scrolling, the cell under the pointer, the marked area
// and the play line
//
// With *pVScroll set, the grid lies on its side: columns run down the screen.

#include "common.h"

/*
================
over_grid
================
*/
inline int over_grid(GRID *grid, int x, int y)
{
    if (tutovergrid(grid, x, y) == 0) {
        return 0;
    }
    if (IsQwertyActive()) {
        return 0;
    }
    if (GetCurrentMode() == 7) {
        return 0;
    }
    if (x >= grid->x && x <= grid->x + grid->w && y > grid->y && y < grid->y + grid->h) {
        return 1;
    }
    return 0;
}

/*
================
grid_get_row_column_at_cursor

Gives the cell that render_grid found under the pointer. Returns 0 while another window has the pointer
================
*/
inline int grid_get_row_column_at_cursor(GRID *grid, int cursor_x, int cursor_y, int *row, int *column, int *x, int *y,
        int *w, int *h)
{
    if (row) {
        *row = grid->overgrid.row;
    }
    if (column) {
        *column = grid->overgrid.column;
    }
    if (x) {
        *x = grid->overgrid.x;
    }
    if (y) {
        *y = grid->overgrid.y;
    }
    if (w) {
        *w = grid->overgrid.w;
    }
    if (h) {
        *h = grid->overgrid.h;
    }

    if (options.riff_scroll_v_h) {
        if (grid == get_keyboard_grid() || grid == get_riff_grid()) {
            if (column) {
                *column = 95 - grid->overgrid.column;
            }
        }
    }

    if (IsQwertyActive()) {
        return 0;
    }
    if (NewModeActive()) {
        return 0;
    }
    if (GetCurrentMode() == 7) {
        return 0;
    }
    return grid->overgrid.found;
}

/*
================
grid_get_screen_coordinates

Gives the corners of a cell in the units of the GS. Returns -1 if there is no such cell
================
*/
int grid_get_screen_coordinates(GRID *grid, int row, int column, int *screen_x1, int *screen_y1, int *screen_x2,
        int *screen_y2)
{
    int i;
    int x;
    int y;

    if (row > grid->nr_rows || column > grid->nr_columns || row < 0 || column < 0) {
        return -1;
    }
    if (*grid->pVScroll && grid == get_riff_grid()) {
        column = 95 - column;
    }

    for (i = 0, x = 0; i < column; i++) {
        x += grid->columns[i].w + grid->columns[i].spacing;
    }
    for (i = 0, y = 0; i < row; i++) {
        y += grid->rows[i].h + grid->rows[i].spacing;
    }

    if (*grid->pVScroll) {
        *screen_x1 = ((grid->x << 4) + 27648) + ((y - grid->y_pos) << 4);
        *screen_x2 = *screen_x1 + (grid->rows[row].h << 4);
        *screen_y1 = ((grid->y << 4) + 28672) + ((x - grid->x_pos) << 4);
        *screen_y2 = *screen_y1 + (grid->columns[column].w << 4);
    } else {
        *screen_x1 = ((grid->x << 4) + 27648) + ((x - grid->x_pos) << 4);
        *screen_y1 = ((grid->y << 4) + 28672) + ((y - grid->y_pos) << 4);
        *screen_x2 = *screen_x1 + (grid->columns[column].w << 4);
        *screen_y2 = *screen_y1 + (grid->rows[row].h << 4);
    }
    return 0;
}

/*
================
process_row_column_at_cursor

Finds the cell under the pointer. The sprites of the grid carry their row and column in q. Returns how many were hit
================
*/
int process_row_column_at_cursor(GRID *grid, int cursor_x, int cursor_y, int *row, int *column, int *x, int *y,
        int *w, int *h)
{
    int i;
    int nNumSpr;
    int found;
    int gx1;
    int gy1;
    int gx2;
    int gy2;

    found = 0;
    gx1 = grid->x - 27648;
    gy1 = grid->y - 28672;
    gx2 = grid->x + grid->w - 27648;
    gy2 = grid->y + grid->h - 28672;

    if (cursor_x > gx1 && cursor_x < gx2 && (cursor_y <= gy1 || cursor_y >= gy2)) {
        return 0;
    }

    nNumSpr = grid->sprite->nr_sprites - (grid->bgnd_a ? 1 : 0);
    for (i = 0; i < nNumSpr; i++) {
        int x1;
        int y1;
        int x2;
        int y2;

        x1 = grid->sprite->sprite_set->sprite_list[i].xyz1.x - 27648 - 32;
        y1 = grid->sprite->sprite_set->sprite_list[i].xyz1.y - 28672 - 32;
        x2 = grid->sprite->sprite_set->sprite_list[i].xyz2.x - 27648 + 32;
        y2 = grid->sprite->sprite_set->sprite_list[i].xyz2.y - 28672 + 32;

        if (cursor_x >= x1 && cursor_x <= x2) {
            if (cursor_y >= y1 && cursor_y <= y2) {
                if (grid->overgrid.update_if_changed == 1) {
                    if (grid->overgrid.row != (grid->sprite->sprite_set->sprite_list[i].rgb.q & 0xFFFF)
                            || grid->overgrid.column != grid->sprite->sprite_set->sprite_list[i].rgb.q >> 16) {
                        grid->changed = 1;
                        if (grid->overgrid.chain_grid) {
                            grid->overgrid.chain_grid->changed = 1;
                        }
                    }
                }

                if (row) {
                    *row = grid->sprite->sprite_set->sprite_list[i].rgb.q & 0xFFFF;
                }
                if (column) {
                    *column = grid->sprite->sprite_set->sprite_list[i].rgb.q >> 16;
                }
                if (x) {
                    *x = grid->sprite->sprite_set->sprite_list[i].xyz1.x;
                }
                if (y) {
                    *y = grid->sprite->sprite_set->sprite_list[i].xyz1.y;
                }
                if (w) {
                    *w = grid->sprite->sprite_set->sprite_list[i].xyz2.x
                            - grid->sprite->sprite_set->sprite_list[i].xyz1.x;
                }
                if (h) {
                    *h = grid->sprite->sprite_set->sprite_list[i].xyz2.y
                            - grid->sprite->sprite_set->sprite_list[i].xyz1.y;
                }

                found++;
                if (found == 2) {
                    return 1;
                }
            }
        } else if (found == 1) {
            return 1;
        }
    }
    return found;
}

/*
================
process_grid_selection

Places the sprite of the marked area
================
*/
void process_grid_selection(GRID *grid)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int w;
    int h;
    int maxx;
    int maxy;
    // These two leave no record, but the original keeps the grid's corner in registers for the comparisons below
    int minx;    // our name
    int miny;    // our name

    if (grid->selection.selection_mode == 1) {
        w = grid->columns[0].w + grid->columns[0].spacing;
        h = grid->rows[0].h + grid->rows[0].spacing;

        if (grid == get_riff_grid() && *grid->pVScroll) {
            x0 = (95 - grid->selection.column_start) * w - grid->x_pos;
            x1 = (95 - grid->selection.column_end) * w - grid->x_pos;
        } else {
            x0 = grid->selection.column_start * w - grid->x_pos;
            x1 = grid->selection.column_end * w - grid->x_pos;
        }
        y0 = grid->selection.row_start * h - grid->y_pos;
        y1 = grid->selection.row_end * h - grid->y_pos;

        if (x0 > x1) {
            SWAP(x0, x1);
        }
        if (y0 > y1) {
            SWAP(y0, y1);
        }
        if (*grid->pVScroll) {
            SWAP(x0, y0);
            SWAP(x1, y1);
            SWAP(w, h);
        }

        x1 += w;
        y1 += h;
        x0 += grid->x;
        x1 += grid->x;
        y0 += grid->y;
        y1 += grid->y;

        minx = grid->x;
        miny = grid->y;
        maxx = grid->x + grid->w;
        maxy = grid->y + grid->h;
        x0 = x0 < minx ? minx : x0 > maxx ? maxx : x0;
        x1 = x1 < minx ? minx : x1 > maxx ? maxx : x1;
        y0 = y0 < miny ? miny : y0 > maxy ? maxy : y0;
        y1 = y1 < miny ? miny : y1 > maxy ? maxy : y1;

        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.x = (x0 << 4) + 27648;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.y = (y0 << 4) + 28672;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.x = (x1 << 4) + 27648;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.y = (y1 << 4) + 28672;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz1.z = grid->default_z_value + 8;
        grid->selection.sprite->sprite_set->sprite_list[0].xyz2.z = grid->default_z_value + 8;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.r = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.g = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.b = 128;
        grid->selection.sprite->sprite_set->sprite_list[0].rgb.a = 255;
        grid->selection.sprite->nr_sprites = 1;
    }
}

/*
================
update_grid_sprites

Makes the sprites of the visible cells, the background, the play line and the marked area
================
*/
void update_grid_sprites(GRID *grid, int proxim_x, int proxim_y)
{
    int x;
    int y;
    int c;
    int r;
    int v;
    int nSprite;
    int start_col;
    int end_col;
    int start_row;
    int end_row;
    int start_row_y;
    int playlineX;
    int playlineY;
    int playlineH;
    PACKET_SPRITE *pSprList;

    playlineX = 0;
    playlineY = 0;
    playlineH = 0;
    grid->playline.process = 0;

    if (grid->changed) {
        if (grid->initialise_data) {
            grid->initialise_data();
        }

        start_col = 0;
        end_col = grid->nr_columns;
        start_row = 0;
        end_row = grid->nr_rows;

        x = 0;
        y = 0;
        v = 0;
        start_row_y = 0;
        nSprite = 0;
        pSprList = grid->sprite->sprite_set->sprite_list;

        for (c = 0; c < end_col; c++) {
            if (x >= grid->x_pos - (grid->columns[c].w + grid->columns[c].spacing)
                    && (*grid->pVScroll ? x <= grid->x_pos + grid->h : x <= grid->x_pos + grid->w)) {
                if (v == 0) {
                    start_col = c;
                }
                y = start_row_y;

                for (r = start_row; r < end_row; r++) {
                    if (y >= grid->y_pos - (grid->rows[r].h + grid->rows[r].spacing)
                            && (*grid->pVScroll ? y <= grid->y_pos + grid->w : y <= grid->y_pos + grid->h)) {
                        int nPreClampX;
                        int nPreClampY;

                        v++;
                        if (v == 1) {
                            start_row_y = y;
                            start_row = r;
                        }

                        if (*grid->pVScroll) {
                            nPreClampX = (y - grid->y_pos + grid->x) << 4;
                            nPreClampY = (x - grid->x_pos + grid->y) << 4;

                            pSprList->xyz1.x = (nPreClampX < 0 ? 0 : MIN(nPreClampX, 640 << 4)) + 27648;
                            pSprList->xyz1.y = (nPreClampY < 0 ? 0 : MIN(nPreClampY, 512 << 4)) + 28672;
                        } else {
                            nPreClampX = (x - grid->x_pos + grid->x) << 4;
                            nPreClampY = (y - grid->y_pos + grid->y) << 4;

                            pSprList->xyz1.x = (nPreClampX < 0 ? 0 : MIN(nPreClampX, 640 << 4)) + 27648;
                            pSprList->xyz1.y = (nPreClampY < 0 ? 0 : MIN(nPreClampY, 512 << 4)) + 28672;
                        }
                        // the original stores y in itself, here and below. Perhaps something was added to it once
                        pSprList->xyz1.y = pSprList->xyz1.y;
                        pSprList->xyz1.z = grid->default_z_value + 1;
                        pSprList->xyz2.z = grid->default_z_value + 1;

                        switch (grid->precidence) {
                        case 0:
                            if (*grid->pVScroll) {
                                pSprList->xyz2.x = (nPreClampX + (grid->rows[r].h << 4) < 0 ? 0
                                        : MIN(nPreClampX + (grid->rows[r].h << 4), 640 << 4)) + 27648;
                                pSprList->xyz2.y = (nPreClampY + (grid->columns[c].w << 4) < 0 ? 0
                                        : MIN(nPreClampY + (grid->columns[c].w << 4), 512 << 4)) + 28672;
                            } else {
                                pSprList->xyz2.x = (nPreClampX + (grid->columns[c].w << 4) < 0 ? 0
                                        : MIN(nPreClampX + (grid->columns[c].w << 4), 640 << 4)) + 27648;
                                pSprList->xyz2.y = (nPreClampY + (grid->rows[r].h << 4) < 0 ? 0
                                        : MIN(nPreClampY + (grid->rows[r].h << 4), 512 << 4)) + 28672;
                            }
                            pSprList->xyz2.y = pSprList->xyz2.y;
                            pSprList->rgb.r = grid->rows[r].r + grid->columns[c].r;
                            pSprList->rgb.g = grid->rows[r].g + grid->columns[c].g;
                            pSprList->rgb.b = grid->rows[r].b + grid->columns[c].b;
                            pSprList->rgb.a = grid->rows[r].a + grid->columns[c].a;
                            break;

                        case 1:
                            if (*grid->pVScroll) {
                                pSprList->xyz2.x = pSprList->xyz1.x + (grid->columns[c].h << 4);
                                pSprList->xyz2.y = pSprList->xyz1.y + (grid->columns[c].w << 4);
                            } else {
                                pSprList->xyz2.x = pSprList->xyz1.x + (grid->columns[c].w << 4);
                                pSprList->xyz2.y = pSprList->xyz1.y + (grid->columns[c].h << 4);
                            }
                            pSprList->xyz2.y = pSprList->xyz2.y;
                            pSprList->rgb.r = grid->columns[c].r;
                            pSprList->rgb.g = grid->columns[c].g;
                            pSprList->rgb.b = grid->columns[c].b;
                            pSprList->rgb.a = grid->columns[c].a;
                            break;

                        case 2:
                            if (*grid->pVScroll) {
                                pSprList->xyz2.x = pSprList->xyz1.x + (grid->rows[r].h << 4);
                                pSprList->xyz2.y = pSprList->xyz1.y + (grid->rows[r].w << 4);
                            } else {
                                pSprList->xyz2.x = pSprList->xyz1.x + (grid->rows[r].w << 4);
                                pSprList->xyz2.y = pSprList->xyz1.y + (grid->rows[r].h << 4);
                            }
                            pSprList->xyz2.y = pSprList->xyz2.y;
                            pSprList->rgb.r = grid->rows[r].r;
                            pSprList->rgb.g = grid->rows[r].g;
                            pSprList->rgb.b = grid->rows[r].b;
                            pSprList->rgb.a = grid->rows[r].a;
                            break;
                        }

                        if ((grid == get_song_mute_grid() && song_data.track_header[c].track_mute)
                                || (grid == get_video_mute_grid() && video_data.Video_tracks[c].mute)) {
                            pSprList->rgb.r = 255 - pSprList->rgb.r;
                            pSprList->rgb.g = 255 - pSprList->rgb.g;
                            pSprList->rgb.b = 255 - pSprList->rgb.b;
                        }
                        if (grid->get_data) {
                            grid->get_data(c, r, grid->columns[c].w, grid->rows[r].h, grid->x + (x - grid->x_pos),
                                    grid->y + (y - grid->y_pos), nSprite, grid);
                        }
                        pSprList->rgb.q = (c << 16) | r;
                        pSprList++;
                        nSprite++;

                        if (grid->playline.on) {
                            if (r == grid->playline.row && grid->playline.process == 0) {
                                grid->playline.process = 1;
                                playlineX = 0;
                                playlineY = y;
                                playlineH = grid->rows[r].h;
                                if (*grid->pVScroll) {
                                    playlineX = y;
                                    playlineY = 0;
                                }
                            }
                        }
                    } else {
                        if (end_row == grid->nr_rows && v > 0) {
                            end_row = r + 1;
                        }
                    }
                    y += grid->rows[r].h + grid->rows[r].spacing;
                }
            } else {
                if (v > 0) {
                    end_col = c;
                }
            }

            if (grid->playline.process == 1) {
                grid->playline.process = 2;
                if (*grid->pVScroll) {
                    playlineY = x;
                } else {
                    playlineX = x;
                }
            }
            x += grid->columns[c].w + grid->columns[c].spacing;
        }

        if (grid->bgnd_a) {
            pSprList->xyz1.x = (grid->x << 4) + 27648;
            pSprList->xyz1.y = (grid->y << 4) + 28672;
            pSprList->xyz1.z = grid->default_z_value;
            pSprList->xyz2.x = ((grid->x + grid->w) << 4) + 27648 + 16;
            pSprList->xyz2.y = ((grid->y + grid->h) << 4) + 28672 + 16;
            pSprList->xyz2.z = grid->default_z_value - 1;
            pSprList->rgb.r = grid->bgnd_r;
            pSprList->rgb.g = grid->bgnd_g;
            pSprList->rgb.b = grid->bgnd_b;
            pSprList->rgb.a = grid->bgnd_a;
            pSprList++;
            nSprite++;
        }

        if (grid->playline.process == 2) {
            int i;
            int dist;
            int offset;
            float add;
            float y;

            offset = 0;
            grid->playline.process = 3;
            if (*grid->pVScroll == 0) {
                dist = grid->playline.y2 - grid->playline.y1;
            } else {
                dist = grid->playline.x2 - grid->playline.x1;
            }
            if (grid->playline.sub_position) {
                offset = *grid->playline.sub_position * dist / grid->playline.max_sub_position;
            }
            add = offset / 16;

            if (*grid->pVScroll) {
                grid->playline.x1 = ((grid->x + (playlineX - grid->y_pos)) << 4) + 27648;
                grid->playline.y1 = (grid->y << 4) + 28672;
                grid->playline.x2 = grid->playline.x1 + (playlineH << 4);
                grid->playline.y2 = grid->playline.y1 + (grid->h << 4);
            } else {
                grid->playline.x1 = (grid->x << 4) + 27648;
                grid->playline.y1 = ((grid->y + (playlineY - grid->y_pos)) << 4) + 28672;
                grid->playline.x2 = grid->playline.x1 + (grid->w << 4);
                grid->playline.y2 = grid->playline.y1 + (playlineH << 4);
            }
            grid->playline.z1 = grid->default_z_value + 33;
            grid->playline.z2 = grid->default_z_value + 33;

            grid->playline.sprite->sprite_set->sprite_list[0].xyz1.x = grid->playline.x1;
            grid->playline.sprite->sprite_set->sprite_list[0].xyz1.y = grid->playline.y1;
            grid->playline.sprite->sprite_set->sprite_list[0].xyz2.x = grid->playline.x2;
            grid->playline.sprite->sprite_set->sprite_list[0].xyz2.y = grid->playline.y2;
            // BUG: the first one is meant for xyz1
            grid->playline.sprite->sprite_set->sprite_list[0].xyz2.z = grid->playline.z1;
            grid->playline.sprite->sprite_set->sprite_list[0].xyz2.z = grid->playline.z2;
            grid->playline.sprite->sprite_set->sprite_list[0].rgb.r = grid->playline.r;
            grid->playline.sprite->sprite_set->sprite_list[0].rgb.g = grid->playline.g;
            grid->playline.sprite->sprite_set->sprite_list[0].rgb.b = grid->playline.b;
            grid->playline.sprite->sprite_set->sprite_list[0].rgb.a = grid->playline.a;
            grid->playline.sprite->nr_sprites = 1;

            for (i = 0, y = 0; i < 16; i++, y += add) {
                if (*grid->pVScroll == 0) {
                    int nY;

                    nY = grid->playline.y1 + y;
                    grid->playline.line->line_set->line_list[i].xyz1.x = grid->playline.x1;
                    grid->playline.line->line_set->line_list[i].xyz2.x = grid->playline.x2;
                    grid->playline.line->line_set->line_list[i].xyz1.y = nY;
                    grid->playline.line->line_set->line_list[i].xyz2.y = nY;
                } else {
                    grid->playline.line->line_set->line_list[i].xyz1.x = (int) (grid->playline.x1 + y);
                    grid->playline.line->line_set->line_list[i].xyz2.x = (int) (grid->playline.x1 + y);
                    grid->playline.line->line_set->line_list[i].xyz1.y = grid->playline.y1;
                    grid->playline.line->line_set->line_list[i].xyz2.y = grid->playline.y2;
                }
                grid->playline.line->line_set->line_list[i].xyz1.z = grid->playline.z1 + 7;
                grid->playline.line->line_set->line_list[i].xyz2.z = grid->playline.z2 + 7;
                grid->playline.line->line_set->line_list[i].rgb.r = grid->playline.r;
                grid->playline.line->line_set->line_list[i].rgb.g = grid->playline.g;
                grid->playline.line->line_set->line_list[i].rgb.b = grid->playline.b;
                grid->playline.line->line_set->line_list[i].rgb.a = grid->playline.a * i / 16;
            }
            grid->playline.line->nr_lines = 16;
            grid->playline.process = 0;
        } else {
            grid->playline.sprite->nr_sprites = 0;
            grid->playline.line->nr_lines = 0;
        }

        grid->sprite->nr_sprites = nSprite;
        grid->far_x_scroll = x - grid->w;
        grid->far_y_scroll = y - grid->h;

        grid->selection.row_draw_start = start_row;
        grid->selection.row_draw_end = end_row - 2;
        grid->selection.column_draw_start = start_col;
        grid->selection.column_draw_end = end_col - 1;

        process_grid_selection(grid);

        grid->changed = 0;
    }
}

/*
================
initialise_grid

Gives all cells one size. Every fourth row is darker
================
*/
void initialise_grid(GRID *grid, int default_cell_width, int default_cell_height)
{
    int i;
    int x;
    int y;
    int xpos;
    int ypos;

    for (i = 0; i < grid->nr_rows; i++) {
        grid->rows[i].w = default_cell_width;
        grid->rows[i].h = default_cell_height;
        grid->rows[i].spacing = 2;
        if (i % 4 == 0) {
            grid->rows[i].r = 0;
            grid->rows[i].g = 0;
            grid->rows[i].b = 0;
        } else {
            grid->rows[i].r = 17;
            grid->rows[i].g = 11;
            grid->rows[i].b = 13;
        }
        grid->rows[i].a = 22;
    }

    for (i = 0; i < grid->nr_columns; i++) {
        grid->columns[i].w = default_cell_width;
        grid->columns[i].h = default_cell_height;
        grid->columns[i].spacing = 2;
        grid->columns[i].r = 90;
        grid->columns[i].g = 96;
        grid->columns[i].b = 94;
        grid->columns[i].a = 22;
    }

    grid->bgnd_a = 60;
    grid->bgnd_r = 150;
    grid->bgnd_g = 150;
    grid->bgnd_b = 150;

    i = 0;
    xpos = grid->x;
    for (x = 0; x < grid->max_visible_cols; x++) {
        ypos = grid->y;
        for (y = 0; y < grid->max_visible_rows; y++, i++) {
            grid->sprite->sprite_set->sprite_list[i].xyz1.x = (xpos << 4) + 27648;
            grid->sprite->sprite_set->sprite_list[i].xyz1.y = (ypos << 4) + 28672;
            grid->sprite->sprite_set->sprite_list[i].xyz2.x = ((xpos + default_cell_width) << 4) + 27648;
            grid->sprite->sprite_set->sprite_list[i].xyz2.y = ((ypos + default_cell_height) << 4) + 28672;
            grid->sprite->sprite_set->sprite_list[i].xyz1.z = grid->default_z_value + 1;
            grid->sprite->sprite_set->sprite_list[i].xyz2.z = grid->default_z_value + 1;
            grid->sprite->sprite_set->sprite_list[i].rgb.r = grid->rows->r + grid->columns->r;
            grid->sprite->sprite_set->sprite_list[i].rgb.g = grid->rows->g + grid->columns->g;
            grid->sprite->sprite_set->sprite_list[i].rgb.b = grid->rows->b + grid->columns->b;
            grid->sprite->sprite_set->sprite_list[i].rgb.a = grid->rows->a + grid->columns->a;
            ypos += default_cell_height + grid->rows->spacing;
        }
        xpos += default_cell_width + grid->columns->spacing;
    }
}

/*
================
create_grid
================
*/
inline GRID *create_grid(int x, int y, int w, int h, int nr_rows, int nr_columns, int max_visible_rows,
        int max_visible_cols, int default_cell_width, int default_cell_height, int default_z_value, int *pVScroll,
        char *filename, int line_nr)
{
    GRID *grid;

    scePrintf("create grid called from %s line %d\n", filename, line_nr);

    grid = memalign(64, sizeof(GRID));
    if (grid == NULL) {
        return NULL;
    }
    memset(grid, 0, sizeof(GRID));
    grid->x = x;
    grid->y = y;
    grid->w = w;
    grid->h = h;
    grid->nr_rows = nr_rows;
    grid->nr_columns = nr_columns;
    grid->max_visible_cols = max_visible_cols;
    grid->max_visible_rows = max_visible_rows;
    grid->default_z_value = default_z_value;
    grid->snap_x_on = 1;
    grid->snap_y_on = 1;
    grid->bDrawMainSpr = 1;
    grid->pVScroll = pVScroll;

    grid->rows = memalign(64, nr_rows * sizeof(ROW_COLUMN));
    memset(grid->rows, 0, nr_rows * sizeof(ROW_COLUMN));

    grid->columns = memalign(64, nr_columns * sizeof(ROW_COLUMN));
    memset(grid->columns, 0, nr_columns * sizeof(ROW_COLUMN));

    grid->sprite = create_sprite_list((max_visible_cols + 2) * (max_visible_rows + 2), default_cell_width,
            default_cell_height);
    grid->selection.sprite = create_sprite_list(1, 16, 16);
    grid->selection.sprite->nr_sprites = 0;
    grid->playline.sprite = create_sprite_list(1, 16, 16);
    grid->playline.sprite->nr_sprites = 0;
    grid->playline.line = create_line_list(16);
    grid->playline.line->nr_lines = 0;

    initialise_grid(grid, default_cell_width, default_cell_height);

    grid->changed = 1;
    grid->scrolled = 1;
    grid->precidence = 0;

    return grid;
}

/*
================
free_grid
================
*/
void free_grid(GRID *grid)
{
    free_sprite_list(grid->sprite);
    free_sprite_list(grid->selection.sprite);
    free_sprite_list(grid->playline.sprite);
    free_line_list(grid->playline.line);

    free(grid->rows);
    free(grid->columns);
    free(grid);
}

/*
================
prime_grid_scroll
================
*/
inline void prime_grid_scroll(GRID *grid)
{
    grid->scrolled = 0;
}

/*
================
scroll_grid_position
================
*/
void scroll_grid_position(GRID *grid, int x, int y)
{
    int maxx;
    int maxy;

    if (IsQwertyActive()) {
        return;
    }

    if (x) {
        if (*grid->pVScroll == 0) {
            maxx = (grid->columns[0].w + grid->columns[0].spacing) * grid->nr_columns - grid->w;
        } else {
            maxx = (grid->columns[0].w + grid->columns[0].spacing) * grid->nr_columns - grid->h;
        }
        grid->changed = 1;
        grid->scrolled = 1;

        grid->x_pos += x;
        grid->x_pos = MAX(grid->x_pos, 0);
        grid->x_pos = MIN(grid->x_pos, maxx);
        if (grid->x_pos < 0) {
            grid->x_pos = 0;
        }
        grid->last_x_scroll = x;
    }

    if (y) {
        if (*grid->pVScroll == 0) {
            maxy = (grid->rows[0].h + grid->rows[0].spacing) * grid->nr_rows - grid->h;
        } else {
            maxy = (grid->rows[0].h + grid->rows[0].spacing) * grid->nr_rows - grid->w;
        }
        grid->changed = 1;
        grid->scrolled = 1;

        grid->y_pos += y;
        grid->y_pos = MAX(grid->y_pos, 0);
        grid->y_pos = MIN(grid->y_pos, maxy);
        if (grid->y_pos < 0) {
            grid->y_pos = 0;
        }
        grid->last_y_scroll = y;
    }
}

/*
================
check_grid_bounds

Keeps the grid from being scrolled past its end
================
*/
void check_grid_bounds(GRID *grid)
{
    int maxx;
    int maxy;

    if (IsQwertyActive()) {
        return;
    }

    if (*grid->pVScroll == 0) {
        maxx = (grid->columns[0].w + grid->columns[0].spacing) * grid->nr_columns - grid->w;
    } else {
        maxx = (grid->columns[0].w + grid->columns[0].spacing) * grid->nr_columns - grid->h;
    }
    grid->changed = 1;
    grid->scrolled = 1;

    grid->x_pos = MAX(grid->x_pos, 0);
    grid->x_pos = MIN(grid->x_pos, maxx);
    if (grid->x_pos < 0) {
        grid->x_pos = 0;
    }
    grid->snap_to_x = grid->x_pos;

    if (*grid->pVScroll == 0) {
        maxy = (grid->rows[0].h + grid->rows[0].spacing) * grid->nr_rows - grid->h;
    } else {
        maxy = (grid->rows[0].h + grid->rows[0].spacing) * grid->nr_rows - grid->w;
    }
    grid->changed = 1;
    grid->scrolled = 1;

    grid->y_pos = MAX(grid->y_pos, 0);
    grid->y_pos = MIN(grid->y_pos, maxy);
    if (grid->y_pos < 0) {
        grid->y_pos = 0;
    }
    grid->snap_to_y = grid->y_pos;
}

/*
================
update_grid
================
*/
inline void update_grid(GRID *grid)
{
    grid->changed = 1;
}

/*
================
snap_grid_to_cell

After scrolling, moves the grid on until a whole cell is at its edge
================
*/
void snap_grid_to_cell(GRID *grid)
{
    int i;
    int x;
    int y;

    x = 0;
    y = 0;
    if (grid->snap_x_on && grid->x_pos != grid->snap_to_x) {
        x = 0;
        for (i = 0; i < grid->nr_columns; i++) {
            if (grid->x_pos == x) {
                break;
            }
            if (x < grid->x_pos && x + grid->columns[i].w > grid->x_pos) {
                if (grid->last_x_scroll > 0) {
                    if (grid->snap_x_on) {
                        grid->snap_to_x = x + grid->columns[i].w + grid->columns[i].spacing;
                    }
                    break;
                } else if (grid->last_x_scroll < 0) {
                    if (grid->snap_x_on) {
                        grid->snap_to_x = x;
                    }
                    break;
                }
            }
            x = x + grid->columns[i].w + grid->columns[i].spacing;
        }
    }

    if (grid->snap_y_on && grid->y_pos != grid->snap_to_y) {
        y = 0;
        for (i = 0; i < grid->nr_rows; i++) {
            if (grid->y_pos == y) {
                break;
            }
            if (y < grid->y_pos && y + grid->rows[i].h > grid->y_pos) {
                if (grid->last_y_scroll > 0) {
                    if (grid->snap_y_on) {
                        grid->snap_to_y = y + grid->rows[i].h + grid->rows[i].spacing;
                    }
                    break;
                } else if (grid->last_y_scroll < 0) {
                    if (grid->snap_y_on) {
                        grid->snap_to_y = y;
                    }
                    break;
                }
            }
            y = y + grid->rows[i].h + grid->rows[i].spacing;
        }
    }

    if (grid->snap_x_on && grid->x_pos < grid->snap_to_x) {
        grid->x_pos++;
        grid->changed = 1;
    }
    if (grid->snap_x_on && grid->x_pos > grid->snap_to_x) {
        grid->x_pos--;
        grid->changed = 1;
    }
    if (grid->snap_y_on && grid->y_pos < grid->snap_to_y) {
        grid->y_pos++;
        grid->changed = 1;
    }
    if (grid->snap_y_on && grid->y_pos > grid->snap_to_y) {
        grid->y_pos--;
        grid->changed = 1;
    }

    update_grid_sprites(grid, -1, -1);
}

/*
================
render_grid
================
*/
void render_grid(GRID *grid, int pointerX, int pointerY)
{
    int nYVals1;
    int nYVals2;

    nYVals1 = MAX(grid->y, 0);
    nYVals2 = MIN(grid->y + grid->h, 512);

    snap_grid_to_cell(grid);

    SetScissor(MAX(grid->x, 0), nYVals1, MIN(grid->x + grid->w, 640), nYVals2);

    if (grid->bDrawMainSpr) {
        render_sprite_list(grid->sprite);
    }
    if (grid->render_data) {
        grid->render_data(grid);
    }
    render_sprite_list(grid->selection.sprite);

    SetScissor(0, 0, 640, 512);
    grid->overgrid.found = process_row_column_at_cursor(grid, pointerX, pointerY, &grid->overgrid.row,
            &grid->overgrid.column, &grid->overgrid.x, &grid->overgrid.y, &grid->overgrid.w, &grid->overgrid.h);

    if (grid->playline.on) {
        render_sprite_list(grid->playline.sprite);
        render_line_list(grid->playline.line);
    }
}
