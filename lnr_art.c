#include "lnr_art.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

/* All artwork decoding runs on the rendering thread. The loader's scratch
 * pixels are shared with other renderer functions and must be copied. */
enum { PATH_CAP = 1024, SLOTS = 64, MAX_ROWS = 100000 };
enum { RES = LNR_ART_COUNT, IMGS, LOWER, UPPER, DIRS };
static const char *const layouts[DIRS] = {
    [LNR_ART_BOXES] = "media/boxes",
    [LNR_ART_IMAGES] = "media/images",
    [LNR_ART_WHEELS] = "media/wheels",
    [RES] = ".res", [IMGS] = "Imgs", [LOWER] = "images", [UPPER] = "Images"
};

typedef struct {
    char dir[PATH_CAP];
    unsigned known, present;
} Directory;

static Directory beside, system_root;

/* Query each directory once per listing, and only if needed. No scan or
 * per-ROM index of the media tree. Failed mounts can be retried later. */
static int exists(Directory *d, int which)
{
    unsigned bit = 1u << which;
    if (!(d->known & bit)) {
        char path[PATH_CAP];
        struct stat st;
        int n = snprintf(path, sizeof path, "%s/%s", d->dir, layouts[which]);
        if (n < 0 || (size_t)n >= sizeof path) return 0;
        if (stat(path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) d->present |= bit;
        } else if (errno != ENOENT && errno != ENOTDIR) {
            return -1;
        }
        d->known |= bit;
    }
    return !!(d->present & bit);
}

static void bind_dir(Directory *d, const char *game, size_t length)
{
    if (!strncmp(d->dir, game, length) && !d->dir[length]) return;
    memcpy(d->dir, game, length);
    d->dir[length] = 0;
    d->known = d->present = 0;
}

static int probe(Directory *d, int which, const char *name, int stem,
                 const char *suffix, Thumbnail *thumb)
{
    char base[PATH_CAP];
    int n = snprintf(base, sizeof base, "%s/%s/%.*s%s",
                     d->dir, layouts[which], stem, name, suffix);
    if (n <= 0 || (size_t)n >= sizeof base) return 0;
    return lnr_art_probe_base(base, thumb);
}

/* Never guess across regions or sibling collections. A nested game may also
 * use the same subpath under its system's media directory, e.g.
 * roms/ps1/A/Title.chd -> roms/ps1/media/boxes/A/Title.png. */
static const char *system_end(const char *game, const char *slash)
{
    for (const char *s = game; s && s < slash; s = strchr(s + 1, '/')) {
        if (strncasecmp(s, "/roms/", 6)) continue;
        const char *p = strchr(s + 6, '/');
        return p && p < slash ? p : NULL;
    }
    return NULL;
}

enum { BOX = 1, TITLE = 2 };
static int resolve(const char *game, int mode, int kinds, Thumbnail *thumb)
{
    static const char *const suffix[] = {
        "", "-title", "_title", ".title", "-titlescreen", "_titlescreen",
        ".titlescreen", "-screenshot", "_screenshot", ".screenshot",
        "-screen", "_screen", "-preview", "_preview"
    };
    memset(thumb, 0, sizeof *thumb);
    if (!game || mode == LNR_ART_OFF || strlen(game) >= PATH_CAP) return 0;
    const char *slash = strrchr(game, '/');
    if (!slash || !slash[1]) return 0;
    const char *name = slash + 1;
    const char *dot = strrchr(name, '.');
    if (!dot) dot = name + strlen(name);
    int stem = (int)(dot - name);
    if (stem <= 0) return 0;
    bind_dir(&beside, game, (size_t)(slash - game));

    if ((kinds & BOX) && !strcasecmp(dot, ".sh")) {
        /* Preserve the legacy custom port basename, then accept Game.png. */
        char base[PATH_CAP];
        int n = snprintf(base, sizeof base, "%.*s.png", (int)(dot - game), game);
        if (n > 4 && (size_t)n < sizeof base) {
            int r = lnr_art_probe_base(base, thumb);
            if (r) return r;
            base[n - 4] = 0;
            r = lnr_art_probe_base(base, thumb);
            if (r) return r;
        }
    }

    if (mode >= LNR_ART_BOXES && mode <= LNR_ART_WHEELS) {
        int found = exists(&beside, mode);
        if (found < 0) return -1;
        if (found) {
            int r = probe(&beside, mode, name, stem, "", thumb);
            if (r) return r;
        }
        const char *root = system_end(game, slash);
        if (root) {
            bind_dir(&system_root, game, (size_t)(root - game));
            found = exists(&system_root, mode);
            if (found < 0) return -1;
            if (found) {
                int r = probe(&system_root, mode, root + 1, (int)(dot - root - 1),
                              "", thumb);
                if (r) return r;
            }
        }
    }
    /* Preserve the ordering of the original two-pass search. Every exact
     * basename has priority over all legacy title/screenshot variants. */
    for (int kind = BOX; kind <= TITLE; kind <<= 1) {
        if (!(kinds & kind)) continue;
        unsigned limit = kind == BOX ? 1 : sizeof suffix / sizeof *suffix;
        for (int f = RES; f < DIRS; ++f) {
            int found = exists(&beside, f);
            if (found < 0) return -1;
            if (!found) continue;
            for (unsigned i = kind == BOX ? 0 : 1; i < limit; ++i) {
                int r = probe(&beside, f, name, stem, suffix[i], thumb);
                if (r) return r;
            }
        }
    }
    return 0;
}

