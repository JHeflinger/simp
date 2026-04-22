/*
* author: Jason Heflinger
* description: Simple glsl import/export system
*/
#define VERSION 1
#define MAJOR_RELEASE 0
#define MINOR_RELEASE 0

#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <stdint.h>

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

size_t s_start_time = 0;
char s_cwd[PATHLEN] = { 0 };
char s_inpdir[PATHLEN * 2] = { 0 };
char s_outdir[PATHLEN * 2] = { 0 };
size_t s_importcount = 0;
ImportList* s_imports = NULL;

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
    if (argc != 3 && argc != 2) improper = 1;
    if (argc == 2) {
        if (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "-version") == 0) {
            print("SIMP IMPORTER \033[32mv%d.%d.%d\033[0m authored by Jason Heflinger (https://github.com/JHeflinger)", VERSION, MAJOR_RELEASE, MINOR_RELEASE);
            exit(0);
        } else improper = 1;
    }
    if (improper) {
        crash("Improper usage detected - proper usage follows:\n\tsimp -v\n\tsimp <input_directory> <output_directory>");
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

int exportending(const char* line) {
    if (line[0] == '}') return 1;
    return 0;
}

int exportname(const char* line, char* name) {
    int ptr = 7;
    while (line[ptr] != 0) {
        if (line[ptr] >= 48 && line[ptr] <= 122) {
            name[ptr - 7] = line[ptr];
            ptr++;
        } else break;
    }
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
                addimport(import);
            }
            if (exporting) importwrite(import, line);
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
        if (start[ptr] >= 48 && start[ptr] <= 122) {
            name[ptr - 8] = start[ptr];
            ptr++;
        } else break;
    }
    return 1;
}

char* injectimport(const char* line) {
    ImportList* curr = s_imports;
    char name[PATHLEN] = { 0 };
    if (!importname(line, name)) return NULL;
    int found = 0;
    while (curr != NULL) {
        curr = (ImportList*)curr->next;
    }
    if (found) {

    }
    return NULL;
}

void importpackages(const char* file) {
    size_t pathlen = strlen(file);
    if (pathlen < 7 || strcmp(file + pathlen - 7, ".import") != 0) {
        FILE* fp = fopen("shaders/analyze.comp", "r");
        if (!fp) {
            crash("Failed to open file");
        }
        char line[PATHLEN * 2] = { 0 };
        int linecount = 0;
        Import filecontent = { 0 };
        while (fgets(line, sizeof(line), fp)) {
            linecount++;
            if (strstr(line, "#import ")) {
                char* injected = injectimport(line);
                if (!injected) {
                    terminateline(line);
                    crash("Unable to find correlating package for import on line %d of file \"%s\" - \"%s\"", linecount, file, line);
                }
                importwrite(&filecontent, injected);
                free(injected);
            } else {
                importwrite(&filecontent, line);
            }
        }
        printf("%s", filecontent.content);
        //TODO: free import
        fclose(fp);
    }
}

void poolimports() {
    walkfiles(s_inpdir, parseimport);
    if (s_importcount == 0) {
        warn("No imports found - why are you using this?");
    }
    walkfiles(s_inpdir, importpackages);
}

int main(int argc, char* argv[]) {
    initialize(argc, argv);
    poolimports();
    return 0;
}
