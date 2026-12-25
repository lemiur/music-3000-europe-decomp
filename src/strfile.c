// strfile.c -- reads the movie's file, from the disc as a stream or from the host

#include "common.h"

int isStrFileInit = 0;

/*
================
strFileOpen

Opens a file: "cdrom0:NAME" is on the disc, another device's file is opened under its name, and without a device it is on
"host0". Returns 0 when that fails, else 1
================
*/
int strFileOpen(StrFile *file, char *filename)
{
    int ret;
    char *body = NULL;
    char fn[256];
    char devname[64];
    int dlen;
    int i;
    int len;
    char *tail;

    body = index(filename, ':');

    if (body) {
        dlen = body - filename;
        strncpy(devname, filename, dlen);
        devname[dlen] = '\0';

        body++;

        if (!strcmp(devname, "cdrom0")) {
            len = strlen(body);

            file->isOnCD = 1;

            for (i = 0; i < len; i++) {
                if (body[i] == '/') {
                    body[i] = '\\';    // the disc's names have upper case letters and backslashes
                }
                body[i] = toupper(body[i]);
            }

            tail = index(filename, ';') ? "" : ";1";
            sprintf(fn, "%s%s", body, tail);
        } else {
            file->isOnCD = 0;
            sprintf(fn, "%s:%s", devname, body);
        }
    } else {
        body = filename;
        strcpy(devname, "host0");
        file->isOnCD = 0;
        sprintf(fn, "%s:%s", devname, body);
    }

    if (file->isOnCD) {
        sceCdRMode mode;

        file->iopBuf = sceSifAllocIopHeap(80 * 2048 + 16);    // 80 sectors, and room to start at a multiple of 16
        sceCdStInit(80, 5, ((u_int) file->iopBuf + 15) / 16 * 16);

        if (!sceCdSearchFile(&file->fp, fn)) {
            scePrintf("Cannot open '%s'(sceCdSearchFile)\n", fn);
            return 0;
        }

        file->size = file->fp.size;
        mode.trycount = 1;
        mode.spindlctrl = 0;
        mode.datapattern = 0;
        sceCdStStart(file->fp.lsn, &mode);
    } else {
        file->fd = sceOpen(fn, 1);
        if (file->fd < 0) {
            scePrintf("Cannot open '%s'(sceOpen)\n", fn);
            return 0;
        }
        file->size = sceLseek(file->fd, 0, 2);
        if (file->size < 0) {
            scePrintf("sceLseek() fails (%s): %d\n", fn, file->size);
            sceClose(file->fd);
            return 0;
        }

        ret = sceLseek(file->fd, 0, 0);
        if (ret < 0) {
            scePrintf("sceLseek() fails (%s)\n", fn);
            sceClose(file->fd);
            return 0;
        }
    }

    return 1;
}

/*
================
strFileClose

Closes the file
================
*/
int strFileClose(StrFile *file)
{
    if (file->isOnCD) {
        sceCdStStop();
        sceSifFreeIopHeap(file->iopBuf);
    } else {
        sceClose(file->fd);
    }
    return 1;
}

/*
================
strFileRead

Reads size bytes, from the disc whole sectors only. Returns the number of bytes
================
*/
int strFileRead(StrFile *file, void *buff, int size)
{
    int count;
    u_int err;

    if (file->isOnCD) {
        count = sceCdStRead(size >> 11, buff, 1, &err);    // sectors of 2,048 bytes
        count <<= 11;
    } else {
        count = sceRead(file->fd, buff, size);
    }
    return count;
}
