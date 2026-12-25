// tutorial.c -- the tutorial: the menu with its 19 lessons, and the lessons, which take the player through the game
// step by step A lesson is a list of steps (LESSON_STEP in lessons.c). A step's type says what the player should do,
// data, gridx and gridy with what or where, and text which message is shown. While a lesson runs tutinput() takes away
// every button that isn't part of the step. nextstep() is called when the step is done: from here, or from the
// callback_... functions, which the other files call when something happens. exittutmode isn't 0 once the player leaves
// the lesson: the buttons to close everything are pressed for them then. nousb is set if no USB device is there for the
// lesson about recording.

#include "common.h"

int nousb = 0;
int loadedgfx = 0;
int njoyicon = 0;
int debuglanguage = 0;
int nrow = 0;
int currentlanguage = -1;
char *languagefile = NULL;
int debug_tutorial = 0;
int exittutmode = 0;
int tutframe = 0;
int tutorialmode = 0;
int oldclick = 0;
int istep = 0;
LESSON_HEAD *less = NULL;
int demoframes = 0;
int clearsongdata = 0;
int checkstage = 0;
int tutorial_mode_active = 0;
int tutorial_number = 0;
int line_number = 0;
int removelanguages = 0;
int notooltip = 1;
int nomorev2mmode;
int lastplayposition;
JOYICON joyicon[64];
int box_z;
int text_z;
int box_tl[2];
int box_tr[2];
int box_bl[2];
int box_br[2];
int box_l[16][2];
int box_r[16][2];
int box_t[2][2];
int box_b[2][2];
int box_m[2][16][2];
int iconlookup[PAD_NUMBER];
int goodhumariff;
int notecount;
int tuticon[43];
char tempbuffer[1024];
char tutbuffer[1024];
int ironic_icons[32];
BUTTON *spiderman[19];
BUTTON *launch;
int goforit;
TYPE_OPTIONS optionsbackup;
int backup_DEFAULT_NOTE_WIDTH;
int backup_DEFAULT_NOTE_HEIGHT;
int backup_DEFAULT_RIFF_WIDTH;
int backup_DEFAULT_RIFF_HEIGHT;

