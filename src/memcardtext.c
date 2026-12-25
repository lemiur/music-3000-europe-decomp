// memcardtext.c -- the texts about memory cards, in the player's language. Each function writes one into memcardtext

#include "common.h"

char memcardtext[256];

/*
================
memcardtext_slot

The name of a slot: number, and a letter behind it on a multitap
================
*/
void memcardtext_slot(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "MEMORY CARD slot %d%s", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext, "fente pour MEMORY CARD (carte mémoire) No %d%s", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "MEMORY CARD-Steckplatz %d%s", slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "ingresso MEMORY CARD %d%s", slot, subslot);
        break;
    case 5:
        sprintf(memcardtext, "ranura para MEMORY CARD (tarjeta de memoria) %d%s", slot, subslot);
        break;
    }
}

/*
================
memcardtext_game_disc
================
*/
void memcardtext_game_disc(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "GAME DISC");
        break;
    case 2:
        sprintf(memcardtext, "DISQUE DE JEU");
        break;
    case 3:
        sprintf(memcardtext, "SPIELE-DVD/CD-ROM");
        break;
    case 4:
        sprintf(memcardtext, "DISCO GIOCO");
        break;
    case 5:
        sprintf(memcardtext, "DISCO DEL JUEGO");
        break;
    }
}

/*
================
memcardtext_kb
================
*/
void memcardtext_kb(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "KB");
        break;
    case 2:
        sprintf(memcardtext, "Ko");
        break;
    case 3:
        sprintf(memcardtext, "KB");
        break;
    case 4:
        sprintf(memcardtext, "KB");
        break;
    case 5:
        sprintf(memcardtext, "KB");
        break;
    }
}

/*
================
memcardtext_insert_card
================
*/
void memcardtext_insert_card(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Insert A Memory Card (PS2)");
        break;
    case 2:
        sprintf(memcardtext, "Insérer Une Memory Card (PS2)");
        break;
    case 3:
        sprintf(memcardtext, "Legen Sie Eine Memory Card (PS2)");
        break;
    case 4:
        sprintf(memcardtext, "Inserire Una Memory Card (PS2)");
        break;
    case 5:
        sprintf(memcardtext, "Inserta Una Memory Card (PS2)");
        break;
    }
}

/*
================
memcardtext_unformatted_card
================
*/
void memcardtext_unformatted_card(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Unformatted Memory Card (PS2)");
        break;
    case 2:
        sprintf(memcardtext, "Memory Card (PS2) Non Formatée");
        break;
    case 3:
        sprintf(memcardtext, "Die Memory Card (PS2) Ist Nicht Formatiert");
        break;
    case 4:
        sprintf(memcardtext, "Memory Card (PS2) Non Formattata");
        break;
    case 5:
        sprintf(memcardtext, "Memory Card (PS2) No Formateada");
        break;
    }
}

/*
================
memcardtext_load_confirm

Asks whether to load
================
*/
void memcardtext_load_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Are you sure you want to load this data?");
        break;
    case 2:
        sprintf(memcardtext, "Voulez-vous vraiment charger ces données?");
        break;
    case 3:
        sprintf(memcardtext, "Möchtest du diese Daten wirklich laden?");
        break;
    case 4:
        sprintf(memcardtext, "Sei sicuro di voler caricare questi dati?");
        break;
    case 5:
        sprintf(memcardtext, "Seguro que quieres cargar estos datos?");
        break;
    }
}

/*
================
memcardtext_load_song_confirm

Asks whether to load, which loses the song
================
*/
void memcardtext_load_song_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "If you load this data you will lose the song you are working on. Are you sure you want to load "
                "this data?");
        break;
    case 2:
        sprintf(memcardtext, "Si vous chargez ce fichier, vous perdrez la chanson sur laquelle vous êtes en train de "
                "travailler. Etes-vous sûr de vouloir charger ce fichier?");
        break;
    case 3:
        sprintf(memcardtext,
                "Wenn du diese Datei lädst, verlierst du den Song, an dem du gerade arbeitest. Möchtest du die "
                "Datei wirklich laden?");
        break;
    case 4:
        sprintf(memcardtext,
                "Caricando questo file perderai la canzone su cui stai lavorando. Sei sicuro di volerlo caricare?");
        break;
    case 5:
        sprintf(memcardtext,
                "Si cargas este archivo perderás la canción que estás creando. ¿Seguro que quieres cargar este "
                "archivo?");
        break;
    }
}

