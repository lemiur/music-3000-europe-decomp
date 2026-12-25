// sprite.c -- lists of lines, sprites and triangles that are sent to the GS as they are: each has a GIF tag, then the
// registers of each piece Coordinates are in sixteenths of a pixel. The upper left corner of the screen is at 27648,
// 28672 (0x6C00, 0x7000).

#include "common.h"

/*
================
intialise_line_list
================
*/
void intialise_line_list(LINE_LIST *line_list)
{
    int i;
    LINE_SET *set;

    set = line_list->line_set;

    set->gif.nloop = line_list->nr_lines;
    set->gif.eop = 1;
    set->gif.pre = 0;
    set->gif.prim = 0;
    set->gif.flg = 1;
    set->gif.nreg = 4;
    set->gif.regs = 0x5510;

    for (i = 0; i < line_list->nr_lines; i++) {
        *(long *) &set->line_list[i].prim = 0x141;
        *(long *) &set->line_list[i].rgb = 0x3F80000080808080L;
        *(long *) &set->line_list[i].xyz1 = 0x70006C00;
        *(long *) &set->line_list[i].xyz2 = 0x70006C00;
    }
}

/*
================
create_line_list
================
*/
LINE_LIST *create_line_list(int nr_lines)
{
    LINE_LIST *line_list;

    line_list = memalign(64, sizeof(LINE_LIST));
    memset(line_list, 0, sizeof(*line_list));

    line_list->line_set = memalign(64, nr_lines * 32 + 64);
    memset(line_list->line_set, 0, nr_lines * 32 + 64);

    line_list->nr_lines = nr_lines;
    line_list->max_lines = nr_lines;

    intialise_line_list(line_list);

    return line_list;
}

/*
================
render_line_list
================
*/
void render_line_list(LINE_LIST *line_list)
{
    int dmasize = 0;

    if (line_list->nr_lines == 0) {
        return;
    }

    line_list->line_set->gif.nloop = line_list->nr_lines;

    dmasize = 32;
    dmasize *= line_list->nr_lines;
    dmasize += 16;
    dmasize /= 16;

    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) line_list->line_set & 0xFFFFFFF), dmasize, 95, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
    SYNC_PATH("sprite.c", 97);
}

/*
================
free_line_list
================
*/
int free_line_list(LINE_LIST *line_list)
{
    int retval = 0;

    if (line_list) {
        if (line_list->line_set) {
            free(line_list->line_set);
        }
        free(line_list);
    } else {
        retval--;
    }

    return retval;
}

/*
================
intialise_sprite_list_tex

Each sprite shows the whole picture
================
*/
void intialise_sprite_list_tex(SPRITE_LIST_TEX *sprite_list)
{
    int i;
    SPRITE_SET_TEX *set;

    set = sprite_list->sprite_set;

    set->gif.nloop = sprite_list->nr_sprites;
    set->gif.eop = 1;
    set->gif.pre = 0;
    set->gif.prim = 0;
    set->gif.flg = 1;
    set->gif.nreg = 6;
    set->gif.regs = 0x535310;

    for (i = 0; i < sprite_list->nr_sprites; i++) {
        *(long *) &set->sprite_list[i].prim = 0x156;
        *(long *) &set->sprite_list[i].rgb = 0x3F80000080808080L;
        *(long *) &set->sprite_list[i].uv1 = 0;
        *(long *) &set->sprite_list[i].xyz1 = 0x70006C00;
        *(long *) &set->sprite_list[i].uv2 = (sprite_list->tim2File->PictureHeader->ImageWidth << 4)
                | ((long) (sprite_list->tim2File->PictureHeader->ImageHeight << 4) << 16);
        *(long *) &set->sprite_list[i].xyz2 = (sprite_list->tim2File->PictureHeader->ImageWidth + 27648)
                | ((long) (sprite_list->tim2File->PictureHeader->ImageHeight + 28672) << 16);
    }
}

