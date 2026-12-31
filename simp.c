/*
* author: Jason Heflinger
* description: Simple glsl import/export system
*/
#define VERSION 1
#define MAJOR_RELEASE 1
#define MINOR_RELEASE 0

#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <stdint.h>
#include <ctype.h>
#include <stdarg.h>

#define print(...) {printf(__VA_ARGS__);printf("\n");}
#define crash(...) {printf("\033[31m[ERROR]\033[0m "); print(__VA_ARGS__);exit(1);}
#define warn(...) {printf("\033[33m[WARNING]\033[0m "); print(__VA_ARGS__);}
#define PATHLEN 4096

typedef void (*FileHandler)(const char*);

#ifdef __linux__
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/time.h>

    #define cwd(buffer) getcwd(buffer, sizeof(buffer))
    #define makedir(dir) (!mkdir(dir, 0755))

    int dexists(const char* dir) {
        struct stat statbuf;
        if (stat(dir, &statbuf) != 0) {
            return 0;
        }
        return S_ISDIR(statbuf.st_mode);
    }

    int fexists(const char* file) {
        struct stat statbuf;
        if (stat(file, &statbuf) != 0) {
            return 0;
        }
        return !S_ISDIR(statbuf.st_mode);
    }

    void walkdir(const char* path, FileHandler func) {
        DIR *dir = opendir(path);
        if (!dir) {
            crash("Unable to open directory \"%s\"", path);
        }
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            char full_path[PATH_MAX];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            struct stat statbuf;
            if (stat(full_path, &statbuf) != 0) {
                crash("Stat call failed");
            }
            if (S_ISDIR(statbuf.st_mode)) {
                func(full_path);
                walkdir(full_path, func);
            }
        }
        closedir(dir);
    }

    void walkfiles(const char* path, FileHandler func) {
        DIR *dir = opendir(path);
        if (!dir) {
            crash("Unable to open directory \"%s\"", path);
        }
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            char full_path[PATH_MAX];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            struct stat statbuf;
            if (stat(full_path, &statbuf) != 0) {
                crash("Stat call failed");
            }
            if (!S_ISDIR(statbuf.st_mode)) {
                func(full_path);
            } else {
                walkfiles(full_path, func);
            }
        }
        closedir(dir);
    }

    uint64_t mtime() {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec) / 1000;
    }
#elif __WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOGDICAPMASKS     // CC_*, LC_*, PC_*, CP_*, TC_*, RC_
    #define NOVIRTUALKEYCODES // VK_*
    #define NOWINMESSAGES     // WM_*, EM_*, LB_*, CB_*
    #define NOWINSTYLES       // WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
    #define NOSYSMETRICS      // SM_*
    #define NOMENUS           // MF_*
    #define NOICONS           // IDI_*
    #define NOKEYSTATES       // MK_*
    #define NOSYSCOMMANDS     // SC_*
    #define NORASTEROPS       // Binary and Tertiary raster ops
    #define NOSHOWWINDOW      // SW_*
    #define OEMRESOURCE       // OEM Resource values
    #define NOATOM            // Atom Manager routines
    #define NOCLIPBOARD       // Clipboard routines
    #define NOCOLOR           // Screen colors
    #define NOCTLMGR          // Control and Dialog routines
    #define NODRAWTEXT        // DrawText() and DT_*
    #define NOGDI             // All GDI defines and routines
    #define NOKERNEL          // All KERNEL defines and routines
    #define NOUSER            // All USER defines and routines
    #define NOMB              // MB_* and MessageBox()
    #define NOMEMMGR          // GMEM_*, LMEM_*, GHND, LHND, associated routines
    #define NOMETAFILE        // typedef METAFILEPICT
    #define NOMSG             // typedef MSG and associated routines
    #define NOOPENFILE        // OpenFile(), OemToAnsi, AnsiToOem, and OF_*
    #define NOSCROLL          // SB_* and scrolling routines
    #define NOSERVICE         // All Service Controller routines, SERVICE_ equates, etc.
    #define NOSOUND           // Sound driver routines
    #define NOTEXTMETRIC      // typedef TEXTMETRIC and associated routines
    #define NOWH              // SetWindowsHook and WH_*
    #define NOWINOFFSETS      // GWL_*, GCL_*, associated routines
    #define NOCOMM            // COMM driver routines
    #define NOKANJI           // Kanji support stuff.
    #define NOHELP            // Help engine interface.
    #define NOPROFILER        // Profiler interface.
    #define NODEFERWINDOWPOS  // DeferWindowPos routines
    #define NOMCX             // Modem Configuration Extensions

    #include <direct.h>
    #include <windows.h>

    #define cwd(buffer) _getcwd(buffer, sizeof(buffer))
    #define makedir(dir) (!_mkdir(dir))

    int dexists(const char* dir) {
        struct _stat statbuf;
        if (_stat(dir, &statbuf) != 0) {
            return 0;
        }
        return (statbuf.st_mode & _S_IFDIR) != 0;
    }

    int fexists(const char* file) {
        struct _stat statbuf;
        if (_stat(file, &statbuf) != 0) {
            return 0;
        }
        return (statbuf.st_mode & _S_IFDIR) == 0;
    }

    void walkdir(const char* path, FileHandler func) {
        char search_path[MAX_PATH];
        snprintf(search_path, MAX_PATH, "%s/*", path);
        WIN32_FIND_DATAA find_data;
        HANDLE hFind = FindFirstFileA(search_path, &find_data);
        if (hFind == INVALID_HANDLE_VALUE) {
            crash("Unable to open directory \"%s\"", path);
        }
        do {
            const char *name = find_data.cFileName;
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
            char full_path[MAX_PATH];
            snprintf(full_path, MAX_PATH, "%s/%s", path, name);
            if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                func(full_path);
                walkdir(full_path, func);
            }
        } while (FindNextFileA(hFind, &find_data) != 0);
        FindClose(hFind);
    }

    void walkfiles(const char* path, FileHandler func) {
        char search_path[MAX_PATH];
        snprintf(search_path, MAX_PATH, "%s/*", path);
        WIN32_FIND_DATAA find_data;
        HANDLE hFind = FindFirstFileA(search_path, &find_data);
        if (hFind == INVALID_HANDLE_VALUE) {
            crash("Unable to open directory \"%s\"", path);
        }
        do {
            const char *name = find_data.cFileName;
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
            char full_path[MAX_PATH];
            snprintf(full_path, MAX_PATH, "%s/%s", path, name);
            if (!(find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                func(full_path);
            } else {
                walkfiles(full_path, func);
            }
        } while (FindNextFileA(hFind, &find_data) != 0);
        FindClose(hFind);
    }

    uint64_t mtime() {
        return (uint64_t)GetTickCount64();
    }
#elif __APPLE__
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/time.h>
    #include <pthread.h>
    #include <limits.h>

    #define cwd(buffer) getcwd(buffer, sizeof(buffer))
    #define makedir(dir) (!mkdir(dir, 0755))

    int dexists(const char* dir) {
        struct stat statbuf;
        if (stat(dir, &statbuf) != 0) {
            return 0;
        }
        return S_ISDIR(statbuf.st_mode);
    }

    int fexists(const char* file) {
        struct stat statbuf;
        if (stat(file, &statbuf) != 0) {
            return 0;
        }
        return !S_ISDIR(statbuf.st_mode);
    }

    void walkdir(const char* path, FileHandler func) {
        DIR *dir = opendir(path);
        if (!dir) {
            crash("Unable to open directory \"%s\"", path);
        }
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            char full_path[PATH_MAX];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            struct stat statbuf;
            if (stat(full_path, &statbuf) != 0) {
                crash("Stat call failed");
            }
            if (S_ISDIR(statbuf.st_mode)) {
                func(full_path);
                walkdir(full_path, func);
            }
        }
        closedir(dir);
    }

    void walkfiles(const char* path, FileHandler func) {
        DIR *dir = opendir(path);
        if (!dir) {
            crash("Unable to open directory \"%s\"", path);
        }
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
            char full_path[PATH_MAX];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            struct stat statbuf;
            if (stat(full_path, &statbuf) != 0) {
                crash("Stat call failed");
            }
            if (!S_ISDIR(statbuf.st_mode)) {
                func(full_path);
            } else {
                walkfiles(full_path, func);
            }
        }
        closedir(dir);
    }

    uint64_t mtime() {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        return (uint64_t)(tv.tv_sec) * 1000 + (tv.tv_usec) / 1000;
    }
#else
    #error "Unsupported operating system detected!"
#endif

typedef struct {
    char name[PATHLEN];
    char* content;
    size_t size;
    size_t ptr;
} Import;

typedef struct {
    Import* import;
    void* next;
} ImportList;

