// language.c -- the texts of the five languages, and the screen that asks for one at the start

#include "common.h"

static char *g_pOutOfStrings = "OutOfStrings";
LANGUAGE language[LANGUAGE_LINES];
int the_language;
SPRITE_LIST_TEX *lang_sprite_tex;
char *lang_strings;
VRAM_ALLOCATION lang_vram_allocation;

/*
================
init_Language

Reads the text file of a language, 1 to 5, and finds the start of each line. The lines end in CR and LF
================
*/
void init_Language(int language_nr)
{
    int i;
    int nLen;
    char *ptr;
    char isayso;

    the_language = language_nr;

    switch (the_language) {
    case 1:
        nLen = WadPositionFile(0, "ee/language/english.txt");
        lang_strings = WadReadAlloc(0, "ee/language/english.txt");
        break;
    case 2:
        nLen = WadPositionFile(0, "ee/language/french.txt");
        lang_strings = WadReadAlloc(0, "ee/language/french.txt");
        break;
    case 3:
        nLen = WadPositionFile(0, "ee/language/german.txt");
        lang_strings = WadReadAlloc(0, "ee/language/german.txt");
        break;
    case 4:
        nLen = WadPositionFile(0, "ee/language/italian.txt");
        lang_strings = WadReadAlloc(0, "ee/language/italian.txt");
        break;
    case 5:
        nLen = WadPositionFile(0, "ee/language/spanish.txt");
        lang_strings = WadReadAlloc(0, "ee/language/spanish.txt");
        break;
    }
    ptr = lang_strings;
    language[0].string = ptr;

    for (i = 1; i < LANGUAGE_LINES + 1; i++) {
        // BUG: goes one past the table: when the file has a line too few, this writes behind language[]
        isayso = 1;
        while (isayso) {
            if (nLen <= ptr - lang_strings) {
                scePrintf("********** LANGUAGE FILE SIZE MISMATCH **********\n");
                language[i].string = g_pOutOfStrings;
                break;
            }

            if (*ptr == '\r') {
                *ptr = '\0';

                ptr += 2;

                if (i != LANGUAGE_LINES) {
                    language[i].string = ptr;
                }

                isayso = 0;
            }
            *ptr = *ptr++;    // NOTE: the original steps on this way: the character is written back to its place
        }
    }
}

/*
================
select_language

Shows the languages until one is chosen with cross, then loads its texts and the saved configuration
================
*/
void select_language(void)
{
    int lang = 1;
    int y = 185;

    cconfig[0].scroll = 1;

    VU1_AddCode((u_int *) &video_micro_flick, eVuVideoFlick);

    load_image(&lang_vram_allocation, "ee/Interface/BaseTex/load_screen.tm2", 2, NO_PREP);
    lang_sprite_tex = create_sprite_list_tex(&lang_vram_allocation.TIM2, 1);
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.x = 27648;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.y = 28672;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz1.z = 30000;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.y = (512 << 4) + 28672;
    lang_sprite_tex->sprite_set->sprite_list[0].xyz2.z = 30000;

    while (1) {
        render_sprite_list_tex(lang_sprite_tex);

        BF_SetCachedPrint();
        BF_FntPrintCentre("Select Language:", 0, 640, y, 40000, 0x80FFFFFF, FONT_SIZE_NORM);
        BF_FntPrintCentre("English", 0, 640, y + 30, 40000, lang == 1 ? 0x80FFFF00 : 0x80FFFFFF, FONT_SIZE_NORM);
        BF_FntPrintCentre("Francais", 0, 640, y + 50, 40000, lang == 2 ? 0x80FFFF00 : 0x80FFFFFF, FONT_SIZE_NORM);
        BF_FntPrintCentre("Deutsch", 0, 640, y + 70, 40000, lang == 3 ? 0x80FFFF00 : 0x80FFFFFF, FONT_SIZE_NORM);
        BF_FntPrintCentre("Italiano", 0, 640, y + 90, 40000, lang == 4 ? 0x80FFFF00 : 0x80FFFFFF, FONT_SIZE_NORM);
        BF_FntPrintCentre("Espanol", 0, 640, y + 110, 40000, lang == 5 ? 0x80FFFF00 : 0x80FFFFFF, FONT_SIZE_NORM);
        BF_PrintCached();

        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();

        PadRead(&controller1, 0, 0);
        if (controller1.OFFCross) {
            comms_play_vag(17);
            break;
        }

        if (controller1.ONUp) {
            comms_play_vag(1);
            lang--;
            if (lang <= 0) {
                lang = 5;
            }
        }
        if (controller1.ONDown) {
            comms_play_vag(1);
            lang++;
            if (lang >= 6) {
                lang = 1;
            }
        }
    }

    init_Language(lang);

    memcard_autoload_config();

    free_sprite_list_tex(lang_sprite_tex);
    free_vram_allocation(&lang_vram_allocation);
}