/*
================
pointeroverbutton
================
*/
int pointeroverbutton(BUTTON *btn)
{
    if (pointer.x < btn->x || btn->x + btn->width < pointer.x || pointer.y < btn->y
            || btn->y + btn->height < pointer.y) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
pointeroverbutton2

For an entry of the library's list, which is as wide as the list
================
*/
int pointeroverbutton2(BUTTON *btn)
{
    int kludgewidth;

    kludgewidth = LIB_VARS[current_library].item_listbox->nWidth;
    kludgewidth <<= 4;
    if (pointer.x < btn->x || btn->x + kludgewidth < pointer.x || pointer.y < btn->y
            || btn->y + btn->height < pointer.y) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
getbuttonxy
================
*/
void getbuttonxy(BUTTON *b, int *x, int *y)
{
    if (!b) {
        *x = *y = 0;
    } else {
        *x = (b->x + (b->width >> 1)) >> 4;
        *y = (b->y + (b->height >> 1)) >> 4;
        *x -= 7;
        *y -= 7;
    }
}

/*
================
getbuttonxy2
================
*/
void getbuttonxy2(BUTTON *b, int *x, int *y)
{
    int kludgewidth;

    kludgewidth = LIB_VARS[current_library].item_listbox->nWidth;
    kludgewidth <<= 4;

    if (!b) {
        *x = *y = 0;
    } else {
        *x = (b->x + (kludgewidth >> 1)) >> 4;
        *y = (b->y + (b->height >> 1)) >> 4;
        *x -= 7;
        *y -= 7;
    }
}

/*
================
stepinfo
================
*/
void stepinfo(void)
{
    LESSON_STEP *s;

    s = &less->step[istep];
    scePrintf("step %d: type = %d\n", istep, s->type);
}

/*
================
formatstring

Breaks a text into lines of at most nw characters and returns their number
================
*/
int formatstring(char *s, int nw)
{
    char *to;
    char *from;
    int finished;
    int n;
    int j;
    int nline;

    to = tempbuffer;
    from = s;
    n = 0;
    nline = 0;
    while (1) {
        if (nw >= strlen(from)) {
            break;
        }
        finished = 0;
        for (j = nw; j >= 0; j--) {
            switch (from[j]) {
            case '\t':
            case ' ':
                finished = 1;
                break;
            }
            if (finished) {
                break;
            }
        }
        if (finished == 0) {
            scePrintf("Failed to format string:\n%s\n", s);

            while (1) {
            }
        }
        memcpy(to, from, j);
        to += j;
        from += j;
        *to++ = '\n';
        nline++;

        do {
            switch (*from) {
            case '\t':
            case ' ':
                finished = 0;
                from++;
                break;
            default:
                finished = 1;
                break;
            }
        } while (finished == 0);
    }

    nline = MAX(1, nline);
    strcpy(to, from);
    strcpy(s, tempbuffer);
    return nline;
}

/*
================
getstring
================
*/
char *getstring(int val)
{
    return lesson_string[val];
}

/*
================
getgridpixel
================
*/
void getgridpixel(GRID *g, int *x, int *y, int gridx, int gridy)
{
    if (*g->pVScroll) {
        *y = g->x - g->x_pos;
        *x = g->y - g->y_pos;
    } else {
        *x = g->x - g->x_pos;
        *y = g->y - g->y_pos;
    }
    *x += (g->rows->w + g->rows->spacing) * gridx;
    *y += (g->columns->h + g->rows->spacing) * gridy;
}

/*
================
getkeyid
================
*/
int getkeyid(int key)
{
    switch (key) {
    case PAD_ACTION:
        return options.action;
        break;
    case PAD_CROSS:
        return options.accept;
        break;
    case PAD_SQUARE:
        return options.delete;
        break;
    case PAD_TRIANGLE:
        return options.cancel;
        break;
    }
    scePrintf("PROGRAM ERROR\n");
    scePrintf("tutorial.c line %d\n", 314);
    while (1) {
    }
}

/*
================
goodmemcard

Is there a card with 4 MB of free space, or one that can be formatted?
================
*/
int goodmemcard(void)
{
    int j;

    for (j = 1; j < 2; j++) {    // only the first card
        memcard_change_device(j);
        if (memcard_type == 2) {
            if (memcard_format) {
                if (memcard_space > 4000) {
                    return 1;
                }
            } else {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
getjoyicon
================
*/
int getjoyicon(int id)
{
    switch (id) {
    case 0:
        return ICON_CONFIRM_TRIANGLE;
        break;
    case 3:
        return ICON_CONFIRM_SQUARE;
        break;
    case 2:
        return ICON_CONFIRM_CROSS;
        break;
    case 1:
        return ICON_CONFIRM_CIRCLE;
        break;
    case 4:
        return ICON_CONFIRM_CIRCLE;
        break;
    case 5:
        return ICON_CONFIRM_CIRCLE;
        break;
    default:
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 353);
        while (1) {
        }
        return 0;
    }
}

char *english_stick[] = { "Left analogue stick", "Right analogue stick", "Direction Pad" };

/*
================
checkformat

If the text goes on with the key, writes what it stands for: # and the icon's number in two bytes, or the name of a
button
================
*/
int checkformat(char **from, char **to, char *key, int id)
{
    int j = 0;

    if (*from != strstr(*from, key)) {
        return 0;
    }
    *from = &(*from)[strlen(key)];
    switch (id) {
    case PAD_ACTION:
        j = options.action;
        break;
    case PAD_TRIANGLE:
        j = options.cancel;
        break;
    case PAD_SQUARE:
        j = options.delete;
        break;
    case PAD_CIRCLE:
        j = options.circle;
        break;
    case PAD_CROSS:
        j = options.accept;
        break;
    case PAD_TRUE_TRIANGLE:
        j = 0;
        break;
    case PAD_TRUE_SQUARE:
        j = 3;
        break;
    case PAD_TRUE_CIRCLE:
        j = 1;
        break;
    case PAD_TRUE_CROSS:
        j = 2;
        break;
    case PAD_MOVEPOINTER:
        strcpy(*to, getstring(options.move_pointer + 14));
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    case PAD_SCROLL:
        strcpy(*to, getstring(options.scroll + 14));
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    case PAD_SAS:
        switch (the_language) {
        case 1:
            strcpy(*to, "START and SELECT button");
            break;
        case 2:
            strcpy(*to, "touche START (de mise en marche) et touche SELECT (de sélection)");
            break;
        case 3:
            strcpy(*to, "START-Taste und SELECT-Taste");
            break;
        case 4:
            strcpy(*to, "tasto START (avvio) e tasto SELECT (selezione)");
            break;
        case 5:
            strcpy(*to, "botón START (inicio) y botón SELECT (selección)");
            break;
        }
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    case PAD_START:
        switch (the_language) {
        case 1:
            strcpy(*to, "START");
            break;
        case 2:
            strcpy(*to, "START (de mise en marche)");
            break;
        case 3:
            strcpy(*to, "START");
            break;
        case 4:
            strcpy(*to, "START (avvio)");
            break;
        case 5:
            strcpy(*to, "START (inicio)");
            break;
        }
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    case PAD_SELECT:
        switch (the_language) {
        case 1:
            strcpy(*to, "SELECT");
            break;
        case 2:
            strcpy(*to, "SELECT (de sélection)");
            break;
        case 3:
            strcpy(*to, "SELECT");
            break;
        case 4:
            strcpy(*to, "SELECT (selezione)");
            break;
        case 5:
            strcpy(*to, "SELECT (selección)");
            break;
        }
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    }
    switch (j) {
    case 0:
        j = ICON_CONFIRM_TRIANGLE;
        break;
    case 2:
        j = ICON_CONFIRM_CROSS;
        break;
    case 3:
        j = ICON_CONFIRM_SQUARE;
        break;
    case 1:
        j = ICON_CONFIRM_CIRCLE;
        break;
    case 5:
        strcpy(*to, "R3");
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    case 4:
        strcpy(*to, "L3");
        *to = &(*to)[strlen(*to)];
        return 1;
        break;
    }
    **to = '#';
    *to += 1;

    **to = j >> 8;
    *to += 1;
    **to = j & 0xFF;
    *to += 1;
    **to = '\0';
    return 1;
}

/*
================
drawtutmessage

Checks whether the step is done, and draws its message and the arrows
================
*/
void drawtutmessage(void)
{
    LESSON_STEP *s;
    int x[2];
    int y[2];
    int w;
    int h;
    int finished;
    int icon;
    int nicon;
    int nline;
    int j;
    int x0;
    int x1;
    int boxw;
    int boxh;
    int domessage;
    int jj;
    char *message;
    char *from;
    char *to;
    char *startstring;
    GRID *g;
    SLIDERDATA sd;
    BUTTON *b;
    static int old_huma_mode = -1;

    if (huma_mode != old_huma_mode) {
        old_huma_mode = huma_mode;
        scePrintf("Changed huma_mode to %d\n", huma_mode);
    }

    if (new_mode == 18) {
        return;
    }
    if (!(tutorialmode && exittutmode == 0)) {
        return;
    }
    undrawjoyicon();

    if (loadedgfx == 0) {
        loadedgfx = 1;
        loadlessongfx();
    }
    s = &less->step[istep];
    tutframe++;

    if (s->type == 88) {
        getsliderdata(s->data, &sd);
        getsliderdata(s->data, &sd);
    }

    if (s->type == 9) {
        box_z = 63998;
        text_z = 63999;
    } else {
        box_z = 31000;
        text_z = 31100;
    }

    for (j = 0; j < PAD_NUMBER; j++) {
        iconlookup[j] = -1;
    }

    iconlookup[PAD_CROSS] = getjoyicon(options.cross);
    iconlookup[PAD_SQUARE] = getjoyicon(options.square);
    iconlookup[PAD_TRIANGLE] = getjoyicon(options.triangle);
    iconlookup[PAD_ACTION] = getjoyicon(options.action);
    iconlookup[PAD_START] = ICON_CONFIRM_CROSS;
    iconlookup[PAD_SELECT] = ICON_CONFIRM_CROSS;

    switch (s->type) {
    case 96:
        if (s->data2 == get_videoslider_red()) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 521);
            nextstep();
        }
        break;
    case 95:
        if (current_mode == 1) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 526);
            nextstep();
        }
        break;
    case 86:
        if (huma_samplea_playing) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 530);
            nextstep();
        }
        break;
    case 85:
        if (s->data2 == usb_or_cd) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 534);
            nextstep();
        }
        break;
    case 78:
        j = getslider(s->data);
        if (s->data2 == get_slider_value(j)) {
            scePrintf("Set desired value on slider\n");
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 541);
            nextstep();
        }
        break;
    case 87:
        if (huma_samplea_playing == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 545);
            nextstep();
        }
        break;
    case 76:
        if (PS_song_mode == 1) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 548);
            nextstep();
        }
        break;
    case 72:
        break;
    case 69:
        switch (s->data) {
        case 31:
            if (sample_rate == s->data2) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 556);
                nextstep();
            }
            break;
        case 23:
            if (hum_type == s->data2) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 559);
                nextstep();
            }
            break;
        case 25:
            if (LIB_VARS[current_library].categoryindex == s->data2) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 563);
                nextstep();
            }
            break;
        case 27:
            if (LIB_VARS[current_library].subcategoryindex == s->data2) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 568);
                nextstep();
            }
            break;
        default:
            break;
        }
        break;
    case 70:
        if (huma_mode == HUMA_MODE_RECORDING) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 577);
            nextstep();
        }
        break;
    case 71:
        if (huma_mode != HUMA_MODE_RECORDING) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 583);
            nextstep();
        }
        break;
    case 63:
        scePrintf("Set start bpm\n");
        scePrintf("bpm_vol_editing.from=%d\n", bpm_vol_editing.from);
        x0 = s->data - 10;
        x1 = s->data + 10;
        if (bpm_vol_editing.from > x0 && bpm_vol_editing.from < x1) {
            bpm_vol_editing.from = s->data;
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 594);
            nextstep();
        }
        break;
    case 64:
        scePrintf("bpm_vol_editing.to=%d\n", bpm_vol_editing.from);
        x0 = s->data - 10;
        x1 = s->data + 10;
        if (bpm_vol_editing.to > x0 && bpm_vol_editing.to < x1) {
            bpm_vol_editing.to = s->data;
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 604);
            nextstep();
        }
        break;
    case 0:
        if (LIB_VARS[current_library].categoryindex == s->data) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 610);
            nextstep();
        }
        break;
    case 1:
        if (LIB_VARS[current_library].subcategoryindex == s->data) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 616);
            nextstep();
        }
        break;
    case 20:
        if (PS_song_mode != 3) {
            enable_pointer();
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 622);
            nextstep();
        }
        break;
    case 45:
        jj = channels[preview_sample_channel].position;
        if (lastplayposition > jj) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 628);
            nextstep();
        }
        lastplayposition = jj;
        // fall through
    case 8:
    case 27:
        if (song_selection_mode == 2) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 637);
            nextstep();
        }
        break;
    case 21:
        if (song_selection_mode == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 642);
            nextstep();
        }
        break;
    case 66:
        break;
    case 46:
        break;
    }

    nicon = 1;
    switch (s->type) {
    case 97:
        getbuttonxy(getbutton(98), x, y);
        break;
    case 91:
    case 92:
        b = get_vepoint_button();
        x[0] = b->x >> 4;
        y[0] = b->y >> 4;
        break;
    case 88:
    case 89:
        getsliderdata(s->data, &sd);
        x[0] = sd.x;
        y[0] = sd.y;
        break;
    case 78:
        for (j = 0; j < 2; j++) {
            getbuttonxy(slider_button(getslider(s->data), j), &x[j], &y[j]);
        }
        nicon = 2;
        break;
    case 85:
        getbuttonxy(getbutton(44), x, y);
        break;
    case 70:
    case 71:
        getbuttonxy(getbutton(28), x, y);
        break;
    case 72:
        getbuttonxy(getbutton(s->data), x, y);
        break;
    case 69:
        getbuttonxy(getbutton(s->data), x, y);
        break;
    case 65:
        nicon = 1;
        getbuttonxy(getbutton(s->data + 12), x, y);
        break;
    case 63:
        nicon = 2;
        getbuttonxy(getbutton(16), x, y);
        getbuttonxy(getbutton(17), &x[1], &y[1]);
        break;
    case 64:
        nicon = 2;
        getbuttonxy(getbutton(18), x, y);
        getbuttonxy(getbutton(19), &x[1], &y[1]);
        break;
    case 0:
        nicon = 2;
        getbuttonxy(cat_prev(), x, y);
        getbuttonxy(cat_next(), &x[1], &y[1]);
        break;
    case 1:
        getbuttonxy(sub_cat_prev(), x, y);
        getbuttonxy(sub_cat_next(), &x[1], &y[1]);
        nicon = 2;
        break;
    case 2:
    case 19:
    case 23:
    case 44:
    case 84:
    case 93:
        getbuttonxy2(LIB_VARS[current_library].item_listbox->ppButtons[s->data], x, y);
        break;
    case 31:
        getbuttonxy(qwerty_get_letter_button(s->data), x, y);
        nicon = 1;
        break;
    case 32:
        getbuttonxy(qwerty_get_uppercase_button(), x, y);
        nicon = 1;
        break;
    case 33:
        getbuttonxy(qwerty_get_special_button(), x, y);
        nicon = 1;
        break;
    case 36:
        getbuttonxy(qwerty_get_space_button(), x, y);
        nicon = 1;
        break;
    case 35:
        getbuttonxy(qwerty_get_accept_button(), x, y);
        nicon = 1;
        break;
    case 38:
        getbuttonxy(getbutton(s->data), x, y);
        nicon = 1;
        break;
    case 37:
        getbuttonxy(library_icon[LIBRARY_MEMCARD].buttonhandle, x, y);
        nicon = 1;
        break;
    case 25:
    case 26:
    case 27:
    case 28:
    case 51:
    case 82:
    case 106:
        getgridpixel(video_grid, x, y, s->gridx, s->gridy);
        break;
    case 54:
        g = number_mute_grid;
        x[0] = g->x - g->x_pos;
        y[0] = g->y - g->y_pos;
        x[0] += (g->rows->w + g->rows->spacing) >> 2;
        break;
    case 53:
    case 55:
        g = number_grid;
        x[0] = g->x - g->x_pos;
        y[0] = g->y - g->y_pos;
        x[0] += (g->rows->w + g->rows->spacing) >> 2;
        y[0] += s->gridy * (g->columns->h + g->rows->spacing);
        break;
    case 9:
        x[0] = current_doughnut->option[s->data].x;
        y[0] = current_doughnut->option[s->data].y;
        break;
    case 3:
    case 4:
    case 7:
    case 8:
    case 10:
    case 13:
    case 22:
    case 29:
    case 43:
    case 67:
    case 68:
    case 73:
    case 81:
    case 108:
        getgridpixel(song_grid, x, y, s->gridx, s->gridy);
        break;
    case 11:
    case 12:
    case 47:
    case 48:
    case 49:
        getgridpixel(riff_grid, x, y, s->gridx, s->gridy);
        break;
    case 60:
    case 61:
    case 62:
        g = fx_grid;
        x[0] = g->x - g->x_pos;
        y[0] = g->y - g->y_pos;
        x[0] += s->gridx * (g->rows->w + g->rows->spacing);
        y[0] += s->gridy * (g->columns->h + g->rows->spacing);
        break;
    case 96:
        nicon = 1;
        getbuttonxy(getbutton(87), x, y);
        getbuttonxy(getbutton(88), &x[1], &y[1]);
        x[0] = (x[0] + x[1]) / 2;
        y[0] = (y[0] + y[1]) / 2;
        break;
    case 5:
    case 20:
    case 21:
    case 30:
    case 34:
    case 40:
    case 41:
    case 45:
    case 50:
    case 52:
    case 56:
    case 57:
    case 58:
    case 59:
    case 66:
    case 74:
    case 75:
    case 76:
    case 77:
    case 79:
    case 80:
    case 86:
    case 87:
    case 94:
    case 95:
    case 99:
    case 100:
    case 109:
    case 112:
    case 113:
    case 114:
        nicon = 0;
        x[0] = 300;
        y[0] = 300;
        break;
    case 6:
        nicon = 0;
        x[0] = s->offx;
        y[0] = s->offx;
        break;
    case 39:
    case 105:
        nicon = 0;
        x[0] = 480;
        y[0] = 0;
        break;
    case 46:
    case 90:
    case 110:
        nicon = 0;
        x[0] = 0;
        y[0] = 0;
        break;
    case 101:
    case 103:
    case 104:
        if (!djmode()) {
            getdjsquare(s->gridx, s->gridy, x, y);
        } else {
            nicon = 0;
        }
        break;
    case 98:
    case 102:
        nicon = 0;
        x[0] = 0;
        y[0] = 0;
        break;
    }
    if (nousb) {
        nicon = 0;
    }

    message = getstring(s->text);
    from = message;
    finished = 0;
    to = tutbuffer;
    while (finished == 0) {
        switch (*from) {
        case '<':
            if (checkformat(&from, &to, "<RAB>", PAD_ACTION)) {
                continue;
            }
            if (checkformat(&from, &to, "<START>", PAD_START)) {
                continue;
            }
            if (checkformat(&from, &to, "<SELECT>", PAD_SELECT)) {
                continue;
            }
            if (checkformat(&from, &to, "<TRIANGLE>", PAD_TRIANGLE)) {
                continue;
            }
            if (checkformat(&from, &to, "<SQUARE>", PAD_SQUARE)) {
                continue;
            }
            if (checkformat(&from, &to, "<CIRCLE>", PAD_CIRCLE)) {
                continue;
            }
            if (checkformat(&from, &to, "<CROSS>", PAD_CROSS)) {
                continue;
            }
            if (checkformat(&from, &to, "<SAS>", PAD_TRIANGLE)) {    // BUG? PAD_SAS is never used
                continue;
            }
            if (checkformat(&from, &to, "<TRUE_TRIANGLE>", PAD_TRUE_TRIANGLE)) {
                continue;
            }
            if (checkformat(&from, &to, "<TRUE_SQUARE>", PAD_TRUE_SQUARE)) {
                continue;
            }
            if (checkformat(&from, &to, "<TRUE_CIRCLE>", PAD_TRUE_CIRCLE)) {
                continue;
            }
            if (checkformat(&from, &to, "<TRUE_CROSS>", PAD_TRUE_CROSS)) {
                continue;
            }
            if (checkformat(&from, &to, "<MOVEPOINTER>", PAD_MOVEPOINTER)) {
                continue;
            }
            if (checkformat(&from, &to, "<SCROLL>", PAD_SCROLL)) {
                continue;
            }
            if (strstr(from, "<JOYPAD>")) {
                from += strlen("<JOYPAD>");
                switch (the_language) {
                case 1:
                    strcpy(to, "directional button");
                    break;
                case 2:
                    strcpy(to, "touche directionnelle");
                    break;
                case 3:
                    strcpy(to, "richtungstaste");
                    break;
                case 4:
                    strcpy(to, "tasto direzionale");
                    break;
                case 5:
                    strcpy(to, "botón de dirección");
                    break;
                default:
                    scePrintf("PROGRAM ERROR\n");
                    scePrintf("tutorial.c line %d\n", 933);
                    while (1) {
                    }
                }
                to += strlen(to);
                continue;
            }

            scePrintf("%s\n", from);
            scePrintf("PROGRAM ERROR\n");
            scePrintf("tutorial.c line %d\n", 939);
            while (1) {
            }
            break;
        case '\0':
            finished = 1;
            *to++ = '\0';
            break;
        default:
            *to++ = *from++;
            break;
        }
    }
    nline = formatstring(tutbuffer, 26);

    for (j = 0; j < 2; j++) {
        if ((tutframe >> 5) & 1) {
            icon = ICON_TUTORIAL_ARROW_1;
        } else {
            icon = ICON_TUTORIAL_ARROW_2;
        }
        if (j < nicon) {
            BF_IconEditIcon(tuticon[j], icon);
            BF_IconEditXYZ(tuticon[j], x[j] - 20, y[j] - 12, 300000, 0);
            BF_IconEditRGBA(tuticon[j], 0x80FFFFFF);
        } else {
            BF_IconEditRGBA(tuticon[j], 0);
        }
    }
    w = 288;
    h = nline * 18 + 40;
    sizebox(h, &boxw, &boxh);

    if (s->type == 101 || s->type == 104) {
        x[0] = 0;
        y[0] = 0;
    }

    if (x[0] < 320) {
        if (y[0] < 240) {
            x[0] += 16;
            y[0] += 16;
        } else {
            x[0] += 16;
            y[0] = y[0] - (boxh + 16);
        }
    } else {
        if (y[0] < 240) {
            x[0] = x[0] - (boxw + 16);
            y[0] += 16;
        } else {
            x[0] = x[0] - (boxw + 16);
            y[0] = y[0] - (boxh + 16);
        }
    }

    switch (s->type) {
    case 9:
        if (s->data2) {
            x[0] += 100;
        }
        break;
    case 0:
    case 1:
        y[0] += 20;
        break;
    }

    if (x[0] < 16) {
        x[0] = 16;
    }
    if (y[0] < 16) {
        y[0] = 16;
    }
    j = x[0] + boxw - 624;
    if (j > 0) {
        x[0] -= j;
    }
    j = y[0] + boxh - 464;
    if (j > 0) {
        y[0] -= j;
    }

    switch (s->type) {
    case 95:
        if (message_active || current_mode == 1) {
            domessage = 0;
        } else {
            domessage = 1;
        }
        break;
    case 101:
        if (!djmode()) {
            domessage = 1;
        } else {
            domessage = 0;
        }
        break;
    case 5:
    case 20:
    case 24:
    case 40:
    case 41:
    case 45:
    case 50:
    case 59:
    case 79:
    case 87:
    case 113:
    case 114:
        domessage = 0;
        break;
    default:
        domessage = 1;
        break;
    }
    if (nousb) {
        domessage = 0;
    }

    if (domessage == 0) {
        addbox(-400, 0, 10);
    } else {
        addbox(x[0], y[0], h);
    }

    if (domessage) {
        x[0] += 16;
        y[0] += 8;
    } else {
        x[0] = -400;
        y[0] = 0;
    }
    BF_PrintCached();
    startstring = tutbuffer;
    from = tutbuffer;
    finished = 0;
    while (finished == 0) {
        switch (*from) {
        case 0:
            finished = 1;
            superprint(startstring, x[0], y[0]);
            break;
        case 10:
            *from++ = '\0';
            superprint(startstring, x[0], y[0]);
            y[0] += 18;
            startstring = from;
            break;
        default:
            from++;
            break;
        }
    }
    drawjoyicon();
    BF_PrintAll(0);
}

