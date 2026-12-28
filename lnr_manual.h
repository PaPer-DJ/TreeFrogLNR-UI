#ifndef LNR_MANUAL_H
#define LNR_MANUAL_H
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

/* Resolve lazily on SELECT. No tree traversal, case folding of titles, or
 * directory scans during navigation. FAT handles differing filename case. */
static int lnr_readable_manual(const char *path) {
    struct stat s;
    return path && *path && !stat(path, &s) && S_ISREG(s.st_mode) && s.st_size > 0;
}

static int lnr_game_manual(const char *root, const char *path, char *out, size_t cap) {
    if (!out || !cap) return 0;
    *out = 0;
    if (!root || !*root || !path || strpbrk(path, "\n\r") || strstr(path, "/../"))
        return 0;
    size_t r = strlen(root);
    if (strncmp(root, path, r) || path[r] != '/') return 0;
    const char *system = path + r + 1;
    const char *end = strchr(system, '/'), *dir = strrchr(path, '/');
    if (!end || end == system || !dir[1]) return 0;
    const char *file = dir + 1;
    const char *dot = strrchr(file, '.');
    if (!dot) dot = file + strlen(file);
    if (!strcasecmp(dot, ".pdf") || dot <= file) return 0;
    if (dot - file >= 3 && !strcasecmp(dot-3, ".p8.png")) dot -= 3;
    if (dot <= file || (size_t)(dot-path) >= cap) return 0;
    /* Nested collections may keep manuals beside the folder, mirror the
     * path under the system's media/manuals, or share a flat library. */
    const char *base[] = {dir, end, end};
    const char *name[] = {file, end+1, file};
    for (int i = 0; i < (end == dir ? 1 : 3); i++) {
        for (int ext = 0; ext < 2; ext++) {
            int n = snprintf(out, cap, "%.*s/media/manuals/%.*s.%s",
                             (int)(base[i]-path), path, (int)(dot-name[i]), name[i],
                             ext ? "PDF" : "pdf");
            if (n > 0 && (size_t)n < cap && lnr_readable_manual(out)) return 1;
        }
    }
    *out = 0;
    return 0;
}
#endif