char s_cpudir[PATHLEN * 2] = { 0 };
size_t s_start_time = 0;
char s_cwd[PATHLEN] = { 0 };
char s_inpdir[PATHLEN * 2] = { 0 };
char s_outdir[PATHLEN * 2] = { 0 };
size_t s_importcount = 0;
size_t s_injectcount = 0;
ImportList* s_imports = NULL;

#define GS_NAME 128
#define GS_DIMS 4
#define GS_PREFIX "GPU"
#define GS_PREFIX_UPPER "GPU"
#define GS_HEADER "gpustructs.h"

static void gs_fail(const char* file, int line, const char* fmt, ...) {
    va_list args;
    printf("\033[31m[ERROR]\033[0m ");
    if (file) printf("%s:%d: ", file, line);
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\n");
    exit(1);
}

static void* gs_grow(void* p, int* cap, int need, size_t elem) {
    if (need <= *cap) return p;
    int c = *cap ? *cap : 16;
    while (c < need) c *= 2;
    p = realloc(p, (size_t)c * elem);
    if (!p) gs_fail(NULL, 0, "Out of memory");
    *cap = c;
    return p;
}

static int gs_round_up(int v, int a) { return (v + a - 1) / a * a; }

typedef enum { GS_IDENT, GS_NUMBER, GS_PUNCT, GS_END } GsTokenKind;

typedef struct {
    GsTokenKind kind;
    char text[GS_NAME];
    int line;
    const char* file;
} GsToken;

typedef struct {
    GsToken* t;
    int n;
    int cap;
} GsTokens;

static GsTokens gs_toks;

static void gs_push(GsTokens* list, GsTokenKind kind, const char* s, size_t len, int line, const char* file) {
    list->t = gs_grow(list->t, &list->cap, list->n + 1, sizeof(GsToken));
    GsToken* t = &list->t[list->n++];
    if (len >= GS_NAME) len = GS_NAME - 1;
    t->kind = kind;
    memcpy(t->text, s, len);
    t->text[len] = '\0';
    t->line = line;
    t->file = file;
}

static void gs_tokenize(const char* s, size_t n, int line, const char* file, GsTokens* out) {
    size_t i = 0;
    while (i < n) {
        char c = s[i];
        if (c == '\n') { line++; i++; continue; }
        if (isspace((unsigned char)c)) { i++; continue; }
        size_t start = i;
        GsTokenKind kind;
        if (isalpha((unsigned char)c) || c == '_') {
            while (i < n && (isalnum((unsigned char)s[i]) || s[i] == '_')) i++;
            kind = GS_IDENT;
        } else if (isdigit((unsigned char)c) || (c == '.' && i + 1 < n && isdigit((unsigned char)s[i + 1]))) {
            int hex = c == '0' && i + 1 < n && (s[i + 1] == 'x' || s[i + 1] == 'X');
            while (i < n && (isalnum((unsigned char)s[i]) || s[i] == '.' ||
                   (!hex && (s[i] == '+' || s[i] == '-') && (s[i - 1] == 'e' || s[i - 1] == 'E')))) i++;
            kind = GS_NUMBER;
        } else {
            if (i + 1 < n && ((c == '<' && s[i + 1] == '<') || (c == '>' && s[i + 1] == '>'))) i += 2;
            else i++;
            kind = GS_PUNCT;
        }
        gs_push(out, kind, s + start, i - start, line, file);
    }
}

typedef enum { GS_FLOAT, GS_INT, GS_UINT, GS_BOOL, GS_DOUBLE } GsBase;

typedef struct {
    int is_float;
    int is_unsigned;
    double f;
    int64_t i;
} GsValue;

typedef struct {
    char name[GS_NAME];
    const char* file;
    int line;
    char* text; // #define: the replacement text
    int tstart, tcount; // const declaration: its initializer's tokens in gs_toks
    int is_define;
    GsBase base; // const declaration: its type
    int state; // 0 not evaluated, 1 being evaluated, 2 numeric, 3 not a numeric constant
    GsValue value;
    char literal[GS_NAME]; // spelling of a single float literal, so PI keeps all its digits
} GsConstant;

static GsConstant* gs_consts;
static int gs_nconsts, gs_constcap;

static GsConstant* gs_find_const(const char* name) {
    for (int i = 0; i < gs_nconsts; i++) if (strcmp(gs_consts[i].name, name) == 0) return &gs_consts[i];
    return NULL;
}

static GsConstant* gs_new_const(const char* name, const char* file, int line) {
    if (gs_find_const(name)) return NULL; // the first definition wins
    gs_consts = gs_grow(gs_consts, &gs_constcap, gs_nconsts + 1, sizeof(GsConstant));
    GsConstant* c = &gs_consts[gs_nconsts++];
    memset(c, 0, sizeof(*c));
    snprintf(c->name, GS_NAME, "%s", name);
    c->file = file;
    c->line = line;
    return c;
}

static int gs_const_value(GsConstant* c, GsValue* out);

typedef struct {
    GsToken* t;
    int n;
    int pos;
    int ok;
} GsExpr;

static GsValue gs_expr(GsExpr* e, int min_prec);

static GsValue gs_int(int64_t v, int is_unsigned) {
    GsValue r = { 0, is_unsigned, 0.0, is_unsigned ? (int64_t)(uint32_t)v : (int64_t)(int32_t)v };
    r.f = (double)r.i;
    return r;
}

static GsValue gs_float(double v) {
    GsValue r = { 1, 0, v, (int64_t)v };
    return r;
}

static int gs_at(GsExpr* e, const char* p) {
    return e->pos < e->n && e->t[e->pos].kind == GS_PUNCT && strcmp(e->t[e->pos].text, p) == 0;
}

static GsValue gs_number(GsExpr* e, const char* s) {
    int hex = s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
    int is_float = !hex && (strchr(s, '.') || strchr(s, 'e') || strchr(s, 'E'));
    int is_unsigned = 0;
    char buf[GS_NAME];
    snprintf(buf, sizeof(buf), "%s", s);
    size_t l = strlen(buf);
    while (l > 0) {
        char c = buf[l - 1];
        if (c == 'u' || c == 'U') is_unsigned = 1;
        else if (!hex && (c == 'f' || c == 'F')) is_float = 1;
        else if (!hex && (c == 'l' || c == 'L')) { /* lf suffix */ }
        else break;
        buf[--l] = '\0';
    }
    char* end;
    if (is_float) {
        double v = strtod(buf, &end);
        if (*end) e->ok = 0;
        return gs_float(v);
    }
    unsigned long long v = strtoull(buf, &end, 0);
    if (*end) e->ok = 0;
    if (v > 0x7FFFFFFFull) is_unsigned = 1;
    return gs_int((int64_t)v, is_unsigned);
}

static GsValue gs_primary(GsExpr* e) {
    if (e->pos >= e->n) { e->ok = 0; return gs_int(0, 0); }
    GsToken* t = &e->t[e->pos];
    if (gs_at(e, "(")) {
        e->pos++;
        GsValue v = gs_expr(e, 0);
        if (!gs_at(e, ")")) e->ok = 0; else e->pos++;
        return v;
    }
    if (t->kind == GS_NUMBER) { e->pos++; return gs_number(e, t->text); }
    if (t->kind == GS_IDENT) {
        e->pos++;
        if (!strcmp(t->text, "uint") || !strcmp(t->text, "int") || !strcmp(t->text, "float") || !strcmp(t->text, "double")) {
            if (!gs_at(e, "(")) { e->ok = 0; return gs_int(0, 0); }
            e->pos++;
            GsValue v = gs_expr(e, 0);
            if (!gs_at(e, ")")) e->ok = 0; else e->pos++;
            if (t->text[0] == 'u') return gs_int(v.is_float ? (int64_t)v.f : v.i, 1);
            if (t->text[0] == 'i') return gs_int(v.is_float ? (int64_t)v.f : v.i, 0);
            return gs_float(v.is_float ? v.f : (double)v.i);
        }
        GsConstant* c = gs_find_const(t->text);
        GsValue v;
        if (!c || !gs_const_value(c, &v)) { e->ok = 0; return gs_int(0, 0); }
        return v;
    }
    e->ok = 0;
    return gs_int(0, 0);
}

static GsValue gs_unary(GsExpr* e) {
    if (gs_at(e, "-")) {
        e->pos++;
        GsValue v = gs_unary(e);
        return v.is_float ? gs_float(-v.f) : gs_int(-v.i, v.is_unsigned);
    }
    if (gs_at(e, "+")) { e->pos++; return gs_unary(e); }
    if (gs_at(e, "~")) {
        e->pos++;
        GsValue v = gs_unary(e);
        if (v.is_float) e->ok = 0;
        return gs_int(~v.i, v.is_unsigned);
    }
    return gs_primary(e);
}

static int gs_precedence(const char* op) {
    if (!strcmp(op, "*") || !strcmp(op, "/") || !strcmp(op, "%")) return 5;
    if (!strcmp(op, "+") || !strcmp(op, "-")) return 4;
    if (!strcmp(op, "<<") || !strcmp(op, ">>")) return 3;
    if (!strcmp(op, "&")) return 2;
    if (!strcmp(op, "^")) return 1;
    if (!strcmp(op, "|")) return 0;
    return -1;
}