/*
================
addjoyicon
================
*/
void addjoyicon(int id, int x, int y)
{
    JOYICON *bi;

    bi = &joyicon[njoyicon++];
    bi->x = x;
    bi->y = y;
    bi->id = id;
}

/*
================
drawjoyicon
================
*/
void drawjoyicon(void)
{
    JOYICON *bi;
    int j;

    for (j = 0; j < njoyicon; j++) {
        bi = &joyicon[j];
        bi->data = BF_IconPrint(bi->id, bi->x, bi->y, text_z, 0x80FFFFFF, 0);
    }
}

/*
================
undrawjoyicon
================
*/
void undrawjoyicon(void)
{
    JOYICON *bi;
    int j;

    for (j = 0; j < njoyicon; j++) {
        bi = &joyicon[j];
        BF_IconUnPrint(&bi->data);
    }
    njoyicon = 0;
}

/*
================
superprint

Prints a text with icons in it. Three spaces make the room for one
================
*/
void superprint(char *s, int x, int y)
{
    char newstring[80];
    int j;
    int len;
    int id;
    int ix;
    int iy;

    strcpy(newstring, s);
    len = strlen(newstring);
    for (j = 0; j < len; j++) {
        if (newstring[j] == '#') {
            if (j == len - 1) {
                scePrintf("PROGRAM ERROR\n");
                scePrintf("tutorial.c line %d\n", 1152);
                while (1) {
                }
            }
            id = ((newstring[j + 1] << 8) & 0xFF00) + (newstring[j + 2] & 0xFF);

            newstring[j] = '\0';
            ix = x + BF_FntWidth(newstring, FONT_SIZE_NORM, 2);
            iy = y;
            addjoyicon(id, ix, iy);
            newstring[j] = ' ';
            newstring[j + 1] = ' ';
            newstring[j + 2] = ' ';
        }
    }
    BF_FntPrintWide(newstring, x, y, text_z, 0x80FFFFFF, FONT_SIZE_NORM);
}

/*
================
getbutton
================
*/
BUTTON *getbutton(int id)
{
    BUTTON *b;

    switch (id) {
    case 102:
        b = get_blob_button(0);
        break;
    case 98:
        b = get_point_1_button();
        break;
    case 99:
        b = get_point_2_button();
        break;
    case 100:
        b = get_point_3_button();
        break;
    case 101:
        b = get_point_4_button();
        break;
    case 97:
        b = get_ramp1_top_button();
        break;
    case 95:
        b = get_layer_fx_icon_button();
        break;
    case 96:
        b = get_masterfx_kaleidoscope_button();
        break;
    case 94:
        b = get_len4_button();
        break;
    case 93:
        b = get_len2_button();
        break;
    case 87:
        b = get_scrollr_left_button();
        break;
    case 88:
        b = get_scrollr_right_button();
        break;
    case 89:
        b = get_scrollg_left_button();
        break;
    case 90:
        b = get_scrollg_right_button();
        break;
    case 91:
        b = get_scrollb_left_button();
        break;
    case 92:
        b = get_scrollb_right_button();
        break;
    case 83:
        b = get_track1_button();
        break;
    case 84:
        b = get_track2_button();
        break;
    case 85:
        b = get_track3_button();
        break;
    case 86:
        b = get_track4_button();
        break;
    case 79:
        b = loop;
        break;
    case 80:
        b = alpha;
        break;
    case 81:
        b = twice;
        break;
    case 82:
        b = riff_block_blank[3];
        break;
    case 77:
        b = slide_marker[0];
        break;
    case 78:
        b = slide_marker[1];
        break;
    case 73:
        b = layer_toggle_1;
        break;
    case 74:
        b = layer_toggle_2;
        break;
    case 75:
        b = layer_toggle_3;
        break;
    case 76:
        b = layer_toggle_4;
        break;
    case 72:
        b = text_ed_btn;
        break;
    case 69:
        b = video_ed_btn;
        break;
    case 70:
        b = stills_ed_btn;
        break;
    case 66:
        b = keyboard_button_1;
        break;
    case 67:
        b = keyboard_button_2;
        break;
    case 62:
        b = get_vefx1_button();
        break;
    case 63:
        b = get_vefx2_button();
        break;
    case 64:
        b = get_vefx3_button();
        break;
    case 65:
        b = get_vefx4_button();
        break;
    case 61:
        b = get_incpitchscale_button();
        break;
    case 59:
        b = get_veinctime_button();
        break;
    case 60:
        b = get_veloop_button();
        break;
    case 57:
        b = get_pitchenvelope_button();
        break;
    case 56:
        b = get_panenvelope_button();
        break;
    case 55:
        b = get_volenvelope_button();
        break;
    case 54:
        b = get_tool_button();
        break;
    case 53:
        b = get_semaximize_button();
        break;
    case 51:
        b = get_zoom_button();
        break;
    case 52:
        b = get_loop_button();
        break;
    case 47:
        b = global_fx(0);
        break;
    case 48:
        b = global_fx(1);
        break;
    case 49:
        b = global_fx(2);
        break;
    case 50:
        b = global_fx(3);
        break;
    case 29:
        b = get_item_button();
        break;
    case 46:
        b = get_maximize_button();
        break;
    case 45:
        b = get_play_button();
        break;
    case 44:
        b = get_record_mode_button();
        break;
    case 40:
        b = get_fx_button(0);
        break;
    case 41:
        b = get_fx_button(1);
        break;
    case 42:
        b = get_fx_button(2);
        break;
    case 43:
        b = get_fx_button(3);
        break;
    case 38:
        b = get_add2palette_button();
        break;
    case 39:
        b = user_palette_button();
        break;
    case 32:
        b = memcard_save_button();
        break;
    case 33:
        b = memcard_delete_button();
        break;
    case 31:
        b = get_sample_rate_button();
        break;
    case 26:
        b = sub_cat_prev();
        break;
    case 27:
        b = sub_cat_next();
        break;
    case 24:
        b = cat_prev();
        break;
    case 25:
        b = cat_next();
        break;
    case 21:
        b = library_icon[LIBRARY_AUTOGEN_FX].buttonhandle;
        break;
    case 0:
        b = library_icon[LIBRARY_MEMCARD].buttonhandle;
        break;
    case 1:
        b = memcard_dvd_button();
        break;
    case 2:
        b = memcard_card1_button();
        break;
    case 3:
        b = memcard_card2_button();
        break;
    case 4:
        b = load_song_button();
        break;
    case 5:
        b = library_icon[LIBRARY_V2M].buttonhandle;
        break;
    case 30:
        b = library_icon[LIBRARY_SAMPLER].buttonhandle;
        break;
    case 8:
        b = rhythm_button();
        break;
    case 7:
        b = melody_button();
        break;
    case 9:
        b = vocals_button();
        break;
    case 6:
        b = bass_button();
        break;
    case 10:
        b = library_icon[LIBRARY_SONG_VIDEO].buttonhandle;
        break;
    case 11:
        b = ic_icons[4].btn;
        break;
    case 12:
        b = library_icon[LIBRARY_BLOCK_SIZE].buttonhandle;
        break;
    case 13:
        b = get_ramp1_button();
        break;
    case 14:
        b = get_ramp2_button();
        break;
    case 15:
        b = get_ramp3_button();
        break;
    case 16:
        b = get_left1_button();
        break;
    case 17:
        b = get_right1_button();
        break;
    case 22:
        b = get_c_pitch_button();
        break;
    case 28:
        b = get_record_button();
        break;
    case 23:
        b = get_mode_button();
        break;
    case 18:
        b = get_left2_button();
        break;
    case 19:
        b = get_right2_button();
        break;
    case 20:
        b = library_icon[LIBRARY_VOLUME_LAYER].buttonhandle;
        break;
    default:
        scePrintf("Button step has invalid button data\n");
        scePrintf("id=%d\n", id);
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 1285);
        while (1) {
        }
        break;
    }
    if (!b) {
        scePrintf("NULL button data\n");
        scePrintf("id = %d\n", id);
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 1291);
        while (1) {
        }
    }
    return b;
}

/*
================
initstep
================
*/
void initstep(void)
{
    LESSON_STEP *s;

    show_message = 1;
    s = &less->step[istep];
    switch (s->type) {
    case 46:
    case 90:
        notecount = 0;
        break;
    case 74:
        checkstage = 0;
        break;
    case 40:
    case 113:
        show_message = 0;
    }
}

/*
================
laststep
================
*/
void laststep(void)
{
    LESSON_STEP *s;

    scePrintf("Back a step!!\n");
    istep--;
    if (istep < 0) {
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 1322);
        while (1) {
        }
    }
    s = &less->step[istep];
    scePrintf("step %d type %d\n", istep, s->type);
    scePrintf("%s\n", getstring(s->text));
    initstep();
}

/*
================
nextstep

Goes on to the next step. Some types are done at once: 17 and 18 move the grids to the start, 107 skips steps, 111 locks
the recording
================
*/
void nextstep(void)
{
    LESSON_STEP *s;
    int finished;

    scePrintf("nextstep():Entry\n");
    istep++;
    if (istep == less->nstep) {
        killlesson();
    } else {
        finished = 0;
        while (finished == 0) {
            s = &less->step[istep];
            scePrintf("step %d type %d\n", istep, s->type);
            scePrintf("%s\n", getstring(s->text));
            switch (s->type) {
            case 17:
                tostartsong();
                istep++;
                break;
            case 18:
                tostartriff();
                istep++;
                break;
            case 112:
                if (memcard_format) {
                    istep++;
                } else {
                    finished = 1;
                }
                break;
            case 107:
                istep += s->data;
                break;
            case 111:
                nomorev2mmode = 1;
                istep++;
                break;
            default:
                finished = 1;
                break;
            }
            if (istep == less->nstep) {
                finished = 1;
                killlesson();
            }
        }
        debug_tutorial = s->type == 74;
        initstep();
        scePrintf("nextstep():Exit\n");
    }
}

/*
================
tutbuttonaccept
================
*/
int tutbuttonaccept(BUTTON *b)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    s = &less->step[istep];
    if (s->type == 84) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 1394);
        nextstep();
    }
    return 0;
}

/*
================
tutbuttonok

May this button be used now?
================
*/
int tutbuttonok(BUTTON *b)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    s = &less->step[istep];

    switch (s->type) {
    case 69:
    case 70:
    case 71:
    case 72:
    case 78:
    case 79:
    case 85:
    case 88:
    case 89:
    case 91:
    case 92:
    case 97:
        return 1;
        break;
    case 63:
    case 64:
    case 65:
        return 1;
        break;
    case 40:
    case 113:
        return 0;
        break;
    case 1:
        if (b == sub_cat_prev()) {
            return 1;
        }
        if (b == sub_cat_next()) {
            return 1;
        }
        break;
    case 0:
        if (b == cat_prev()) {
            return 1;
        }
        if (b == cat_next()) {
            return 1;
        }
        break;
    case 2:
    case 19:
    case 23:
    case 44:
    case 84:
    case 93:
        if (b == LIB_VARS[current_library].item_listbox->ppButtons[s->data]) {
            return 1;
        }
        break;
    case 37:
        if (b == library_icon[LIBRARY_MEMCARD].buttonhandle) {
            return 1;
        }
        break;
    case 38:
        if (b == getbutton(s->data)) {
            return 1;
        }
        break;
    case 31:
        if (b == qwerty_get_letter_button(s->data)) {
            return 1;
        }
        break;
    case 32:
        if (b == qwerty_get_uppercase_button()) {
            return 1;
        }
        break;
    case 36:
        if (b == qwerty_get_space_button()) {
            return 1;
        }
        break;
    case 33:
        if (b == qwerty_get_special_button()) {
            return 1;
        }
        break;
    case 35:
        if (b == qwerty_get_accept_button()) {
            return 1;
        }
        break;
    default:
        return 0;
        break;
    }
    return 0;
}