/*
================
memcardtext_load_video_confirm

Asks whether to load, which loses the video
================
*/
void memcardtext_load_video_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "If you load this data you will lose the video you are working on. Are you sure you want to load "
                "this data?");
        break;
    case 2:
        sprintf(memcardtext,
                "Si vous chargez ce fichier, vous perdrez la vidéo sur laquelle vous êtes en train de travailler. "
                "Etes-vous sûr de vouloir charger ce fichier?");
        break;
    case 3:
        sprintf(memcardtext,
                "Wenn du diese Datei lädst, verlierst du das Video, an dem du gerade arbeitest. Möchtest du die "
                "Datei wirklich laden?");
        break;
    case 4:
        sprintf(memcardtext,
                "Caricando questo file perderai il video su cui stai lavorando. Sei sicuro di volerlo caricare?");
        break;
    case 5:
        sprintf(memcardtext,
                "Si cargas este archivo perderás el vídeo que estás creando. ¿Seguro que quieres cargar este "
                "archivo?");
        break;
    }
}

/*
================
memcardtext_load_song_video_confirm

Asks whether to load, which loses both
================
*/
void memcardtext_load_song_video_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "If you load this data you will lose the song and video you are working on. Are you sure you want "
                "to load this data?");
        break;
    case 2:
        sprintf(memcardtext,
                "Si vous chargez ce fichier, vous perdrez la chanson et la vidéo sur lesquelles vous êtes en train "
                "de travailler. Etes-vous sûr de vouloir charger ce fichier?");
        break;
    case 3:
        sprintf(memcardtext,
                "Wenn du diese Datei lädst, verlierst du den Song und das Video, an denen du gerade arbeitest. "
                "Möchtest du die Datei wirklich laden?");
        break;
    case 4:
        sprintf(memcardtext,
                "Caricando questo file perderai la canzone e il video su cui stai lavorando. Sei sicuro di volerlo "
                "caricare?");
        break;
    case 5:
        sprintf(memcardtext,
                "Si cargas este archivo perderás la canción Y el vídeo que estás creando. ¿Seguro que quieres "
                "cargar este archivo?");
        break;
    }
}

/*
================
memcardtext_save_confirm

Asks whether to save
================
*/
void memcardtext_save_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Are you sure you want to save this data?");
        break;
    case 2:
        sprintf(memcardtext, "Voulez-vous vraiment sauvegarder ces données?");
        break;
    case 3:
        sprintf(memcardtext, "Möchtest du diese Daten wirklich speichern?");
        break;
    case 4:
        sprintf(memcardtext, "Sei sicuro di voler salvare questi dati?");
        break;
    case 5:
        sprintf(memcardtext, "Seguro que quieres guardar estos datos?");
        break;
    }
}

/*
================
memcardtext_save_different_components_confirm

Asks whether to save only the song or only the video
================
*/
void memcardtext_save_different_components_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Warning, you have not selected to save both song and video, are you sure?");
        break;
    case 2:
        sprintf(memcardtext,
                "Avertissement : vous n'avez pas sélectionné la sauvegarde de la chanson et de la vidéo. OK ?");
        break;
    case 3:
        sprintf(memcardtext,
                "Achtung, mit dieser Einstellung werden Song und Video nicht gespeichert. Bist du sicher?");
        break;
    case 4:
        sprintf(memcardtext, "Attenzione: non hai selezionato l'opzione 'salva canzone e video'; sei sicuro?");
        break;
    case 5:
        sprintf(memcardtext, "Aviso: no has guardado ni la canción ni el vídeo, ¿quieres continuar?");
        break;
    }
}

/*
================
memcardtext_delete_confirm

Asks whether to delete
================
*/
void memcardtext_delete_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "This will permanently delete the data.  Are you sure you want to delete this data?");
        break;
    case 2:
        sprintf(memcardtext,
                "Les données seront définitivement supprimées. Voulez-vous vraiment supprimer ces données?");
        break;
    case 3:
        sprintf(memcardtext, "Die Daten werden dauerhaft gelöscht. Möchtest du diese Daten wirklich löschen?");
        break;
    case 4:
        sprintf(memcardtext, "Questo cancellerà permanentemente i dati. Sei sicuro di voler cancellare questi dati?");
        break;
    case 5:
        sprintf(memcardtext, "Se borrarán definitivamente los datos. Seguro que quieres continuar?");
        break;
    }
}

/*
================
memcardtext_overwrite_confirm

Asks whether to overwrite
================
*/
void memcardtext_overwrite_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "You are about to overwrite data on the Memory Card (PS2). Are you sure you want to replace this "
                "data?");
        break;
    case 2:
        sprintf(memcardtext,
                "Vous êtes sur le point de remplacer les données présentes sur la Memory Card (PS2). Voulez-vous "
                "vraiment les remplacer?");
        break;
    case 3:
        sprintf(memcardtext,
                "Die Daten auf der Memory Card (PS2) werden \201berschrieben. Möchtest du diese Daten wirklich "
                "\201berschreiben?");
        break;
    case 4:
        sprintf(memcardtext,
                "Stai per sovrascrivere i dati sulla Memory Card (PS2). Sei sicuro di voler sostituire questi dati?");
        break;
    case 5:
        sprintf(memcardtext,
                "Se sobrescribirán los datos de la Memory Card (PS2). Seguro que quieres reemplazar estos datos?");
        break;
    }
}