static GsValue gs_apply(GsExpr* e, const char* op, GsValue a, GsValue b) {
    if (a.is_float || b.is_float) {
        double x = a.is_float ? a.f : (double)a.i, y = b.is_float ? b.f : (double)b.i;
        if (!strcmp(op, "*")) return gs_float(x * y);
        if (!strcmp(op, "/")) return gs_float(x / y);
        if (!strcmp(op, "+")) return gs_float(x + y);
        if (!strcmp(op, "-")) return gs_float(x - y);
        e->ok = 0;
        return gs_float(0.0);
    }
    int u = a.is_unsigned || b.is_unsigned;
    int64_t x = a.i, y = b.i, r = 0;
    if (!strcmp(op, "*")) r = x * y;
    else if (!strcmp(op, "/") || !strcmp(op, "%")) {
        if (y == 0) { e->ok = 0; return gs_int(0, u); }
        if (u) r = op[0] == '/' ? (int64_t)((uint32_t)x / (uint32_t)y) : (int64_t)((uint32_t)x % (uint32_t)y);
        else r = op[0] == '/' ? x / y : x % y;
    }
    else if (!strcmp(op, "+")) r = x + y;
    else if (!strcmp(op, "-")) r = x - y;
    else if (!strcmp(op, "<<")) r = (int64_t)((uint64_t)x << (y & 31));
    else if (!strcmp(op, ">>")) r = u ? (int64_t)((uint32_t)x >> (y & 31)) : (int64_t)((int32_t)x >> (y & 31));
    else if (!strcmp(op, "&")) r = x & y;
    else if (!strcmp(op, "^")) r = x ^ y;
    else if (!strcmp(op, "|")) r = x | y;
    else e->ok = 0;
    return gs_int(r, u);
}

static GsValue gs_expr(GsExpr* e, int min_prec) {
    GsValue lhs = gs_unary(e);
    while (e->pos < e->n && e->t[e->pos].kind == GS_PUNCT) {
        int p = gs_precedence(e->t[e->pos].text);
        if (p < min_prec) break;
        char op[GS_NAME];
        snprintf(op, sizeof(op), "%s", e->t[e->pos].text);
        e->pos++;
        GsValue rhs = gs_expr(e, p + 1);
        lhs = gs_apply(e, op, lhs, rhs);
    }
    return lhs;
}

static int gs_eval(GsToken* t, int n, GsValue* out) {
    if (n <= 0) return 0;
    GsExpr e = { t, n, 0, 1 };
    *out = gs_expr(&e, 0);
    return e.ok && e.pos == n;
}

static int gs_const_value(GsConstant* c, GsValue* out) {
    if (c->state == 2) { *out = c->value; return 1; }
    if (c->state != 0) return 0; // not numeric, or defined in terms of itself
    c->state = 1;
    GsTokens local = { 0 };
    GsToken* t;
    int n;
    if (c->is_define) {
        gs_tokenize(c->text, strlen(c->text), c->line, c->file, &local);
        t = local.t;
        n = local.n;
    } else {
        t = &gs_toks.t[c->tstart];
        n = c->tcount;
    }
    GsValue v;
    int ok = gs_eval(t, n, &v);
    if (ok && !c->is_define) { // a const takes its declared type
        if (c->base == GS_FLOAT || c->base == GS_DOUBLE) { if (!v.is_float) v = gs_float((double)v.i); }
        else v = gs_int(v.is_float ? (int64_t)v.f : v.i, c->base == GS_UINT);
    }
    if (ok && n == 1 && t[0].kind == GS_NUMBER && v.is_float) snprintf(c->literal, GS_NAME, "%s", t[0].text);
    free(local.t);
    c->state = ok ? 2 : 3;
    c->value = v;
    *out = v;
    return ok;
}

static void gs_strip_comments(char* s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '/' && i + 1 < n && s[i + 1] == '/') {
            while (i < n && s[i] != '\n') s[i++] = ' ';
        } else if (s[i] == '/' && i + 1 < n && s[i + 1] == '*') {
            s[i] = s[i + 1] = ' ';
            i += 2;
            while (i < n && !(s[i] == '*' && i + 1 < n && s[i + 1] == '/')) { if (s[i] != '\n') s[i] = ' '; i++; }
            if (i < n) { s[i] = ' '; if (i + 1 < n) s[i + 1] = ' '; i++; }
        }
    }
}

static void gs_preprocess(char* s, size_t n, const char* file) {
    int line = 1;
    size_t i = 0;
    int continued = 0;
    while (i < n) {
        size_t start = i;
        while (i < n && s[i] != '\n') i++;
        size_t end = i; // [start, end) is one line
        size_t last = end;
        while (last > start && (s[last - 1] == '\r' || s[last - 1] == ' ' || s[last - 1] == '\t')) last--;
        size_t p = start;
        while (p < end && (s[p] == ' ' || s[p] == '\t')) p++;
        int directive = continued || (p < end && s[p] == '#');
        if (directive && !continued) {
            size_t q = p + 1;
            while (q < end && (s[q] == ' ' || s[q] == '\t')) q++;
            if (end - q > 6 && !strncmp(s + q, "define", 6) && (s[q + 6] == ' ' || s[q + 6] == '\t')) {
                q += 6;
                while (q < end && (s[q] == ' ' || s[q] == '\t')) q++;
                char name[GS_NAME];
                size_t k = 0;
                while (q < end && (isalnum((unsigned char)s[q]) || s[q] == '_') && k < GS_NAME - 1) name[k++] = s[q++];
                name[k] = '\0';
                int function_like = q < end && s[q] == '(';
                int has_continuation = last > start && s[last - 1] == '\\';
                if (k > 0 && !function_like && !has_continuation) {
                    GsConstant* c = gs_new_const(name, file, line);
                    if (c) {
                        size_t len = last - q;
                        c->is_define = 1;
                        c->text = calloc(len + 1, 1);
                        memcpy(c->text, s + q, len);
                    }
                }
            }
        }
        continued = directive && last > start && s[last - 1] == '\\';
        if (directive) for (size_t x = start; x < end; x++) s[x] = ' ';
        if (i < n) i++;
        line++;
    }
}

typedef enum { GS_STD430 = 0, GS_STD140 = 1 } GsLayout;

#define GS_USE_STD140 1
#define GS_USE_STD430 2
#define GS_USE_DEFAULT 4 // imported without a layout qualifier

typedef struct {
    char glsl[GS_NAME]; // type name as written in GLSL
    int is_struct;
    int struct_index; // into gs_types once resolved
    GsBase base;
    int columns; // matrix columns, 1 for scalars and vectors
    int rows; // vector size, 1 for scalars
} GsType;

typedef struct {
    char name[GS_NAME];
    GsType type;
    int ndims;
    int dims[GS_DIMS]; // 0: runtime sized
    int dim_start[GS_DIMS], dim_count[GS_DIMS]; // size expressions in gs_toks
    const char* file;
    int line;
} GsMember;

typedef enum { GS_KIND_STRUCT, GS_KIND_BUFFER, GS_KIND_UNIFORM } GsKind;

typedef struct {
    char name[GS_NAME];
    char export_name[GS_NAME]; // the export the declaration lives in
    GsKind kind;
    GsMember* members;
    int nmembers, cap;
    const char* file;
    int line;
    int layout_use; // GS_USE_STD140/GS_USE_STD430 from a layout() written on the block itself, 0 if none
    int dead; // a repeated struct definition
    int emitted[2];
    int cache_align[2], cache_size[2], busy[2];
} GsTypeDef;

static GsTypeDef* gs_types;
static int gs_ntypes, gs_typecap;

typedef struct {
    int align;
    int size; // size of the value (arrays: all elements)
    int stride; // stride of one element in an array
} GsInfo;

static int gs_builtin(const char* s, GsType* t) {
    memset(t, 0, sizeof(*t));
    snprintf(t->glsl, GS_NAME, "%s", s);
    t->columns = 1;
    t->rows = 1;
    if (!strcmp(s, "float")) { t->base = GS_FLOAT; return 1; }
    if (!strcmp(s, "int")) { t->base = GS_INT; return 1; }
    if (!strcmp(s, "uint")) { t->base = GS_UINT; return 1; }
    if (!strcmp(s, "bool")) { t->base = GS_BOOL; return 1; }
    if (!strcmp(s, "double")) { t->base = GS_DOUBLE; return 1; }
    const char* p = s;
    GsBase base = GS_FLOAT;
    if (*p == 'i') { base = GS_INT; p++; }
    else if (*p == 'u') { base = GS_UINT; p++; }
    else if (*p == 'b') { base = GS_BOOL; p++; }
    else if (*p == 'd') { base = GS_DOUBLE; p++; }
    if (!strncmp(p, "vec", 3) && p[3] >= '2' && p[3] <= '4' && p[4] == '\0') {
        t->base = base;
        t->rows = p[3] - '0';
        return 1;
    }
    if ((base == GS_FLOAT || base == GS_DOUBLE) && !strncmp(p, "mat", 3) && p[3] >= '2' && p[3] <= '4') {
        t->base = base;
        t->columns = p[3] - '0';
        if (p[4] == '\0') { t->rows = t->columns; return 1; }
        if (p[4] == 'x' && p[5] >= '2' && p[5] <= '4' && p[6] == '\0') { t->rows = p[5] - '0'; return 1; }
    }
    return 0;
}

