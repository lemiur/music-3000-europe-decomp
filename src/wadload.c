// wadload.c -- files inside the two large files of the disc (WADs): an index with names, places and lengths. Also the
// queue for loading in the background, and small WADs that are kept in memory An entry's directory has 0x8000 added if
// the entry is itself a directory.

#include "common.h"

ASYNC_LOAD_QUEUE *ASyncQueue = NULL;
int MaxQueueItems = 0;
int ASyncOrderCount = 0;
int close_flag = 0;
static int g_bHasMini = 0;
static char *g_pMWadIdx = NULL;
WAD_INFO wad_info[2];
static filelist_t *g_pMiniWads[8];
static int g_nMiniWads[8];

/*
================
AsyncInit
================
*/
int AsyncInit(int MaxItems)
{
    ASyncQueue = memalign(64, MaxItems * sizeof(ASYNC_LOAD_QUEUE));
    if (ASyncQueue) {
        close_flag = 0;
        memset(ASyncQueue, 0, MaxItems * sizeof(ASYNC_LOAD_QUEUE));
        MaxQueueItems = MaxItems;
        return 0;
    } else {
        return -1;
    }
}

/*
================
ASyncFree
================
*/
int ASyncFree(void)
{
    if (ASyncQueue) {
        free(ASyncQueue);
        ASyncQueue = NULL;
        return 0;
    } else {
        return -1;
    }
}

/*
================
ASyncClose
================
*/
int ASyncClose(void)
{
    memset(ASyncQueue, 0, MaxQueueItems * sizeof(ASYNC_LOAD_QUEUE));
    close_flag = 1;
    return 0;
}

/*
================
AsyncAdd

Adds something to load: type 1 is a riff, 2 a sample, 3 a video. The callback gets the result
================
*/
int AsyncAdd(int type, int userId, char *filename, char *name, void (*CallBack)())
{
    int i;
    ASYNC_LOAD_QUEUE *ASync;

    scePrintf("ASYNC ADD - TYPE %d\n", type);

    ASync = ASyncQueue;
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type == 0) {
            ASync->type = type;
            ASync->userId = userId;
            memset(ASync->filename, 0, sizeof(ASync->filename));
            memcpy(&ASync->filename, filename, strlen(filename));
            memset(ASync->name, 0, sizeof(ASync->name));
            memcpy(&ASync->name, name, strlen(name));

            ASync->CallBack = CallBack;
            ASync->order = ASyncOrderCount++;
            FlushCache(0);

            return i;
        }
        ASync++;
    }

    return -1;
}

/*
================
ASyncIsEmpty
================
*/
int ASyncIsEmpty(void)
{
    int i;
    ASYNC_LOAD_QUEUE *ASync;

    ASync = ASyncQueue;
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type) {
            return 0;
        }
    }
    return 1;    // BUG: ASync never moves on, so only the first entry is looked at
}

/*
================
ASyncProcessQueue

Loads the oldest entry of the queue. Only riffs are loaded: for the other types the callback gets a number that was
never set
================
*/
int ASyncProcessQueue(void)
{
    int i;
    int lowest;
    int lowval;
    ASYNC_LOAD_QUEUE *ASync;

    if (!ASyncQueue) {
        return -1;
    }

    ASync = ASyncQueue;
    lowval = 0x7FFFFFFF;
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type) {
            if (ASync->order < lowval) {
                lowval = ASync->order;
                lowest = i;
            }
        }
        ASync++;
    }
    ASync = &ASyncQueue[lowest];

    if (ASync->type == 0 || lowval == 0x7FFFFFFF) {
        return -1;
    }

    scePrintf("ASYNC PROCESS - TYPE %d\n", ASync->type);

    if (ASync->type == 1) {
        int riff_nr;

        riff_nr = load_library_riff(ASync->filename, ASync->name);
        ASync->CallBack(ASync->type, ASync->userId, riff_nr, &ASync->filename, &ASync->name);

        memset(ASync, 0, sizeof(*ASync));
        return i;
    } else if (ASync->type == 2) {
        int sample_nr;

        ASync->CallBack(ASync->type, ASync->userId, sample_nr, &ASync->filename, &ASync->name);

        memset(ASync, 0, sizeof(*ASync));
        return i;
    } else if (ASync->type == 3) {
        void *video_ptr;

        ASync->CallBack(ASync->type, ASync->userId, video_ptr, &ASync->filename, &ASync->name);

        memset(ASync, 0, sizeof(*ASync));
        return i;
    }
    if (close_flag) {
        ASyncFree();
    }

    return -1;
}

