// asc2sjis.c -- converts between ASCII and Shift-JIS, the coding of the names that the memory card shows

#include "common.h"

// digits, capitals and small letters: the first Shift-JIS code and the first ASCII character
static unsigned short ascii_table[3][2] = {
    { 0x824F, '0' },
    { 0x8260, 'A' },
    { 0x8281, 'a' }
};
// the Shift-JIS codes of the punctuation, in ASCII order
static unsigned short ascii_k_table[] = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166, 0x8169, 0x816A, 0x8196, 0x817B, 0x8143, 0x817C,
    0x8144, 0x815E, 0x8146, 0x8147, 0x8171, 0x8181, 0x8172, 0x8148, 0x8197, 0x816D, 0x818F, 0x816E, 0x814F, 0x8151,
    0x8165, 0x816F, 0x8162, 0x8170, 0x8150
};
static SjisTrans sjis_k_table[] = {
    { 0x8140, ' ' },
    { 0x8149, ' ' },
    { 0x8168, '"' },
    { 0x8194, ' ' },
    { 0x8190, ' ' },
    { 0x8193, ' ' },
    { 0x8195, ' ' },
    { 0x8166, '\'' },
    { 0x8169, '(' },
    { 0x816A, ')' },
    { 0x8196, ' ' },
    { 0x817B, ' ' },
    { 0x8143, ',' },
    { 0x817C, '-' },
    { 0x8144, '.' },
    { 0x815E, '/' },
    { 0x8146, ':' },
    { 0x8147, ';' },
    { 0x8171, '(' },
    { 0x8181, '=' },
    { 0x8172, ')' },
    { 0x8148, '?' },
    { 0x8197, ' ' },
    { 0x816D, '(' },
    { 0x818F, '\\' },
    { 0x816E, ')' },
    { 0x814F, ' ' },
    { 0x8151, '-' },
    { 0x8165, '\'' },
    { 0x816F, '(' },
    { 0x8162, ' ' },
    { 0x8170, ')' },
    { 0x8150, ' ' }
};

/*
================
ascii2sjis

Returns the full width Shift-JIS code of a printable ASCII character with its two bytes swapped, ready to
be stored in memory. 0 for any other character
================
*/
int ascii2sjis(unsigned char ascii_code)
{
    short sjis_code = 0;
    unsigned char stmp;
    unsigned char stmp2;
    char *a;
    char b;

    stmp2 = 0;

    // punctuation: stmp2 is how much to take off besides the 31; letters and digits: stmp is the row of ascii_table
    if (ascii_code >= ' ' && ascii_code < '0') {
        stmp2 = 1;
    } else if (ascii_code >= '0' && ascii_code < ':') {
        stmp = 0;
    } else if (ascii_code >= ':' && ascii_code < 'A') {
        stmp2 = 11;
    } else if (ascii_code >= 'A' && ascii_code < '[') {
        stmp = 1;
    } else if (ascii_code >= '[' && ascii_code < 'a') {
        stmp2 = 37;
    } else if (ascii_code >= 'a' && ascii_code < '{') {
        stmp = 2;
    } else if (ascii_code >= '{' && ascii_code < '') {
        stmp2 = 63;
    } else {
        return 0;
    }
    if (stmp2) {
        sjis_code = ascii_k_table[ascii_code - 31 - stmp2];
    } else {
        sjis_code = ascii_table[stmp][0] + ascii_code - ascii_table[stmp][1];
    }
    a = (char *) &sjis_code;
    b = *a;
    *a = a[1];
    a[1] = b;

    return sjis_code;
}

/*
================
sjis2asc

The way back: takes a Shift-JIS code with its bytes swapped and returns the ASCII character, 0 if it has none
================
*/
unsigned char sjis2asc(int sjis_code)
{
    unsigned char ascii_code = 0;
    unsigned short sjis;
    char *a;
    char b;
    int loop;

    sjis = sjis_code;

    a = (char *) &sjis;
    b = *a;
    *a = a[1];
    a[1] = b;

    if (sjis >= ascii_table[0][0] && sjis < ascii_table[0][0] + 10) {
        ascii_code = sjis - ascii_table[0][0] + ascii_table[0][1];
    } else if (sjis >= ascii_table[1][0] && sjis < ascii_table[1][0] + 26) {
        ascii_code = sjis - ascii_table[1][0] + ascii_table[1][1];
    } else if (sjis >= ascii_table[2][0] && sjis < ascii_table[2][0] + 26) {
        ascii_code = sjis - ascii_table[2][0] + ascii_table[2][1];
    }
    // BUG: sjis_k_table has 33 entries; the last one, 0x8150, is never found
    for (loop = 0; loop < 32; loop++) {
        if (sjis_k_table[loop].sjis == sjis) {
            ascii_code = sjis_k_table[loop].ascii;
            break;
        }
    }

    return ascii_code;
}

/*
================
sjisncpy

Copies number codes from src to dest, swapping the bytes of each and adding 1. After the end of src it fills
dest with 0. Nothing calls it
================
*/
void sjisncpy(unsigned short *dest, unsigned short *src, int number)
{
    unsigned short *oPtr;
    unsigned short *iPtr;
    int expired;
    int loop;
    char *a;
    char b;

    expired = 0;

    oPtr = dest;
    iPtr = src;

    for (loop = 0; loop < number; loop++) {
        if (expired) {
            *oPtr++ = 0;
        } else {
            *oPtr = *iPtr++;
            a = (char *) oPtr;
            b = *a;
            *a = a[1];
            a[1] = b;
            if (*oPtr == 0) {
                expired = 1;
            }
            // BUG: the terminating 0 gets 1 added too, so dest holds 1 where src ended
            *oPtr += 1;
        }
    }
}