static int gs_scalar_size(GsBase b) { return b == GS_DOUBLE ? 8 : 4; }
static int gs_vector_align(GsBase b, int n) { int s = gs_scalar_size(b); return n == 1 ? s : (n == 2 ? 2 * s : 4 * s); }
static int gs_vector_size(GsBase b, int n) { return n * gs_scalar_size(b); }

static GsInfo gs_struct_info(int index, GsLayout layout);

// a matrix is an array of column vectors: the column stride in the given layout
static int gs_column_stride(const GsType* t, GsLayout layout) {
    int a = gs_vector_align(t->base, t->rows);
    if (layout == GS_STD140) a = gs_round_up(a, 16);
    return gs_round_up(gs_vector_size(t->base, t->rows), a);
}

static GsInfo gs_type_info(const GsType* t, GsLayout layout) {
    GsInfo r;
    if (t->is_struct) {
        r = gs_struct_info(t->struct_index, layout);
    } else if (t->columns > 1) {
        r.align = gs_vector_align(t->base, t->rows);
        if (layout == GS_STD140) r.align = gs_round_up(r.align, 16);
        r.size = gs_column_stride(t, layout) * t->columns;
    } else {
        r.align = gs_vector_align(t->base, t->rows);
        r.size = gs_vector_size(t->base, t->rows);
    }
    r.stride = gs_round_up(r.size, layout == GS_STD140 ? gs_round_up(r.align, 16) : r.align);
    return r;
}

static GsInfo gs_member_info(const GsMember* m, GsLayout layout) {
    GsInfo e = gs_type_info(&m->type, layout);
    if (m->ndims == 0) return e;
    GsInfo r;
    r.align = layout == GS_STD140 ? gs_round_up(e.align, 16) : e.align;
    r.size = e.stride;
    for (int d = 0; d < m->ndims; d++) r.size *= m->dims[d];
    r.stride = e.stride;
    return r;
}

static GsInfo gs_members_info(const GsMember* members, int n, GsLayout layout) {
    int offset = 0, align = 1;
    for (int i = 0; i < n; i++) {
        GsInfo m = gs_member_info(&members[i], layout);
        offset = gs_round_up(offset, m.align) + m.size;
        if (m.align > align) align = m.align;
    }
    if (layout == GS_STD140) align = gs_round_up(align, 16);
    GsInfo r = { align, gs_round_up(offset, align), 0 };
    r.stride = r.size;
    return r;
}

static GsInfo gs_struct_info(int index, GsLayout layout) {
    GsTypeDef* td = &gs_types[index];
    if (!td->cache_align[layout]) {
        if (td->busy[layout]) gs_fail(td->file, td->line, "struct %s contains itself", td->name);
        td->busy[layout] = 1;
        GsInfo r = gs_members_info(td->members, td->nmembers, layout);
        td->busy[layout] = 0;
        td->cache_align[layout] = r.align;
        td->cache_size[layout] = r.size;
    }
    GsInfo r = { td->cache_align[layout], td->cache_size[layout], td->cache_size[layout] };
    return r;
}

static int gs_pos;
static char gs_export[GS_NAME];

static GsToken* gs_peek(int ahead) { return &gs_toks.t[gs_pos + ahead]; }
static int gs_is_punct(GsToken* t, const char* p) { return t->kind == GS_PUNCT && !strcmp(t->text, p); }
static int gs_is_ident(GsToken* t, const char* s) { return t->kind == GS_IDENT && !strcmp(t->text, s); }

static int gs_qualifier(const char* s) {
    static const char* q[] = { "highp", "mediump", "lowp", "readonly", "writeonly", "coherent", "volatile",
                               "restrict", "flat", "smooth", "noperspective", "precise", "invariant", "const", NULL };
    for (int i = 0; q[i]; i++) if (!strcmp(s, q[i])) return 1;
    return 0;
}

static void gs_skip_layout(void) {
    if (!gs_is_ident(gs_peek(0), "layout") || !gs_is_punct(gs_peek(1), "(")) return;
    gs_pos++;
    int depth = 0;
    do {
        if (gs_is_punct(gs_peek(0), "(")) depth++;
        else if (gs_is_punct(gs_peek(0), ")")) depth--;
        gs_pos++;
    } while (depth > 0 && gs_peek(0)->kind != GS_END);
}

static GsTypeDef* gs_new_type(const char* name, GsKind kind, const char* file, int line) {
    gs_types = gs_grow(gs_types, &gs_typecap, gs_ntypes + 1, sizeof(GsTypeDef));
    GsTypeDef* td = &gs_types[gs_ntypes++];
    memset(td, 0, sizeof(*td));
    snprintf(td->name, GS_NAME, "%s", name);
    snprintf(td->export_name, GS_NAME, "%s", gs_export);
    td->kind = kind;
    td->file = file;
    td->line = line;
    return td;
}

static void gs_parse_dims(GsMember* m, const char* owner) {
    while (gs_is_punct(gs_peek(0), "[")) {
        gs_pos++;
        int start = gs_pos, depth = 1;
        while (gs_peek(0)->kind != GS_END) {
            if (gs_is_punct(gs_peek(0), "[")) depth++;
            else if (gs_is_punct(gs_peek(0), "]") && --depth == 0) break;
            gs_pos++;
        }
        if (gs_peek(0)->kind == GS_END) gs_fail(m->file, m->line, "unterminated array size in %s", owner);
        if (m->ndims >= GS_DIMS) gs_fail(m->file, m->line, "too many array dimensions in %s.%s", owner, m->name);
        m->dim_start[m->ndims] = start;
        m->dim_count[m->ndims] = gs_pos - start;
        m->ndims++;
        gs_pos++; // ]
    }
}

static void gs_parse_body(GsTypeDef* td) {
    while (!gs_is_punct(gs_peek(0), "}")) {
        if (gs_peek(0)->kind == GS_END) gs_fail(td->file, td->line, "unterminated body of %s", td->name);
        gs_skip_layout();
        while (gs_peek(0)->kind == GS_IDENT && gs_qualifier(gs_peek(0)->text)) gs_pos++;
        GsToken* type = gs_peek(0);
        if (type->kind != GS_IDENT) gs_fail(type->file, type->line, "expected a member type in %s, found \"%s\"", td->name, type->text);
        gs_pos++;
        GsType tr;
        if (!gs_builtin(type->text, &tr)) { // a struct, resolved once every file is read
            memset(&tr, 0, sizeof(tr));
            snprintf(tr.glsl, GS_NAME, "%s", type->text);
            tr.is_struct = 1;
            tr.struct_index = -1;
        }
        for (;;) { // one or more declarators: "vec3 a, b[2];"
            GsToken* name = gs_peek(0);
            if (name->kind != GS_IDENT) gs_fail(name->file, name->line, "expected a member name in %s", td->name);
            td->members = gs_grow(td->members, &td->cap, td->nmembers + 1, sizeof(GsMember));
            GsMember* m = &td->members[td->nmembers++];
            memset(m, 0, sizeof(*m));
            snprintf(m->name, GS_NAME, "%s", name->text);
            m->type = tr;
            m->file = name->file;
            m->line = name->line;
            gs_pos++;
            gs_parse_dims(m, td->name);
            if (gs_is_punct(gs_peek(0), ",")) { gs_pos++; continue; }
            if (gs_is_punct(gs_peek(0), ";")) { gs_pos++; break; }
            gs_fail(gs_peek(0)->file, gs_peek(0)->line, "expected ',' or ';' after %s.%s", td->name, m->name);
        }
    }
    gs_pos++; // }
}