/*
================
WadMiniMemUpdate

After the heap has moved: corrects the pointers into the small WADs
================
*/
static void WadMiniMemUpdate(void)
{
    int i;
    int j;

    for (i = 0; i < 8; i++) {
        if (g_pMiniWads[i]) {
            g_pMiniWads[i]->ppFiles = NMF_adjust_pointer(g_pMiniWads[i]->ppFiles);
            g_pMiniWads[i]->ppNames = NMF_adjust_pointer(g_pMiniWads[i]->ppNames);
            g_pMiniWads[i]->pSizes = NMF_adjust_pointer(g_pMiniWads[i]->pSizes);

            for (j = 0; j < g_pMiniWads[i]->nFiles; j++) {
                g_pMiniWads[i]->ppFiles[j] = NMF_adjust_pointer(g_pMiniWads[i]->ppFiles[j]);
                g_pMiniWads[i]->ppNames[j] = NMF_adjust_pointer(g_pMiniWads[i]->ppNames[j]);
            }
        }
    }
}

/*
================
WadInit

Opens a WAD and reads its index
================
*/
void WadInit(int wad_nr, char *wad_data, char *wad_index)
{
    char *p;

    p = FileReadAlloc(wad_index);

    wad_info[wad_nr].wadheader = (INDEXHEADER *) p;
    p = (char *) (wad_info[wad_nr].wadheader + 1);
    wad_info[wad_nr].wadname = (NAMETABLE *) p;
    p = wad_info[wad_nr].wadname[wad_info[wad_nr].wadheader->nrnames].filename;
    wad_info[wad_nr].wadfat = (FATTABLE *) p;

    wad_info[wad_nr].wadfile = FileOpen(wad_data);

    if (wad_nr == 0) {
        memset(g_pMiniWads, 0, sizeof(g_pMiniWads));
        memset(g_nMiniWads, 0, sizeof(g_nMiniWads));

        NMF_add_pointer_adjustment_callback(WadMiniMemUpdate);
    }
}

/*
================
WadMiniInit

Loads a small WAD into memory, where its offsets become addresses. Its files are found first from now on. Returns its
number, or -1
================
*/
int WadMiniInit(char *pFilename)
{
    int i;
    int j;

    for (i = 0; i < 8; i++) {
        if (!g_pMiniWads[i]) {
            break;
        }
    }
    ASSERT(i != 8);
    g_nMiniWads[i] = WadPositionFile(0, pFilename);
    if (g_nMiniWads[i] == 0) {
        return -1;
    }
    g_pMiniWads[i] = NMF_alloc(g_nMiniWads[i], 3, &g_pMiniWads[i]);
    if (!g_pMiniWads[i]) {
        return -1;
    }
    WadReadFile(0, (char *) g_pMiniWads[i], g_nMiniWads[i]);

    g_pMiniWads[i]->ppFiles = (char **) ((int) g_pMiniWads[i]->ppFiles + (int) g_pMiniWads[i]);
    g_pMiniWads[i]->pSizes = (int *) ((int) g_pMiniWads[i]->pSizes + (int) g_pMiniWads[i]);
    g_pMiniWads[i]->ppNames = (char **) ((int) g_pMiniWads[i]->ppNames + (int) g_pMiniWads[i]);

    j = 0;
    if (!((int) g_pMiniWads[i]->ppFiles & 3) && !((int) g_pMiniWads[i]->ppNames & 3)) {
        for (; j < g_pMiniWads[i]->nFiles; j++) {
            if ((int) g_pMiniWads[i]->ppFiles[j] & 3) {
                break;
            }
            if ((int) g_pMiniWads[i]->ppNames[j] & 3) {
                break;
            }
            g_pMiniWads[i]->ppFiles[j] += (int) g_pMiniWads[i];
            g_pMiniWads[i]->ppNames[j] += (int) g_pMiniWads[i];
        }
    }

    if (j != g_pMiniWads[i]->nFiles) {
        WadMiniExit(&i);
    } else {
        g_bHasMini = 1;
    }
    return i;
}

