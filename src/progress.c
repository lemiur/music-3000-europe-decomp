// progress.c -- the loading screen with its progress bar. It also shows the legal text, and the credits of the licensed
// songs (progress_license_flag 1 to 9)

#include "common.h"

int progress_license_flag = 0;
int progress_active = 0;
int old_pointer_removed;
int old_pointer_disabled;
float progress_min;
float progress_max;
float progress_lastwidth;
float progress_scale;
float progress_offset;
SPRITE_LIST *progress_sprite;

/*
================
create_progress_bar

Shows the loading screen with a message, or with a text of its own if the message is empty. Takes the pointer away
================
*/
void create_progress_bar(char *message)
{
    SPRITE_LIST_TEX *progress_sprite_tex;
    VRAM_ALLOCATION progress_vram_allocation;
    int y;

    if (progress_active) {
        return;
    }
    progress_active = 1;

    progress_sprite = create_sprite_list(2, 1, 1);
    progress_sprite->nr_sprites = 2;

    progress_sprite->sprite_set->sprite_list[0].xyz1.x = (180 << 4) + 27648;
    progress_sprite->sprite_set->sprite_list[0].xyz1.y = (435 << 4) + 28672;
    progress_sprite->sprite_set->sprite_list[0].xyz1.z = 70000;
    progress_sprite->sprite_set->sprite_list[0].xyz2.x = (460 << 4) + 27648;
    progress_sprite->sprite_set->sprite_list[0].xyz2.y = (440 << 4) + 28672;
    progress_sprite->sprite_set->sprite_list[0].xyz2.z = 70000;
    progress_sprite->sprite_set->sprite_list[0].rgb.r = 0;
    progress_sprite->sprite_set->sprite_list[0].rgb.g = 0;
    progress_sprite->sprite_set->sprite_list[0].rgb.b = 0;
    progress_sprite->sprite_set->sprite_list[0].rgb.a = 128;

    progress_sprite->sprite_set->sprite_list[1].xyz1.x = (180 << 4) + 27648;
    progress_sprite->sprite_set->sprite_list[1].xyz1.y = (435 << 4) + 28672;
    progress_sprite->sprite_set->sprite_list[1].xyz1.z = 70001;
    progress_sprite->sprite_set->sprite_list[1].xyz2.y = (440 << 4) + 28672;
    progress_sprite->sprite_set->sprite_list[1].xyz2.z = 70001;
    progress_sprite->sprite_set->sprite_list[1].rgb.r = 39;
    progress_sprite->sprite_set->sprite_list[1].rgb.g = 90;
    progress_sprite->sprite_set->sprite_list[1].rgb.b = 107;
    progress_sprite->sprite_set->sprite_list[1].rgb.a = 128;

    sceGsSetDefDBuffDc(&db, 0, 640, 512, 3, 58, 0);
    ResetDisplayDelta();

    load_image(&progress_vram_allocation, "ee/Interface/BaseTex/load_screen.tm2", 2, NO_PREP);
    progress_sprite_tex = create_sprite_list_tex(&progress_vram_allocation.TIM2, 1);
    progress_sprite_tex->sprite_set->sprite_list[0].xyz1.x = 27648;
    progress_sprite_tex->sprite_set->sprite_list[0].xyz1.y = 28672;
    progress_sprite_tex->sprite_set->sprite_list[0].xyz1.z = 69999;
    progress_sprite_tex->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    progress_sprite_tex->sprite_set->sprite_list[0].xyz2.y = (512 << 4) + 28672;
    progress_sprite_tex->sprite_set->sprite_list[0].xyz2.z = 69999;
    render_sprite_list_tex(progress_sprite_tex);
    free_sprite_list_tex(progress_sprite_tex);
    free_vram_allocation(&progress_vram_allocation);

    if (!strcmp(message, "LEGAL")) {
        if (the_language == 1) {
            y = 170;
            BF_SetCachedPrint();
            BF_FntPrintCentre("(C) 2003 Jester Interactive. All rights reserved.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Developed and published by Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Music 3000 and all related titles and logos are trademarks of Jester Interactive.", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("All credited compositions, recordings and videos are (C) their respective owners.", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("See manual for full details and additional legal restrictions on your use of this game.",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("You may not sell, distribute, publish, perform in public or make available to the", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("public such credited material or any adaptation or variation thereof.", 0, 640, y, 70010,
                    0x80FFFFFF, FONT_SIZE_NORM);
            BF_PrintCached();
        } else if (the_language == 2) {
            y = 145;
            BF_SetCachedPrint();
            BF_FntPrintCentre("(C) 2003 Jester Interactive. Tous droits réservés.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Développé et édité par Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Music 3000 et tous les titres et logos associés sont des marques", 0, 640, y, 70010,
                    0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("déposées de Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("Tous les enregistrements, compositions et vidéos crédités sont (C) de leurs", 0, 640, y,
                    70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("propriétaires respectifs. Consultez le manuel pour des informations supplémentaires", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("et pour connaître les autres restrictions juridiques qui s'appliquent à l'utilisation",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("de ce jeu. Vous n'êtes pas autorisé à vendre, distribuer, éditer, interpréter en", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("public ou mettre à la disposition du public ces éléments crédités ou toute", 0, 640, y,
                    70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("adaptation ou variation de ces éléments.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            BF_PrintCached();
        } else if (the_language == 3) {
            y = 150;
            BF_SetCachedPrint();
            BF_FntPrintCentre("(C) 2003 Jester Interactive. Alle Rechte vorbehalten.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Entwickelt und publiziert von Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Music 3000 und alle zugehörigen Titel und Logos sind Marken von Jester Interactive.", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("Für alle vorliegenden Kompositionen, Aufnahmen und Videos liegt das (C) bei", 0, 640, y,
                    70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("den jeweiligen Eigentümern. Das Benutzerhandbuch enthält weitere Informationen", 0, 640,
                    y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("sowie zusätzliche rechtliche Einschränkungen der Nutzung dieses Spiels. Es ist", 0, 640,
                    y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("nicht erlaubt, das vorliegende Material selbst oder in einer adaptierten oder", 0, 640,
                    y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("abgewandelten Form zu verkaufen, zu verbreiten, zu publizieren, öffentlich", 0, 640, y,
                    70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("aufzuführen oder der Öffentlichkeit verfügbar zu machen.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            BF_PrintCached();
        } else if (the_language == 4) {
            y = 150;
            BF_SetCachedPrint();
            BF_FntPrintCentre("(C) 2003 Jester Interactive. Tutti i diritti riservati.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Sviluppato e pubblicato da Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Music 3000 e tutti i titoli e i logo relativi sono marchi commerciali", 0, 640, y, 70010,
                    0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("di Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("Tutte le composizioni, le registrazioni e i video contenuti nei riconoscimenti sono", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("(C) dei rispettivi proprietari. Consultare il manuale per ulteriori dettagli e", 0, 640,
                    y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("restrizioni legali sull'uso del gioco. Non è concesso distribuire, pubblicare, eseguire",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("in pubblico o rendere disponibile al pubblico il materiale descritto nei riconoscimenti",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("o alcun suo adattamento o variazione.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            BF_PrintCached();
        } else if (the_language == 5) {
            y = 150;
            BF_SetCachedPrint();
            BF_FntPrintCentre("(C) 2003 Jester Interactive. Todos los derechos reservados.", 0, 640, y, 70010,
                    0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Desarrollado y publicado por Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            y += 34;
            BF_FntPrintCentre("Music 3000 y todos los títulos y logotipos relacionados son marcas", 0, 640, y, 70010,
                    0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("registradas de Jester Interactive.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 34;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("Todas las composiciones, grabaciones y vídeos que aparecen en los créditos son propiedad", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("intelectual de sus respectivos propietarios. Si deseas obtener más información acerca",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("de las restricciones legales del uso de este juego, consulta el manual. Queda prohibido",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_PrintCached();
            BF_SetCachedPrint();
            BF_FntPrintCentre("vender, distribuir, publicar, mostrar en público o poner a disposición del público el",
                    0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            y += 17;
            BF_FntPrintCentre("material que aparece en los créditos o cualquier adaptación o variación del mismo.", 0,
                    640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
            BF_PrintCached();
        }
    } else if (progress_license_flag == 1) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Disco Hurts", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by NU. Written and composed by NU", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("(Lars Iversen, Peter Iversen, Stine Jacobsen, Morten K. Helgesen)", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by Copyright Control. Licensed courtesy of Adventures In Music Ltd.", 0, 640, y,
                70010, 0x80FFFFFF, FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 2) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("G-House Project", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Gerling. Written and composed by", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Darren Cross, Burke Reid and Paul Towner", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by Universal Music Publishing Ltd.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of Mushroom Records (UK) Ltd.", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 3) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Help Me", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Timo Maas", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written and composed by Maas / Buttrich / Rogers / Hermann", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by EMI Music Publishing Ltd. and Copyright Control", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of Mushroom Records (UK) Ltd.", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 4) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("In And Out", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by 3rd Edge", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written and composed by Stock / Grant / Thompson / Adams / Hurrell", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by Zomba Music Publishers Ltd., Bucks Music Ltd. and Copyright Control", 0, 640, y,
                70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of EMI Records Ltd.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 5) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Pounding", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Doves", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written and composed by Jimi Goodwin, Jez Williams and Andy Williams", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by EMI Music Publishing Ltd.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of EMI Records Ltd.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 6) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Ready Steady Go", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Paul Oakenfold", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written and composed by Andy Gray and Paul Oakenfold", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by Universal Music Publishing Ltd. and Mute Song Ltd.", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of Mushroom Records (UK) Ltd.", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 7) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Reload", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by PPK", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written, composed and arranged by Janis Lusens and Alexander Polyakov", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by MicRec Publishing Ltd. and Copyright Control", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of Mushroom Records (UK) Ltd.", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 8) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Starry Eyed Surprise", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Paul Oakenfold", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written and composed by Andy Gray, Paul Oakenfold, Seth Binzer and Fred Neil.", 0, 640, y,
                70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Published by Carlin Music Corp., Mute Song Ltd., EMI Music Publishing Ltd.", 0, 640, y,
                70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("and Universal Music Publishing Ltd.", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Licensed courtesy of Mushroom Records (UK) Ltd.", 0, 640, y, 70010, 0x80FFFFFF,
                FONT_SIZE_NORM);
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (progress_license_flag == 9) {
        y = 150;
        BF_SetCachedPrint();
        BF_FntPrintCentre("Muddy", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Performed by Motley", 0, 640, y, 70010, 0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_FntPrintCentre("Written, composed and licensed courtesy of Motley (Copyright Control)", 0, 640, y, 70010,
                0x80FFFFFF, FONT_SIZE_NORM);
        y += 17;
        BF_PrintCached();

        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 310, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else if (*message == '\0') {
        memcardtext_loading();
        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(memcardtext, 50, 240, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    } else {
        BF_SetCachedPrint();
        BF_FntPrintWordWrapCentre(message, 50, 240, 70010, 0x80FFFFFF, FONT_SIZE_NORM, 540);
        BF_PrintCached();
    }
    update_progress_bar_range(0.0f, 100.0f);
    update_progress_bar_value(0.0f);
    progress_lastwidth = -6481295.0f;

    old_pointer_removed = pointer_removed;
    old_pointer_disabled = pointer_disabled;
    pointer_removed = 1;
    pointer_disabled = 1;

    progress_license_flag = 0;
}

/*
================
destroy_progress_bar
================
*/
void destroy_progress_bar(void)
{
    if (progress_active == 0) {
        return;
    }
    progress_active = 0;

    free_sprite_list(progress_sprite);

    sceGsSetDefDBuffDc(&db, 0, 640, 512, 3, 58, 1);
    ResetDisplayDelta();

    pointer_removed = old_pointer_removed;
    pointer_disabled = old_pointer_disabled;
}

/*
================
update_progress_bar_range
================
*/
void update_progress_bar_range(float min, float max)
{
    progress_min = min;
    progress_max = max;
    progress_lastwidth = -1.0f;
}

/*
================
_update_progress_bar_value

Draws the bar if its width has changed, and shows it at once
================
*/
static void _update_progress_bar_value(float value)
{
    float width;
    float ratio;

    if (progress_active == 0) {
        return;
    }

    if (value < progress_min) {
        value = progress_min;
    }
    if (value > progress_max) {
        value = progress_max;
    }

    ratio = (value - progress_min) / (progress_max - progress_min);
    width = ratio * 280.0f;
    if (width == progress_lastwidth) {
        return;
    }
    progress_lastwidth = width;

    progress_sprite->sprite_set->sprite_list[1].xyz2.x = (int) width * 16 + 30528;
    render_sprite_list(progress_sprite);

    sceGsSyncV(0);
    FrameEnd();
    FrameBegin();
}

/*
================
update_progress_bar_value

Sets the value. If memory card actions have several passes, each has its share of the bar
================
*/
void update_progress_bar_value(float value)
{
    float d;
    float v;
    float m;

    progress_scale = 0.1f;
    progress_offset = value;

    if ((current_mode == 16 || current_mode == 17) && memcard_passes) {
        d = 100 / memcard_passes;
        v = memcard_pass * d + d / progress_max * value;
        m = progress_max;
        progress_max = 100.0f;
        _update_progress_bar_value(v);
        progress_max = m;
        return;
    }

    _update_progress_bar_value(value);
}

/*
================
update_progress_bar_scale_offs

Says which part of the bar the next step takes, for update_progress_bar_sub_value
================
*/
void update_progress_bar_scale_offs(float scale, float offset)
{
    progress_scale = scale;
    progress_offset = offset;
}

/*
================
update_progress_bar_sub_value
================
*/
void update_progress_bar_sub_value(float value)
{
    value = value * progress_scale + progress_offset;
    _update_progress_bar_value(value);
}