/* Backwards-compatible, immediate API for non-browser users. */
int load_game_artwork(const char *game, ArtworkKind kind, Thumbnail *thumb)
{
    /* Standalone callers have no listing generation or refresh callback. */
    beside.known = beside.present = 0;
    return thumb && resolve(game, LNR_ART_CLASSIC,
                            kind == ARTWORK_TITLE_SCREEN ? TITLE : BOX, thumb) > 0;
}

typedef struct {
    Thumbnail thumb;
    char *key;
    size_t bytes;
    uint64_t age;
} Entry;

static Entry cache[SLOTS];
static size_t allocated;
static uint64_t age;
static int cache_mode = -1;
static unsigned char *absent;
static int map_count;
static struct {
    char path[PATH_CAP];
    uint64_t since, attempted;
    int index, cells, active, limit;
} focus;
static uint64_t now;
static int wake, spent, checked_selection;

static void discard(Entry *entry)
{
    allocated -= entry->bytes;
    free(entry->thumb.data);
    memset(entry, 0, sizeof *entry);
}

static Entry *find(const char *path)
{
    for (unsigned i = 0; i < SLOTS; ++i) {
        Entry *e = &cache[i];
        if (e->key && !strcmp(path, e->key)) {
            e->age = ++age;
            return e;
        }
    }
    return NULL;
}

static Entry *reserve(size_t bytes)
{
    /* Slot count and byte capacity are independent. Evict the least
     * recently used entry until there is room under both limits. */
    for (;;) {
        Entry *vacant = NULL, *oldest = NULL;
        for (int i = 0; i < SLOTS; ++i) {
            Entry *e = &cache[i];
            if (!e->key) vacant = e;
            else if (!oldest || e->age < oldest->age) oldest = e;
        }
        if (vacant && allocated + bytes + sizeof cache <= LNR_ART_CACHE_BYTES) {
            vacant->thumb.data = malloc(bytes);
            if (!vacant->thumb.data) return NULL;
            vacant->bytes = bytes;
            allocated += bytes;
            vacant->age = ++age;
            return vacant;
        }
        if (!oldest) return NULL;
        discard(oldest);
    }
}

/* Reserve room for every visible grid cell, even with full transparency
 * and long names. Otherwise a 64-cell page could evict itself forever. */
static int cell_limit(int cells)
{
    if (cells <= 0) return LNR_PREVIEW_W;
    size_t room = (LNR_ART_CACHE_BYTES - sizeof cache) / (size_t)cells;
    int side = 160;
    while ((size_t)side * side * 3 + PATH_CAP > room) --side;
    return side;
}

static int needs_alpha(const Thumbnail *t)
{
    if (t->alpha) {
        int n = t->width * t->height;
        for (int i = 0; i < n; ++i)
            if (t->alpha[i] != 255) return 1;
    }
    return 0;
}

/* Store pixels, optional alpha and the complete path in one allocation.
 * When moving from a list to a dense grid, shrink existing hits in place.
 * Separate passes matter here: an interleaved alpha write could overwrite
 * an RGB pixel which hasn't been sampled yet. */