static void gs_parse_file(void) {
    int depth = 0;
    int pending_layout = 0; // a layout() seen right before what comes next
    gs_export[0] = '\0';
    while (gs_peek(0)->kind != GS_END) {
        GsToken* t = gs_peek(0);
        if (gs_is_ident(t, "layout") && gs_is_punct(gs_peek(1), "(")) {
            pending_layout = 0;
            gs_pos += 2;
            for (int level = 1; gs_peek(0)->kind != GS_END && level > 0; gs_pos++) {
                GsToken* q = gs_peek(0);
                if (gs_is_punct(q, "(")) level++;
                else if (gs_is_punct(q, ")")) level--;
                else if (gs_is_ident(q, "std140")) pending_layout = GS_USE_STD140;
                else if (gs_is_ident(q, "std430") || gs_is_ident(q, "push_constant")) pending_layout = GS_USE_STD430;
            }
            continue;
        }
        if (t->kind == GS_IDENT && gs_qualifier(t->text) && strcmp(t->text, "const")) { gs_pos++; continue; } // readonly etc. keep the layout pending
        int is_struct = gs_is_ident(t, "struct"), is_uniform = gs_is_ident(t, "uniform"), is_buffer = gs_is_ident(t, "buffer");
        if ((is_struct || is_uniform || is_buffer) && gs_peek(1)->kind == GS_IDENT && gs_is_punct(gs_peek(2), "{")) {
            GsTypeDef* td = gs_new_type(gs_peek(1)->text, is_struct ? GS_KIND_STRUCT : (is_buffer ? GS_KIND_BUFFER : GS_KIND_UNIFORM), t->file, t->line);
            td->layout_use = is_struct ? 0 : pending_layout;
            pending_layout = 0;
            gs_pos += 3;
            gs_parse_body(td);
            continue;
        }
        // a scalar constant at the top level of an export: "const uint NAME = expr;"
        GsType ct;
        if (depth == 1 && gs_is_ident(t, "const") && gs_peek(1)->kind == GS_IDENT && gs_builtin(gs_peek(1)->text, &ct) &&
            ct.columns == 1 && ct.rows == 1 && gs_peek(2)->kind == GS_IDENT && gs_is_punct(gs_peek(3), "=")) {
            GsConstant* c = gs_new_const(gs_peek(2)->text, t->file, t->line);
            gs_pos += 4;
            int start = gs_pos;
            while (gs_peek(0)->kind != GS_END && !gs_is_punct(gs_peek(0), ";")) gs_pos++;
            if (c) {
                c->base = ct.base;
                c->tstart = start;
                c->tcount = gs_pos - start;
            }
            continue;
        }
        pending_layout = 0;
        if (depth == 0 && gs_is_ident(t, "export") && gs_peek(1)->kind == GS_IDENT && gs_is_punct(gs_peek(2), "{"))
            snprintf(gs_export, GS_NAME, "%s", gs_peek(1)->text);
        if (gs_is_punct(t, "{")) depth++;
        else if (gs_is_punct(t, "}") && --depth == 0) gs_export[0] = '\0';
        gs_pos++;
    }
}

static int gs_find_struct(const char* name) {
    for (int i = 0; i < gs_ntypes; i++)
        if (gs_types[i].kind == GS_KIND_STRUCT && !gs_types[i].dead && !strcmp(gs_types[i].name, name)) return i;
    return -1;
}

static int gs_same_members(GsTypeDef* a, GsTypeDef* b) {
    if (a->nmembers != b->nmembers) return 0;
    for (int i = 0; i < a->nmembers; i++) {
        GsMember* x = &a->members[i];
        GsMember* y = &b->members[i];
        if (strcmp(x->name, y->name) || strcmp(x->type.glsl, y->type.glsl) || x->ndims != y->ndims) return 0;
        for (int d = 0; d < x->ndims; d++) if (x->dims[d] != y->dims[d]) return 0;
    }
    return 1;
}

static void gs_resolve(void) {
    for (int i = 0; i < gs_ntypes; i++) {
        GsTypeDef* td = &gs_types[i];
        for (int j = 0; j < td->nmembers; j++) {
            GsMember* m = &td->members[j];
            for (int d = 0; d < m->ndims; d++) {
                if (m->dim_count[d] == 0) {
                    if (td->kind != GS_KIND_BUFFER || d != 0 || j != td->nmembers - 1)
                        gs_fail(m->file, m->line, "%s.%s: only the last member of a buffer block can be runtime sized", td->name, m->name);
                    m->dims[d] = 0;
                    continue;
                }
                GsValue v;
                if (!gs_eval(&gs_toks.t[m->dim_start[d]], m->dim_count[d], &v) || v.is_float || v.i <= 0)
                    gs_fail(m->file, m->line, "cannot evaluate the array size of %s.%s (is the constant defined?)", td->name, m->name);
                m->dims[d] = (int)v.i;
            }
        }
    }
    for (int i = 0; i < gs_ntypes; i++) { // the same struct in several suites must agree with itself
        if (gs_types[i].kind != GS_KIND_STRUCT || gs_types[i].dead) continue;
        for (int j = i + 1; j < gs_ntypes; j++) {
            if (gs_types[j].kind != GS_KIND_STRUCT || gs_types[j].dead || strcmp(gs_types[i].name, gs_types[j].name)) continue;
            if (!gs_same_members(&gs_types[i], &gs_types[j]))
                gs_fail(gs_types[j].file, gs_types[j].line, "struct %s is redefined with different members (first defined at %s:%d)",
                        gs_types[j].name, gs_types[i].file, gs_types[i].line);
            gs_types[j].dead = 1;
        }
    }
    for (int i = 0; i < gs_ntypes; i++) { // remaining repeats would make the C names clash
        if (gs_types[i].dead) continue;
        for (int j = i + 1; j < gs_ntypes; j++) {
            if (gs_types[j].dead || strcmp(gs_types[i].name, gs_types[j].name)) continue;
            gs_fail(gs_types[j].file, gs_types[j].line, "%s is declared twice (also at %s:%d), the C names would clash",
                    gs_types[j].name, gs_types[i].file, gs_types[i].line);
        }
    }
    for (int i = 0; i < gs_ntypes; i++) {
        GsTypeDef* td = &gs_types[i];
        if (td->dead) continue;
        for (int j = 0; j < td->nmembers; j++) {
            GsMember* m = &td->members[j];
            if (!m->type.is_struct) continue;
            m->type.struct_index = gs_find_struct(m->type.glsl);
            if (m->type.struct_index < 0)
                gs_fail(m->file, m->line, "unknown type \"%s\" in %s (opaque types like samplers have no CPU layout)", m->type.glsl, td->name);
        }
    }
}

typedef struct {
    char export_name[GS_NAME];
    int uses;
} GsUse;

static GsUse* gs_uses;
static int gs_nuses, gs_usecap;

static int gs_has_word(const char* s, size_t n, const char* word) {
    size_t w = strlen(word);
    for (size_t i = 0; i + w <= n; i++) {
        if (memcmp(s + i, word, w)) continue;
        int before = i == 0 || !(isalnum((unsigned char)s[i - 1]) || s[i - 1] == '_');
        int after = i + w == n || !(isalnum((unsigned char)s[i + w]) || s[i + w] == '_');
        if (before && after) return 1;
    }
    return 0;
}

void gs_note_import(const char* text) {
    char line[PATHLEN * 2];
    snprintf(line, sizeof(line), "%s", text);
    char* comment = strstr(line, "//");
    if (comment) *comment = '\0';
    char* imp = strstr(line, "#import ");
    if (!imp) return;
    char name[GS_NAME];
    size_t k = 0;
    for (char* p = imp + 8; (isalnum((unsigned char)*p) || *p == '_') && k < GS_NAME - 1; p++) name[k++] = *p;
    name[k] = '\0';
    if (k == 0) return;
    size_t prefix = (size_t)(imp - line);
    int use = GS_USE_DEFAULT;
    if (gs_has_word(line, prefix, "std140")) use = GS_USE_STD140;
    else if (gs_has_word(line, prefix, "std430") || gs_has_word(line, prefix, "push_constant")) use = GS_USE_STD430;
    for (int i = 0; i < gs_nuses; i++) {
        if (strcmp(gs_uses[i].export_name, name)) continue;
        gs_uses[i].uses |= use;
        return;
    }
    gs_uses = gs_grow(gs_uses, &gs_usecap, gs_nuses + 1, sizeof(GsUse));
    snprintf(gs_uses[gs_nuses].export_name, GS_NAME, "%s", name);
    gs_uses[gs_nuses++].uses = use;
}

static int gs_block_layouts(GsTypeDef* td) {
    if (td->layout_use) return td->layout_use; // written on the block itself
    int def = td->kind == GS_KIND_UNIFORM ? GS_USE_STD140 : GS_USE_STD430;
    int uses = 0;
    for (int i = 0; i < gs_nuses; i++) if (!strcmp(gs_uses[i].export_name, td->export_name)) uses = gs_uses[i].uses;
    if (uses == 0) return def; // never imported
    int r = uses & (GS_USE_STD140 | GS_USE_STD430);
    if (uses & GS_USE_DEFAULT) r |= def;
    if (r == (GS_USE_STD140 | GS_USE_STD430)) { // both: one version is enough when the layouts agree
        int a = 0, b = 0, same = 1;
        for (int i = 0; i < td->nmembers && same; i++) {
            GsInfo x = gs_member_info(&td->members[i], GS_STD140), y = gs_member_info(&td->members[i], GS_STD430);
            a = gs_round_up(a, x.align);
            b = gs_round_up(b, y.align);
            same = a == b && x.size == y.size && x.stride == y.stride;
            a += x.size;
            b += y.size;
        }
        if (same) r = def;
    }
    return r;
}