/*
================
memcardtext_format_confirm

Asks whether to format a card
================
*/
void memcardtext_format_confirm(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "This Memory Card (PS2) is not formatted. Would you like to format it now?");
        break;
    case 2:
        sprintf(memcardtext, "La Memory Card (PS2) n'est pas formatée. Souhaitez-vous la formater maintenant?");
        break;
    case 3:
        sprintf(memcardtext, "Diese Memory Card (PS2) ist nicht formatiert. Möchtest du sie jetzt formatieren?");
        break;
    case 4:
        sprintf(memcardtext, "Questa Memory Card (PS2) non è formattata. Vuoi formattarla adesso?");
        break;
    case 5:
        sprintf(memcardtext, "Esta Memory Card (PS2) no está formateada. ¿Quieres formatearla ahora?");
        break;
    }
}

/*
================
memcardtext_save_config_confirm

Asks whether to save the configuration
================
*/
void memcardtext_save_config_confirm(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Do you want to save the configuration to MEMORY CARD slot %d%s?", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Voulez-vous sauvegarder cette configuration dans l'emplacement pour MEMORY CARD (carte mémoire) "
                "No%d%s?", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Soll die Konfiguration auf MEMORY CARD Steckplatz %d%s gespeichert werden?",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Salvare la configurazione sulla MEMORY CARD nell'ingresso %d%s?", slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Quieres guardar la configuración en la ranura para MEMORY CARD (tarjeta de memoria) %d%s?",
                slot, subslot);
        break;
    }
}

/*
================
memcardtext_update_config_confirm

Asks whether to save the configuration over an older one
================
*/
void memcardtext_update_config_confirm(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Do you want to update the configuration on MEMORY CARD slot %d%s?", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Voulez-vous mettre la configuration à jour dans l'emplacement pour MEMORY CARD (carte mémoire) "
                "No%d%s?", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Soll die Konfiguration auf MEMORY CARD Steckplatz %d%s aktualisiert werden?",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Aggiornare la configurazione sulla MEMORY CARD nell'ingresso %d%s?", slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Quieres guardar actualizar la configuración en la ranura para MEMORY CARD (tarjeta de memoria) "
                "%d%s?", slot, subslot);
        break;
    }
}

/*
================
memcardtext_no_save_config_confirm

Asks whether to go on without saving the configuration: there is no card
================
*/
void memcardtext_no_save_config_confirm(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Cannot save configuration to MEMORY CARD slot %d%s as no Memory Card (PS2) inserted. Continue "
                "without saving?", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Pas de Memory Card (PS2) dans la fente pour MEMORY CARD (carte mémoire) No%d%s. Continuer sans "
                "sauvegarder?", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Keine Memory Card (PS2) in MEMORY CARD-Steckplatz %d%s. Weiter ohne zu speichern?",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext,
                "Nessuna Memory Card (PS2) inserita nell'ingresso MEMORY CARD %d%s. Continuare sensa salvataggio?",
                slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "No hay Memory Card (PS2) en la ranura para MEMORY CARD (tarjeta de memoria) %d%s. ¿Continuar sin "
                "guardar?", slot, subslot);
        break;
    }
}

/*
================
memcardtext_loading
================
*/
void memcardtext_loading(void)
{
    switch (the_language) {
    case 1:
        strcpy(memcardtext, "Loading...");
        break;
    case 2:
        strcpy(memcardtext, "Charger...");
        break;
    case 3:
        strcpy(memcardtext, "Laden...");
        break;
    case 4:
        strcpy(memcardtext, "Caricando...");
        break;
    case 5:
        strcpy(memcardtext, "Cargando...");
        break;
    }
}

/*
================
memcardtext_load_wait
================
*/
void memcardtext_load_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Loading game data... Do not remove the Memory Card (PS2) or controller(s), reset or switch off "
                "the console");
        break;
    case 2:
        sprintf(memcardtext,
                "Chargement des données de jeu en cours... Ne pas retirer la Memory Card (PS2) ou les manettes, "
                "réinitialiser ou éteindre la console");
        break;
    case 3:
        sprintf(memcardtext,
                "Spieldaten werden geladen... Memory Card (PS2) oder Controller nicht entfernen und Konsole nicht "
                "resetten oder ausschalten.");
        break;
    case 4:
        sprintf(memcardtext,
                "Caricamento dati in corso... Non rimuovere la Memory Card (PS2) o i controller, non resettare o "
                "spegnere la console");
        break;
    case 5:
        sprintf(memcardtext,
                "Cargando datos del juego... No extraigas la Memory Card (PS2) ni desconectes mandos. No reinicies "
                "ni apagues la consola");
        break;
    }
}