/*
================
tutbuttondown
================
*/
void tutbuttondown(BUTTON *b)
{
    LESSON_STEP *s;
    int oldstep;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    oldstep = istep;
    s = &less->step[istep];
    switch (s->type) {
    case 88:
    case 89:
    case 91:
    case 92:
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 1493);
        nextstep();
        break;
    case 69:
        switch (s->data) {
        case 22:
        case 23:
            break;
        default:
            break;
        }
        break;
    case 40:
    case 113:
        break;
    case 31:
        if (b == qwerty_get_letter_button(s->data)) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1509);
            nextstep();
        }
        break;
    case 36:
        if (b == qwerty_get_space_button()) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1514);
            nextstep();
        }
        break;
    case 33:
        if (b == qwerty_get_special_button()) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1519);
            nextstep();
        }
        break;
    case 32:
        if (b == qwerty_get_uppercase_button()) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1524);
            nextstep();
        }
        break;
    case 35:
        if (b == qwerty_get_accept_button()) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1529);
            nextstep();
        }
        break;
    case 38:
        if (b == getbutton(s->data)) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1534);
            nextstep();
        }
        break;
    case 37:
        if (b == library_icon[LIBRARY_MEMCARD].buttonhandle) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1539);
            nextstep();
        }
        break;
    case 1:
        break;
    case 2:
    case 19:
    case 23:
    case 44:
    case 84:
    case 93:
        if (b == LIB_VARS[current_library].item_listbox->ppButtons[s->data]) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 1550);
            nextstep();
        }
        break;
    default:
        break;
    }
}

/*
================
loadlessongfx
================
*/
void loadlessongfx(void)
{
    int x = 500;
    int y = 100;
    int ix;
    int iy = -1;
    int il;

    for (il = 0; il < 2; il++) {
        nrow = 0;
        box_tl[il] = -1;
        box_bl[il] = -1;
        box_tr[il] = -1;
        box_br[il] = -1;
        for (ix = 0; ix < 16; ix++) {
            box_l[ix][il] = -1;
            box_r[ix][il] = -1;
        }
        for (ix = 0; ix < 2; ix++) {
            box_t[ix][il] = -1;
            box_b[ix][il] = -1;
        }
        if (il == 0) {
            for (ix = 0; ix < 2; ix++) {
                for (iy = 0; iy < 16; iy++) {
                    box_m[ix][iy][il] = -1;
                }
            }
        }
    }
    tuticon[0] = BF_IconPrint(ICON_TUTORIAL_ARROW_1, x, y, 30000, 0x80FFFFFF, 3);

    tuticon[1] = BF_IconPrint(ICON_TUTORIAL_ARROW_1, x, y, 30000, 0x80FFFFFF, 3);
}

/*
================
killlessongfx
================
*/
void killlessongfx(void)
{
    int ix;
    int iy;
    int il;

    loadedgfx = 0;

    BF_IconUnPrint(tuticon);
    BF_IconUnPrint(&tuticon[1]);

    for (il = 0; il < 2; il++) {
        BF_IconUnPrint(&box_tl[il]);
        BF_IconUnPrint(&box_bl[il]);
        BF_IconUnPrint(&box_tr[il]);
        BF_IconUnPrint(&box_br[il]);
        for (ix = 0; ix < 16; ix++) {
            BF_IconUnPrint(&box_l[ix][il]);
            BF_IconUnPrint(&box_r[ix][il]);
        }
        for (ix = 0; ix < 2; ix++) {
            BF_IconUnPrint(&box_t[ix][il]);
            BF_IconUnPrint(&box_b[ix][il]);
        }
        if (il == 0) {
            for (ix = 0; ix < 2; ix++) {
                for (iy = 0; iy < 16; iy++) {
                    BF_IconUnPrint(&box_m[ix][iy][il]);
                }
            }
        }
    }

    for (il = 0; il < njoyicon; il++) {
        BF_IconUnPrint(&joyicon[il].data);
    }
    njoyicon = 0;
}

/*
================
zeroposition
================
*/
void zeroposition(GRID *g)
{
    if (g) {
        g->x_pos = 0;
        g->y_pos = 0;
        g->snap_to_x = 0;
        g->snap_to_y = 0;
        update_grid(g);
    }
}

/*
================
tostartsong
================
*/
void tostartsong(void)
{
    zeroposition(song_grid);
    zeroposition(number_grid);
    zeroposition(song_grid);
    zeroposition(video_grid);
    zeroposition(fx_grid);
    zeroposition(number_grid);
    zeroposition(song_mute_grid);
    zeroposition(video_mute_grid);
    zeroposition(fx_mute_grid);
    zeroposition(number_mute_grid);
}

/*
================
tostartriff
================
*/
void tostartriff(void)
{
    zeroposition(riff_grid);
    zeroposition(keyboard_grid);
    zeroposition(octave_count_grid);
    zeroposition(bar_count_grid);
}

int xICON_CONFIRM_TOPLEFT[2] = { ICON_CONFIRM_TOPLEFT, ICON_CONFIRM_TOPLEFT2 };

int xICON_CONFIRM_TOPRIGHT[2] = { ICON_CONFIRM_TOPRIGHT, ICON_CONFIRM_TOPRIGHT2 };

int xICON_CONFIRM_BOTTOMLEFT[2] = { ICON_CONFIRM_BOTTOMLEFT, ICON_CONFIRM_BOTTOMLEFT2 };

int xICON_CONFIRM_BOTTOMRIGHT[2] = { ICON_CONFIRM_BOTTOMRIGHT, ICON_CONFIRM_BOTTOMRIGHT2 };

int xICON_CONFIRM_MIDDLE[2] = { ICON_CONFIRM_MIDDLE, ICON_CONFIRM_MIDDLE };

int xICON_CONFIRM_TOP[2] = { ICON_CONFIRM_TOP, ICON_CONFIRM_TOP2 };

int xICON_CONFIRM_BOTTOM[2] = { ICON_CONFIRM_BOTTOM, ICON_CONFIRM_BOTTOM2 };

int xICON_CONFIRM_LEFT[2] = { ICON_CONFIRM_LEFT, ICON_CONFIRM_LEFT2 };

int xICON_CONFIRM_RIGHT[2] = { ICON_CONFIRM_RIGHT, ICON_CONFIRM_RIGHT2 };

int xCOLOR[2] = { 0x80000000, 0x80FFFFFF };

/*
================
sizebox
================
*/
void sizebox(int h, int *wout, int *hout)
{
    int j;
    int a0;
    int a1;
    int a2;
    int height;

    BF_IconGetSize(xICON_CONFIRM_TOPLEFT[0], NULL, &height);
    BF_IconGetSize(xICON_CONFIRM_BOTTOMLEFT[0], NULL, &j);
    height += j;

    while (height < h) {
        BF_IconGetSize(xICON_CONFIRM_MIDDLE[0], NULL, &j);
        height += j;
    }
    *hout = height;
    BF_IconGetSize(xICON_CONFIRM_BOTTOMLEFT[0], &a0, NULL);
    BF_IconGetSize(xICON_CONFIRM_BOTTOM[0], &a1, NULL);
    BF_IconGetSize(xICON_CONFIRM_BOTTOMRIGHT[0], &a2, NULL);
    *wout = a1 * 2 + a0 + a2;
}

/*
================
subbox
================
*/
void subbox(void)
{
    addbox(-400, 0, 10);
}

/*
================
addbox

Draws the message's box, first as a shadow and then in colour. It has as many rows as the text needs
================
*/
void addbox(int xplot, int yplot, int h)
{
    int j;
    int ix;
    int iy;
    int x;
    int y;
    int il;
    int width;
    int height;
    int nrow2;

    height = 0;
    BF_IconGetSize(xICON_CONFIRM_TOPLEFT[0], NULL, &j);
    height += j;
    BF_IconGetSize(xICON_CONFIRM_BOTTOMLEFT[0], NULL, &j);
    height += j;
    nrow2 = 0;
    while (height < h) {
        BF_IconGetSize(xICON_CONFIRM_MIDDLE[0], NULL, &j);
        height += j;
        nrow2++;
    }
    for (il = 0; il < 2; il++) {
        if (box_tl[il] == -1) {
            box_tl[il] = BF_IconPrint(xICON_CONFIRM_TOPLEFT[il], 0, 0, box_z, xCOLOR[il], 0);

            box_tr[il] = BF_IconPrint(xICON_CONFIRM_TOPRIGHT[il], 0, 0, box_z, xCOLOR[il], 0);

            box_bl[il] = BF_IconPrint(xICON_CONFIRM_BOTTOMLEFT[il], 0, 0, box_z, xCOLOR[il], 0);

            box_br[il] = BF_IconPrint(xICON_CONFIRM_BOTTOMRIGHT[il], 0, 0, box_z, xCOLOR[il], 0);

            for (ix = 0; ix < 2; ix++) {
                box_t[ix][il] = BF_IconPrint(xICON_CONFIRM_TOP[il], 0, 0, box_z, xCOLOR[il], 0);

                box_b[ix][il] = BF_IconPrint(xICON_CONFIRM_BOTTOM[il], 0, 0, box_z, xCOLOR[il], 0);
            }
        }

        if (nrow2 < nrow) {
            for (iy = nrow2; iy < nrow; iy++) {
                BF_IconUnPrint(&box_l[iy][il]);
                BF_IconUnPrint(&box_r[iy][il]);
                if (il == 0) {
                    for (ix = 0; ix < 2; ix++) {
                        BF_IconUnPrint(&box_m[ix][iy][il]);
                    }
                }
            }
        } else if (nrow2 > nrow) {
            for (iy = nrow; iy < nrow2; iy++) {
                box_l[iy][il] = BF_IconPrint(xICON_CONFIRM_LEFT[il], 0, 0, box_z, xCOLOR[il], 0);

                box_r[iy][il] = BF_IconPrint(xICON_CONFIRM_RIGHT[il], 0, 0, box_z, xCOLOR[il], 0);

                if (il == 0) {
                    for (ix = 0; ix < 2; ix++) {
                        box_m[ix][iy][il] = BF_IconPrint(xICON_CONFIRM_MIDDLE[il], 0, 0, box_z, xCOLOR[il], 0);
                    }
                }
            }
        }

        x = xplot;
        y = yplot;
        BF_IconEditXYZ(box_tl[il], x, y, box_z, 0);
        BF_IconGetSize(xICON_CONFIRM_TOPLEFT[il], &width, &height);
        x += width;
        for (ix = 0; ix < 2; ix++) {
            BF_IconEditXYZ(box_t[ix][il], x, y, box_z, 0);
            BF_IconGetSize(xICON_CONFIRM_TOP[il], &width, &height);
            x += width;
        }
        BF_IconEditXYZ(box_tr[il], x, y, box_z, 0);
        BF_IconGetSize(xICON_CONFIRM_TOPRIGHT[il], &width, &height);
        y += height;
        x = xplot;
        for (iy = 0; iy < nrow; iy++) {
            BF_IconEditXYZ(box_l[iy][il], x, y, box_z, 0);
            BF_IconGetSize(xICON_CONFIRM_LEFT[il], &width, &height);
            x += width;
            for (ix = 0; ix < 2; ix++) {
                if (il == 0) {
                    BF_IconEditXYZ(box_m[ix][iy][il], x, y, box_z, 0);
                }
                BF_IconGetSize(xICON_CONFIRM_MIDDLE[il], &width, &height);
                x += width;
            }
            BF_IconEditXYZ(box_r[iy][il], x, y, box_z, 0);
            BF_IconGetSize(xICON_CONFIRM_RIGHT[il], &width, &height);
            x = xplot;
            y += height;
        }
        BF_IconEditXYZ(box_bl[il], x, y, box_z, 0);
        BF_IconGetSize(xICON_CONFIRM_BOTTOMLEFT[il], &width, &height);
        x += width;
        for (ix = 0; ix < 2; ix++) {
            BF_IconEditXYZ(box_b[ix][il], x, y, box_z, 0);
            BF_IconGetSize(xICON_CONFIRM_BOTTOM[il], &width, &height);
            x += width;
        }
        BF_IconEditXYZ(box_br[il], x, y, box_z, 0);
    }
    nrow = nrow2;
    if (nrow >= 17) {
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 1838);
        while (1) {
        }
    }
}

int gfxloaded = 0;

int nletter = 0;

char *languagefilename[] = {
    "ee/language/tut_english.txt", "ee/language/tut_french.txt", "ee/language/tut_german.txt",
    "ee/language/tut_italian.txt", "ee/language/tut_spanish.txt"
};

/*
================
killlanguage
================
*/
void killlanguage(void)
{
    if (languagefile) {
        free(languagefile);
    }
    languagefile = NULL;
}

/*
================
makelanguage

Loads the lessons' texts, one in each line
================
*/
void makelanguage(void)
{
    int len;
    int j;
    int idata;
    int whichone;

    whichone = the_language - 1;

    if (languagefile) {
        return;
    }

    len = WadPositionFile(0, languagefilename[whichone]);
    languagefile = WadReadAlloc(0, languagefilename[whichone]);
    languagefile[len - 1] = '\0';
    scePrintf("Length file = %d\n", len);
    scePrintf("name file = %s\n", languagefilename[whichone]);
    for (j = 0; j < 522; j++) {
        lesson_string[j] = "TRANSLATE ME";
    }

    idata = 0;
    for (j = 0; j < 522; j++) {
        lesson_string[j] = languagefile + idata;
        while (languagefile[idata] != '\n') {
            if (idata == len) {
                scePrintf("Corrupt language file\n");
                return;
            }

            idata++;
        }
        languagefile[idata++] = '\0';
    }
    exit: ;
}

