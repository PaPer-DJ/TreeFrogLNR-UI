/*
 * core_override.c - per-game / per-folder core selection overrides.
 * See core_override.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include "core_override.h"

#define OVERRIDE_FILE "/mnt/sdcard/frogui/core_overrides.txt"
/* The SF3500 trial starts from the owner's overrides. Only an in-RAM
 * copy of that list is edited for the rest of the boot. */
#define D4_SESSION "/tmp/lnr7_core_overrides.txt"
static int d4_session(void) {
    const char *s = getenv("TF_DEVICE");
    return s && !strcmp(s, "SF3500");
}
#define MAX_OVERRIDES 512
#define KEY_LEN       512
#define CORE_LEN      256

typedef struct {
    char key[KEY_LEN];
    char core[CORE_LEN];
} Override;

static Override overrides[MAX_OVERRIDES];
static int override_count = 0;

static void save_file(void) {
    FILE *f = fopen(d4_session() ? D4_SESSION ".tmp" : OVERRIDE_FILE, "w");
    if (!f) return;
    for (int i = 0; i < override_count; i++)
        fprintf(f, "%s|%s\n", overrides[i].key, overrides[i].core);
    int ok = !ferror(f);
    if (fclose(f)) ok = 0;
    if (d4_session() && (!ok || rename(D4_SESSION ".tmp", D4_SESSION)))
        remove(D4_SESSION ".tmp");
}

void core_override_load(void) {
    override_count = 0;
    FILE *f = d4_session() ? fopen(D4_SESSION, "r") : NULL;
    if (!f) f = fopen(OVERRIDE_FILE, "r");
    if (!f) return;
    char line[KEY_LEN + CORE_LEN + 2];
    while (override_count < MAX_OVERRIDES && fgets(line, sizeof(line), f)) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        line[strcspn(line, "\r")] = 0;
        char *bar = strchr(line, '|');
        if (!bar) continue;
        *bar = '\0';
        const char *core = bar + 1;
        if (line[0] == '\0' || core[0] == '\0') continue;
        strncpy(overrides[override_count].key,  line, KEY_LEN - 1);
        overrides[override_count].key[KEY_LEN - 1] = '\0';
        strncpy(overrides[override_count].core, core, CORE_LEN - 1);
        overrides[override_count].core[CORE_LEN - 1] = '\0';
        override_count++;
    }
    fclose(f);
}

/* A retired stock trial is treated as an absent override only on SF3500.
 * A valid folder override can still take effect. Leave the owner's file,
 * the core binaries and every save untouched. */
static int retired_trial(const char *path) {
    const char *name=strrchr(path,'/');
    name=name ? name+1 : path;
    return !strcasecmp(name,"libemu_fba.so") || !strcasecmp(name,"libemu_fbalpha2012.so") ||
           !strcasecmp(name,"libemu_fbafast.so") || !strcasecmp(name,"libemu_fba3100.so") ||
           !strcasecmp(name,"libemu_capcom.so");
}

static const char *find(const char *key) {
    if (!key) return NULL;
    for (int i = 0; i < override_count; i++)
        if (strcmp(overrides[i].key, key) == 0)
            return d4_session() && retired_trial(overrides[i].core) ? NULL : overrides[i].core;
    return NULL;
}

const char *core_override_lookup(const char *rom_path, const char *folder_path) {
    const char *c = find(rom_path);      /* per-game first */
    if (c) return c;
    return find(folder_path);            /* then per-folder */
}

void core_override_set(const char *key, const char *core_path) {
    if (!key || key[0] == '\0') return;
    int idx = -1;
    for (int i = 0; i < override_count; i++)
        if (strcmp(overrides[i].key, key) == 0) { idx = i; break; }

    if (!core_path || core_path[0] == '\0') {
        /* clear: remove entry if present */
        if (idx >= 0) {
            for (int i = idx; i < override_count - 1; i++)
                overrides[i] = overrides[i + 1];
            override_count--;
            save_file();
        }
        return;
    }

    if (idx < 0) {
        if (override_count >= MAX_OVERRIDES) return;
        idx = override_count++;
        strncpy(overrides[idx].key, key, KEY_LEN - 1);
        overrides[idx].key[KEY_LEN - 1] = '\0';
    }
    strncpy(overrides[idx].core, core_path, CORE_LEN - 1);
    overrides[idx].core[CORE_LEN - 1] = '\0';
    save_file();
}
