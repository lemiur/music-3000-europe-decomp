// system.c -- starts the game: the modules of the IOP, then all parts of the program

#include "common.h"

/*
================
Load_irx

Restarts the IOP and loads its modules from the disc
================
*/
void Load_irx(int mode)
{
    int i;
    char host[256];
    char s[256];

    memset(host, 0, sizeof(host));
    memset(s, 0, sizeof(s));

    sprintf(host, "%s", "cdrom0:\\MG3DATA\\");

    sceSifInitRpc(0);
    sceCdInit(0);

    sprintf(s, "%s%s", host, "IOPRP255.IMG");
    while (!sceSifRebootIop(s)) {
    }

    sceSifLoadFileReset();

    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);

    sceSifInitIopHeap();

    FileSystemInit();

    sprintf(s, "%s%s", host, "SIO2MAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load SIO2MAN.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load MCMAN.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCSERV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load MCSERV.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "PADMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load PADMAN.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "LIBSD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load LIBSD.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "SDRDRV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load SDRDRV.IRX\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "USBD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load USBD.irx\n");
        exit(0);
    }

    sprintf(s, "cdrom0:\\MG3DATA\\MUSIC.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        scePrintf("Can't load MUSIC.IRX\n");
        exit(0);
    }

    for (i = 0; i < 15; i++) {
        sceGsSyncV(0);
    }
}

/*
================
system_vb_update

Reads the controllers, once a frame, and shows a message while the first one is missing
================
*/
void system_vb_update(void)
{
    static int vramdelay = 0;
    static int controller_message = -1;
    static int pad_check = -1;

    // switched off in the release: showed the video memory (vramview.c)
    if (0) {
        if (vramdelay == 0) {
            if (get_gamemode() == vramview_loop) {
                set_gamemode(get_prevmode());
                vramdelay = 100;
            } else {
                set_prevmode(get_gamemode());
                vramview_init();
                vramdelay = 100;
            }
        } else {
            vramdelay--;
        }
    }
    pad_check = PadRead(&controller1, 0, 0);

    if (pad_check == 0 && controller_message == -1) {
        controller_message = Create_Message2(0, CONTROLLER_REMOVED, 100, 0, 0, NULL, NULL);
    } else if (pad_check == 1 && controller_message != -1) {
        Kill_Message(controller_message);
        controller_message = -1;
    }
    PadRead(&controller2, 1, 0);
}

/*
================
InitSystem

Starts everything, under the progress bar, and ends in the intro
================
*/
void InitSystem(void)
{
    InitGraphics(0);

    WadInit(0, "MG3DATA\\DATA.DAT", "MG3DATA\\DATA.IND");

    BF_Init();

    InitSound();

    select_language();

    create_progress_bar("LEGAL");
    update_progress_bar_range(0.0f, 100.0f);
    update_progress_bar_value(0.0f);

    Set_Btns();
    init_video();
    set_pointer_bounds_to_default();
    init_spectrum();
    init_pointer();
    init_pointer_gravity();
    initialise_doughnut();
    init_icon_control();
    Initialise_Messages();
    EUI_Init();
    VV_Init();
    VF_Init();
    initialise_undoredo();
    FX_initialise();
    init_video_system();
    init_slider();
    update_progress_bar_value(15.0f);
    update_progress_bar_scale_offs(0.75f, 15.0f);
    EUI_ModeChange(18);
    update_progress_bar_value(90.0f);
    fx_parameters_set_values();
    initialise_modecontrol();
    intro_load_video();
    update_progress_bar_value(100.0f);

    destroy_progress_bar();

    intro_init();
}