/*
================
printvars
================
*/
void printvars(void)
{
    scePrintf("NULL=%x\n", 0);
    scePrintf("song_grid=%x\n", song_grid);
    scePrintf("riff_grid=%x\n", riff_grid);
    scePrintf("work_riff=%x\n", work_riff);
    scePrintf("bar_count_grid=%x\n", bar_count_grid);
    scePrintf("octave_count_grid=%x\n", octave_count_grid);
    scePrintf("keyboard_grid=%x\n", keyboard_grid);
}

/*
================
startlesson
================
*/
void startlesson(int j)
{
    if (j < 0 || j >= nlesson) {
        scePrintf("You idiot. You choose lesson %d and this doesnt exist!!\n", j);

        while (1) {
        }
    }
    scePrintf("Lesson = %d\n", j);
    if (j == 11) {
        notooltip = 0;
    } else {
        notooltip = 1;
    }

    debug_tutorial = 0;
    istep = 0;
    exittutmode = 0;
    less = &lesson[j];
    initstep();
    scePrintf(">>>%s\n", getstring(less->step[istep].text));
    tutorialmode = 1;

    printvars();

    wipe_entire_song();
    set_default_library();
    set_bpm(130);
    exittutmode = 0;
    nousb = 0;
    nomorev2mmode = 0;

    tostartsong();
    tostartriff();
}

/*
================
killlesson
================
*/
void killlesson(void)
{
    killlessongfx();
    scePrintf("Lesson complete\n");
    printvars();

    unsettutoptions();
}

/*
================
maskinput_superdj

Leaves only the buttons of the mask pressed: 0x10 Start, 0x20 Select, 0x400 cross, 0x800 triangle, 0x1000 square, 0x2000
circle, from 0x4000 on L1, L2, L3, R1, R2, R3
================
*/
void maskinput_superdj(PADDATA *new, int mask)
{
    if (!(mask & 0x400)) {
        new->Cross = new->ONCross = new->OFFCross = 0;
    }
    if (!(mask & 0x800)) {
        new->Triangle = new->ONTriangle = new->OFFTriangle = 0;
    }
    if (!(mask & 0x2000)) {
        new->Circle = new->ONCircle = new->OFFCircle = 0;
    }
    if (!(mask & 0x1000)) {
        new->Square = new->ONSquare = new->OFFSquare = 0;
    }
    if (!(mask & 0x20000)) {
        new->R1 = new->ONR1 = new->OFFR1 = 0;
    }
    if (!(mask & 0x40000)) {
        new->R2 = new->ONR2 = new->OFFR2 = 0;
    }
    if (!(mask & 0x80000)) {
        new->R3 = new->ONR3 = new->OFFR3 = 0;
    }
    if (!(mask & 0x4000)) {
        new->L1 = new->ONL1 = new->OFFL1 = 0;
    }
    if (!(mask & 0x8000)) {
        new->L2 = new->ONL2 = new->OFFL2 = 0;
    }
    if (!(mask & 0x10000)) {
        new->L3 = new->ONL3 = new->OFFL3 = 0;
    }
    if (!(mask & 0x10)) {
        new->Start = 0;
        new->ONStart = 0;
        new->OFFStart = 0;
    }
    if (!(mask & 0x20)) {
        new->Select = 0;
        new->ONSelect = 0;
        new->OFFSelect = 0;
    }
}

/*
================
maskinput_elsewhere

The same by what the buttons do: 1 action, 2 cancel, 4 accept, 8 delete, 0x10 Start, 0x20 Select, 0x40 left, 0x80 right,
0x100 up, 0x200 down
================
*/
void maskinput_elsewhere(PADDATA *new, int mask)
{
    if (!(mask & 1)) {
        *new->ONaction_btn = 0;
        *new->OFFaction_btn = 0;
        *new->ONaction_btn = 0;
        *new->action_btn = 0;
    }
    if (!(mask & 2)) {
        *new->ONcancel_btn = 0;
        *new->OFFcancel_btn = 0;
        *new->ONcancel_btn = 0;
        *new->cancel_btn = 0;
    }
    if (!(mask & 8)) {
        *new->ONdelete_btn = 0;
        *new->OFFdelete_btn = 0;
        *new->ONdelete_btn = 0;
        *new->delete_btn = 0;
    }
    if (!(mask & 4)) {
        *new->ONaccept_btn = 0;
        *new->OFFaccept_btn = 0;
        *new->ONaccept_btn = 0;
    }
    if (!(mask & 0x10)) {
        new->Start = 0;
        new->ONStart = 0;
        new->OFFStart = 0;
    }
    if (!(mask & 0x20)) {
        new->Select = 0;
        new->ONSelect = 0;
        new->OFFSelect = 0;
    }
    if (!(mask & 0x40)) {
        new->Left = 0;
        new->OFFLeft = 0;
        new->ONLeft = 0;
    }
    if (!(mask & 0x80)) {
        new->Right = new->ONRight = 0;

        new->OFFRight = 0;
    }
    if (!(mask & 0x100)) {
        new->Up = 0;
        new->ONUp = 0;
        new->OFFUp = 0;
    }
    if (!(mask & 0x200)) {
        new->Down = 0;
        new->ONDown = 0;
        new->OFFDown = 0;
    }
    new->R1 = new->ONR1 = new->OFFR1 = 0;
    new->R2 = new->ONR2 = new->OFFR2 = 0;
    new->L1 = new->ONL1 = new->OFFL1 = 0;
    new->L2 = new->ONL2 = new->OFFL2 = 0;
}

/*
================
getslider
================
*/
int getslider(int whichone)
{
    switch (whichone) {
    case 11:
        return g_nSampSlider;
        break;
    case 9:
        return bpm_vol_slider[0];
        break;
    case 10:
        return bpm_vol_slider[1];
        break;
    case 7:
        return scaler_slider;
        break;
    case 0:
        return huma_vol_slider;
        break;
    case 1:
        return sampler_pitch_slider;
        break;
    case 2:
        return layer_from_slider;
        break;
    case 3:
        return layer_to_slider;
        break;
    case 4:
        return get_fx_slider(0);
        break;
    case 5:
        return get_fx_slider(1);
        break;
    case 6:
        return sampler_vol_slider;
        break;
    case 8:
        return sampler_pitch_slider;
        break;
    case 12:
        return get_option_slider_1();
        break;
    case 13:
        return get_option_slider_2();
        break;
    case 14:
        return get_master_slider_1();
        break;
    case 15:
        return get_master_slider_1();    // BUG? 14 is the same slider
        break;
    default:
        scePrintf("Unknown type of slider\n");
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 2105);
        while (1) {
        }
        break;
    }
    return 0;
}

/*
================
pointeroversquare
================
*/
int pointeroversquare(GRID *g)
{
    LESSON_STEP *s;
    int x0;
    int x1;
    int y0;
    int y1;

    s = &less->step[istep];
    x0 = g->x - g->x_pos;
    y0 = g->y - g->y_pos;
    x0 += s->gridx * (g->rows->w + g->rows->spacing);
    y0 += s->gridy * (g->columns->h + g->rows->spacing);

    x1 = x0 + (g->rows->w + g->rows->spacing);
    y1 = y0 + (g->columns->h + g->rows->spacing);

    x0 <<= 4;
    y0 <<= 4;
    x1 <<= 4;
    y1 <<= 4;

    if (pointer.x > x0 && pointer.x < x1 && pointer.y > y0 && pointer.y < y1) {
        return 1;
    } else {
        return 0;
    }
}

int debug_messageon = 0;

int debug_cancelon = 0;