/*
================
intialise_sprite_list
================
*/
void intialise_sprite_list(SPRITE_LIST *sprite_list, int w, int h)
{
    int i;
    SPRITE_SET *set;

    set = sprite_list->sprite_set;

    set->gif0.nloop = 1;
    set->gif0.eop = 0;
    set->gif0.pre = 0;
    set->gif0.prim = 0;
    set->gif0.flg = 1;
    set->gif0.nreg = 2;
    set->gif0.regs = 16;

    *(long *) &set->prim = 326;

    set->gif1.nloop = sprite_list->nr_sprites;
    set->gif1.eop = 1;
    set->gif1.pre = 0;
    set->gif1.prim = 0;
    set->gif1.flg = 1;
    set->gif1.nreg = 3;
    set->gif1.regs = 0x551;

    for (i = 0; i < sprite_list->nr_sprites; i++) {
        *(long *) &set->sprite_list[i].rgb = 0x3F80000080808080L;
        *(long *) &set->sprite_list[i].xyz1 = 0x70006C00;
        *(long *) &set->sprite_list[i].xyz2 = (w + 27648) | ((long) (h + 28672) << 16);
    }
}

/*
================
create_sprite_list_tex
================
*/
SPRITE_LIST_TEX *create_sprite_list_tex(TIM2_FILE *tim2File, int nr_sprites)
{
    SPRITE_LIST_TEX *sprite_list;

    sprite_list = memalign(64, sizeof(SPRITE_LIST_TEX));
    memset(sprite_list, 0, sizeof(*sprite_list));

    sprite_list->tim2File = tim2File;

    sprite_list->sprite_set = memalign(64, nr_sprites * 48 + 64);
    memset(sprite_list->sprite_set, 0, nr_sprites * 48 + 64);

    sprite_list->nr_sprites = nr_sprites;
    sprite_list->max_sprites = nr_sprites;

    intialise_sprite_list_tex(sprite_list);

    return sprite_list;
}

/*
================
create_sprite_list
================
*/
SPRITE_LIST *create_sprite_list(int nr_sprites, int w, int h)
{
    int nMemSize;
    SPRITE_LIST *sprite_list;

    sprite_list = memalign(64, sizeof(SPRITE_LIST));
    memset(sprite_list, 0, sizeof(*sprite_list));

    nMemSize = ((nr_sprites + 1) & ~1) * 48;
    sprite_list->sprite_set = memalign(64, nMemSize);
    memset(sprite_list->sprite_set, 0, nMemSize);

    sprite_list->nr_sprites = nr_sprites;
    sprite_list->max_sprites = nr_sprites;

    intialise_sprite_list(sprite_list, w, h);

    return sprite_list;
}

/*
================
free_sprite_list_tex
================
*/
int free_sprite_list_tex(SPRITE_LIST_TEX *sprite_list)
{
    int retval = 0;

    if (sprite_list) {
        if (sprite_list->sprite_set) {
            free(sprite_list->sprite_set);
        }
        free(sprite_list);
    } else {
        retval--;
    }

    return retval;
}

/*
================
free_sprite_list
================
*/
int free_sprite_list(SPRITE_LIST *sprite_list)
{
    int retval = 0;

    if (sprite_list) {
        if (sprite_list->sprite_set) {
            free(sprite_list->sprite_set);
        }
        free(sprite_list);
    } else {
        retval--;
    }

    return retval;
}

/*
================
render_sprite_list_tex
================
*/
void render_sprite_list_tex(SPRITE_LIST_TEX *sprite_list)
{
    int dmasize;

    if (sprite_list->nr_sprites == 0) {
        return;
    }
    SYNC_PATH("sprite.c", 304);
    DMAselectTIM2(sprite_list->tim2File, 1, 0, 0, 0);

    sprite_list->sprite_set->gif.nloop = sprite_list->nr_sprites;

    dmasize = 48;
    dmasize *= sprite_list->nr_sprites;
    dmasize += 16;
    dmasize /= 16;

    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) sprite_list->sprite_set & 0xFFFFFFF), dmasize, 320, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
    SYNC_PATH("sprite.c", 322);
}

/*
================
render_sprite_list
================
*/
void render_sprite_list(SPRITE_LIST *sprite_list)
{
    int dmasize;

    if (sprite_list->nr_sprites == 0) {
        return;
    }
    dmasize = sprite_list->nr_sprites;
    sprite_list->sprite_set->gif1.nloop = dmasize;

    dmasize *= 24;
    dmasize += 48;
    dmasize >>= 4;

    if (sprite_list->nr_sprites & 1) {
        dmasize++;
    }
    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) sprite_list->sprite_set & 0xFFFFFFF), dmasize, 349, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
    SYNC_PATH("sprite.c", 351);
}