/*
================
WadMiniExit
================
*/
void WadMiniExit(int *pId)
{
    int i;

    if (*pId >= 0 && g_pMiniWads[*pId]) {
        if (g_pMWadIdx > g_pMiniWads[*pId] && (int) g_pMiniWads[*pId] + g_nMiniWads[*pId] >= g_pMWadIdx) {
            g_pMWadIdx = NULL;
        }

        NMF_free(g_pMiniWads[*pId]);
        g_pMiniWads[*pId] = NULL;
    }

    *pId = -1;
    for (g_bHasMini = 0, i = 0; i < 8; i++) {
        if (g_pMiniWads[i]) {
            g_bHasMini = 1;
            break;
        }
    }
}

/*
================
WadPos

The place of a character in a name, 0 if it isn't there
================
*/
int WadPos(char *s1, char *s2)
{
    int i = 0;

    while (s2[i]) {
        if (s2[i] == *s1) {
            return i;
        }
        i++;
    }
    return 0;
}

/*
================
WadFindFile

Finds a file by its path. Returns its number, -1 if the file or -2 if a directory is missing. The slashes are stars
meanwhile, and stay stars if nothing is found
================
*/
int WadFindFile(int wad_nr, char *name)
{
    int pos;
    int lastpos = 0;
    char dirname[24];
    short pdir;
    short found;
    int i;
    NAMETABLE *p;
    char indexname[24];

    pdir = 0;

    if (wad_nr == 0) {
        g_pMWadIdx = NULL;
    }

    while ((pos = WadPos("/", name)) != 0) {
        name[pos] = '*';
        memset(dirname, 0, sizeof(dirname));
        memcpy(dirname, name + lastpos, pos - lastpos);
        lastpos = pos + 1;
        p = wad_info[wad_nr].wadname;
        found = 0;
        for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, p++) {
            if (p->dirnr == (short) (pdir | 0x8000)) {
                memset(indexname, 0, sizeof(indexname));
                memcpy(indexname, p->filename, sizeof(indexname));
                if (!strcasecmp(dirname, indexname)) {
                    pdir = p->fatentry;
                    found = 1;
                    break;
                }
            }
        }

        if (found == 0) {
            return -2;
        }
    }

    memset(dirname, 0, sizeof(dirname));
    memcpy(dirname, name + lastpos, strlen(name) - lastpos);
    p = wad_info[wad_nr].wadname;
    for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, p++) {
        if (p->dirnr == pdir) {
            memset(indexname, 0, sizeof(indexname));
            memcpy(indexname, p->filename, sizeof(indexname));
            if (!strcasecmp(dirname, indexname)) {
                while ((pos = WadPos("*", name)) != 0) {
                    name[pos] = '/';
                }
                return p->fatentry - 1;
                break;
            }
        }
    }
    return -1;
}

/*
================
WadGetLogicalSectorNr
================
*/
int WadGetLogicalSectorNr(int wad_nr, char *name)
{
    int index;
    FATTABLE *fat;

    index = WadFindFile(wad_nr, name);
    if (index == -1) {
        scePrintf("GET SECTOR_NR - FILE NOT FOUND IN WAD : %s\n", name);
    }
    if (index == -2) {
        scePrintf("GET SECTOR_NR - DIRECTORY NOT FOUND IN WAD : %s\n", name);
    }
    if (index < 0) {
        return 0;
    }
    fat = &wad_info[wad_nr].wadfat[index];
    return fat->sector;
}