/*
================
memcardtext_save_wait
================
*/
void memcardtext_save_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Saving game data... Do not remove the Memory Card (PS2) or controller(s), reset or switch off the "
                "console");
        break;
    case 2:
        sprintf(memcardtext,
                "Sauvegarde des données de jeu en cours... Ne pas retirer la Memory Card (PS2) ou les manettes, "
                "réinitialiser ou éteindre la console");
        break;
    case 3:
        sprintf(memcardtext,
                "Spieldaten werden gespeichert... Memory Card (PS2) oder Controller nicht entfernen und Konsole "
                "nicht resetten oder ausschalten");
        break;
    case 4:
        sprintf(memcardtext,
                "Salvataggio dati in corso... Non rimuovere la Memory Card (PS2) o i controller, non resettare o "
                "spegnere la console");
        break;
    case 5:
        sprintf(memcardtext, "Guardando datos del juego... No extraigas la Memory Card (PS2) ni desconectes mandos. No "
                "reinicies ni apagues la consola");
        break;
    }
}

/*
================
memcardtext_delete_wait
================
*/
void memcardtext_delete_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Deleting data... Do not remove the Memory Card (PS2) or controller(s), reset or switch off the "
                "console");
        break;
    case 2:
        sprintf(memcardtext, "Suppression des données en cours... Ne pas retirer la Memory Card (PS2) ou les manettes, "
                "redémarrer ou éteindre la console");
        break;
    case 3:
        sprintf(memcardtext,
                "Daten werden gelöscht ... Memory Card (PS2) oder Controller nicht entfernen und die Konsole nicht "
                "zur\201cksetzen oder abschalten");
        break;
    case 4:
        sprintf(memcardtext,
                "Cancellazione dei dati in corso... Non rimuovere la Memory Card (PS2) o i controller, non "
                "spegnere o riavviare la console");
        break;
    case 5:
        sprintf(memcardtext,
                "Borrando datos... No extraigas la Memory Card (PS2) ni desconectes los mandos. No reinicies ni "
                "apagues la consola");
        break;
    }
}

/*
================
memcardtext_format_wait
================
*/
void memcardtext_format_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Formatting... Do not remove the Memory Card (PS2) or controller(s), reset or switch off the "
                "console");
        break;
    case 2:
        sprintf(memcardtext,
                "Formatage... Ne pas retirer la Memory Card (PS2) ou les manettes, réinitialiser ou éteindre la "
                "console");
        break;
    case 3:
        sprintf(memcardtext,
                "Formatierung... Memory Card (PS2) oder Controller nicht entfernen und Konsole nicht resetten oder "
                "ausschalten");
        break;
    case 4:
        sprintf(memcardtext,
                "Formattazione... Non rimuovere la Memory Card (PS2) o i controller, non resettare o spegnere la "
                "console");
        break;
    case 5:
        sprintf(memcardtext,
                "Formato... No extraigas la Memory Card (PS2) ni desconectes mandos. No reinicies ni apagues la "
                "consola");
        break;
    }
}

/*
================
memcardtext_loadconfig_wait
================
*/
void memcardtext_loadconfig_wait(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Auto loading game data from MEMORY CARD slot %d%s. Do not remove the Memory Card (PS2) or "
                "controller(s), reset or switch off the console", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Chargement automatique des données à partir de la fente pour MEMORY CARD No %d%s. Ne pas retirer "
                "la Memory Card (PS2) ou les manettes, redémarrer ou éteindre la console", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext,
                "Spieldaten werden automatisch von der MEMORY CARD Steckplatz %d%s geladen.  Memory Card (PS2) "
                "oder Controller nicht entfernen und die Konsole nicht zur\201cksetzen oder ausschalten",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext,
                "Caricamento automatico dei dati di gioco dall'ingresso MEMORY CARD %d%s in corso. Non rimuovere "
                "la Memory Card (PS2) o i controller, non spegnere o riavviare la console", slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Cargando automáticamente los datos de la ranura para MEMORY CARD (tarjeta de memoria) %d%s. No "
                "extraigas la Memory Card (PS2) ni desconectes los mandos. No reinicies ni apagues la consola",
                slot, subslot);
        break;
    }
}