static Entry *retain(const char *path, Thumbnail src, Entry *hit)
{
    int w = src.width, h = src.height, limit = focus.limit;
    if (w > limit || h > limit) {
        if (w >= h) {
            h = h * limit / w;
            w = limit;
        } else {
            w = w * limit / h;
            h = limit;
        }
        if (!w) w = 1;
        if (!h) h = 1;
    } else if (hit) {
        return hit;
    }
    int alpha = hit ? src.alpha != NULL : needs_alpha(&src);
    size_t count = (size_t)w * h;
    size_t key_bytes = strlen(path) + 1;
    size_t image_bytes = count * (alpha ? 3 : 2);
    size_t bytes = image_bytes + key_bytes;
    Entry *e = hit ? hit : reserve(bytes);
    if (!e) return NULL;
    uint16_t *pixels = e->thumb.data;
    uint8_t *alphas = (uint8_t *)(pixels + count);
    if (src.width == w && src.height == h) {
        memcpy(pixels, src.data, count * 2);
        if (alpha) memcpy(alphas, src.alpha, count);
    } else {
        for (int y = 0; y < h; ++y) {
            int row = y * src.height / h * src.width;
            for (int x = 0; x < w; ++x)
                pixels[y*w+x] = src.data[row + x * src.width / w];
        }
        if (alpha) {
            for (int y = 0; y < h; ++y) {
                int row = y * src.height / h * src.width;
                for (int x = 0; x < w; ++x)
                    alphas[y*w+x] = src.alpha[row + x * src.width / w];
            }
        }
    }
    memmove((uint8_t *)pixels + image_bytes, path, key_bytes);
    if (hit) {
        uint16_t *p = realloc(pixels, bytes);
        if (p) {
            allocated -= e->bytes - bytes;
            e->bytes = bytes;
            pixels = p;
        }
    }
    e->thumb = (Thumbnail){pixels, alpha ? (uint8_t *)(pixels + count) : NULL, w, h};
    e->key = (char *)pixels + image_bytes;
    return e;
}

void lnr_art_leave(void)
{
    focus.active = 0;
    wake = 0;
}

void lnr_art_relist(void)
{
    lnr_art_leave();
    free(absent);
    absent = NULL;
    map_count = 0;
    beside.known = beside.present = system_root.known = system_root.present = 0;
}

void lnr_art_reset(void)
{
    lnr_art_relist();
    for (unsigned i = 0; i < SLOTS; ++i) discard(&cache[i]);
    cache_mode = -1;
    age = 0;
}

int lnr_art_ready(void)
{
    return focus.active && (cache_mode == LNR_ART_OFF ||
           (now >= focus.since && now - focus.since >= LNR_ART_DELAY_MS));
}

int lnr_art_tick(uint64_t now_ms)
{
    if (now_ms < now) focus.since = now_ms;
    now = now_ms;
    spent = checked_selection = 0;
    if (!wake || !lnr_art_ready()) return 0;
    wake = 0;
    return 1;
}

void lnr_art_focus(const char *path, int index, int count, int mode, int cells)
{
    if (mode < 0 || mode >= LNR_ART_COUNT) mode = LNR_ART_BOXES;
    if (mode != cache_mode) {
        lnr_art_reset();
        cache_mode = mode;
    }
    if (cells > SLOTS) cells = SLOTS;
    /* Recents can reorder independently. Only normal, stable listings use
     * the bit map. Call relist when changing the contents of a directory. */
    int rows = cells >= 0 && count > 0 && count <= MAX_ROWS ? count : 0;
    if (rows != map_count) {
        lnr_art_relist();
        map_count = rows;
    }
    if (!path || strlen(path) >= PATH_CAP) path = "";
    if (focus.active && focus.index == index && focus.cells == cells &&
        !strcmp(focus.path, path)) return;
    focus.active = 1;
    focus.index = index;
    focus.cells = cells;
    focus.limit = cell_limit(cells);
    focus.since = now;
    focus.attempted = 0;
    strcpy(focus.path, path);
    wake = 0;
}

static const Thumbnail *request(const char *path, int index)
{
    Entry *e = find(path);
    if (e) return &retain(path, e->thumb, e)->thumb;
    if (index < map_count && absent && (absent[index/8] & (1u << (index%8))))
        return NULL;
    /* A page has up to 64 consecutive rows. No retries on a damaged image
     * or a transient error until the selection moves. */
    uint64_t bit = UINT64_C(1) << (index % SLOTS);
    if (focus.attempted & bit) return NULL;
    if (spent || !lnr_art_ready()) {
        wake = 1;
        return NULL;
    }
    focus.attempted |= bit;
    spent = 1;
    Thumbnail source;
    int found = resolve(path, cache_mode, BOX | TITLE, &source);
    if (found <= 0) {
        if (!found && index < map_count) {
            if (!absent) absent = calloc((map_count + 7) / 8, 1);
            if (absent) absent[index/8] |= 1u << (index%8);
        }
        return NULL;
    }
    e = retain(path, source, NULL);
    return e ? &e->thumb : NULL;
}

const Thumbnail *lnr_art_get(const char *path, int index)
{
    if (!focus.active || cache_mode == LNR_ART_OFF || index < 0 ||
        !path || !*path || strlen(path) >= PATH_CAP) return NULL;
    /* The grid iterates in screen order. Reserve the first cold decode
     * for the selected game, even when it occupies the last cell. */
    if (focus.cells > 0 && !checked_selection && lnr_art_ready()) {
        checked_selection = 1;
        if (index != focus.index && focus.path[0] && focus.index >= 0)
            request(focus.path, focus.index);
    }
    return request(path, index);
}