/*
================
intialise_tri_list
================
*/
void intialise_tri_list(TRI_LIST *tri_list)
{
    int i;
    TRI_SET *set = tri_list->tri_set;

    set->gif.nloop = tri_list->nr_tris;
    set->gif.eop = 1;
    set->gif.pre = 0;
    set->gif.prim = 0;
    set->gif.flg = 1;
    set->gif.nreg = 6;
    set->gif.regs = 0x55510;

    for (i = 0; i < tri_list->nr_tris; i++) {
        *(long *) &set->tri_list[i].prim = 0x143;
        *(long *) &set->tri_list[i].rgb = 0x3F80000080808080L;
        *(long *) &set->tri_list[i].xyz1 = 0x70006C00;
        *(long *) &set->tri_list[i].xyz2 = 0x70006C00;
        *(long *) &set->tri_list[i].xyz3 = 0x70006C00;
    }
}

/*
================
create_tri_list
================
*/
TRI_LIST *create_tri_list(int nr_tris)
{
    TRI_LIST *tri_list;

    tri_list = memalign(64, sizeof(TRI_LIST));
    memset(tri_list, 0, sizeof(*tri_list));

    tri_list->tri_set = memalign(64, nr_tris * 48 + 64);
    memset(tri_list->tri_set, 0, nr_tris * 48 + 64);

    tri_list->nr_tris = nr_tris;
    tri_list->max_tris = nr_tris;

    intialise_tri_list(tri_list);

    return tri_list;
}

/*
================
free_tri_list
================
*/
int free_tri_list(TRI_LIST *tri_list)
{
    if (tri_list) {
        if (tri_list->tri_set) {
            free(tri_list->tri_set);
        }
        free(tri_list);
        return 0;
    } else {
        return -1;
    }
}

/*
================
render_tri_list
================
*/
void render_tri_list(TRI_LIST *tri_list)
{
    int dmasize = 0;

    if (tri_list->nr_tris == 0) {
        return;
    }
    SYNC_PATH("sprite.c", 438);
    tri_list->tri_set->gif.nloop = tri_list->nr_tris;

    dmasize = 48;
    dmasize *= tri_list->nr_tris;
    dmasize += 16;
    dmasize /= 16;

    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) tri_list->tri_set & 0xFFFFFFF), dmasize, 449, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
    SYNC_PATH("sprite.c", 451);
}

/*
================
intialise_tri_list_tex
================
*/
void intialise_tri_list_tex(TRI_LIST_TEX *tri_list)
{
    int i;
    TRI_SET_TEX *set = tri_list->tri_set;

    set->gif.nloop = tri_list->nr_tris;
    set->gif.eop = 1;
    set->gif.pre = 0;
    set->gif.prim = 0;
    set->gif.flg = 1;
    set->gif.nreg = 8;
    set->gif.regs = 0x53535310;

    for (i = 0; i < tri_list->nr_tris; i++) {
        *(long *) &set->tri_list[i].prim = 0x153;
        *(long *) &set->tri_list[i].rgb = 0x3F80000080808080L;

        *(long *) &set->tri_list[i].uv1 = 0;
        *(long *) &set->tri_list[i].xyz1 = 0x70006C00;

        *(long *) &set->tri_list[i].uv2 = 0;
        *(long *) &set->tri_list[i].xyz2 = 0x70006C00;

        *(long *) &set->tri_list[i].uv3 = 0;
        *(long *) &set->tri_list[i].xyz3 = 0x70006C00;
    }
}

/*
================
create_tri_list_tex
================
*/
TRI_LIST_TEX *create_tri_list_tex(TIM2_FILE *tim2File, int nr_tris)
{
    TRI_LIST_TEX *tri_list;

    tri_list = memalign(64, sizeof(TRI_LIST_TEX));
    memset(tri_list, 0, sizeof(*tri_list));

    tri_list->tim2File = tim2File;

    tri_list->tri_set = memalign(64, nr_tris * 64 + 64);
    memset(tri_list->tri_set, 0, nr_tris * 64 + 64);

    tri_list->nr_tris = nr_tris;
    tri_list->max_tris = nr_tris;

    intialise_tri_list_tex(tri_list);

    return tri_list;
}