/*
================
memcardtext_saveconfig_wait
================
*/
void memcardtext_saveconfig_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Saving options data... Do not remove the Memory Card (PS2) or controller(s), reset or switch off "
                "the console");
        break;
    case 2:
        sprintf(memcardtext,
                "Sauvegarde des données des options en cours... Ne pas retirer la Memory Card (PS2) ou les "
                "manettes, redémarrer ou éteindre la console");
        break;
    case 3:
        sprintf(memcardtext,
                "Einstellungsdaten werden gespeichert... Memory Card (PS2) oder Controller nicht entfernen und die "
                "Konsole nicht zur\201cksetzen oder abschalten");
        break;
    case 4:
        sprintf(memcardtext,
                "Salvataggio dei dati delle opzioni in corso... Non rimuovere la Memory Card (PS2) o i controller, "
                "non spegnere o riavviare la console");
        break;
    case 5:
        sprintf(memcardtext,
                "Guardando datos de opciones... No extraigas la Memory Card (PS2) ni desconectes los mandos. No "
                "reinicies ni apagues la consola");
        break;
    }
}

/*
================
memcardtext_autogenerate_wait
================
*/
void memcardtext_autogenerate_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Auto generating a video, please wait...");
        break;
    case 2:
        sprintf(memcardtext, "Auto-génération d'une vidéo en cours. Veuillez patienter...");
        break;
    case 3:
        sprintf(memcardtext, "Video wird automatisch erstellt, bitte warten ...");
        break;
    case 4:
        sprintf(memcardtext, "Attendere: generazione automatica del video in corso...");
        break;
    case 5:
        sprintf(memcardtext, "Generando vídeo automáticamente. Espera...");
        break;
    }
}

/*
================
memcardtext_closejukebox_wait
================
*/
void memcardtext_closejukebox_wait(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Closing down jukebox, please wait...");
        break;
    case 2:
        sprintf(memcardtext, "Fermeture du jukebox en cours. Veuillez patienter...");
        break;
    case 3:
        sprintf(memcardtext, "Jukebox wird geschlossen, bitte warten...");
        break;
    case 4:
        sprintf(memcardtext, "Attendere: chiusura del jukebox in corso...");
        break;
    case 5:
        sprintf(memcardtext, "Cerrando jukebox. Espera...");
        break;
    }
}

/*
================
memcardtext_load_successful
================
*/
void memcardtext_load_successful(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Load Successful");
        break;
    case 2:
        sprintf(memcardtext, "Chargement réussi");
        break;
    case 3:
        sprintf(memcardtext, "Laden erfolgreich");
        break;
    case 4:
        sprintf(memcardtext, "Caricamento completato");
        break;
    case 5:
        sprintf(memcardtext, "Cargado con éxito");
        break;
    }
}

/*
================
memcardtext_save_successful
================
*/
void memcardtext_save_successful(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Save Successful");
        break;
    case 2:
        sprintf(memcardtext, "Sauvegarde réussie");
        break;
    case 3:
        sprintf(memcardtext, "Speichern erfolgreich");
        break;
    case 4:
        sprintf(memcardtext, "Salvataggio completato");
        break;
    case 5:
        sprintf(memcardtext, "Guardado con éxito");
        break;
    }
}

/*
================
memcardtext_delete_successful
================
*/
void memcardtext_delete_successful(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Delete Successful");
        break;
    case 2:
        sprintf(memcardtext, "Suppression réussie");
        break;
    case 3:
        sprintf(memcardtext, "Löschen erfolgreich");
        break;
    case 4:
        sprintf(memcardtext, "Cancellazione completata");
        break;
    case 5:
        sprintf(memcardtext, "Borrado con éxito");
        break;
    }
}

/*
================
memcardtext_format_successful
================
*/
void memcardtext_format_successful(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Format Successful");
        break;
    case 2:
        sprintf(memcardtext, "Formatage réussi");
        break;
    case 3:
        sprintf(memcardtext, "Formatieren erfolgreich");
        break;
    case 4:
        sprintf(memcardtext, "Formattazione completata");
        break;
    case 5:
        sprintf(memcardtext, "Formateado con éxito");
        break;
    }
}

/*
================
memcardtext_memcard_required

There is no card
================
*/
void memcardtext_memcard_required(int kb)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "No Memory Card (PS2) inserted.  Please insert a Memory Card (PS2) with at least %dKB of free "
                "space in order to save game data.  Do you want to continue?", kb);
        break;
    case 2:
        sprintf(memcardtext,
                "Aucune Memory Card (PS2) insérée. Insérez une Memory Card (PS2) avec au moins %dKo d'espace libre "
                "pour sauvegarder les données. Continuer?", kb);
        break;
    case 3:
        sprintf(memcardtext,
                "Keine Memory Card (PS2) eingelegt. Lege eine Memory Card (PS2) mit mindestens %dKB freiem "
                "Speicherplatz ein, um die Spieldaten zu speichern. Möchtest du fortfahren?", kb);
        break;
    case 4:
        sprintf(memcardtext,
                "Nessuna Memory Card (PS2) presente. Per poter salvare i dati di gioco è necessario inserire una "
                "Memory Card (PS2) con almeno %dKb di spazio libero. Vuoi continuare?", kb);
        break;
    case 5:
        sprintf(memcardtext,
                "No se ha insertado ninguna Memory Card (PS2). Para guardar los datos del juego, introduce una "
                "Memory Card (PS2) con al menos %dKB de espacio disponible. Deseas continuar?", kb);
        break;
    }
}