/*
================
tutinput
================
*/
int tutinput(PADDATA *new)
{
    LESSON_STEP *s;
    BUTTON *b;
    int jj;
    int j;
    int mask;
    int x;
    int y;
    int row;
    int column;
    int slider;
    int bx;
    int by;
    int bw;
    int bh;
    static int frame = 0;
    SLIDERDATA sd;
    void (*maskinput)();

    mask = 0;

    if (tutorialmode == 0) {
        return 0;
    }
    if (nousb) {
        maskinput_elsewhere(new, 4);
        if (message_active == 0) {
            exittutmode = 1;
            nousb = 0;
        }
        return 0;
    }
    s = &less->step[istep];
    if (playing_song) {
        switch (s->type) {
        case 4:
        case 106:
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2179);
            nextstep();
            break;
        case 59:
            maskinput_elsewhere(new, 2);
            break;
        default:
            maskinput_superdj(new, 0);
            break;
        }
        return 0;
    }

    if (tutorial_number == 7) {
        maskinput = maskinput_superdj;
    } else {
        maskinput = maskinput_elsewhere;
    }

    frame++;

    if (exittutmode) {
        static int calls = 0;

        maskinput(new, 0);
        calls++;

        if (preview_sample_mode) {
            stop_preview_sample();
        } else if (message_active) {
            *new->OFFaccept_btn = 1;
            *new->ONaccept_btn = 1;
            *new->accept_btn = 1;
        } else if (movingsliders()) {
            *new->ONaction_btn = 1;
        } else if (song_selection_mode || keyboardactive() || trackedit_mode || doingbigbutton()) {
            *new->OFFcancel_btn = 1;
        } else if (tutorial_number == 8) {
            new->OFFTriangle = 1;
        } else {
            switch (current_mode) {
            case 1:
                scePrintf("##exit lesson!!\n");
                modecontrol_change_mode(20);
                wipe_entire_song();
                Clear_all_video();
                tutorialmode = 0;
                break;
            case 4:
                if (calls % 60 == 0) {
                    scePrintf("##exit super dj!!\n");
                }
                new->OFFTriangle = 1;
                break;
            default:
                if (message_active) {
                    debug_messageon = 1;
                    *new->OFFaccept_btn = 1;
                    *new->ONaccept_btn = 1;
                    *new->accept_btn = 1;
                } else {
                    debug_cancelon = 1;
                    *new->OFFcancel_btn = 1;
                }
                break;
            }
        }
        return 0;
    }

    if (s->type != 59 && s->type != 92 && s->type != 71 && s->type != 105) {
        if (new->Start && new->Select) {
            maskinput(new, 0);
            exittutmode = 3;
            killlesson();
            return 0;
        }
    }

    if (s->type == 6) {
        if (tutorial_number == 7) {
            if (new->Triangle) {
                exittutmode = 3;
                killlesson();
            }
        } else if (*new->cancel_btn) {
            exittutmode = 3;
            killlesson();
        }
        maskinput(new, 0);
        return 0;
    }

    switch (s->type) {
    case 105:
        mask = 0x20;
        break;
    case 103:
    case 104:
        if (djishere(s->gridx, s->gridy)) {
            mask = s->data;
        }
        break;
    case 102:
        mask = s->data;
        break;
    case 101:
        mask = 0x80000;
        break;
    case 98:
        mask = 0x700;
        break;
    case 112:
        mask = 0xC;
        break;
    case 99:
    case 100:
        mask = 4;
        break;
    case 97:
        mask = 1;
        break;
    case 96:
        if (pointeroverbutton(getbutton(87)) || pointeroverbutton(getbutton(88))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 95:
        if (message_active) {
            mask = 4;
        } else {
            mask = 2;
        }
        break;
    case 94:
        mask = 2;
        break;
    case 90:
        if (over_grid(g_pKeyboard, pointer.x >> 4, pointer.y >> 4)) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 91:
    case 92:
        b = get_vepoint_button();
        x = pointer.x;
        y = pointer.y;
        bx = b->x;
        by = b->y;
        bw = b->width;
        bh = b->height;
        if (x > bx && x < bx + bw && y > by && y < by + bh) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 88:
    case 89:
        getsliderdata(s->data, &sd);
        x = pointer.x >> 4;
        y = pointer.y >> 4;
        if (x > sd.x && x < sd.x + 16 && y > sd.y && y < sd.y + 16) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 81:
        if (pointeroversquare(song_grid)) {
            mask = 8;
        }
        break;
    case 80:
    case 109:
        mask = 2;
        break;
    case 79:
    case 85:
        mask = 1;
        break;
    case 78:
        slider = getslider(s->data);
        for (j = 0; j < 3; j++) {
            if (pointeroverbutton(slider_button(slider, j))) {
                mask = 1;
            }
        }
        break;
    case 75:
    case 86:
        mask = 0x10;
        break;
    case 74:
        mask = 4;
        break;
    case 93:
        if (pointeroverbutton2(LIB_VARS[current_library].item_listbox->ppButtons[s->data])) {
            mask = 8;
        } else {
            mask = 0;
        }
        break;
    case 84:
        if (pointeroverbutton2(LIB_VARS[current_library].item_listbox->ppButtons[s->data])) {
            mask = 4;
        } else {
            mask = 0;
        }
        break;
    case 2:
        if (pointeroverbutton2(LIB_VARS[current_library].item_listbox->ppButtons[s->data])) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 70:
        if (pointeroverbutton(getbutton(28))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 71:
        if (pointeroverbutton(getbutton(28))) {
            if (hum_phase == 3) {
                mask = 1;
            }
        }
        break;
    case 110:
        mask = 0x10;
        break;
    case 72:
        if (pointeroverbutton(getbutton(s->data))) {
            mask = 0x10;
        } else {
            mask = 0;
        }
        break;
    case 69:
        if (pointeroverbutton(getbutton(s->data))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 67:
    case 68:
        mask = 1;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 66:
        mask = 2;
        break;
    case 65:
        if (pointeroverbutton(getbutton(s->data + 12))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 64:
        if (pointeroverbutton(getbutton(18)) || pointeroverbutton(getbutton(19))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 63:
        if (pointeroverbutton(getbutton(16)) || pointeroverbutton(getbutton(17))) {
            mask = 1;
        } else {
            mask = 0;
        }
        break;
    case 56:
        if (over_song_list()) {
            mask = 1;
        }
        break;
    case 57:
        if (over_play_list()) {
            mask = 1;
        }
        break;
    case 59:
        mask = 2;
        break;
    case 58:
        mask = 0x10;
        break;
    case 61:
        mask = 1;
        break;
    case 60:
        mask = 1;
        if (!over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 47:
        mask = 1;
        if (!over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 48:
        mask = 1;
        break;
    case 40:
    case 113:
        mask = 4;
        *new->accept_btn = 1;
        *new->OFFaccept_btn = 1;
        *new->ONaccept_btn = 1;
        break;
    case 39:
        if (over_song_list()) {
            mask = 0x301;
        }
        break;
    case 38:
        if (pointeroverbutton(getbutton(s->data))) {
            mask = 1;
        }
        break;
    case 30:
    case 34:
        mask = 8;
        break;
    case 52:
        mask = 0x302;
        break;
    case 21:
    case 77:
        mask = 2;
        break;
    case 19:
    case 44:
        mask = 0x10;
        break;
    case 23:
        if (pointeroverbutton2(LIB_VARS[current_library].item_listbox->ppButtons[s->data])) {
            mask = 0x10;
        }
        break;
    case 0:
        if (pointeroverbutton(cat_prev()) || pointeroverbutton(cat_next())) {
            mask = 1;
        }
        break;
    case 1:
        if (pointeroverbutton(sub_cat_prev()) || pointeroverbutton(sub_cat_next())) {
            mask = 1;
        }
        break;
    case 31:
    case 32:
    case 33:
    case 35:
    case 36:
    case 37:
        mask = 1;
        break;
    case 46:
        mask = 1;
        if (!over_grid(keyboard_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        }
        break;
    case 49:
        mask = 0x10;
        if (!over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 106:
        mask = 0x10;
        if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 4:
        mask = 0x10;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 5:
    case 50:
        mask = 0;
        break;
    case 27:
        mask = 0x3C0;
        grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);

        if (row == s->gridy && column == s->gridx) {
            mask |= 1;
        }
        break;
    case 26:
        mask = 0x20;
        if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);

            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 73:
        mask = 0x3C0;
        grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);

        if (row == s->gridy && column == s->gridx) {
            mask |= 8;
        }
        break;
    case 8:
        mask = 0x3C0;
        grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);

        if (row == s->gridy && column == s->gridx) {
            mask |= 1;
        }
        break;
    case 29:
        mask = 0x3C0;
        grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);

        if (row == s->gridy && column == s->gridx) {
            mask |= 8;
        }
        break;
    case 7:
        mask = 0x20;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 108:
        mask = 4;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 10:
        mask = 4;
        if (get_gamemode() == riffedit_loop) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2723);
            nextstep();
        }
        break;
    case 11:
        mask = 1;
        if (!over_grid(riff_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(riff_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 22:
        mask = 8;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 28:
        mask = 8;
        if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 62:
        mask = 4;
        if (!over_grid(fx_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(fx_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 51:
        mask = 4;
        if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 43:
        mask = 4;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 54:
        mask = 1;
        if (!over_grid(number_mute_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(number_mute_grid, pointer.x, pointer.y, &row, &column, NULL,
                    NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 55:
        mask = 4;
        if (!over_grid(number_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(number_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 53:
        mask = 1;
        if (!over_grid(number_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(number_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 3:
    case 13:
        mask = 1;
        if (!over_grid(song_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(song_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 25:
    case 82:
        mask = 1;
        if (!over_grid(video_grid, pointer.x >> 4, pointer.y >> 4)) {
            mask = 0;
        } else {
            grid_get_row_column_at_cursor(video_grid, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row != s->gridy || column != s->gridx) {
                mask = 0;
            }
        }
        break;
    case 6:
        mask = 0;
        break;
    case 9:
        mask = 0x3C0;
        mask |= 1;
        break;
    case 87:
        mask = 0x10;
        break;
    default:
        mask = 0;
        break;
    }
    maskinput(new, mask);

    switch (s->type) {
    case 109:
        if (*new->OFFcancel_btn) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2855);
            nextstep();
        }
        break;
    case 23:
        if (new->OFFStart) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2860);
            nextstep();
        }
        break;
    case 104:
        switch (s->data) {
        case 0x400:
            if (new->OFFCross) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2867);
                nextstep();
            }
            break;
        case 0x2000:
            if (new->OFFCircle) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2872);
                nextstep();
            }
            break;
        case 0x1000:
            if (new->OFFSquare) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2877);
                nextstep();
            }
            break;
        case 0x800:
            if (new->OFFTriangle) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2882);
                nextstep();
            }
            break;
        default:
            scePrintf("PROGRAM ERROR\n");
            scePrintf("tutorial.c line %d\n", 2886);
            while (1) {
            }
            break;
        }
        break;
    case 102:
    case 103:
        switch (s->data) {
        case 0x4000:
            if (new->OFFL1) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2895);
                nextstep();
            }
            break;
        case 32:
            if (new->OFFSelect) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2900);
                nextstep();
            }
            break;
        default:
            scePrintf("PROGRAM ERROR\n");
            scePrintf("tutorial.c line %d\n", 2904);
            while (1) {
            }
            break;
        }
        break;
    case 97:
        break;
    case 94:
        if (*new->OFFcancel_btn) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2915);
            nextstep();
        }
        break;
    case 93:
        if (*new->OFFdelete_btn) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2920);
            nextstep();
        }
        break;
    case 79:
        if (*new->OFFaction_btn) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2931);
            nextstep();
        }
        break;
    case 72:
    case 110:
        if (new->ONStart) {
            scePrintf("end start button\n");
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2938);
            nextstep();
        }
        break;
    case 69:
        switch (s->data) {
        case 38:
        case 40:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
            if (*new->ONaction_btn) {
                scePrintf("end action button\n");
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 2953);
                nextstep();
            }
            break;
        }
        break;
    case 5:
        if (playing_song == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2959);
            nextstep();
        }
        break;
    case 49:
        if (riffedit_play_mode == 1) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2962);
            nextstep();
        }
        break;
    case 50:
        if (riffedit_play_mode == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2965);
            nextstep();
        }
        break;
    case 4:
    case 106:
        if (playing_song) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2969);
            nextstep();
        }
        break;
    case 26:
        if (song_selection_mode == 1) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2972);
            nextstep();
        }
        break;
    case 7:
        if (song_selection_mode == 1) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2975);
            nextstep();
        }
        break;
    case 25:
        jj = get_video_info(s->gridy, s->gridx);
        if (jj) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2979);
            nextstep();
        }
        break;
    case 3:
        jj = get_song_info(s->gridy, s->gridx);
        if (jj) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2983);
            nextstep();
        }
        break;
    case 28:
        jj = get_video_info(s->gridy, s->gridx);
        if (jj == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2987);
            nextstep();
        }
        break;
    case 22:
        jj = get_song_info(s->gridy, s->gridx);
        if (jj == 0) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 2991);
            nextstep();
        }
        break;
    default:
        break;
    }
    return 0;
}

/*
================
tutovergrid
================
*/
int tutovergrid(GRID *g, int x, int y)
{
    LESSON_STEP *s;
    int row;
    int column;
    int ret;

    ret = 0;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    s = &less->step[istep];
    switch (s->type) {
    case 88:
    case 89:
    case 90:
    case 91:
    case 92:
        return 1;
        break;
    case 67:
    case 68:
    case 81:
        if (g == song_grid) {
            ret = 1;
        }
        break;
    case 46:
        if (g == keyboard_grid) {
            ret = 1;
        }
        break;
    case 13:
    case 21:
        if (g == video_grid) {
            ret = 1;
        }
        ret = 1;
        break;
    case 25:
    case 82:
        if (g == video_grid) {
            ret = 1;
        }
        break;
        break;
    case 27:
    case 28:
    case 51:
        if (g == video_grid) {
            ret = 1;
        }
        break;
    case 7:
        if (g == song_grid) {
            grid_get_row_column_at_cursor(g, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row == s->gridy && column == s->gridx) {
                ret = 1;
            }
        }
        break;
    case 26:
        if (g == video_grid) {
            grid_get_row_column_at_cursor(g, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row == s->gridy && column == s->gridx) {
                ret = 1;
            }
        }
        break;
    case 60:
    case 61:
    case 62:
        if (g == fx_grid) {
            ret = 1;
        }
        break;
    case 47:
    case 48:
    case 49:
        if (g == riff_grid) {
            ret = 1;
        }
        break;
    case 54:
        if (g == number_mute_grid) {
            ret = 1;
        }
        break;
    case 53:
    case 55:
        if (g == number_grid) {
            ret = 1;
        }
        break;
    case 106:
        if (g == video_grid) {
            ret = 1;
        }
        break;
    case 3:
    case 4:
    case 8:
    case 10:
    case 22:
    case 29:
    case 43:
    case 108:
        if (g == song_grid) {
            ret = 1;
        }
        break;
    case 11:
        if (g == riff_grid) {
            grid_get_row_column_at_cursor(g, pointer.x, pointer.y, &row, &column, NULL, NULL, NULL, NULL);
            if (row == s->gridy && column == s->gridx) {
                ret = 1;
            }
        }
        break;
    case 9:
        if (g == song_grid) {
            ret = 1;
        }
        break;
    default:
        break;
    }
    return ret;
}

/*
================
tutdonutenable
================
*/
int tutdonutenable(int segment)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    s = &less->step[istep];
    if (segment != s->data) {
        scePrintf("Option blocked!!\n");
        return 0;
    } else {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3135);
        nextstep();
        scePrintf("Option selected\n");
        return 1;
    }
}

/*
================
tutpastenote
================
*/
void tutpastenote(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("paste note event\n");
    s = &less->step[istep];
    switch (s->type) {
    case 11:
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3152);
        nextstep();
        break;
    }
}

/*
================
callback_songsaved
================
*/
void callback_songsaved(void)
{
    LESSON_STEP *s;

    if (tutorialmode == 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 113) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3162);
        nextstep();
    }
}

/*
================
callback_songdeleted
================
*/
void callback_songdeleted(void)
{
    LESSON_STEP *s;

    if (tutorialmode == 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 114) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3171);
        nextstep();
    }
}

/*
================
callback_startmix
================
*/
void callback_startmix(void)
{
    LESSON_STEP *s;

    if (tutorialmode == 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 67) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3180);
        nextstep();
    }
}

/*
================
callback_endmix
================
*/
int callback_endmix(int x, int y)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("callback_endmix at %d, %d\n", x, y);
    s = &less->step[istep];
    if (s->type == 68) {
        if (x == s->gridx && y == s->gridy) {
            scePrintf("end mix success\n");
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3192);
            nextstep();
            return 1;
        } else {
            scePrintf("end mix BAD\n");
            laststep();
            return 0;
        }
    } else {
        scePrintf("end mix stupid\n");
        return 1;
    }
}

/*
================
callback_startnote
================
*/
void callback_startnote(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("begin note event\n");
    s = &less->step[istep];
    if (s->type == 47) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3215);
        nextstep();
    }
}

/*
================
callback_endnote
================
*/
int callback_endnote(int id, int endnoteoffset)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("end note event\n");
    scePrintf("id = %d\n", id);
    scePrintf("endnoteoffset = %d\n", endnoteoffset);
    s = &less->step[istep];
    if (s->type == 48) {
        if (endnoteoffset != s->gridy) {
            laststep();
            return 0;
        } else {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3235);
            nextstep();
        }
    }
    return 1;
}

/*
================
callback_continuenote
================
*/
void callback_continuenote(void)
{
    scePrintf("Note continues!!\n");
}

/*
================
callback_pasteriffblock
================
*/
void callback_pasteriffblock(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: End riff block paste!!");
    s = &less->step[istep];
    if (s->type == 12) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3256);
        nextstep();
    }
}

/*
================
callback_pastetrackblock
================
*/
void callback_pastetrackblock(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: End track block paste!!");
    s = &less->step[istep];
    if (s->type == 13) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3267);
        nextstep();
    }
}

/*
================
callback_demoriff
================
*/
void callback_demoriff(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: begin riff demo\n");
    s = &less->step[istep];
    if (s->type == 19) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3278);
        nextstep();
    }
}

/*
================
callback_demonote
================
*/
void callback_demonote(void)
{
    LESSON_STEP *s;

    demoframes = 0;
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: begin note demo\n");
    s = &less->step[istep];
    switch (s->type) {
    case 44:
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3292);
        nextstep();
        break;
    case 46:
        notecount++;
        break;
    }
}