/*
================
WadReadAlloc
================
*/
char *WadReadAlloc(int wad_nr, char *name)
{
    char *buffer;
    int len;
    int index;
    FATTABLE *fat;

    index = WadFindFile(wad_nr, name);
    if (index == -1) {
        scePrintf("WADREADALLOC - FILE NOT FOUND IN WAD : %s\n", name);
    }
    if (index == -2) {
        scePrintf("WADREADALLOC - DIRECTORY NOT FOUND IN WAD : %s\n", name);
    }
    if (index < 0) {
        return NULL;
    }

    fat = &wad_info[wad_nr].wadfat[index];
    len = fat->length;

    FileSeek(wad_info[wad_nr].wadfile, fat->sector << 11, 0);
    buffer = memalign(64, len);
    if (!buffer) {
        return NULL;
    }
    FileRead(wad_info[wad_nr].wadfile, buffer, len);

    return buffer;
}

/*
================
WadReadAllocProgress

Reads a file in pieces of 256 KB, and tells progress_fn how far it is
================
*/
char *WadReadAllocProgress(int wad_nr, char *name, void (*progress_fn)())
{
    char *buffer;
    int len;
    int index;
    int offset;
    int sectors;
    int done;
    int readsector;
    int readsize;
    FATTABLE *fat;

    index = WadFindFile(wad_nr, name);
    if (index == -1) {
        scePrintf("WADREADALLOC - FILE NOT FOUND IN WAD : %s\n", name);
    }
    if (index == -2) {
        scePrintf("WADREADALLOC - DIRECTORY NOT FOUND IN WAD : %s\n", name);
    }
    if (index < 0) {
        return NULL;
    }

    fat = &wad_info[wad_nr].wadfat[index];
    len = fat->length;

    buffer = memalign(64, len);

    readsector = fat->sector;
    offset = 0;
    done = 0;
    while (!done) {
        sectors = 128;
        readsize = sectors * 2048;
        if (offset + readsize > len) {
            readsize = len - offset;
            done = 1;
        }

        FileSeek(wad_info[wad_nr].wadfile, readsector << 11, 0);
        FileRead(wad_info[wad_nr].wadfile, buffer + offset, readsize);
        readsector += sectors;
        offset += readsize;

        if (progress_fn) {
            progress_fn(offset);
        }
    }

    return buffer;
}

/*
================
WadPositionFile

Goes to the start of a file for WadReadFile. Returns its length
================
*/
int WadPositionFile(int wad_nr, char *name)
{
    int len;
    int index;
    FATTABLE *fat;

    if (g_bHasMini && wad_nr == 0) {
        int i;
        int j;
        char *pFile;

        pFile = strrchr(name, '/');

        if (++pFile != (char *) 1) {    // there was a slash
            for (i = 0; i < 8; i++) {
                if (g_pMiniWads[i]) {
                    for (j = 0; j < g_pMiniWads[i]->nFiles; j++) {
                        if (!strcasecmp(g_pMiniWads[i]->ppNames[j], pFile)) {
                            g_pMWadIdx = g_pMiniWads[i]->ppFiles[j];
                            return g_pMiniWads[i]->pSizes[j];
                        }
                    }
                }
            }
        }
    }

    index = WadFindFile(wad_nr, name);
    if (index == -1) {
        scePrintf("WADPOSITIONFILE - FILE NOT FOUND IN WAD : %s\n", name);
    }
    if (index == -2) {
        scePrintf("WADPOSITIONFILE - DIRECTORY NOT FOUND IN WAD : %s\n", name);
    }
    if (index < 0) {
        return 0;
    }

    fat = &wad_info[wad_nr].wadfat[index];
    len = fat->length;
    FileSeek(wad_info[wad_nr].wadfile, fat->sector << 11, 0);

    return len;
}

/*
================
WadFileLen
================
*/
int WadFileLen(int wad_nr, char *name)
{
    int len;
    int index;
    FATTABLE *fat;

    index = WadFindFile(wad_nr, name);
    if (index == -1) {
        scePrintf("WADFILELEN - FILE NOT FOUND IN WAD : %s\n", name);
    }
    if (index == -2) {
        scePrintf("WADFILELEN - DIRECTORY NOT FOUND IN WAD : %s\n", name);
    }
    if (index < 0) {
        return 0;
    }
    fat = &wad_info[wad_nr].wadfat[index];
    len = fat->length;
    return len;
}