/*
================
memcardtext_memcard_min_kb_required

The card hasn't enough space
================
*/
void memcardtext_memcard_min_kb_required(int slot, char *subslot, int kb)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "The Memory Card (PS2) in MEMORY CARD slot %d%s has insufficient space.  At least %dKB is needed "
                "to save this application data.  Do you want to start?", slot, subslot, kb);
        break;
    case 2:
        sprintf(memcardtext,
                "La Memory Card (PS2) dans la fente pour MEMORY CARD (carte mémoire) No %d%s n'a pas assez "
                "d'espace libre. Il faut au moins %dKB pour sauvegarder les données de l'application. Voulez-vous "
                "commencer?", slot, subslot, kb);
        break;
    case 3:
        sprintf(memcardtext,
                "Die Memory Card (PS2) in MEMORY CARD-Steckplatz %d%s hat nicht gen\201gend Speicherplatz. F\201r "
                "diese Anwendung werden mindestens %dKB benötigt. Möchtest Du starten?", slot, subslot, kb);
        break;
    case 4:
        sprintf(memcardtext,
                "La Memory Card (PS2) nel ingresso MEMORY CARD %d%s non ha spazio sufficiente. Almeno %dKb è "
                "necessario per salvare questi dati di applicazione. Desiderate cominciare?", slot, subslot, kb);
        break;
    case 5:
        sprintf(memcardtext,
                "La Memory Card (PS2) en la ranura para MEMORY CARD (tarjeta de memoria) %d%s tiene insuficiente "
                "espacio.  Se necesita al menos %dKB para guardar estos datos.  ¿Quieres guardar?", slot, subslot, kb);
        break;
    }
}

/*
================
memcardtext_failed_memory
================
*/
void memcardtext_failed_memory(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "There is insufficient storage space to complete this operation");
        break;
    case 2:
        sprintf(memcardtext, "Il n'y a pas assez de espace de sauvegarde libre pour effectuer cette tâche");
        break;
    case 3:
        sprintf(memcardtext, "Unzureichender speicherplatz f\201r die Ausf\201hrung dieses Vorgangs");
        break;
    case 4:
        sprintf(memcardtext, "Spazio di immagazzinaggio insufficiente per completare l'operazione");
        break;
    case 5:
        sprintf(memcardtext, "No hay espacio de almacenamiento suficiente para finalizar esta operación");
        break;
    }
}

/*
================
memcardtext_load_failed_corrupt

The data may be corrupt. Without a slot it came from the disc
================
*/
void memcardtext_load_failed_corrupt(int slot, char *subslot)
{
    if (slot == 1 || slot == 2) {
        switch (the_language) {
        case 1:
            sprintf(memcardtext, "Load failed, data may be corrupt, MEMORY CARD slot %d%s", slot, subslot);
            break;
        case 2:
            sprintf(memcardtext,
                    "Echec du chargement, les données sont peut-être endommagées, fente pour MEMORY CARD (carte "
                    "mémoire) Nº %d%s", slot, subslot);
            break;
        case 3:
            sprintf(memcardtext, "Laden gescheitert, daten sind möglicherweise beschädigt, MEMORY CARD-Steckplatz %d%s",
                    slot, subslot);
            break;
        case 4:
            sprintf(memcardtext, "Caricamento fallito, I dati potrebbero essere danneggiati, ingresso MEMORY CARD %d%s",
                    slot, subslot);
            break;
        case 5:
            sprintf(memcardtext,
                    "Fallo al cargar, los datos pueden estar dañados, ranura para MEMORY CARD (tarjeta de memoria) "
                    "%d%s", slot, subslot);
            break;
        }
        return;
    }

    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Load failed, data may be corrupt");
        break;
    case 2:
        sprintf(memcardtext, "Echec du chargement, les données sont peut-être endommagées");
        break;
    case 3:
        sprintf(memcardtext, "Laden gescheitert, daten sind möglicherweise beschädigt");
        break;
    case 4:
        sprintf(memcardtext, "Caricamento fallito, I dati potrebbero essere danneggiati");
        break;
    case 5:
        sprintf(memcardtext, "Fallo al cargar, los datos pueden estar dañados");
        break;
    }
}

