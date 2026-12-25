// cconfig.c -- which buttons of the two controllers are the action, cancel, accept and delete buttons

#include "common.h"

CCONFIG cconfig[2];

/*
================
init_config

The buttons at the start of the game, the same for both controllers
================
*/
void init_config(void)
{
    cconfig[0].action_btn = &controller1.R3;
    cconfig[0].ONaction_btn = &controller1.ONR3;
    cconfig[0].OFFaction_btn = &controller1.OFFR3;

    cconfig[0].cancel_btn = &controller1.Triangle;
    cconfig[0].ONcancel_btn = &controller1.ONTriangle;
    cconfig[0].OFFcancel_btn = &controller1.OFFTriangle;

    cconfig[0].accept_btn = &controller1.Cross;
    cconfig[0].ONaccept_btn = &controller1.ONCross;
    cconfig[0].OFFaccept_btn = &controller1.OFFCross;

    cconfig[0].delete_btn = &controller1.Square;
    cconfig[0].ONdelete_btn = &controller1.ONSquare;
    cconfig[0].OFFdelete_btn = &controller1.OFFSquare;

    cconfig[0].pointer_x = &controller1.JOYRx;
    cconfig[0].pointer_y = &controller1.JOYRy;

    cconfig[0].pointer = 3;
    cconfig[0].scroll = 1;

    cconfig[1].action_btn = &controller2.R3;
    cconfig[1].ONaction_btn = &controller2.ONR3;
    cconfig[1].OFFaction_btn = &controller2.OFFR3;

    cconfig[1].cancel_btn = &controller2.Triangle;
    cconfig[1].ONcancel_btn = &controller2.ONTriangle;
    cconfig[1].OFFcancel_btn = &controller2.OFFTriangle;

    cconfig[1].accept_btn = &controller2.Cross;
    cconfig[1].ONaccept_btn = &controller2.ONCross;
    cconfig[1].OFFaccept_btn = &controller2.OFFCross;

    cconfig[1].delete_btn = &controller2.Square;
    cconfig[1].ONdelete_btn = &controller2.ONSquare;
    cconfig[1].OFFdelete_btn = &controller2.OFFSquare;

    cconfig[1].pointer_x = &controller2.JOYRx;
    cconfig[1].pointer_y = &controller2.JOYRy;

    cconfig[1].pointer = 3;
    cconfig[1].scroll = 1;
}

/*
================
Set_Btns

Gives both controllers the buttons of their configuration
================
*/
void Set_Btns(void)
{
    controller1.action_btn = cconfig[0].action_btn;
    controller1.ONaction_btn = cconfig[0].ONaction_btn;
    controller1.OFFaction_btn = cconfig[0].OFFaction_btn;

    controller1.cancel_btn = cconfig[0].cancel_btn;
    controller1.ONcancel_btn = cconfig[0].ONcancel_btn;
    controller1.OFFcancel_btn = cconfig[0].OFFcancel_btn;

    controller1.accept_btn = cconfig[0].accept_btn;
    controller1.ONaccept_btn = cconfig[0].ONaccept_btn;
    controller1.OFFaccept_btn = cconfig[0].OFFaccept_btn;

    controller1.delete_btn = cconfig[0].delete_btn;
    controller1.ONdelete_btn = cconfig[0].ONdelete_btn;
    controller1.OFFdelete_btn = cconfig[0].OFFdelete_btn;

    controller1.pointer_x = cconfig[0].pointer_x;
    controller1.pointer_y = cconfig[0].pointer_y;

    controller2.action_btn = cconfig[1].action_btn;
    controller2.ONaction_btn = cconfig[1].ONaction_btn;
    controller2.OFFaction_btn = cconfig[1].OFFaction_btn;

    controller2.cancel_btn = cconfig[1].cancel_btn;
    controller2.ONcancel_btn = cconfig[1].ONcancel_btn;
    controller2.OFFcancel_btn = cconfig[1].OFFcancel_btn;

    controller2.accept_btn = cconfig[1].accept_btn;
    controller2.ONaccept_btn = cconfig[1].ONaccept_btn;
    controller2.OFFaccept_btn = cconfig[1].OFFaccept_btn;

    controller2.delete_btn = cconfig[1].delete_btn;
    controller2.ONdelete_btn = cconfig[1].ONdelete_btn;
    controller2.OFFdelete_btn = cconfig[1].OFFdelete_btn;

    controller2.pointer_x = cconfig[1].pointer_x;
    controller2.pointer_y = cconfig[1].pointer_y;
}
