/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "path.h"

char *dirfind(char *name, const char *dir) {
    if (!dir) { errno = EINVAL; return NULL;}
    size_t dirlen = strlen(dir);
    if (dirlen >= PATH_MAX) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    char candidate[PATH_MAX];
    memcpy(candidate, dir, dirlen);
    candidate[dirlen] = '\0';
    char resolved[PATH_MAX];
    if (!joinpath(candidate, name)) return NULL;
    if (!realpath(candidate, resolved)) return NULL;
    strcpy(name, resolved);
    return name;
}

#ifdef _WIN32
    #define PATHLIST_SEP ';'
#else
    #define PATHLIST_SEP ':'
#endif

char *pathfind(char *name, const char *envpath) {
    char dir[PATH_MAX];
    const char *p, *q;
    size_t len;
    int error = ENOENT;
    if (!name) {
        errno = EINVAL;
        return NULL;
    }
    if (strlen(name) >= PATH_MAX) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (!envpath) {
        errno = ENOENT;
        return NULL;
    }
    p = envpath;
    for (;;) {
        q = strchr(p, PATHLIST_SEP);
        len = q ? (size_t)(q - p) : strlen(p);
        if (!len) {
            strcpy(dir, ".");
        } else if (len < PATH_MAX) {
            memcpy(dir, p, len);
            dir[len] = '\0';
        } else {
            error = ENAMETOOLONG;
            goto next;
        }
        if (dirfind(name, dir))
            return name;
        error = errno;
next:
        if (!q)
            break;
        p = q + 1;
    }
    errno = error;
    return NULL;
}