/*
================
memcardtext_load_failed_removed

The card was taken out
================
*/
void memcardtext_load_failed_removed(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Load failed, Memory Card (PS2) removed from MEMORY CARD slot %d%s", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Echec du chargement, Memory Card (PS2) retirée de la fente pour MEMORY CARD (carte mémoire) No%d%s",
                slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Laden gescheitert, Memory Card (PS2) aus MEMORY CARD-Steckplatz %d%s entnommen",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Caricamento fallito, Memory Card (PS2) rimossa dall'ingresso MEMORY CARD %d%s",
                slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Fallo al cargar, Memory Card (PS2) retirada de la ranura para MEMORY CARD (tarjeta de memoria) "
                "%d%s", slot, subslot);
        break;
    }
}

/*
================
memcardtext_append_failed_timesig

The song has another time signature
================
*/
void memcardtext_append_failed_timesig(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "You cannot append this data because it is saved in a different time signature");
        break;
    case 2:
        sprintf(memcardtext,
                "Vous ne pouvez pas ajouter ce fichier à celui sur lequel vous travaillez car leurs mesures sont "
                "différentes");
        break;
    case 3:
        sprintf(memcardtext, "Du kannst diese Datei nicht an die Datei anhängen, die du gerade bearbeitest, da sie "
                "unterschiedliche Takte haben");
        break;
    case 4:
        sprintf(memcardtext,
                "Non puoi aggiungere questo file a quello su cui stai lavorando perché hanno diverse indicazioni "
                "di tempo");
        break;
    case 5:
        sprintf(memcardtext, "No puedes añadir este archivo al que estás creando porque tienen compases distintos");
        break;
    }
}

/*
================
memcardtext_append_failed_memory
================
*/
void memcardtext_append_failed_memory(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext,
                "Unfortunately, there is not enough storage space to add this song to the end of the one you are "
                "working on");
        break;
    case 2:
        sprintf(memcardtext,
                "Il n'y a malheureusement pas assez de espace de sauvegarde pour ajouter cette chanson à la fin de "
                "celle sur laquelle vous travaillez");
        break;
    case 3:
        sprintf(memcardtext,
                "Leider ist nicht genug speicherplatz verf\201gbar, um diesen Song an das Ende des aktuellen Songs "
                "anzuhängen");
        break;
    case 4:
        sprintf(memcardtext,
                "Putroppo, non c'è abbastanza spazio di immagazzinaggio per aggiungere questa canzone alla fine di "
                "quella su cui stai lavorando");
        break;
    case 5:
        sprintf(memcardtext,
                "Lamentablemente no hay espacio de almacenamiento suficiente para combinar esta canción con el "
                "final de la que estás creando");
        break;
    }
}

/*
================
memcardtext_save_failed_corrupt
================
*/
void memcardtext_save_failed_corrupt(int slot, char *subslot)
{
    if (slot == 1 || slot == 2) {
        switch (the_language) {
        case 1:
            sprintf(memcardtext, "Save failed, data may be corrupt, MEMORY CARD slot %d%s", slot, subslot);
            break;
        case 2:
            sprintf(memcardtext,
                    "Echec de la sauvegarde, les données sont peut-être endommagées, fente pour MEMORY CARD (carte "
                    "mémoire) Nº %d%s", slot, subslot);
            break;
        case 3:
            sprintf(memcardtext,
                    "Speichern gescheitert, daten sind möglicherweise beschädigt, MEMORY CARD-Steckplatz %d%s",
                    slot, subslot);
            break;
        case 4:
            sprintf(memcardtext, "Salvataggio fallito, I dati potrebbero essere danneggiati, ingresso MEMORY CARD %d%s",
                    slot, subslot);
            break;
        case 5:
            sprintf(memcardtext,
                    "Fallo al guardar, los datos pueden estar dañados, ranura para MEMORY CARD (tarjeta de "
                    "memoria) %d%s", slot, subslot);
            break;
        }
        return;
    }

    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Save failed, data may be corrupt");
        break;
    case 2:
        sprintf(memcardtext, "Echec de la sauvegarde, les données sont peut-être endommagées");
        break;
    case 3:
        sprintf(memcardtext, "Speichern gescheitert, daten sind möglicherweise beschädigt");
        break;
    case 4:
        sprintf(memcardtext, "Salvataggio fallito, I dati potrebbero essere danneggiati");
        break;
    case 5:
        sprintf(memcardtext, "Fallo al guardar, los datos pueden estar dañados");
        break;
    }
}

/*
================
memcardtext_save_failed_removed
================
*/
void memcardtext_save_failed_removed(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Save failed, Memory Card (PS2) removed from MEMORY CARD slot %d%s", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Echec de la sauvegarde, Memory Card (PS2) retirée de la fente pour MEMORY CARD (carte mémoire) "
                "No%d%s", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Speichern gescheitert, Memory Card (PS2) aus MEMORY CARD-Steckplatz %d%s entnommen",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Salvataggio fallito, Memory Card (PS2) rimossa dall'ingresso MEMORY CARD %d%s",
                slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Fallo al guardar, Memory Card (PS2) retirada de la ranura para MEMORY CARD (tarjeta de memoria) "
                "%d%s", slot, subslot);
        break;
    }
}

