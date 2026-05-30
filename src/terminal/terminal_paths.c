#include "terminal_internal.h"

void split_path_dir_base(const char* path, char* dir, char* base) {
    int len = strlen(path);
    int slash = -1;

    for (int i = 0; i < len; i++)
        if (path[i] == '/')
            slash = i;

    if (slash < 0) {
        dir[0] = 0;
        strncpy(base, path, 31);
        base[31] = 0;
        return;
    }

    if (slash >= 32) slash = 31;

    strncpy(dir, path, slash);
    dir[slash] = 0;

    strncpy(base, path + slash + 1, 31);
    base[31] = 0;
}