static char* gs_out;
static int gs_outn, gs_outcap;

static void gs_print(const char* fmt, ...) {
    va_list args, copy;
    va_start(args, fmt);
    va_copy(copy, args);
    int need = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    gs_out = gs_grow(gs_out, &gs_outcap, gs_outn + need + 1, 1);
    vsnprintf(gs_out + gs_outn, (size_t)need + 1, fmt, args);
    gs_outn += need;
    va_end(args);
}

static char gs_wrappers[256][GS_NAME * 2];
static int gs_nwrappers;

static const char* gs_c_scalar(GsBase b) {
    switch (b) {
        case GS_FLOAT: return "float";
        case GS_INT: return "int32_t";
        case GS_UINT: return "uint32_t";
        case GS_BOOL: return "uint32_t";
        case GS_DOUBLE: return "double";
    }
    return "float";
}

static const char* gs_member_name(const char* name, char* buf, size_t n) {
    static const char* kw[] = { "auto", "char", "register", "signed", "unsigned", "short", "long", "extern", "static",
                                "typedef", "union", "enum", "goto", "sizeof", "restrict", "inline", "volatile",
                                "alignas", "alignof", "_Bool", "_Alignas", "_Alignof", "_Atomic", "_Complex",
                                "_Generic", "_Noreturn", "_Static_assert", "_Thread_local", "bool", "true", "false",
                                "offsetof", NULL };
    for (int i = 0; kw[i]; i++) if (!strcmp(name, kw[i])) { snprintf(buf, n, "%s_", name); return buf; }
    return name;
}

static const char* gs_macro_names[] = { "near", "far", "min", "max", "interface", "small", "pascal", "cdecl", "IN",
                                        "OUT", "OPTIONAL", "CONST", "VOID", "TRUE", "FALSE", "minor", "major", NULL };

static void gs_struct_name(char* out, size_t n, int index, GsLayout layout) {
    snprintf(out, n, GS_PREFIX "%s%s", gs_types[index].name, layout == GS_STD140 ? "_std140" : "");
}

static void gs_builtin_c(const GsType* t, GsLayout layout, char* type, size_t tn, char* suffix, size_t sn) {
    snprintf(type, tn, "%s", gs_c_scalar(t->base));
    if (t->columns > 1) snprintf(suffix, sn, "[%d][%d]", t->columns, gs_column_stride(t, layout) / gs_scalar_size(t->base));
    else if (t->rows > 1) snprintf(suffix, sn, "[%d]", t->rows);
    else suffix[0] = '\0';
}

static void gs_wrapper_name(const GsType* t, int stride, char* out, size_t n) {
    snprintf(out, n, GS_PREFIX "%s_stride%d", t->glsl, stride);
}

static void gs_emit_wrapper(const GsType* t, GsLayout layout, int stride) {
    char name[GS_NAME * 2];
    gs_wrapper_name(t, stride, name, sizeof(name));
    for (int i = 0; i < gs_nwrappers; i++) if (!strcmp(gs_wrappers[i], name)) return;
    if (gs_nwrappers >= 256) gs_fail(NULL, 0, "too many padded array element types");
    snprintf(gs_wrappers[gs_nwrappers++], sizeof(gs_wrappers[0]), "%s", name);
    char type[64], suffix[32];
    gs_builtin_c(t, layout, type, sizeof(type), suffix, sizeof(suffix));
    gs_print("// one %s array element, padded to the GPU's %d byte array stride\n", t->glsl, stride);
    gs_print("typedef struct { alignas(%d) %s v%s; } %s;\n", stride >= 16 ? 16 : stride, type, suffix, name);
    gs_print("_Static_assert(sizeof(%s) == %d, \"%s: stride\");\n\n", name, stride, name);
}

static void gs_emit_struct(int index, GsLayout layout);

static void gs_emit_dependencies(const GsMember* members, int n, GsLayout layout) {
    for (int i = 0; i < n; i++) {
        const GsMember* m = &members[i];
        if (m->type.is_struct) { gs_emit_struct(m->type.struct_index, layout); continue; }
        if (m->ndims == 0) continue;
        GsInfo e = gs_type_info(&m->type, layout);
        if (e.stride != e.size) gs_emit_wrapper(&m->type, layout, e.stride);
    }
}

static void gs_emit_members(GsTypeDef* td, GsLayout layout, const char* cname) {
    int offset = 0;
    int nasserts = 0;
    char (*asserts)[GS_NAME * 4] = calloc((size_t)td->nmembers + 1, sizeof(*asserts));
    for (int i = 0; i < td->nmembers; i++) {
        GsMember* m = &td->members[i];
        GsInfo mi = gs_member_info(m, layout);
        GsInfo e = gs_type_info(&m->type, layout);
        offset = gs_round_up(offset, mi.align);
        int a = mi.align;
        if (i == 0 && layout == GS_STD140 && a < 16) a = 16; // std140 structs are 16 byte aligned
        char type[GS_NAME * 2], suffix[64] = "", dims[64] = "";
        if (m->type.is_struct) gs_struct_name(type, sizeof(type), m->type.struct_index, layout);
        else if (m->ndims > 0 && e.stride != e.size) gs_wrapper_name(&m->type, e.stride, type, sizeof(type));
        else gs_builtin_c(&m->type, layout, type, sizeof(type), suffix, sizeof(suffix));
        for (int d = 0; d < m->ndims; d++) {
            char one[16];
            if (m->dims[d] == 0) snprintf(one, sizeof(one), "[]");
            else snprintf(one, sizeof(one), "[%d]", m->dims[d]);
            strcat(dims, one);
        }
        char renamed[GS_NAME + 2];
        const char* mname = gs_member_name(m->name, renamed, sizeof(renamed));
        gs_print("    alignas(%d) %s %s%s%s; // %s%s, offset %d\n", a, type, mname, dims, suffix, m->type.glsl, dims, offset);
        snprintf(asserts[nasserts++], sizeof(asserts[0]), "_Static_assert(offsetof(%s, %s) == %d, \"%s.%s\");", cname, mname, offset, cname, mname);
        offset += mi.size;
    }
    GsInfo total = gs_members_info(td->members, td->nmembers, layout);
    gs_print("} %s;\n", cname);
    for (int i = 0; i < nasserts; i++) gs_print("%s\n", asserts[i]);
    GsMember* last = td->nmembers ? &td->members[td->nmembers - 1] : NULL;
    if (!(last && last->ndims > 0 && last->dims[0] == 0)) gs_print("_Static_assert(sizeof(%s) == %d, \"%s: size\");\n", cname, total.size, cname);
    gs_print("\n");
    free(asserts);
}

static void gs_emit_struct(int index, GsLayout layout) {
    GsTypeDef* td = &gs_types[index];
    if (td->emitted[layout]) return;
    td->emitted[layout] = 1;
    gs_emit_dependencies(td->members, td->nmembers, layout);
    char cname[GS_NAME * 2];
    gs_struct_name(cname, sizeof(cname), index, layout);
    GsInfo info = gs_struct_info(index, layout);
    gs_print("// struct %s (%s): %d bytes, aligned to %d\n", td->name, layout == GS_STD140 ? "std140" : "std430", info.size, info.align);
    gs_print("typedef struct %s {\n", cname);
    gs_emit_members(td, layout, cname);
}

static void gs_emit_block(GsTypeDef* td, GsLayout layout, const char* suffix) {
    const char* layout_name = layout == GS_STD140 ? "std140" : "std430";
    if (td->nmembers == 1 && td->members[0].ndims > 0 && td->members[0].dims[0] == 0) {
        // a buffer that is only a runtime array: its element type is all the CPU needs
        GsMember* m = &td->members[0];
        GsMember element = *m;
        element.ndims--;
        memmove(element.dims, element.dims + 1, sizeof(int) * (size_t)element.ndims);
        gs_emit_dependencies(&element, 1, layout);
        int stride = element.ndims == 0 ? gs_type_info(&m->type, layout).stride : gs_member_info(&element, layout).size;
        char type[GS_NAME * 2], csuffix[32] = "", dims[64] = "";
        GsInfo e = gs_type_info(&m->type, layout);
        if (m->type.is_struct) gs_struct_name(type, sizeof(type), m->type.struct_index, layout);
        else if (element.ndims > 0 && e.stride != e.size) gs_wrapper_name(&m->type, e.stride, type, sizeof(type));
        else gs_builtin_c(&m->type, layout, type, sizeof(type), csuffix, sizeof(csuffix));
        for (int d = 0; d < element.ndims; d++) {
            char one[16];
            snprintf(one, sizeof(one), "[%d]", element.dims[d]);
            strcat(dims, one);
        }
        gs_print("// buffer %s (%s): runtime array %s of %s%s%s, %d byte stride\n\n", td->name, layout_name, m->name, type, dims, csuffix, stride);
        return;
    }
    gs_emit_dependencies(td->members, td->nmembers, layout);
    char cname[GS_NAME * 2];
    snprintf(cname, sizeof(cname), GS_PREFIX "%s%s", td->name, suffix);
    gs_print("// %s block %s (%s%s)\n", td->kind == GS_KIND_UNIFORM ? "uniform" : "buffer", td->name, layout_name,
             td->kind == GS_KIND_UNIFORM && layout == GS_STD430 ? ", push constant" : "");
    gs_print("typedef struct %s {\n", cname);
    gs_emit_members(td, layout, cname);
}

