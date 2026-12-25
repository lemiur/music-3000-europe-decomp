// message.c -- the message boxes: warnings, questions and other texts with an ok and a cancel button
//
// The type of a message is 0 for a warning, 1 for a question, 2 for a lesson and 3 for an information

#include "common.h"

int icon_warning = -1;
int icon_button1 = -1;
int icon_button2 = -1;
int icon_button_back1 = -1;
int icon_button_back2 = -1;
int icon_okbtn = -1;
int icon_cancbtn = -1;
int icon_topleft = -1;
int icon_topleft2 = -1;
int icon_topright = -1;
int icon_topright2 = -1;
int icon_bottomleft = -1;
int icon_bottomleft2 = -1;
int icon_bottomright = -1;
int icon_bottomright2 = -1;
int ICON_OFF_X = 10;
int ICON_OFF_Y = 10;
int TEXT_OFF_X = 70;
int TEXT_OFF_Y = 30;
int HEAD_TEXT_OFF_X = 10;
int HEAD_TEXT_OFF_Y = 10;
int BUTTON_OFF_LEFT_X = 0;
int BUTTON_OFF_LEFT_Y = 0;
int BUTTON_OFF_RIGHT_X = 0;
int BUTTON_OFF_RIGHT_Y = 0;
int message_active = 0;
int button_colour_1 = 0;
int button_colour_2 = 0;
int allow_message_cancel = 1;
int show_message = 1;
MESSAGE *messages[10];
int allow_message_shutdown;
BUTTON *ok_btn[10];
BUTTON *canc_btn[10];
static MESSAGE g_Messages[10];
SPRITE_LIST *fade_sprite_message;
SPRITE_LIST *message_underline;
int icon_top[3];
int icon_top2[3];
int icon_bottom[3];
int icon_bottom2[3];
int icon_left[3];
int icon_left2[3];
int icon_right[3];
int icon_right2[3];
int icon_middle[9];
int processing_message;