/*
================
WadReadFile
================
*/
int WadReadFile(int wad_nr, char *buffer, int nrbytes)
{
    if (g_pMWadIdx && wad_nr == 0) {
        memcpy(buffer, g_pMWadIdx, nrbytes);
        g_pMWadIdx += nrbytes;
        return nrbytes;
    } else {
        return FileRead(wad_info[wad_nr].wadfile, buffer, nrbytes);
    }
}

/*
================
WadFindFirst
================
*/
int WadFindFirst(int wad_nr, char *name, FINDFILE *ff)
{
    int pos;
    int lastpos = 0;
    int i;
    int foundit;
    char dirname[24];
    char indexname[24];

    ff->pdir = 0;
    while ((pos = WadPos("/", name)) != 0) {
        memset(dirname, 0, sizeof(dirname));
        memcpy(dirname, name + lastpos, pos - lastpos);
        name[pos] = '*';
        lastpos = pos + 1;
        ff->p = wad_info[wad_nr].wadname;

        foundit = 0;
        for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, ff->p++) {
            if ((ff->p->dirnr & 0x8000) && (ff->p->dirnr & 0x7FFF) == ff->pdir) {
                memset(indexname, 0, sizeof(indexname));
                memcpy(indexname, ff->p->filename, sizeof(indexname));
                if (!strcasecmp(dirname, indexname)) {
                    ff->pdir = ff->p->fatentry;
                    foundit = 1;
                    break;
                }
            }
        }

        if (foundit == 0) {
            return 0;
        }
    }
    ff->p = wad_info[wad_nr].wadname;
    for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, ff->p++) {
        if ((ff->p->dirnr & 0x7FFF) == ff->pdir) {
            return 1;
        }
    }
    return 0;
}

/*
================
WadFindNext
================
*/
int WadFindNext(FINDFILE *ff)
{
    ff->p++;
    if ((ff->p->dirnr & 0x7FFF) != ff->pdir) {
        ff->p--;
        return 0;
    }
    return 1;
}

/*
================
WadFindPrev
================
*/
int WadFindPrev(int wad_nr, FINDFILE *ff)
{
    if (ff->p == wad_info[wad_nr].wadname) {
        return 0;
    }
    ff->p--;
    if ((ff->p->dirnr & 0x7FFF) != ff->pdir) {
        ff->p++;
        return 0;
    }
    return 1;
}

/*
================
DirectoryRead

Counts the entries of a directory. They follow one another in the index
================
*/
void DirectoryRead(int wad_nr, DIRECTORYINFO *directoryinfo, char *subdir)
{
    FINDFILE entry;
    char filename[100];

    directoryinfo->top = NULL;
    directoryinfo->entries = 0;

    sprintf(filename, "%s/", subdir);
    if (WadFindFirst(wad_nr, filename, &entry)) {
        directoryinfo->top = entry.p;
        if (!strncmp(entry.p->filename, "EMPTY_DIRECTORY", 15)) {
            return;
        }
        directoryinfo->entries = 1;
        while (WadFindNext(&entry)) {
            directoryinfo->entries++;
        }
    }
}

/*
================
DirectoryCount
================
*/
int DirectoryCount(DIRECTORYINFO *directoryinfo)
{
    return directoryinfo->entries;
}

/*
================
DirectoryItem
================
*/
void DirectoryItem(DIRECTORYINFO *directoryinfo, int index, char *outbuffer)
{
    memcpy(outbuffer, directoryinfo->top[index].filename, 24);
}

/*
================
DirectoryItemSize
================
*/
int DirectoryItemSize(DIRECTORYINFO *directoryinfo, int index)
{
    return directoryinfo->top[index].loadsize;
}