/*
================
callback_deleteblock
================
*/
void callback_deleteblock(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: block deleted\n");
    s = &less->step[istep];
    if (s->type == 29) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3308);
        nextstep();
    }
}

/*
================
callback_deleteletter
================
*/
void callback_deleteletter(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Event: delete letter\n");
    s = &less->step[istep];
    if (s->type == 34) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3317);
        nextstep();
    } else {
        if (s->type == 30) {
            scePrintf("g_nCurChar=%d\n", g_nCurChar);
            if (g_nCurChar == 0) {
                scePrintf("***************************\n");
                scePrintf("tutorial.c line %d\n", 3320);
                nextstep();
            }
        } else {
            scePrintf("PROGRAM ERROR\n");
            scePrintf("tutorial.c line %d\n", 3322);
            while (1) {
            }
        }
    }
}

/*
================
callback_jukebox_select
================
*/
int callback_jukebox_select(char *string, int j)
{
    LESSON_STEP *s;
    char *ss;
    int jj;

    scePrintf("option=%d: string=\"%s\"\n", j, string);

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }

    scePrintf("Select song %d callback\n", j);

    s = &less->step[istep];
    switch (s->type) {
    case 39:
        ss = *(char **) s->data;    // the address of discohurts or flowerduet
        scePrintf("seeking \"%s\"\n", ss);
        jj = strcmp(string, ss) == 0;
        if (jj) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3347);
            nextstep();
        }
        return jj;
        break;
    case 56:
        if (s->data == j) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3353);
            nextstep();
            return 1;
        }
        break;
    }
    return 0;
}

/*
================
callback_songloaded
================
*/
void callback_songloaded(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 41) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3369);
        nextstep();
    }
}

/*
================
callback_load_confirmed
================
*/
void callback_load_confirmed(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 113) {
        return;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3380);
    nextstep();
}

/*
================
callback_startriff
================
*/
void callback_startriff(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 43) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3388);
        nextstep();
    }
}

/*
================
callback_startvideoriff
================
*/
void callback_startvideoriff(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 51) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3398);
        nextstep();
    }
}

/*
================
callback_exitresize
================
*/
void callback_exitresize(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 52) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3407);
        nextstep();
    }
}

/*
================
callback_bookmark
================
*/
void callback_bookmark(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 53) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3416);
        nextstep();
    }
}

/*
================
callback_songlabel
================
*/
void callback_songlabel(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("song label callback\n");
    s = &less->step[istep];
    if (s->type == 55) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3427);
        nextstep();
    }
}

/*
================
callback_gotobookmark
================
*/
void callback_gotobookmark(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 54) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3437);
        nextstep();
    }
}

/*
================
callback_playlist_select
================
*/
int callback_playlist_select(int selection)
{
    LESSON_STEP *s;

    scePrintf("Selection of %d on playlist\n", selection);
    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    s = &less->step[istep];
    if (s->type != 57) {
        return 0;
    }
    if (selection != s->data) {
        return 0;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3449);
    nextstep();
    return 1;
}

/*
================
callback_jukebox_play
================
*/
void callback_jukebox_play(void)
{
    LESSON_STEP *s;

    scePrintf("Beginning of playback!!\n");
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 58) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3458);
        nextstep();
    }
}

/*
================
callback_jukebox_stop
================
*/
void callback_jukebox_stop(void)
{
    LESSON_STEP *s;

    scePrintf("playback ended!!\n");
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 59) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3467);
        nextstep();
    }
}

/*
================
callback_endeditbpm
================
*/
void callback_endeditbpm(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("editing op bpm/volume ended!!\n");
    s = &less->step[istep];
    if (s->type == 66) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3475);
        nextstep();
    }
}

/*
================
callback_bpmpasteokay
================
*/
int callback_bpmpasteokay(int row, int column)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("check bpm riff!!\n");
    s = &less->step[istep];
    if (row != s->gridy) {
        laststep();
        return 0;
    } else {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3492);
        nextstep();
        return 1;
    }
}

/*
================
callback_startbpmpaste
================
*/
void callback_startbpmpaste(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("pasteb riff begins!!\n");
    s = &less->step[istep];
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3502);
    nextstep();
}

/*
================
callback_editbpm
================
*/
void callback_editbpm(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("EDIT BPM BEGINS!!\n");
    s = &less->step[istep];
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3510);
    nextstep();
}

/*
================
callback_ramp
================
*/
int callback_ramp(int iramp)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("change of ramp to %d!!\n", iramp);
    s = &less->step[istep];
    if (s->data == iramp) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3519);
        nextstep();
        return 1;
    } else {
        return 0;
    }
}

/*
================
callback_c_pitch
================
*/
void callback_c_pitch(void)
{
}

/*
================
callback_start_c_tone
================
*/
void callback_start_c_tone(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Start C Pitch\n");
    s = &less->step[istep];
    if (s->data == 22) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3533);
        nextstep();
    }
}

/*
================
callback_selectdelete
================
*/
void callback_selectdelete(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 73) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3540);
        nextstep();
    }
}

/*
================
callback_goodhumariff
================
*/
void callback_goodhumariff(void)
{
    LESSON_STEP *s;

    scePrintf("Good humarriff\n");
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    switch (s->type) {
    case 71:
        goodhumariff = 1;
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3552);
        nextstep();
        break;
    case 74:
        goodhumariff = 1;
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3556);
        nextstep();
        break;
    default:
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 3559);
        while (1) {
        }
        break;
    }
}

/*
================
callback_badhumariff
================
*/
void callback_badhumariff(void)
{
    LESSON_STEP *s;

    scePrintf("Bad humarriff\n");
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    goodhumariff = 0;
    switch (s->type) {
    case 71:
        laststep();
        break;
    case 74:
        laststep();
        laststep();
        break;
    default:
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 3579);
        while (1) {
        }
        break;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3582);
    nextstep();
}

/*
================
callback_cancelformat
================
*/
void callback_cancelformat(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type != 112) {
        return;
    }
    exittutmode = 3;
    killlesson();
}

/*
================
callback_okaymessage
================
*/
void callback_okaymessage(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("Okay message!!\n");
    s = &less->step[istep];
    switch (s->type) {
    case 74:
        laststep();
        laststep();
        break;
    case 99:
    case 100:
        laststep();
        break;
    case 40:
    case 77:
    case 112:
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3612);
        nextstep();
        break;
    case 113:
        break;
    default:
        scePrintf("WARNING: Dodgy coding practices detected\n");
        scePrintf("tutorial.c line %d\n", 3617);
        stepinfo();
        break;
    }
}

/*
================
callback_playriff
================
*/
void callback_playriff(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_playriff()\n");
    s = &less->step[istep];
    stepinfo();
    if (s->type == 75) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3633);
        nextstep();
    }
}

/*
================
callback_endv2m
================
*/
void callback_endv2m(void)
{
    LESSON_STEP *s;

    scePrintf("callback_endv2m()\n");
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    stepinfo();
    if (s->type == 77) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3644);
        nextstep();
    }
}

/*
================
callback_exit
================
*/
void callback_exit(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_exit()\n");
    s = &less->step[istep];
    stepinfo();
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3654);
    nextstep();
}

/*
================
callback_seplaynote
================
*/
void callback_seplaynote(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_seplaynote()\n");
    s = &less->step[istep];
    stepinfo();
    notecount++;
    if (notecount == s->data) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3665);
        nextstep();
    }
}

/*
================
callback_endmovept
================
*/
void callback_endmovept(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_endmovept()\n");
    s = &less->step[istep];
    stepinfo();
    if (s->type != 91 && s->type != 92) {
        scePrintf("PROGRAM ERROR\n");
        scePrintf("tutorial.c line %d\n", 3677);
        while (1) {
        }
    } else {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3679);
        nextstep();
    }
}

/*
================
callback_movedpoint
================
*/
void callback_movedpoint(void)
{
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3685);
    nextstep();
}

/*
================
callback_startedcdrecord
================
*/
void callback_startedcdrecord(void)
{
    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3690);
    nextstep();
}

/*
================
callback_badcdrecord
================
*/
void callback_badcdrecord(void)
{
}

/*
================
callback_goodsave
================
*/
void callback_goodsave(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    s = &less->step[istep];
    if (s->type == 113) {
        return;
    }
    scePrintf("***************************\n");
    scePrintf("tutorial.c line %d\n", 3703);
    nextstep();
}

/*
================
callback_djtrack
================
*/
int callback_djtrack(int x)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("callback_djtrack(), option = %d\n", x);
    s = &less->step[istep];
    if (s->type == 98) {
        if (s->data == x) {
            scePrintf("Chose correct option\n");

            return 1;
        } else {
            scePrintf("Chose wrong option\n");
            return 0;
        }
    } else {
        return 1;
    }
}

/*
================
callback_enddjslider
================
*/
void callback_enddjslider(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_enddjslider()\n");
    s = &less->step[istep];
    if (s->type == 98) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3731);
        nextstep();
    }
}

/*
================
callback_highlight
================
*/
int callback_highlight(int x, int y)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("callback_highlight(), x, y = %d, %d\n", x, y);
    s = &less->step[istep];
    if (s->gridy == y) {
        if (y == 7) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3743);
            nextstep();
            return 1;
        } else if (s->gridx == x) {
            scePrintf("***************************\n");
            scePrintf("tutorial.c line %d\n", 3746);
            nextstep();
            return 1;
        } else {
            return 0;
        }
    } else {
        return 0;
    }
}

/*
================
callback_decktrack
================
*/
int callback_decktrack(int track)
{
    LESSON_STEP *s;

    if (tutorialmode == 0 || exittutmode || nousb) {
        return 1;
    }
    scePrintf("callback_decktrack() %d\n", track);
    s = &less->step[istep];
    if (s->data == track) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3763);
        nextstep();
        return 1;
    } else {
        return 0;
    }
}

/*
================
callback_lessonfinished
================
*/
void callback_lessonfinished(void)
{
    scePrintf("callback_lessonfinished()\n");

    modecontrol_change_mode(20);
    wipe_entire_song();
    Clear_all_video();

    *controller1.ONcancel_btn = 0;
    *controller1.ONaccept_btn = 0;
    controller1.ONStart = 0;
    *controller1.cancel_btn = 1;
    *controller1.accept_btn = 1;
    controller1.Start = 1;
    tutorialmode = 0;
}

/*
================
callback_editlayer
================
*/
void callback_editlayer(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_editlayer()\n");
    s = &less->step[istep];
    if (s->type == 108) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3793);
        nextstep();
    }
}

/*
================
callback_nousb
================
*/
void callback_nousb(void)
{
    if (!tutorialmode || exittutmode != 0) {
        return;
    }
    nousb = 1;
}

/*
================
callback_endpreview
================
*/
void callback_endpreview(void)
{
    LESSON_STEP *s;

    if (!tutorialmode || exittutmode != 0 || nousb != 0) {
        return;
    }
    scePrintf("callback_editpreview()\n");
    s = &less->step[istep];
    if (s->type == 46) {
        scePrintf("***************************\n");
        scePrintf("tutorial.c line %d\n", 3808);
        nextstep();
    }
}