/*
================
Kill_Message

Removes a message with its buttons and icons
================
*/
void Kill_Message(int message_nr)
{
    int i;

    messages[message_nr] = NULL;

    if (ok_btn[message_nr]) {
        Destroy_Button(ok_btn[message_nr]);
        ok_btn[message_nr] = NULL;
    }
    if (canc_btn[message_nr]) {
        Destroy_Button(canc_btn[message_nr]);
        canc_btn[message_nr] = NULL;
    }

    BF_IconEditRGBA(icon_warning, 0);
    BF_IconUnPrint(&icon_button1);
    BF_IconUnPrint(&icon_button2);
    BF_IconUnPrint(&icon_button_back1);
    BF_IconUnPrint(&icon_button_back2);
    BF_IconUnPrint(&icon_okbtn);
    BF_IconUnPrint(&icon_cancbtn);
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_top[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_top2[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_bottom[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_bottom2[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_left[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_left2[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_right[i]);
    }
    for (i = 0; i < 3; i++) {
        BF_IconUnPrint(&icon_right2[i]);
    }
    for (i = 0; i < 9; i++) {
        BF_IconUnPrint(&icon_middle[i]);
    }
    BF_IconUnPrint(&icon_topleft);
    BF_IconUnPrint(&icon_topleft2);
    BF_IconUnPrint(&icon_topright);
    BF_IconUnPrint(&icon_topright2);
    BF_IconUnPrint(&icon_bottomleft);
    BF_IconUnPrint(&icon_bottomleft2);
    BF_IconUnPrint(&icon_bottomright);
    BF_IconUnPrint(&icon_bottomright2);

    icon_topleft = -1;
}

/*
================
Kill_Messages

Removes all messages
================
*/
void Kill_Messages(void)
{
    int i;
    int killed_count = 0;

    for (i = 0; i < 10; i++) {
        if (!messages[i]) {
            continue;
        }
        Kill_Message(i);
        killed_count++;
    }
    if (killed_count > 0) {
        comms_play_vag(11);
    }
}

/*
================
message_ok_button

The ok button: runs the message's function, which can keep the message by clearing allow_message_shutdown
================
*/
void message_ok_button(BUTTON *btn)
{
    comms_play_vag(17);
    allow_message_shutdown = 1;
    if (messages[processing_message]->Mess_Ok_CB) {
        messages[processing_message]->Mess_Ok_CB();
    }
    if (allow_message_shutdown) {
        Kill_Message(processing_message);
        callback_okaymessage();
    }
}

/*
================
message_canc_button

The cancel button, in the same way
================
*/
void message_canc_button(BUTTON *btn)
{
    comms_play_vag(11);
    allow_message_shutdown = 1;
    if (messages[processing_message]->Mess_Canc_CB) {
        messages[processing_message]->Mess_Canc_CB();
    }
    if (allow_message_shutdown) {
        Kill_Message(processing_message);
    }
}

/*
================
Draw_Warning_message

The icon and the line of a warning are red
================
*/
void Draw_Warning_message(int message_nr)
{
    int width;

    BF_IconEditIcon(icon_warning, ICON_WARNING_CONFIRM);
    BF_IconGetSize(ICON_WARNING_CONFIRM, &width, NULL);

    BF_IconEditXYZ(icon_warning, messages[message_nr]->x + ICON_OFF_X, messages[message_nr]->y + ICON_OFF_Y, 60010, 0);
    BF_IconEditRGBA(icon_warning, 0x800000FF);

    TEXT_OFF_X = ICON_OFF_X + width;
    message_underline->sprite_set->sprite_list[0].xyz1.x = ((messages[message_nr]->x + TEXT_OFF_X) << 4) + 27648;
    message_underline->sprite_set->sprite_list[0].rgb.r = 255;
    message_underline->sprite_set->sprite_list[0].rgb.g = 0;
    message_underline->sprite_set->sprite_list[0].rgb.b = 0;
}

/*
================
Draw_question_message

Those of a question are green
================
*/
void Draw_question_message(int message_nr)
{
    int width;

    BF_IconEditIcon(icon_warning, ICON_QUESTION_CONFIRM);
    BF_IconGetSize(ICON_QUESTION_CONFIRM, &width, NULL);

    BF_IconEditRGBA(icon_warning, 0x8000FF00);
    BF_IconEditXYZ(icon_warning, messages[message_nr]->x + ICON_OFF_X, messages[message_nr]->y + ICON_OFF_Y, 60010, 0);

    TEXT_OFF_X = ICON_OFF_X + width;
    message_underline->sprite_set->sprite_list[0].xyz1.x = ((messages[message_nr]->x + TEXT_OFF_X) << 4) + 27648;
    message_underline->sprite_set->sprite_list[0].rgb.r = 0;
    message_underline->sprite_set->sprite_list[0].rgb.g = 255;
    message_underline->sprite_set->sprite_list[0].rgb.b = 0;
}

/*
================
Draw_lesson_message

Those of a lesson are white
================
*/
void Draw_lesson_message(int message_nr)
{
    int width;

    BF_IconGetSize(ICON_LESSON_CONFIRM, &width, NULL);
    BF_IconEditIcon(icon_warning, ICON_LESSON_CONFIRM);

    BF_IconEditRGBA(icon_warning, 0x80FFFFFF);
    BF_IconEditXYZ(icon_warning, messages[message_nr]->x + ICON_OFF_X, messages[message_nr]->y + ICON_OFF_Y, 60010, 0);

    TEXT_OFF_X = ICON_OFF_X + width;
    message_underline->sprite_set->sprite_list[0].xyz1.x = ((messages[message_nr]->x + TEXT_OFF_X) << 4) + 27648;
    message_underline->sprite_set->sprite_list[0].rgb.r = 225;
    message_underline->sprite_set->sprite_list[0].rgb.g = 225;
    message_underline->sprite_set->sprite_list[0].rgb.b = 225;
}

/*
================
Draw_info_message

Those of an information are yellow
================
*/
void Draw_info_message(int message_nr)
{
    int width;

    BF_IconGetSize(ICON_INFO_CONFIRM, &width, NULL);
    BF_IconEditIcon(icon_warning, ICON_INFO_CONFIRM);

    BF_IconEditRGBA(icon_warning, 0x8000FFFF);
    BF_IconEditXYZ(icon_warning, messages[message_nr]->x + ICON_OFF_X, messages[message_nr]->y + ICON_OFF_Y, 60010, 0);

    TEXT_OFF_X = ICON_OFF_X + width;
    message_underline->sprite_set->sprite_list[0].xyz1.x = ((messages[message_nr]->x + TEXT_OFF_X) << 4) + 27648;
    message_underline->sprite_set->sprite_list[0].rgb.r = 255;
    message_underline->sprite_set->sprite_list[0].rgb.g = 255;
    message_underline->sprite_set->sprite_list[0].rgb.b = 0;
}

/*
================
draw_large_back

Puts the box together: corners, edges and middle, each with its shadow. Works out the places of the texts and buttons
================
*/
void draw_large_back(int message_nr)
{
    int c;
    int r;
    int x;
    int y;
    int w;
    int h;

    y = messages[message_nr]->y;

    x = messages[message_nr]->x;
    icon_topleft = BF_IconPrint(ICON_CONFIRM_TOPLEFT, x, y, 60000, 0x80000000, 0);
    icon_topleft2 = BF_IconPrint(ICON_CONFIRM_TOPLEFT2, x, y, 60010, 0x80808080, 0);
    BF_IconGetSize(ICON_CONFIRM_TOPLEFT, &w, &h);
    x += w;
    for (c = 0; c < 3; c++) {
        icon_top[c] = BF_IconPrint(ICON_CONFIRM_TOP, x, y, 60000, 0x80000000, 0);
        icon_top2[c] = BF_IconPrint(ICON_CONFIRM_TOP2, x, y, 60010, 0x80808080, 0);
        BF_IconGetSize(ICON_CONFIRM_TOP, &w, &h);
        x += w;
    }
    icon_topright = BF_IconPrint(ICON_CONFIRM_TOPRIGHT, x, y, 60000, 0x80000000, 0);
    icon_topright2 = BF_IconPrint(ICON_CONFIRM_TOPRIGHT2, x, y, 60010, 0x80808080, 0);
    y += h;

    HEAD_TEXT_OFF_X = x;
    HEAD_TEXT_OFF_Y = messages[message_nr]->y + 5;
    message_underline->sprite_set->sprite_list[0].xyz2.x = (x << 4) + 27648;
    message_underline->sprite_set->sprite_list[0].xyz1.y = ((messages[message_nr]->y + 22) << 4) + 28672;
    message_underline->sprite_set->sprite_list[0].xyz2.y = ((messages[message_nr]->y + 23) << 4) + 28672;
    message_underline->sprite_set->sprite_list[0].xyz1.z = 60010;
    message_underline->sprite_set->sprite_list[0].xyz2.z = 60010;

    for (r = 0; r < 3; r++) {
        x = messages[message_nr]->x;
        icon_left[r] = BF_IconPrint(ICON_CONFIRM_LEFT, x, y, 60000, 0x80000000, 0);
        icon_left2[r] = BF_IconPrint(ICON_CONFIRM_LEFT2, x, y, 60010, 0x80808080, 0);
        BF_IconGetSize(ICON_CONFIRM_LEFT, &w, &h);
        x += w;
        for (c = 0; c < 3; c++) {
            icon_middle[r * 3 + c] = BF_IconPrint(ICON_CONFIRM_MIDDLE, x, y, 60000, 0x80000000, 0);
            BF_IconGetSize(ICON_CONFIRM_MIDDLE, &w, &h);
            x += w;
        }
        icon_right[r] = BF_IconPrint(ICON_CONFIRM_RIGHT, x, y, 60000, 0x80000000, 0);
        icon_right2[r] = BF_IconPrint(ICON_CONFIRM_RIGHT2, x, y, 60010, 0x80808080, 0);
        y += h;
    }

    x = messages[message_nr]->x;
    icon_bottomleft = BF_IconPrint(ICON_CONFIRM_BOTTOMLEFT, x, y, 60000, 0x80000000, 0);
    icon_bottomleft2 = BF_IconPrint(ICON_CONFIRM_BOTTOMLEFT2, x, y, 60010, 0x80808080, 0);
    BF_IconGetSize(ICON_CONFIRM_TOPLEFT, &w, &h);
    x += w;
    BUTTON_OFF_LEFT_X = x - 15;
    BUTTON_OFF_LEFT_Y = y;
    BUTTON_OFF_RIGHT_Y = y;
    for (c = 0; c < 3; c++) {
        icon_bottom[c] = BF_IconPrint(ICON_CONFIRM_BOTTOM, x, y, 60000, 0x80000000, 0);
        icon_bottom2[c] = BF_IconPrint(ICON_CONFIRM_BOTTOM2, x, y, 60010, 0x80808080, 0);
        BF_IconGetSize(ICON_CONFIRM_TOP, &w, &h);
        BUTTON_OFF_RIGHT_X = x - 15;
        x += w;
    }
    icon_bottomright = BF_IconPrint(ICON_CONFIRM_BOTTOMRIGHT, x, y, 60000, 0x80000000, 0);
    icon_bottomright2 = BF_IconPrint(ICON_CONFIRM_BOTTOMRIGHT2, x, y, 60010, 0x80808080, 0);
}

/*
================
Get_The_Button_For

The icon of a button of the controller, and its colour. -1: not one of the four
================
*/
int Get_The_Button_For(u_int *btn, int *col)
{
    if (btn == &controller1.Square) {
        *col = 0x80CE72E0;
        return ICON_CONFIRM_SQUARE;
    } else if (btn == &controller1.Circle) {
        *col = 0x806767EB;
        return ICON_CONFIRM_CIRCLE;
    } else if (btn == &controller1.Cross) {
        *col = 0x80FAB17F;
        return ICON_CONFIRM_CROSS;
    } else if (btn == &controller1.Triangle) {
        *col = 0x8000FF00;
        return ICON_CONFIRM_TRIANGLE;
    }
    return -1;
}

/*
================
Draw_ok_button
================
*/
void Draw_ok_button(int message_nr)
{
    int button;
    int width;
    int height;

    BF_IconGetSize(ICON_FIRST_ICON, &width, &height);
    ok_btn[message_nr] = Create_Button(BUTTON_OFF_LEFT_X, BUTTON_OFF_LEFT_Y, width, height, message_ok_button, NULL,
            NULL, NULL, 1, NULL, NO_MESSAGE);

    icon_button_back1 = BF_IconPrint(ICON_FIRST_ICON, BUTTON_OFF_LEFT_X + 1, BUTTON_OFF_LEFT_Y + 1, 60005,
            0x80000000, 0);
    icon_button1 = BF_IconPrint(ICON_BUTTON_CONFIRM, BUTTON_OFF_LEFT_X, BUTTON_OFF_LEFT_Y, 60010, 0x80FFDF28, 0);
    button = Get_The_Button_For(controller1.accept_btn, &button_colour_1);
    icon_okbtn = BF_IconPrint(button, BUTTON_OFF_LEFT_X + 6, BUTTON_OFF_LEFT_Y + 7, 60020, button_colour_1, 0);
}

/*
================
Draw_cancel_button
================
*/
void Draw_cancel_button(int message_nr)
{
    int button;
    int width;
    int height;

    BF_IconGetSize(ICON_FIRST_ICON, &width, &height);
    canc_btn[message_nr] = Create_Button(BUTTON_OFF_RIGHT_X, BUTTON_OFF_RIGHT_Y, width, height, message_canc_button,
            NULL, NULL, NULL, 1, NULL, NO_MESSAGE);

    icon_button_back2 = BF_IconPrint(ICON_FIRST_ICON, BUTTON_OFF_RIGHT_X + 1, BUTTON_OFF_RIGHT_Y + 1, 60005,
            0x80000000, 0);
    icon_button2 = BF_IconPrint(ICON_BUTTON_CONFIRM, BUTTON_OFF_RIGHT_X, BUTTON_OFF_RIGHT_Y, 60010, 0x80FFDF28, 0);
    button = Get_The_Button_For(controller1.delete_btn, &button_colour_2);
    icon_cancbtn = BF_IconPrint(button, BUTTON_OFF_RIGHT_X + 6, BUTTON_OFF_RIGHT_Y + 7, 60020, button_colour_2, 0);
}

/*
================
create_message_icons

Sets up everything of a message
================
*/
void create_message_icons(int message_nr)
{
    draw_large_back(message_nr);
    if (messages[message_nr]->ok_button) {
        Draw_ok_button(message_nr);
    }
    if (messages[message_nr]->canc_button) {
        Draw_cancel_button(message_nr);
    }
    switch (messages[message_nr]->type) {
    case 0:
        Draw_Warning_message(message_nr);
        break;
    case 1:
        Draw_question_message(message_nr);
        break;
    case 2:
        Draw_lesson_message(message_nr);
        break;
    case 3:
        Draw_info_message(message_nr);
        break;
    }
}

/*
================
Display_Message

Draws the message processing_message and asks its buttons, unless a more important one is there. The second player's
buttons count in the mixer (mode 4)
================
*/
void Display_Message(void)
{
    int i;
    int old_message_active;

    for (i = 0; i < 10; i++) {
        if (!messages[i]) {
            continue;
        }
        if (messages[i]->display_importance > messages[processing_message]->display_importance) {
            return;
        }
    }
    if (messages[processing_message]->message_text[0] && show_message) {
        if (icon_topleft == -1) {
            create_message_icons(processing_message);
        }

        render_sprite_list(fade_sprite_message);
        render_sprite_list(message_underline);
        switch (messages[processing_message]->type) {
        case 0:
            Draw_Warning_message(processing_message);
            BF_FntPrintRight(language[WARNING_MESSAGE].string, HEAD_TEXT_OFF_X, HEAD_TEXT_OFF_Y, 60050, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            break;
        case 1:
            Draw_question_message(processing_message);
            BF_FntPrintRight(language[QUESTION_MESSAGE].string, HEAD_TEXT_OFF_X, HEAD_TEXT_OFF_Y, 60050, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            break;
        case 2:
            Draw_lesson_message(processing_message);
            BF_FntPrintRight(language[LESSON_MESSAGE].string, HEAD_TEXT_OFF_X, HEAD_TEXT_OFF_Y, 60050, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            break;
        case 3:
            Draw_info_message(processing_message);
            BF_FntPrintRight(language[INFORMATION_MESSAGE].string, HEAD_TEXT_OFF_X, HEAD_TEXT_OFF_Y, 60050, 0x80FFFFFF,
                    FONT_SIZE_NORM);
            break;
        }

        BF_IconEditRGBA(icon_button1, 0);
        BF_IconEditRGBA(icon_button_back1, 0);
        BF_IconEditRGBA(icon_okbtn, 0);
        BF_IconEditRGBA(icon_button2, 0);
        BF_IconEditRGBA(icon_button_back2, 0);
        BF_IconEditRGBA(icon_cancbtn, 0);
        if (messages[processing_message]->ok_button) {
            int nLang = messages[processing_message]->canc_button ? LANG_YES : TOOL_TIP_0434;

            BF_IconEditRGBA(icon_button1, 0x80FFDF28);
            BF_IconEditRGBA(icon_button_back1, 0x80000000);
            BF_IconEditRGBA(icon_okbtn, button_colour_1);
            BF_FntPrint(language[nLang].string, BUTTON_OFF_LEFT_X + 45, BUTTON_OFF_LEFT_Y + 4, 60050, 0x80000000,
                    FONT_SIZE_NORM);
        }
        if (messages[processing_message]->canc_button) {
            BF_IconEditRGBA(icon_button2, 0x80FFDF28);
            BF_IconEditRGBA(icon_button_back2, 0x80000000);
            BF_IconEditRGBA(icon_cancbtn, button_colour_2);
            BF_FntPrint(language[LANG_NO].string, BUTTON_OFF_RIGHT_X + 45, BUTTON_OFF_RIGHT_Y + 4, 60050, 0x80000000,
                    FONT_SIZE_NORM);
        }

        BF_FntPrintWordWrap(messages[processing_message]->message_text, messages[processing_message]->x + TEXT_OFF_X,
                messages[processing_message]->y + TEXT_OFF_Y, 60010, 0x80FFFFFF, FONT_SIZE_NORM,
                HEAD_TEXT_OFF_X - (messages[processing_message]->x + TEXT_OFF_X));
    }

    if ((*controller1.OFFaccept_btn && messages[processing_message]->ok_button == 1)
            || (*controller2.OFFaccept_btn && messages[processing_message]->ok_button == 1 && current_mode == 4)) {
        *controller1.OFFaccept_btn = 0;
        message_ok_button(NULL);
    } else if ((*controller1.OFFdelete_btn && messages[processing_message]->canc_button == 1)
            || (*controller2.OFFdelete_btn && messages[processing_message]->canc_button == 1 && current_mode == 4)) {
        *controller1.OFFdelete_btn = 0;
        message_canc_button(NULL);
    } else if ((*controller1.OFFcancel_btn && allow_message_cancel)
            || (*controller2.OFFcancel_btn && allow_message_cancel && current_mode == 4)) {
        *controller1.OFFcancel_btn = 0;
        comms_play_vag(11);
        Kill_Message(processing_message);
    } else {
        old_message_active = message_active;
        message_active = 0;
        if (ok_btn[processing_message]) {
            Process_Button(ok_btn[processing_message]);
        }
        if (canc_btn[processing_message]) {
            Process_Button(canc_btn[processing_message]);
        }
        message_active = old_message_active;
    }
}

/*
================
Display_Messages

One frame of all messages
================
*/
void Display_Messages(void)
{
    int message_count = 0;

    for (processing_message = 0; processing_message < 10; processing_message++) {
        if (!messages[processing_message]) {
            continue;
        }
        Display_Message();
        message_count++;
    }

    message_active = message_count >= 1;
}

/*
================
Find_Free_Message

The first free place, or -1
================
*/
int Find_Free_Message(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (!messages[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
Create_Message2

Shows a message with text number trans_nr. Without one the caller fills in message_text. The sound stops, except in the
mixer (mode 4). Returns the message's number, or -1
================
*/
int Create_Message2(int type, int trans_nr, int display_importance, char ok_button, char canc_button,
        void (*Mess_Ok_CB)(), void (*Mess_Canc_CB)())
{
    int message_nr;

    if (current_mode != 4) {
        stop_all_channels();
        stop_song_play(1);
    }

    message_nr = Find_Free_Message();
    if (message_nr == -1) {
        scePrintf("ERROR: Could Not Find Free Message Slot\n");
        return -1;
    }

    messages[message_nr] = &g_Messages[message_nr];

    messages[message_nr]->type = type;
    messages[message_nr]->x = 160;
    messages[message_nr]->y = 128;
    messages[message_nr]->display_importance = display_importance;
    messages[message_nr]->ok_button = ok_button;
    messages[message_nr]->canc_button = canc_button;
    messages[message_nr]->Mess_Ok_CB = Mess_Ok_CB;
    messages[message_nr]->Mess_Canc_CB = Mess_Canc_CB;

    if (!language[trans_nr].string || (tutorialmode && trans_nr == APPLY_CHANGES)) {
        messages[message_nr]->message_text[0] = '\0';
    } else {
        strcpy(messages[message_nr]->message_text, language[trans_nr].string);
    }

    *controller1.OFFaccept_btn = 0;
    *controller1.OFFdelete_btn = 0;

    return message_nr;
}

/*
================
Initialise_Messages

No messages, and the sprite that darkens the screen behind one
================
*/
void Initialise_Messages(void)
{
    message_underline = create_sprite_list(1, 1, 1);
    fade_sprite_message = create_sprite_list(1, 1, 1);
    fade_sprite_message->sprite_set->sprite_list[0].xyz1.x = 27648;
    fade_sprite_message->sprite_set->sprite_list[0].xyz1.y = 28672;
    fade_sprite_message->sprite_set->sprite_list[0].xyz1.z = 59980;
    fade_sprite_message->sprite_set->sprite_list[0].xyz2.x = (640 << 4) + 27648;
    fade_sprite_message->sprite_set->sprite_list[0].xyz2.y = (480 << 4) + 28672;
    fade_sprite_message->sprite_set->sprite_list[0].xyz2.z = 59980;
    fade_sprite_message->sprite_set->sprite_list[0].rgb.r = 0;
    fade_sprite_message->sprite_set->sprite_list[0].rgb.g = 0;
    fade_sprite_message->sprite_set->sprite_list[0].rgb.b = 0;
    fade_sprite_message->sprite_set->sprite_list[0].rgb.a = 55;

    memset(g_Messages, 0, sizeof(g_Messages));
    memset(messages, 0, sizeof(messages));
    memset(ok_btn, 0, sizeof(ok_btn));
    memset(canc_btn, 0, sizeof(canc_btn));

    icon_warning = BF_IconPrint(ICON_QUESTION_CONFIRM, 0, 0, 60010, 0, 0);
}