static void gs_emit_constants(void) {
    gs_print("// constants\n");
    for (int i = 0; i < gs_nconsts; i++) {
        GsConstant* c = &gs_consts[i];
        GsValue v;
        if (!gs_const_value(c, &v)) continue; // not a number (a vec3, a function-like expression, ...)
        gs_print("#define " GS_PREFIX_UPPER "_%s ", c->name);
        if (v.is_float) {
            char num[GS_NAME];
            if (c->literal[0]) snprintf(num, sizeof(num), "%s", c->literal);
            else snprintf(num, sizeof(num), "%.9g", v.f);
            size_t len = strlen(num);
            while (len && (num[len - 1] == 'f' || num[len - 1] == 'F' || num[len - 1] == 'l' || num[len - 1] == 'L')) num[--len] = '\0';
            if (!strchr(num, '.') && !strchr(num, 'e') && !strchr(num, 'E') && !strstr(num, "inf") && !strstr(num, "nan")) strcat(num, ".0");
            gs_print(num[0] == '-' ? "(%sf)\n" : "%sf\n", num);
        } else if (v.is_unsigned) {
            uint32_t u = (uint32_t)v.i;
            gs_print(u > 0xFFFFu ? "0x%08Xu\n" : "%uu\n", u);
        } else {
            int32_t s = (int32_t)v.i;
            gs_print(s < 0 ? "(%d)\n" : "%d\n", s);
        }
    }
    gs_print("\n");
}

static char** gs_files;
static int gs_nfiles, gs_filecap;

static void gs_collect(const char* file) {
    size_t len = strlen(file);
    if (len < 7 || strcmp(file + len - 7, ".import") != 0) return;
    gs_files = gs_grow(gs_files, &gs_filecap, gs_nfiles + 1, sizeof(char*));
    gs_files[gs_nfiles] = calloc(len + 1, 1);
    memcpy(gs_files[gs_nfiles++], file, len);
}

static int gs_compare_paths(const void* a, const void* b) { return strcmp(*(char* const*)a, *(char* const*)b); }

static char* gs_read(const char* path, size_t* size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = calloc((size_t)(n > 0 ? n : 0) + 1, 1);
    size_t got = n > 0 ? fread(buf, 1, (size_t)n, f) : 0;
    fclose(f);
    *size = got;
    return buf;
}

static const char* gs_display(const char* file) {
    size_t n = strlen(s_inpdir);
    if (!strncmp(file, s_inpdir, n) && (file[n] == '/' || file[n] == '\\')) return file + n + 1;
    return file;
}

void generatestructs() {
    walkfiles(s_inpdir, gs_collect);
    qsort(gs_files, (size_t)gs_nfiles, sizeof(char*), gs_compare_paths); // stable output whatever the directory order

    for (int f = 0; f < gs_nfiles; f++) { // defines and tokens of every file first, so files can use each other's
        size_t size;
        char* src = gs_read(gs_files[f], &size);
        if (!src) crash("Failed to open file \"%s\"", gs_files[f]);
        const char* name = gs_display(gs_files[f]);
        gs_strip_comments(src, size);
        gs_preprocess(src, size, name);
        gs_tokenize(src, size, 1, name, &gs_toks);
        for (int k = 0; k < 4; k++) gs_push(&gs_toks, GS_END, "", 0, -1, name); // lookahead never leaves the file
        free(src);
    }
    gs_pos = 0;
    for (int f = 0; f < gs_nfiles; f++) {
        gs_parse_file();
        while (gs_pos < gs_toks.n && gs_peek(0)->kind == GS_END) gs_pos++;
    }
    gs_resolve();

    gs_print("// generated by simp from the .import files of the shader directory - do not edit, rerun simp instead\n");
    gs_print("// structs and buffer blocks use std430, uniform blocks std140, push constants std430. Every member is aligned like\n");
    gs_print("// on the GPU and the static asserts check each offset, so these types can be uploaded and read back as they are.\n");
    gs_print("// matCxR members are float[C][padded rows] (the GPU pads each column), vec3 arrays use padded elements.\n");
    gs_print("// sources:");
    for (int f = 0; f < gs_nfiles; f++) gs_print(" %s", gs_display(gs_files[f]));
    gs_print("\n#ifndef SIMP_GPUSTRUCTS_H\n#define SIMP_GPUSTRUCTS_H\n\n");
    gs_print("#include <stddef.h>\n#include <stdint.h>\n#include <stdalign.h>\n\n");
    gs_emit_constants();
    int guarded[32], nguarded = 0;
    for (int k = 0; gs_macro_names[k] && nguarded < 32; k++) {
        int used = 0;
        for (int i = 0; i < gs_ntypes && !used; i++)
            for (int j = 0; j < gs_types[i].nmembers && !used; j++) used = !gs_types[i].dead && !strcmp(gs_types[i].members[j].name, gs_macro_names[k]);
        if (!used) continue;
        guarded[nguarded++] = k;
        gs_print("#pragma push_macro(\"%s\")\n#undef %s\n", gs_macro_names[k], gs_macro_names[k]);
    }
    if (nguarded) gs_print("\n");
    int nstructs = 0, nblocks = 0;
    for (int i = 0; i < gs_ntypes; i++) {
        GsTypeDef* td = &gs_types[i];
        if (td->dead) continue;
        if (td->kind == GS_KIND_STRUCT) { gs_emit_struct(i, GS_STD430); nstructs++; continue; }
        nblocks++;
        int layouts = gs_block_layouts(td);
        int both = layouts == (GS_USE_STD140 | GS_USE_STD430);
        if (layouts & GS_USE_STD140) gs_emit_block(td, GS_STD140, both && td->kind != GS_KIND_UNIFORM ? "_std140" : "");
        if (layouts & GS_USE_STD430) gs_emit_block(td, GS_STD430, both && td->kind == GS_KIND_UNIFORM ? "_std430" : "");
    }
    for (int k = 0; k < nguarded; k++) gs_print("#pragma pop_macro(\"%s\")\n", gs_macro_names[guarded[k]]);
    if (nguarded) gs_print("\n");
    gs_print("#endif\n");

    // only touch the header when it changes, so builds that depend on it don't rebuild for nothing
    char path[PATHLEN * 2 + 32];
    snprintf(path, sizeof(path), "%s/" GS_HEADER, s_cpudir);
    size_t oldsize = 0;
    char* old = gs_read(path, &oldsize);
    int same = old && oldsize == (size_t)gs_outn && memcmp(old, gs_out, oldsize) == 0;
    free(old);
    if (!same) {
        FILE* dst = fopen(path, "wb");
        if (!dst) crash("Failed to open destination file \"%s\"", path);
        if (fwrite(gs_out, 1, (size_t)gs_outn, dst) != (size_t)gs_outn) {
            fclose(dst);
            crash("Critical write error while writing to destination file \"%s\"", path);
        }
        fclose(dst);
    }
    print("Generated %d struct%s and %d block%s into \"%s\"%s", nstructs, nstructs != 1 ? "s" : "", nblocks,
          nblocks != 1 ? "s" : "", path, same ? " (unchanged)" : "");

    for (int i = 0; i < gs_ntypes; i++) free(gs_types[i].members);
    for (int i = 0; i < gs_nconsts; i++) free(gs_consts[i].text);
    for (int f = 0; f < gs_nfiles; f++) free(gs_files[f]);
    free(gs_types);
    free(gs_consts);
    free(gs_files);
    free(gs_toks.t);
    free(gs_uses);
    free(gs_out);
}


void addimport(Import* import) {
    if (s_imports == NULL) {
        s_imports = calloc(1, sizeof(ImportList));
        s_imports->import = import;
        s_imports->next = NULL;
    } else {
        ImportList* nlist = calloc(1, sizeof(ImportList));
        nlist->import = import;
        nlist->next = s_imports;
        s_imports = nlist;
    }
}

void importwrite(Import* import, const char* data) {
    size_t lsize = strlen(data);
    if (import->size == 0) {
        import->size = PATHLEN;
        import->content = calloc(import->size, sizeof(char));
    }
    while (import->ptr + lsize > import->size) {
        import->size *= 2;
        import->content = realloc(import->content, import->size);
    }
    memcpy(import->content + import->ptr, data, lsize);
    import->ptr += lsize;
}

