// carry.c -- put functions of a finished project into our drafts
//
//   carry FINISHED DRAFT OUT [-skip FILE] [-only FILE]
//
// FINISHED is the source folder of a sibling game that is done (../hard-hitter-decomp/src), DRAFT a folder that `draft all -o`
// (or an earlier carry) wrote (src/ and map.txt), and OUT gets the same files, in which each function that FINISHED also has stands as it does there,
// with the comment above it. OUT/map.txt says for every function: file, first line, last line, name, and where it was taken from
// ("-": still the draft; what an earlier carry took keeps its origin). Functions named in the skip file keep their draft; with -only, only the named ones are taken.
//
// A name proves nothing: tools/carry.sh compiles the result and keeps what has the bytes of this game. What the comments say is
// about the other game, so read them before a function goes to src/.

#include <dirent.h>
#include <sys/stat.h>

#include "elf.h"

typedef struct {
    char **line;
    int n;
} Text;

typedef struct {
    const char *name, *file;                                 // file: its path under FINISHED
    const Text *text;
    int from, to;                                            // lines, counted from 0, with the comment above; to is the brace
} Function;

typedef struct {
    char **name;
    int n;
} Names;

static Function *found;
static int nfound;

static char *format(const char *fmt, ...)
{
    char buf[2000];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0 || n >= (int) sizeof buf) {
        die("a path is too long");
    }
    char *p = xalloc(n + 1);
    memcpy(p, buf, n + 1);
    return p;
}

static Text read_lines(const char *path)
{
    size_t size;
    char *data = read_file(path, &size);
    if (!data) {
        die("can't read %s", path);
    }
    int n = 1;
    for (char *p = data; *p; p++) {
        n += *p == '\n';
    }
    Text t = {xalloc(n * sizeof *t.line), 0};
    for (char *p = data; *p;) {
        char *end = strchr(p, '\n');
        t.line[t.n++] = p;
        if (!end) {
            break;
        }
        *end = 0;
        if (end > p && end[-1] == '\r') {
            end[-1] = 0;
        }
        p = end + 1;
    }
    return t;
}

// One name on each line; what follows it is ignored. No file: no names
static Names read_names(const char *path)
{
    Names names = {NULL, 0};
    if (path) {
        Text t = read_lines(path);
        names.name = t.line;
        for (int i = 0; i < t.n; i++) {
            char *p = t.line[i] + strspn(t.line[i], " \t");
            p[strcspn(p, " \t")] = 0;
            if (*p) {
                names.name[names.n++] = p;
            }
        }
    }
    return names;
}

static int has(const Names *names, const char *name)
{
    for (int i = 0; i < names->n; i++) {
        if (!strcmp(names->name[i], name)) {
            return 1;
        }
    }
    return 0;
}

