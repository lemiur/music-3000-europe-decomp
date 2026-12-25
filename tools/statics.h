// statics.h -- gives the statics of the debug info their addresses, in the copy of the executable that a tool has read into memory.
//
// SN's and Sony's later linkers put the address of a static variable into its debug record. This game's left many as the compiler wrote them: an
// offset into the data of the file (N_STSYM, N_LCSYM). The symbol table has each of them as a local symbol, NAME or NAME.12 for one inside a function.
// Files and symbols come in the same order, so the first record of a name belongs to its first symbol. tools/stabs.py does the same: change both.

#ifndef HH_STATICS_H
#define HH_STATICS_H

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    uint32_t value;                                          // of a record: the offset; of a symbol: the address
    uint8_t *at;                                             // the record's value
    int kind, file;                                          // kind: 0 with an initial value, 1 without
} StaticItem;

static uint32_t st_get(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24;
}

static int st_same(const char *record, const char *symbol)   // "last_pad:V1" and "last_pad" or "last_pad.123"
{
    size_t n = strcspn(record, ":");
    if (strncmp(record, symbol, n)) {
        return 0;
    }
    if (symbol[n] == '.' && isdigit((unsigned char) symbol[n + 1])) {
        for (n++; isdigit((unsigned char) symbol[n]); n++) {
        }
    }
    return !symbol[n];
}

static int st_order(const void *a, const void *b)
{
    const StaticItem *x = a, *y = b;
    return x->value < y->value ? -1 : x->value > y->value;
}

// 1 when every record has got its address, or none needed one. Else 0, and nothing is certain.
static __attribute__((unused)) int place_statics(uint8_t *d, size_t size)
{
    if (size < 52 || st_get(d + 16) << 16 != 2u << 16) {     // a program, not an object file
        return 1;
    }
    uint32_t head = st_get(d + 32), num = d[48] | d[49] << 8, strx = d[50] | d[51] << 8, names = st_get(d + head + 40 * strx + 16), lowest = 0xFFFFFFFF;
    const uint8_t *debug = NULL, *symtab = NULL;
    for (uint32_t i = 0; i < num; i++) {
        const uint8_t *s = d + head + 40 * i;
        debug = !strcmp((char *) d + names + st_get(s), ".mdebug") ? s : debug;
        symtab = st_get(s + 4) == 2 ? s : symtab;
        lowest = st_get(s + 8) & 2 && st_get(s + 12) < lowest ? st_get(s + 12) : lowest;
    }
    if (!debug || !symtab || d[st_get(debug + 16)] != 9 || d[st_get(debug + 16) + 1] != 0x70) {
        return 1;
    }
    uint8_t *h = d + st_get(debug + 16) + 4;
    uint32_t syms = st_get(h + 32), strs = st_get(h + 56), nfile = st_get(h + 68), files = st_get(h + 72);
    uint32_t nsym = st_get(symtab + 20) / 16, text = st_get(d + head + 40 * st_get(symtab + 24) + 16);
    int n = 0, nlocal = 0, good = 1;
    StaticItem *item = NULL, *local = malloc((nsym + 1) * sizeof *local);
    for (uint32_t i = 0; local && i < nsym; i++) {
        const uint8_t *p = d + st_get(symtab + 16) + 16 * i;
        uint32_t a = st_get(p + 4);
        if (p[12] >> 4 || a < lowest) {
            continue;
        }
        for (uint32_t k = 0; k < num; k++) {
            const uint8_t *s = d + head + 40 * k;
            if ((st_get(s + 8) & 6) == 2 && a >= st_get(s + 12) && a - st_get(s + 12) < st_get(s + 20)) {        // data, constants included
                local[nlocal++] = (StaticItem) {(char *) d + text + st_get(p), a, NULL, st_get(s + 4) == 8, 0};
                break;
            }
        }
    }
    qsort(local, (size_t) nlocal, sizeof *local, st_order);
    for (uint32_t i = 0; local && i < nfile; i++) {
        const uint8_t *fd = d + files + 72 * i;
        uint32_t base = st_get(fd + 8), first = st_get(fd + 16), count = st_get(fd + 20);
        for (uint32_t j = 0; j < count; j++) {
            uint8_t *r = d + syms + 12 * (first + j);
            uint32_t index = st_get(r + 8) >> 12, code = index & 0xFF;
            if ((index & 0xFFF00) == 0x8F300 && (code == 0x26 || code == 0x28) && st_get(r) != 0xFFFFFFFF) {
                if (!(n & (n - 1))) {
                    item = realloc(item, (size_t) (n ? 2 * n : 1) * sizeof *item);
                }
                item[n++] = (StaticItem) {(char *) d + strs + base + st_get(r), st_get(r + 4), r + 4, code == 0x28, (int) i};
            }
        }
    }
    for (int i = 0; i < n; i++) {                            // those with an address have their symbol
        for (int k = 0; item[i].value >= lowest && k < nlocal; k++) {
            if (local[k].value == item[i].value && st_same(item[i].name, local[k].name)) {
                local[k].name = "";
            }
        }
    }
    for (int i = 0; i < n; i++) {
        int k = 0;
        while (item[i].value < lowest && k < nlocal && !(local[k].kind == item[i].kind && st_same(item[i].name, local[k].name))) {
            k++;
        }
        if (item[i].value < lowest && k < nlocal) {
            local[k].name = "";
            for (int b = 0; b < 4; b++) {
                item[i].at[b] = (uint8_t) (local[k].value >> 8 * b);
            }
        }
        good &= item[i].value >= lowest || k < nlocal;
    }
    free(item);
    free(local);
    return good;
}

#endif