/*
================
free_tri_list_tex
================
*/
int free_tri_list_tex(TRI_LIST_TEX *tri_list)
{
    if (tri_list) {
        if (tri_list->tri_set) {
            free(tri_list->tri_set);
        }
        free(tri_list);
        return 0;
    } else {
        return -1;
    }
}

/*
================
render_tri_list_tex
================
*/
void render_tri_list_tex(TRI_LIST_TEX *tri_list)
{
    int dmasize;

    if (tri_list->nr_tris == 0) {
        return;
    }

    SYNC_PATH("sprite.c", 548);
    DMAselectTIM2(tri_list->tim2File, 1, 0, 0, 0);

    tri_list->tri_set->gif.nloop = tri_list->nr_tris;

    dmasize = 64;
    dmasize *= tri_list->nr_tris;
    dmasize += 16;
    dmasize /= 16;

    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) tri_list->tri_set & 0xFFFFFFF), dmasize, 562, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
}

/*
================
intialise_tri_list_smooth

Triangles with a colour at each corner
================
*/
void intialise_tri_list_smooth(TRI_LIST_SMOOTH *tri_list)
{
    int i;
    TRI_SET_SMOOTH *set = tri_list->tri_set;

    set->gif.nloop = tri_list->nr_tris;
    set->gif.eop = 1;
    set->gif.pre = 0;
    set->gif.prim = 0;
    set->gif.flg = 1;
    set->gif.nreg = 8;
    set->gif.regs = 0x5151510;

    for (i = 0; i < tri_list->nr_tris; i++) {
        *(long *) &set->tri_list[i].prim = 0x14B;

        *(long *) &set->tri_list[i].rgb1 = 0x3F80000080808080L;

        *(long *) &set->tri_list[i].xyz1 = 0x70006C00;

        *(long *) &set->tri_list[i].rgb2 = 0x3F80000080808080L;

        *(long *) &set->tri_list[i].xyz2 = 0x70006C00;

        *(long *) &set->tri_list[i].rgb3 = 0x3F80000080808080L;

        *(long *) &set->tri_list[i].xyz3 = 0x70006C00;
    }
}

/*
================
create_tri_list_smooth
================
*/
TRI_LIST_SMOOTH *create_tri_list_smooth(int nr_tris)
{
    TRI_LIST_SMOOTH *tri_list;

    tri_list = memalign(64, sizeof(TRI_LIST_SMOOTH));
    memset(tri_list, 0, sizeof(*tri_list));

    tri_list->tri_set = memalign(64, nr_tris * 64 + 64);
    memset(tri_list->tri_set, 0, nr_tris * 64 + 64);

    tri_list->nr_tris = nr_tris;
    tri_list->max_tris = nr_tris;

    intialise_tri_list_smooth(tri_list);

    return tri_list;
}

/*
================
free_tri_list_smooth
================
*/
int free_tri_list_smooth(TRI_LIST_SMOOTH *tri_list)
{
    if (tri_list) {
        if (tri_list->tri_set) {
            free(tri_list->tri_set);
        }
        free(tri_list);
        return 0;
    } else {
        return -1;
    }
}

/*
================
render_tri_list_smooth
================
*/
void render_tri_list_smooth(TRI_LIST_SMOOTH *tri_list)
{
    int dmasize;

    if (tri_list->nr_tris == 0) {
        return;
    }

    tri_list->tri_set->gif.nloop = tri_list->nr_tris;

    SYNC_PATH("sprite.c", 663);
    dmasize = 64;
    dmasize *= tri_list->nr_tris;
    dmasize += 16;
    dmasize /= 16;

    FlushCache(0);
    SYNC_ALL();
    DBGsceDmaSendN2(dmaGIF, (void *) ((int) tri_list->tri_set & 0xFFFFFFF), dmasize, 672, "sprite.c");
    sceDmaSync(dmaGIF, 0, 0);
}
