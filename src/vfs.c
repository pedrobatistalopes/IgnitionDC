/*
 * vfs.c - the game's paths on the host file system.
 */

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#ifdef IGN_DREAMCAST
#include <ctype.h>
#include <sys/stat.h>
#endif

#include "vfs.h"

static char s_root[1024] = ".";

void vfs_set_root(const char *root)
{
    snprintf(s_root, sizeof(s_root), "%s", root);
}

const char *vfs_root(void)
{
    return s_root;
}

/* Appends `part` to `path` with the case found on disk. */
static int append_component(char *path, size_t size, const char *part, int last)
{
    DIR *dir = opendir(path);
    struct dirent *e;
    size_t n = strlen(path);
    const char *found = part;

    if (dir == NULL) {
        return 0;
    }
    while ((e = readdir(dir)) != NULL) {
        if (strcasecmp(e->d_name, part) == 0) {
            found = e->d_name;
            break;
        }
    }
    if (e == NULL && !last) {
        closedir(dir);
        return 0;
    }
    snprintf(path + n, size - n, "/%s", found);
    closedir(dir);
    return 1;
}

int vfs_resolve(const char *name, char *out, size_t out_size)
{
    char tmp[1024], *part, *save;

    snprintf(tmp, sizeof(tmp), "%s", name);
    for (part = tmp; *part != '\0'; part++) {
        if (*part == '\\') {
            *part = '/';
        }
    }
    snprintf(out, out_size, "%s", s_root);
    for (part = strtok_r(tmp, "/", &save); part != NULL; ) {
        char *next = strtok_r(NULL, "/", &save);

        if (strcmp(part, ".") != 0
            && !append_component(out, out_size, part, next == NULL)) {
            return 0;
        }
        part = next;
    }
    return 1;
}

FILE *vfs_fopen(const char *name, const char *mode)
{
    char path[1024];
#ifdef IGN_DREAMCAST
    /* GD-ROM is read-only. Keep settings and race records in volatile RAM;
     * reads prefer this overlay, so the race sees the menu's saved config. */
    char overlay[1024];
    const char *prefix = "/ram/ign_";
    const char hex[] = "0123456789abcdef";
    size_t base = strlen(prefix), i;
    int writing = strpbrk(mode, "wa+") != NULL;
    /* KOS 2.2.3 ramdisk has no mkdir. Encode the whole normalized path
     * in a flat filename, preserving distinct names without hash collisions. */
    if (strlen(name) * 2 + base >= sizeof(overlay)) return NULL;
    memcpy(overlay, prefix, base);
    for (i=0; name[i]; i++) {
        unsigned char c = name[i] == '\\' ? '/' : (unsigned char)tolower((unsigned char)name[i]);
        overlay[base+2*i] = hex[c >> 4];
        overlay[base+2*i+1] = hex[c & 15];
    }
    overlay[base+2*i] = 0;
    if (writing) return fopen(overlay, mode);
    FILE *saved = fopen(overlay, mode);
    if (saved) return saved;
#endif
    if (!vfs_resolve(name, path, sizeof(path))) {
        return NULL;
    }
    return fopen(path, mode);
}