/*
================
memcardtext_save_failed_memory
================
*/
void memcardtext_save_failed_memory(void)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "There is not enough space on the Memory Card (PS2) to save your work.");
        break;
    case 2:
        sprintf(memcardtext, "Il n'y a pas assez d'espace sur la Memory Card (PS2) pour sauvegarder votre travail.");
        break;
    case 3:
        sprintf(memcardtext, "Es ist nicht genug Speicher zum Speichern deiner Arbeit verf\201gbar.");
        break;
    case 4:
        sprintf(memcardtext, "Non c'è spazio sufficiente nella Memory Card (PS2) per salvare il tuo lavoro.");
        break;
    case 5:
        sprintf(memcardtext, "No hay espacio suficiente en la Memory Card (PS2) para guardar tu composición.");
        break;
    }
}

/*
================
memcardtext_format_failed_corrupt
================
*/
void memcardtext_format_failed_corrupt(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Format failed, data may be corrupt, MEMORY CARD slot %d%s", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Echec du formatage, les données sont peut-être endommagées, fente pour MEMORY CARD (carte "
                "mémoire) Nº %d%s", slot, subslot);
        break;
    case 3:
        sprintf(memcardtext,
                "Formatieren gescheitert, daten sind möglicherweise beschädigt, MEMORY CARD-Steckplatz %d%s",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Formattazione fallita, I dati potrebbero essere danneggiati, ingresso MEMORY CARD %d%s",
                slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Fallo al formatear, los datos pueden estar dañados, ranura para MEMORY CARD (tarjeta de memoria) "
                "%d%s", slot, subslot);
        break;
    }
}

/*
================
memcardtext_format_failed_removed
================
*/
void memcardtext_format_failed_removed(int slot, char *subslot)
{
    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Format failed, Memory Card (PS2) removed from MEMORY CARD slot %d%s", slot, subslot);
        break;
    case 2:
        sprintf(memcardtext,
                "Echec du formatage, Memory Card (PS2) retirée de la fente pour MEMORY CARD (carte mémoire) No%d%s",
                slot, subslot);
        break;
    case 3:
        sprintf(memcardtext, "Formatieren gescheitert, Memory Card (PS2) aus MEMORY CARD-Steckplatz %d%s entnommen",
                slot, subslot);
        break;
    case 4:
        sprintf(memcardtext, "Formattazione fallita, Memory Card (PS2) rimossa dall'ingresso MEMORY CARD %d%s",
                slot, subslot);
        break;
    case 5:
        sprintf(memcardtext,
                "Fallo al formatear, Memory Card (PS2) retirada de la ranura para MEMORY CARD (tarjeta de memoria) "
                "%d%s", slot, subslot);
        break;
    }
}

/*
================
memcardtext_jukebox_load_failed

The jukebox goes on with the next song
================
*/
void memcardtext_jukebox_load_failed(int slot, char *subslot)
{
    if (slot == 1 || slot == 2) {
        switch (the_language) {
        case 1:
            sprintf(memcardtext, "Load Failed, Memory Card (PS2) removed from MEMORY CARD slot %d%s, skipping data",
                    slot, subslot);
            break;
        case 2:
            sprintf(memcardtext,
                    "Echec du chargement, Memory Card (PS2) retirée de la fente pour MEMORY CARD (carte mémoire) "
                    "No%d%s, sauter fichier", slot, subslot);
            break;
        case 3:
            sprintf(memcardtext,
                    "Laden gescheitert, Memory Card (PS2) aus MEMORY CARD-Steckplatz %d%s entnommen, datei "
                    "\201berspringen", slot, subslot);
            break;
        case 4:
            sprintf(memcardtext,
                    "Caricamento fallito, Memory Card (PS2) rimossa dall'ingresso MEMORY CARD %d%s, archivio di "
                    "salto", slot, subslot);
            break;
        case 5:
            sprintf(memcardtext,
                    "Fallo al cargar, Memory Card (PS2) retirada de la ranura para MEMORY CARD (tarjeta de "
                    "memoria) %d%s, saltando archivo", slot, subslot);
            break;
        }
        return;
    }

    switch (the_language) {
    case 1:
        sprintf(memcardtext, "Load Failed, skipping data");
        break;
    case 2:
        sprintf(memcardtext, "Echec du chargement, sauter fichier");
        break;
    case 3:
        sprintf(memcardtext, "Laden gescheitert, datei \201berspringen");
        break;
    case 4:
        sprintf(memcardtext, "Caricamento fallito, archivio di salto");
        break;
    case 5:
        sprintf(memcardtext, "Fallo al cargar, saltando archivo");
        break;
    }
}