static int is_name(char c)
{
    return c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// The name that a function's head defines: what stands in front of its first bracket. NULL for anything else
static char *head_name(const char *line)
{
    const char *open = strchr(line, '(');
    if (!open || !is_name(line[0]) || strchr(line, '=') || !strncmp(line, "typedef", 7)) {
        return NULL;
    }
    const char *end = open;
    while (end > line && end[-1] == ' ') {
        end--;
    }
    const char *p = end;
    while (p > line && is_name(p[-1])) {
        p--;
    }
    return p > line && p < end ? format("%.*s", (int) (end - p), p) : NULL;
}

// The functions of one file. Our layout has the brace that opens and the one that closes a function alone in column 0
static void find_functions(const char *top, const char *file)
{
    Text *t = xalloc(sizeof *t);
    *t = read_lines(format("%s/%s", top, file));
    for (int i = 0; i < t->n; i++) {
        char *name = head_name(t->line[i]);
        if (!name) {
            continue;
        }
        int brace = i + 1;
        while (brace < t->n && t->line[brace][0] == ' ') {    // a head of several lines
            brace++;
        }
        if (brace >= t->n || strcmp(t->line[brace], "{")) {
            continue;
        }
        int to = brace;
        while (to < t->n && strcmp(t->line[to], "}")) {
            to++;
        }
        if (to == t->n) {
            die("%s:%d: %s has no end", file, i + 1, name);
        }
        int from = i;
        while (from > 0 && !strncmp(t->line[from - 1], "//", 2)) {
            from--;
        }
        if (from > 0 && !strcmp(t->line[from - 1], "*/")) {
            for (from--; from > 0 && strncmp(t->line[from], "/*", 2); from--) {
            }
        }
        found = realloc(found, (nfound + 1) * sizeof *found);
        if (!found) {
            die("out of memory");
        }
        found[nfound++] = (Function) {name, file, t, from, to};
        i = to;
    }
}

static void walk(const char *top, const char *sub)
{
    DIR *dir = opendir(format("%s/%s", top, sub));
    if (!dir) {
        die("no folder %s/%s", top, sub);
    }
    for (struct dirent *e; (e = readdir(dir));) {
        const char *path = *sub ? format("%s/%s", sub, e->d_name) : format("%s", e->d_name);
        size_t n = strlen(path);
        struct stat st;
        if (e->d_name[0] == '.' || stat(format("%s/%s", top, path), &st)) {
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            walk(top, path);
        } else if (n > 2 && !strcmp(path + n - 2, ".c")) {
            find_functions(top, path);
        }
    }
    closedir(dir);
}

// The function of that name: the one in a file of the same path if there are several, NULL if that doesn't settle it
static const Function *lookup(const char *name, const char *file)
{
    const Function *any = NULL;
    int n = 0;
    for (int i = 0; i < nfound; i++) {
        if (!strcmp(found[i].name, name)) {
            if (!strcmp(found[i].file, file)) {
                return &found[i];
            }
            any = &found[i];
            n++;
        }
    }
    return n == 1 ? any : NULL;
}

static FILE *create(const char *path)
{
    for (char *p = format("%s", path), *slash = p; (slash = strchr(slash + 1, '/'));) {
        *slash = 0;
        mkdir(p, 0777);
        *slash = '/';
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        die("can't write %s", path);
    }
    return f;
}

int main(int argc, char **argv)
{
    const char *folder[3], *skip_file = NULL, *only_file = NULL;
    int nfolder = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-skip") && i + 1 < argc) {
            skip_file = argv[++i];
        } else if (!strcmp(argv[i], "-only") && i + 1 < argc) {
            only_file = argv[++i];
        } else if (argv[i][0] != '-' && nfolder < 3) {
            folder[nfolder++] = argv[i];
        } else {
            nfolder = 4;
        }
    }
    if (nfolder != 3) {
        die("carry FINISHED DRAFT OUT [-skip FILE] [-only FILE]");
    }
    Names skip = read_names(skip_file), only = read_names(only_file);
    walk(folder[0], "");

    // map.txt has the functions of a file together and in order: file, first line, last line, name
    Text map = read_lines(format("%s/map.txt", folder[1]));
    FILE *out_map = create(format("%s/map.txt", folder[2])), *out = NULL;
    const char *file = "";
    Text draft = {NULL, 0};
    int done = 0, written = 0, functions = 0, carried = 0;
    for (int i = 0; i <= map.n; i++) {
        char *field[5] = {"", "", "", "", "-"};
        if (i < map.n) {
            char *p = map.line[i];
            for (int k = 0; k < 5 && p; k++) {
                field[k] = strsep(&p, "\t");
            }
        }
        if (strcmp(field[0], file)) {
            for (; out && done < draft.n; done++) {
                fprintf(out, "%s\n", draft.line[done]);
            }
            if (out && fclose(out)) {
                die("can't write %s", file);
            }
            out = NULL;
            file = field[0];
            if (*file) {
                draft = read_lines(format("%s/src/%s", folder[1], file));
                out = create(format("%s/src/%s", folder[2], file));
                done = written = 0;
            }
        }
        if (!*field[0]) {
            continue;
        }
        int from = atoi(field[1]) - 1, to = atoi(field[2]);  // from 0, and behind the last line
        const char *name = field[3];
        if (from < done || to <= from || to > draft.n || strcmp(draft.line[to - 1], "}")) {
            die("%s/map.txt, line %d: %s doesn't end there; draft again", folder[1], i + 1, name);
        }
        for (; done < from; done++, written++) {
            fprintf(out, "%s\n", draft.line[done]);
        }
        const Function *f = has(&skip, name) || (only_file && !has(&only, name)) ? NULL : lookup(name, file);
        const Text *text = f ? f->text : &draft;
        int a = f ? f->from : from, b = f ? f->to + 1 : to;
        for (int k = a; k < b; k++) {
            fprintf(out, "%s\n", text->line[k]);
        }
        fprintf(out_map, "%s\t%d\t%d\t%s\t%s\n", file, written + 1, written + b - a, name, f ? format("%s/%s:%d", folder[0], f->file, f->from + 1) : field[4]);
        written += b - a;
        done = to;
        functions++;
        carried += f != NULL;
    }
    if (fclose(out_map)) {
        die("can't write map.txt");
    }
    printf("%d functions there; %d of our %d taken from there\n", nfound, carried, functions);
    return 0;
}