ICONDATA tutbackground[] = {
    { 257, 363, ICON_CONFIRM_CROSS, 0, 31000, 0x80FAB17F, 0 },
    { 80, 138, ICON_OPT_BOARDER_CORNER_TL, 0, 5000, 0x80FFDF28, 0 },
    { 523, 138, ICON_OPT_BOARDER_CORNER_TR, 0, 5000, 0x80FFDF28, 0 },
    { 80, 380, ICON_OPT_BOARDER_CORNER_BL, 0, 5000, 0x80FFDF28, 0 },
    { 523, 380, ICON_OPT_BOARDER_CORNER_BR, 0, 5000, 0x80FFDF28, 0 },
    { 54, 152, ICON_OPT_BOARDER_L_1, 0, 5000, 0x80FFDF28, 0 },
    { 47, 192, ICON_OPT_BOARDER_L_2, 0, 5000, 0x80FFDF28, 0 },
    { 46, 232, ICON_OPT_BOARDER_L_3, 0, 5000, 0x80FFDF28, 0 },
    { 46, 272, ICON_OPT_BOARDER_L_3, 1, 5000, 0x80FFDF28, 0 },
    { 47, 312, ICON_OPT_BOARDER_L_2, 1, 5000, 0x80FFDF28, 0 },
    { 54, 352, ICON_OPT_BOARDER_L_1, 1, 5000, 0x80FFDF28, 0 },
    { 550, 132, ICON_OPT_BOARDER_R_1, 0, 5000, 0x80FFDF28, 0 },
    { 550, 172, ICON_OPT_BOARDER_R_2, 0, 5000, 0x80FFDF28, 0 },
    { 550, 212, ICON_OPT_BOARDER_R_3, 0, 5000, 0x80FFDF28, 0 },
    { 550, 252, ICON_OPT_BOARDER_R_3, 1, 5000, 0x80FFDF28, 0 },
    { 550, 292, ICON_OPT_BOARDER_R_2, 1, 5000, 0x80FFDF28, 0 },
    { 550, 332, ICON_OPT_BOARDER_R_1, 1, 5000, 0x80FFDF28, 0 },
    { 79, 160, ICON_OPT_BOARDER_SMALL_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 79, 180, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 79, 220, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 79, 260, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 79, 300, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 79, 340, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 160, ICON_OPT_BOARDER_SMALL_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 180, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 220, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 260, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 300, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 542, 340, ICON_OPT_BOARDER_BIG_V_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 103, 138, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 203, 138, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 303, 138, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 403, 138, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 503, 138, ICON_OPT_BOARDER_SMALL_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 103, 400, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 203, 400, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 303, 400, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 403, 400, ICON_OPT_BOARDER_BIG_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 503, 400, ICON_OPT_BOARDER_SMALL_H_LINE, 0, 5000, 0x80FFDF28, 0 },
    { 104, 155, ICON_OPT_BIG_INFO_BG_L, 0, 5000, 0x80FFDF28, 0 },
    { 112, 155, ICON_OPT_BIG_INFO_BG_M, 0, 5000, 0x80FFDF28, 0 },
    { 212, 155, ICON_OPT_BIG_INFO_BG_M, 0, 5000, 0x80FFDF28, 0 },
    { 312, 155, ICON_OPT_BIG_INFO_BG_M, 0, 5000, 0x80FFDF28, 0 },
    { 412, 155, ICON_OPT_BIG_INFO_BG_M, 0, 5000, 0x80FFDF28, 0 },
    { 512, 155, ICON_OPT_BIG_INFO_BG_R, 0, 5000, 0x80FFDF28, 0 },
    { 112, 148, ICON_TUTORIAL_HAT_TOP, 0, 5000, 0x80FFDF28, 0 },
    { 118, 164, ICON_TUTORIAL_HAT_BOT, 0, 5000, 0x80FFDF28, 0 },
    { 251, 356, ICON_FIRST_ICON, 0, 30980, 0x80000000, 0 },
    { 251, 356, ICON_BUTTON_CONFIRM, 0, 30990, 0x80FFDF28, 0 }
};

int ntutbackground = 49;

/*
================
spidermanclick

Chooses a lesson. spiderman are the 19 buttons with the numbers, launch is the one that starts it
================
*/
void spidermanclick(struct _BUTTON_ *b)
{
    int j;

    for (j = 0; j < 19; j++) {
        if (spiderman[j] == b) {
            tutorial_number = j;
        }
    }
}

/*
================
spidermanrelease
================
*/
void spidermanrelease(struct _BUTTON_ *b)
{
}

/*
================
spidermanover
================
*/
void spidermanover(struct _BUTTON_ *b)
{
}

/*
================
spidermanpulloff
================
*/
void spidermanpulloff(struct _BUTTON_ *b)
{
}

/*
================
spidermanaccept
================
*/
void spidermanaccept(struct _BUTTON_ *b)
{
}

/*
================
launchclick
================
*/
void launchclick(struct _BUTTON_ *b)
{
    goforit = 1;
}

/*
================
launchrelease
================
*/
void launchrelease(struct _BUTTON_ *b)
{
}

/*
================
launchover
================
*/
void launchover(struct _BUTTON_ *b)
{
}

/*
================
launchpulloff
================
*/
void launchpulloff(struct _BUTTON_ *b)
{
}

/*
================
launchaccept
================
*/
void launchaccept(struct _BUTTON_ *b)
{
}

/*
================
tutorials_mode_init
================
*/
int tutorials_mode_init(void)
{
    int j;
    int x;
    int y;

    scePrintf("tutorials_mode_init()\n");

    for (j = 0; j < 19; j++) {
        x = j * 22 + 113;
        y = 36;
        spiderman[j] = Create_Button(x, y, 22, 22, spidermanclick, spidermanrelease, spidermanover, spidermanpulloff, 1,
                spidermanaccept, NO_MESSAGE);
    }

    launch = Create_Button(260, 351, 120, 32, launchclick, launchrelease, launchover, launchpulloff, 1,
            launchaccept, NO_MESSAGE);

    funkychicken();
    return 1;
}

/*
================
funkychicken
================
*/
void funkychicken(void)
{
    goforit = 0;
    enable_pointer();
    reenstate_pointer();
    pointer.x = 320 << 4;
    pointer.y = 240 << 4;
}

/*
================
repeatdown

Does a button repeat, that has been held for so many frames?
================
*/
int repeatdown(int timedown)
{
    if (timedown == 1) {
        return 1;
    } else if (timedown < 20) {
        return 0;
    } else {
        timedown -= 20;
        if (timedown % 7 == 0) {
            return 1;
        } else {
            return 0;
        }
    }
}

/*
================
textmiddle
================
*/
void textmiddle(char *s, int y, int z)
{
    int w;
    int x;

    w = BF_FntWidth(s, FONT_SIZE_NORM, 2);
    x = (640 - w) / 2;
    BF_FntPrintWide(s, x, y, z, 0x80FFDF28, FONT_SIZE_NORM);
}

int optionschanged = 0;

/*
================
unsettutoptions
================
*/
void unsettutoptions(void)
{
    if (optionschanged == 0) {
        return;
    }
    optionschanged = 0;
    options = optionsbackup;
    set_time_sig(options.time_sig);
    DEFAULT_NOTE_WIDTH = backup_DEFAULT_NOTE_WIDTH;
    DEFAULT_NOTE_HEIGHT = backup_DEFAULT_NOTE_HEIGHT;
    DEFAULT_RIFF_WIDTH = backup_DEFAULT_RIFF_WIDTH;
    DEFAULT_RIFF_HEIGHT = backup_DEFAULT_RIFF_HEIGHT;
    show_message = 1;
}

/*
================
settutoptions

Lessons run with fixed options. Those of the player are put back afterwards
================
*/
void settutoptions(void)
{
    if (optionschanged) {
        return;
    }
    optionschanged = 1;
    optionsbackup = options;
    backup_DEFAULT_NOTE_WIDTH = DEFAULT_NOTE_WIDTH;
    backup_DEFAULT_NOTE_HEIGHT = DEFAULT_NOTE_HEIGHT;
    backup_DEFAULT_RIFF_WIDTH = DEFAULT_RIFF_WIDTH;
    backup_DEFAULT_RIFF_HEIGHT = DEFAULT_RIFF_HEIGHT;

    DEFAULT_NOTE_WIDTH = 14;
    DEFAULT_NOTE_HEIGHT = 14;
    DEFAULT_RIFF_WIDTH = 14;
    DEFAULT_RIFF_HEIGHT = 14;

    scePrintf("videoeditor_on_off=%d\nvideo_mode=%d\nvideo_fullscreen_info=%d\nriff_edit_on_off=%d\ntime_sig=%d\n",
            options.videoeditor_on_off, options.video_mode, options.video_fullscreen_info, options.riff_edit_on_off,
            options.time_sig);

    options.metronome = 1;
    options.riff_scroll_v_h = 0;
    options.track_scroll_v_h = 0;

    options.videoeditor_on_off = 1;
    options.video_mode = 1;
    options.video_fullscreen_info = 0;

    options.riff_edit_on_off = 1;
    options.time_sig = 4;
    set_time_sig(options.time_sig);
}

/*
================
tutorials_loop
================
*/
int tutorials_loop(void)
{
    int x = 0;
    int y = 0;
    int j;
    int icon;
    int yblob;
    int istring;
    static int leftdown = 0;
    static int rightdown = 0;
    ICONDATA *id;
    char ss[64];

    if (new_mode == 18) {
        return 1;
    }
    reenstate_pointer();
    makelanguage();

    if (tutorial_mode_active == 0) {
        tutorial_mode_active = 1;
        rightdown = 0;
        leftdown = 0;

        for (j = 0; j < 19; j++) {
            ironic_icons[j] = BF_IconPrint(j * 2 + ICON_TUTORIAL_1_OFF, x, y, 6000, 0x80FFDF28, 0);

            x += 26;
        }

        switch (options.accept) {
        case 0:
            tutbackground[0].color = 0x8000FF00;
            tutbackground[0].icon = ICON_CONFIRM_TRIANGLE;
            break;
        case 2:
            tutbackground[0].color = 0x80FAB17F;
            tutbackground[0].icon = ICON_CONFIRM_CROSS;
            break;
        case 3:
            tutbackground[0].color = 0x80CE72E0;
            tutbackground[0].icon = ICON_CONFIRM_SQUARE;
            break;
        case 1:
            tutbackground[0].color = 0x806767EB;
            tutbackground[0].icon = ICON_CONFIRM_CIRCLE;
            break;
        default:
            scePrintf("PROGRAM ERROR\n");
            scePrintf("tutorial.c line %d\n", 4100);
            while (1) {
            }
        }
        for (j = 0; j < ntutbackground; j++) {
            id = &tutbackground[j];
            id->handle = BF_IconPrint(id->icon, id->x, id->y, id->z, id->color, id->flip);
        }
    }

    y = 188;
    SetScissor(80, 188, 540, 399);
    BF_SetCachedPrint();

    sprintf(ss, "%s %d", getstring(17), tutorial_number + 1);
    textmiddle(ss, y, 6000);
    y += 12;
    y += 12;
    istring = lesson[tutorial_number].text;
    textmiddle(getstring(istring++), y, 6000);
    y += 12;
    textmiddle(getstring(istring++), y, 6000);
    y += 12;
    textmiddle(getstring(istring++), y, 6000);
    BF_PrintCached();

    y += 12;
    textmiddle(getstring(istring++), y, 6000);
    BF_PrintCached();
    y += 12;
    textmiddle(getstring(istring++), y, 6000);
    BF_PrintCached();

    if (tutorial_number == 4) {
        y += 12;
        textmiddle(getstring(13), y, 6000);
        BF_PrintCached();
    }

    textmiddle(getstring(137), 158, 8000);
    textmiddle(getstring(132), 320, 8000);
    textmiddle(getstring(133), 336, 8000);
    BF_FntPrintWide(language[TOOL_TIP_0434].string, 300, 361, 31000, 0x80000000, FONT_SIZE_NORM);

    SetScissor(0, 0, 640, 512);

    yblob = line_number * 138 / 3876;
    yblob += 210;

    x = 113;
    y = 36;
    for (j = 0; j < 19; j++) {
        if (j == tutorial_number) {
            icon = j * 2 + ICON_TUTORIAL_1_ON;
        } else {
            icon = j * 2 + ICON_TUTORIAL_1_OFF;
        }
        BF_IconEditIcon(ironic_icons[j], icon);
        BF_IconEditXYZ(ironic_icons[j], x, y, 6000, 0);
        BF_IconEditRGBA(ironic_icons[j], 0x80FFDF28);
        x += 22;
    }

    if (*controller1.ONcancel_btn) {
        scePrintf("Exit tutorials\n");
        intro_init();
        killlanguage();
        debuglanguage = 1;
        return 1;
    }
    if (controller1.Left) {
        leftdown++;
    } else {
        leftdown = 0;
    }
    if (controller1.Right) {
        rightdown++;
    } else {
        rightdown = 0;
    }

    if (repeatdown(leftdown)) {
        tutorial_number--;
    }
    if (repeatdown(rightdown)) {
        tutorial_number++;
    }
    if (*controller1.ONaccept_btn || controller1.ONStart) {
        removelanguages = 1;
        goforit = 1;
    }

    if (tutorial_number < 0) {
        tutorial_number = 18;
    }
    if (tutorial_number >= 19) {
        tutorial_number = 0;
    }
    if (tutorial_number == 4) {
        if (goforit) {
            if (!goodmemcard()) {
                goforit = 0;
            }
        }
    }
    if (goforit && new_mode == 0) {
        removelanguages = 0;
        scePrintf("Launching lesson %d\n", tutorial_number);

        settutoptions();

        goforit = 0;

        switch (tutorial_number) {
        case 7:
            scePrintf("Starting dj super mixer lesson\n");
            if (modecontrol_change_mode(4) == 1) {
                reenstate_pointer();
            }
            break;
        case 8:
            scePrintf("Starting juke box lesson\n");
            jukebox_init();
            break;
        default:
            adjust_track_grids();

            modecontrol_change_mode(1);
            break;
        }

        reenstate_pointer();
        startlesson(tutorial_number);
    }
    for (j = 0; j < 19; j++) {
        Process_Button(spiderman[j]);
    }
    Process_Button(launch);
    return 1;
}

/*
================
tutorials_close
================
*/
int tutorials_close(void)
{
    int j;

    show_message = 1;
    if (removelanguages) {
        killlanguage();
    }
    if (tutorial_mode_active) {
        tutorial_mode_active = 0;
        for (j = 0; j < 19; j++) {
            BF_IconUnPrint(&ironic_icons[j]);
        }
        for (j = 0; j < ntutbackground; j++) {
            BF_IconUnPrint(&tutbackground[j].handle);
        }
    }
    if (new_mode == 18) {
        unsettutoptions();
    }
    adjust_track_grids();

    return 1;
}

/*
================
tutorials_canclose
================
*/
int tutorials_canclose(void)
{
    return 1;
}