/*
================
DirectoryGetPath
================
*/
void DirectoryGetPath(int wad_nr, DIRECTORYINFO *directoryinfo, char *outbuffer)
{
    int parent;
    int i;
    int found;
    NAMETABLE *nt;
    char s[80];

    *outbuffer = '\0';
    if (!directoryinfo->top) {
        return;
    }
    parent = (short) (directoryinfo->top->dirnr & 0x7FFF);
    while (parent) {
        nt = wad_info[wad_nr].wadname;
        found = 0;
        for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, nt++) {
            if ((nt->dirnr & 0x8000) > 0 && nt->fatentry == parent) {
                parent = (short) (nt->dirnr & 0x7FFF);
                sprintf(s, "%s/%s", nt->filename, outbuffer);
                strcpy(outbuffer, s);
                found = 1;
                break;
            }
        }

        if (found == 0) {
            break;
        }
    }
}

/*
================
game_disc_in

Is the game's disc in the drive? Closes the tray, sets the drive up again and reads a test file
================
*/
int game_disc_in(void)
{
    int disk_type;
    char *text;
    int open;

    FileFlushCache();
    sceCdTrayReq(2, (unsigned int *) &open);
    if (open) {
        sceCdTrayReq(1, (unsigned int *) &open);
    }

    sceCdInit(0);

    disk_type = sceCdGetDiskType();
    switch (disk_type) {
    case 255:
        scePrintf("Disk Type= IllgalMedia\n");
        break;
    case 20:
        scePrintf("Disk Type= PlayStation2 DVD\n");
        break;
    case 18:
        scePrintf("Disk Type= PlayStation2 CD\n");
        break;
    case 19:
        scePrintf("Disk Type= PlayStation2 CD with CDDA\n");
        break;
    case 16:
        scePrintf("Disk Type= PlayStation CD\n");
        break;
    case 17:
        scePrintf("Disk Type= PlayStation CD with CDDA\n");
        break;
    case 254:
        scePrintf("Disk Type= DVD video\n");
        break;
    case 253:
        scePrintf("Disk Type= CD-DA\n");
        break;
    case 1:
        scePrintf("Working\n");
        break;
    case 0:
        scePrintf("Disk Type= No Disc\n");
        break;
    default:
        scePrintf("Disk Type= OTHER DISK\n");
        break;
    }

    if (disk_type == 20) {
        sceCdMmode(2);
    } else {
        sceCdMmode(1);
    }
    sceFsReset();
    sceCdDiskReady(0);

    text = WadReadAlloc(0, "ee/disc in.txt");

    if (!text) {
        return 0;
    } else if (strncmp(text, "here", 4)) {
        free(text);
        return 0;
    } else {
        free(text);
        return 1;
    }
}

/*
================
WadGetFileLoadSize

The memory that a file will need, as the index says
================
*/
int WadGetFileLoadSize(int wad_nr, char *name)
{
    int pos;
    int lastpos = 0;
    char dirname[24];
    short pdir;
    short found;
    int i;
    NAMETABLE *p;
    char indexname[24];

    pdir = 0;

    while ((pos = WadPos("/", name)) != 0) {
        name[pos] = '*';
        memset(dirname, 0, sizeof(dirname));
        memcpy(dirname, name + lastpos, pos - lastpos);
        lastpos = pos + 1;
        p = wad_info[wad_nr].wadname;
        found = 0;
        for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, p++) {
            if (p->dirnr == (short) (pdir | 0x8000)) {
                memset(indexname, 0, sizeof(indexname));
                memcpy(indexname, p->filename, sizeof(indexname));
                if (!strcasecmp(dirname, indexname)) {
                    pdir = p->fatentry;
                    found = 1;
                    break;
                }
            }
        }

        if (found == 0) {
            return -2;
        }
    }

    memset(dirname, 0, sizeof(dirname));
    memcpy(dirname, name + lastpos, strlen(name) - lastpos);
    p = wad_info[wad_nr].wadname;
    for (i = 0; i < wad_info[wad_nr].wadheader->nrnames; i++, p++) {
        if (p->dirnr == pdir) {
            memset(indexname, 0, sizeof(indexname));
            memcpy(indexname, p->filename, sizeof(indexname));
            if (!strcasecmp(dirname, indexname)) {
                while ((pos = WadPos("*", name)) != 0) {
                    name[pos] = '/';
                }
                return p->loadsize;
                break;
            }
        }
    }
    return -1;
}