void initialize(int argc, char* argv[]) {
    // start time
    s_start_time = mtime();

    // detect improper usage
    int improper = 0;
    if (argc != 4 && argc != 3 && argc != 2) improper = 1;
    if (argc == 2) {
        if (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "-version") == 0) {
            print("SIMP IMPORTER \033[32mv%d.%d.%d\033[0m authored by Jason Heflinger (https://github.com/JHeflinger)", VERSION, MAJOR_RELEASE, MINOR_RELEASE);
            exit(0);
        } else improper = 1;
    }
    if (improper) {
        crash("Improper usage detected - proper usage follows:\n\tsimp -v\n\tsimp <input_directory> <output_directory> [cpu_output_directory]");
    } 

    // set up cwd
    if (cwd(s_cwd) == NULL) {
        crash("Unable to find the current working directory");
    }

    // input directory
    if (dexists(argv[1])) sprintf(s_inpdir, "%s", argv[1]);
    else sprintf(s_inpdir, "%s/%s", s_cwd, argv[1]);
    if (!dexists(s_inpdir)) {
        crash("Input directory \"%s\" does not exist", argv[1]);
    }

    // output directory
    if (dexists(argv[2])) sprintf(s_outdir, "%s", argv[2]);
    else sprintf(s_outdir, "%s/%s", s_cwd, argv[2]);
    if (!dexists(s_outdir)) {
        crash("Output directory \"%s\" does not exist", argv[2]);
    }

    // cpu output directory (optional): where CPU-syncing artifacts like gpustructs.h go
    if (argc == 4) {
        if (dexists(argv[3])) sprintf(s_cpudir, "%s", argv[3]);
        else sprintf(s_cpudir, "%s/%s", s_cwd, argv[3]);
        if (!dexists(s_cpudir)) {
            crash("CPU output directory \"%s\" does not exist", argv[3]);
        }
    }
}

int exportstarting(const char* line) {
    const char* match = "export ";
    if (strlen(line) > 7) {
        for (int i = 0; i < 7; i++) {
            if (line[i] != match[i]) return 0;
        }
        return 1;
    }
    return 0;
}

void terminateline(char* line) {
    int ptr = 0;
    while(line[ptr] != 0) {
        if (line[ptr] == '\n' || line[ptr] == '\r') {
            line[ptr] = 0;
            return;
        }
        ptr++;
    }
}

void pruneline(char* line) {
    char nbuf[PATHLEN] = { 0 };
    if (strstr(line, "    ") == line) {
        strcpy(nbuf, line);
        strcpy(line, nbuf + 4);
    } else if (strstr(line, "\t") == line) {
        strcpy(nbuf, line);
        strcpy(line, nbuf + 1);
    }
}

int exportending(const char* line) {
    if (line[0] == '}') return 1;
    return 0;
}

int exportname(const char* line, char* name) {
    int ptr = 7;
    while (line[ptr] != 0) {
        if (line[ptr] >= 65 && line[ptr] <= 122) {
            name[ptr - 7] = line[ptr];
            ptr++;
        } else break;
    }
    name[ptr - 7] = 0;
    if (line[ptr] != ' ' || ptr >= PATHLEN || line[ptr + 1] != '{') return 0;
    return 1;
}

void parseimport(const char* file) {
    size_t pathlen = strlen(file);
    if (pathlen > 6 && strcmp(file + pathlen - 7, ".import") == 0) {
        FILE* fp = fopen(file, "r");
        if (!fp) {
            crash("Failed to open file");
        }
        char line[PATHLEN * 2] = { 0 };
        char ename[PATHLEN * 2] = { 0 };
        int linecount = 0;
        int exporting = 0;
        Import* import = NULL;
        while (fgets(line, sizeof(line), fp)) {
            linecount++;
            if (exporting && exportending(line)) {
                exporting = 0;
                if (import->content[import->ptr - 1] == '\n' || import->content[import->ptr - 1] == '\r') {
                    import->content[import->ptr - 1] = 0;
                    import->ptr--;
                }
                addimport(import);
            }
            if (exporting) {
                pruneline(line);
                importwrite(import, line);
            }
            terminateline(line);
            if (!exporting && exportstarting(line)) {
                s_importcount++;
                exporting = 1;
                import = calloc(1, sizeof(Import));
                if (!exportname(line, ename)) {
                    crash("bad export name detected on line %d of file \"%s\" - \"%s\"", linecount, file, line);
                }
                strcpy(import->name, ename);
            }
        }
        fclose(fp);
    }
}

int importname(const char* line, char* name) {
    const char* start = strstr(line, "#import ");
    if (!start) return 0;
    int ptr = 8;
    while (start[ptr] != 0) {
        if (start[ptr] >= 65 && start[ptr] <= 122) {
            name[ptr - 8] = start[ptr];
            ptr++;
        } else break;
    }
    name[ptr - 8] = 0;
    return 1;
}

char* injectimport(const char* line) {
    ImportList* curr = s_imports;
    char name[PATHLEN] = { 0 };
    if (!importname(line, name)) return NULL;
    int found = 0;
    while (curr != NULL) {
        if (strcmp(curr->import->name, name) == 0) {
            found = 1;
            break;
        }
        curr = (ImportList*)curr->next;
    }
    if (found) {
        char* injectable = calloc(curr->import->ptr + strlen(line), sizeof(char));
        strcpy(injectable, line);
        char* injectat = strstr(injectable, "#import ");
        strcpy(injectat, curr->import->content);
        strcpy(injectat + curr->import->ptr, strstr(line, "#import ") + strlen(name) + 8);
        return injectable;
    }
    return NULL;
}

void importpackages(const char* file) {
    size_t pathlen = strlen(file);
    if (pathlen < 7 || strcmp(file + pathlen - 7, ".import") != 0) {
        FILE* fp = fopen(file, "r");
        if (!fp) {
            crash("Failed to open file");
        }
        char line[PATHLEN * 2] = { 0 };
        int linecount = 0;
        Import filecontent = { 0 };
        while (fgets(line, sizeof(line), fp)) {
            linecount++;
            if (strstr(line, "#import ")) {
                if (s_cpudir[0]) gs_note_import(line);
                char* injected = injectimport(line);
                if (!injected) {
                    terminateline(line);
                    crash("Unable to find correlating package for import on line %d of file \"%s\" - \"%s\"", linecount, file, line);
                }
                s_injectcount++;
                importwrite(&filecontent, injected);
                free(injected);
            } else {
                importwrite(&filecontent, line);
            }
        }
        char outpath[PATHLEN * 2 + 1] = { 0 };
        sprintf(outpath, "%s/%s", s_outdir, file + strlen(s_inpdir) + 1);
        FILE* dst = fopen(outpath, "wb");
        if (!dst) {
            crash("Failed to open destination file \"%s\"", outpath);
        }
        if (fwrite(filecontent.content, 1, filecontent.ptr, dst) != filecontent.ptr) {
            fclose(dst);
            crash("Critical write error while writing to destination file \"%s\"", outpath);
        }
        fclose(dst);
        if (filecontent.content != NULL) free(filecontent.content);
        fclose(fp);
    }
}

void poolimports() {
    walkfiles(s_inpdir, parseimport);
    if (s_importcount == 0) {
        warn("No imports found - why are you using this tool?");
    }
    print("Extracted %d export%s", (int)s_importcount, s_importcount != 1 ? "s" : "");
}

void useimports() {
    walkfiles(s_inpdir, importpackages);
    if (s_injectcount == 0) {
        warn("No packages imported - why are you using this tool?");
    }
    print("Injected %d import%s", (int)s_injectcount, s_injectcount != 1 ? "s" : "");
}

void cleanup() {
    ImportList* curr = s_imports;
    while (curr != NULL) {
        if (curr->import->content != NULL) free(curr->import->content);
        free(curr->import);
        ImportList* t = (ImportList*)curr->next;
        free(curr);
        curr = t;
    }
    uint64_t timer = mtime() - s_start_time;
	int hours = (int)(timer / 3600000);
	int minutes = (int)((timer - (hours * 3600000)) / 60000);
	float seconds = (((float)timer) - (hours * 3600000) - (minutes * 60000)) / 1000.0f;
	print("\033[32mFinished\033[0m expanding in %d:%d:%.3f", hours, minutes, seconds);
}

void printimports() {
    ImportList* curr = s_imports;
    while (curr != NULL) {
        print("\n==== IMPORT <%s> ====\n%s", curr->import->name, curr->import->content);
        curr = (ImportList*)curr->next;
    }
}

int main(int argc, char* argv[]) {
    initialize(argc, argv);
    poolimports();
    useimports();
    if (s_cpudir[0]) generatestructs();
    cleanup();
    return 0;
}
