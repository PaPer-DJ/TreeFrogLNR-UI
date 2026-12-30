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
    unsigned char reduced, pinned;
} Entry;

enum { AHEAD = 10, BEHIND = 5, IDLE_GAP_MS = 50 };

static Entry cache[SLOTS];
static size_t allocated;
static uint64_t age;
static int cache_mode = -1;
static unsigned char *absent;
static int map_count;
static int compact_side;  /* nonzero only after a real allocation failure */
static struct {
    char path[PATH_CAP];
    uint64_t since, attempted;
    int index, cells, active, limit;
    LnrArtLookup lookup;
    int direction, planned, queued, next;
    int rows[AHEAD + BEHIND];
    uint64_t after;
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

static size_t budget(void)
{
    if (!focus.lookup) return LNR_ART_CACHE_BYTES;
    size_t max = compact_side ? LNR_ART_CACHE_BYTES : LNR_ART_LIST_BYTES;
    return max - (map_count + 7) / 8;
}

static int list_limit(int position)
{
    if (compact_side) return compact_side;
    return position < 2 ? LNR_PREVIEW_W : LNR_ART_SMALL;
}

static Entry *oldest_except(const Entry *keep)
{
    Entry *oldest = NULL;
    for (unsigned i = 0; i < SLOTS; ++i) {
        Entry *e = &cache[i];
        if (!e->key || e == keep || (focus.lookup && e->pinned)) continue;
        if (!oldest || e->age < oldest->age) oldest = e;
    }
    return oldest;
}

static Entry *reserve(size_t bytes, Entry *replace)
{
    /* A failed upgrade leaves the smaller, already usable image in place. */
    Entry *e = replace;
    size_t previous = replace ? replace->bytes : 0;
    for (unsigned i = 0; !e && i < SLOTS; ++i)
        if (!cache[i].key) e = &cache[i];
    while (!e || allocated - previous + bytes + sizeof cache > budget()) {
        Entry *victim = oldest_except(replace);
        if (!victim) { errno = ENOSPC; return NULL; }
        discard(victim);
        if (!e) e = victim;
    }
    uint16_t *pixels = realloc(e->thumb.data, bytes);
    if (!pixels) { errno = ENOMEM; return NULL; }
    e->thumb.data = pixels;
    e->bytes = bytes;
    allocated = allocated - previous + bytes;
    e->age = ++age;
    return e;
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
static Entry *retain(const char *path, Thumbnail src, Entry *hit, int limit)
{
    int in_place = hit && src.data == hit->thumb.data;
    int w = src.width, h = src.height;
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
    } else if (in_place) {
        return hit;
    }
    int alpha = in_place ? src.alpha != NULL : needs_alpha(&src);
    size_t count = (size_t)w * h;
    size_t key_bytes = strlen(path) + 1;
    size_t image_bytes = count * (alpha ? 3 : 2);
    size_t bytes = image_bytes + key_bytes;
    Entry *e = in_place ? hit : reserve(bytes, hit);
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
    if (in_place) {
        uint16_t *p = realloc(pixels, bytes);
        if (p) {
            allocated -= e->bytes - bytes;
            e->bytes = bytes;
            pixels = p;
        }
    }
    e->thumb = (Thumbnail){pixels, alpha ? (uint8_t *)(pixels + count) : NULL, w, h};
    e->key = (char *)pixels + image_bytes;
    e->reduced = w < src.width || h < src.height;
    return e;
}

void lnr_art_leave(void)
{
    Entry *keep = focus.lookup ? find(focus.path) : NULL;
    focus.active = 0;
    focus.lookup = NULL;
    wake = 0;
    /* Restore the original limit on leaving a list, including grid, recent
     * games, settings and launch. No work on repeated calls while idle. */
    while (allocated + sizeof cache > LNR_ART_CACHE_BYTES) {
        Entry *e = oldest_except(keep);
        if (!e) break;
        discard(e);
    }
}

void lnr_art_relist(void)
{
    lnr_art_leave();
    free(absent);
    absent = NULL;
    map_count = compact_side = 0;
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
    if (now_ms < now) {
        focus.since = now_ms;
        focus.after = now_ms + LNR_ART_DELAY_MS + IDLE_GAP_MS;
    }
    now = now_ms;
    spent = checked_selection = 0;
    if (!wake || !lnr_art_ready()) return 0;
    wake = 0;
    return 1;
}

static void set_focus(const char *path, int index, int count, int mode, int cells,
                      LnrArtLookup lookup)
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
    if (!rows || !*path || mode == LNR_ART_OFF || index < 0 || index >= rows)
        lookup = NULL;
    if (focus.active && focus.index == index && focus.cells == cells &&
        focus.lookup == lookup && !strcmp(focus.path, path)) return;
    if (focus.lookup != lookup) lnr_art_leave();
    focus.direction = focus.active && index < focus.index ? -1 : 1;
    focus.lookup = lookup;
    focus.planned = focus.queued = focus.next = 0;
    focus.after = now + LNR_ART_DELAY_MS + IDLE_GAP_MS;
    focus.active = 1;
    focus.index = index;
    focus.cells = cells;
    focus.limit = cell_limit(cells);
    focus.since = now;
    focus.attempted = 0;
    strcpy(focus.path, path);
    wake = 0;
}

void lnr_art_focus(const char *path, int index, int count, int mode, int cells)
{
    set_focus(path, index, count, mode, cells, NULL);
}

void lnr_art_list(const char *path, int index, int count, int mode, LnrArtLookup lookup)
{
    set_focus(path, index, count, mode, 0, lookup);
}

/* Build from the new selection only after it has settled. Alternate the
 * two sides, starting with the direction of travel. The remaining five
 * rows extend that direction. Never walk the directory or wrap the list. */
static void plan_list(void)
{
    if (!focus.lookup || focus.planned) return;
    focus.planned = 1;
    for (unsigned i = 0; i < SLOTS; ++i) cache[i].pinned = 0;
    Entry *center = find(focus.path);
    if (center) center->pinned = 2;
    for (int step = 1; step <= AHEAD; ++step) {
        for (int side = 1; side >= (step <= BEHIND ? -1 : 1); side -= 2) {
            int row = focus.index + focus.direction * side * step;
            char path[PATH_CAP];
            if (row < 0 || row >= map_count || !focus.lookup(row, path, sizeof path))
                continue;
            Entry *e = find(path);
            if (e && !e->pinned) e->pinned = list_limit(focus.queued) == LNR_PREVIEW_W ? 2 : 1;
            focus.rows[focus.queued++] = row;
        }
    }
    /* Demote displaced images in RAM before reserving any new pixels. */
    int small = list_limit(2);
    for (unsigned i = 0; i < SLOTS; ++i) {
        Entry *e = &cache[i];
        if (e->key && e->pinned != 2 &&
            (e->thumb.width > small || e->thumb.height > small))
            retain(e->key, e->thumb, e, small);
    }
    if (center) center->age = ++age;
}

/* Once per listing, and only if allocation failed. Keep the current image
 * intact; use the existing render scratch for the retry. Reserve space for
 * the longest keys, the full visibility bitmap and translucent thumbnails. */
static void compact_list(void)
{
    compact_side = 96;
    size_t fixed = sizeof cache + (1 + AHEAD + BEHIND) * PATH_CAP +
                   3u * LNR_PREVIEW_W * LNR_PREVIEW_H;
    while (fixed + 3u * (AHEAD + BEHIND) * compact_side * compact_side > budget())
        --compact_side;
    Entry *selected = find(focus.path);
    for (unsigned i = 0; i < SLOTS; ++i) {
        Entry *e = &cache[i];
        if (!e->key || e == selected) continue;
        if (!e->pinned) { discard(e); continue; }
        e->pinned = 1;
        retain(e->key, e->thumb, e, compact_side);
        /* realloc may refuse even a shrink. Never count unreleased bytes
         * as available, and never sacrifice the selected preview. */
        if (e->bytes > 3u * compact_side * compact_side + PATH_CAP) discard(e);
    }
}

static const Thumbnail *request_size(const char *path, int index, int limit, int idle)
{
    Entry *e = find(path);
    if (e) {
        /* A duplicate row must not shrink a full-size neighbour. */
        if (idle && e->pinned == 2 && limit < LNR_PREVIEW_W) return &e->thumb;
        /* Even a small hit renders immediately. Re-read only once per
         * settled selection when more resolution is actually available. */
        if (!focus.lookup || !e->reduced ||
            e->thumb.width >= limit || e->thumb.height >= limit)
            return &retain(path, e->thumb, e, limit)->thumb;
    }
    const Thumbnail *fallback = e ? &e->thumb : NULL;
    if (!e && index < map_count && absent && (absent[index/8] & (1u << (index%8))))
        return NULL;
    uint64_t bit = UINT64_C(1) << (index % SLOTS);
    if (focus.attempted & bit) return fallback;
    if (spent || !lnr_art_ready()) {
        if (!idle) wake = 1;
        return fallback;
    }
    focus.attempted |= bit;
    spent = 1;
    plan_list();
    Thumbnail source;
    int found = resolve(path, cache_mode, BOX | TITLE, &source);
    if (found <= 0) {
        if (!found && !e && index < map_count) {
            if (!absent) absent = calloc((map_count + 7) / 8, 1);
            if (absent) absent[index/8] |= 1u << (index%8);
        }
        if (found < 0 && errno == ENOMEM) focus.next = focus.queued;
        return fallback;
    }
    Entry *stored = retain(path, source, e, limit);
    if (!stored && focus.lookup && !compact_side && errno == ENOMEM) {
        compact_list();
        if (idle) limit = compact_side;
        e = find(path);
        stored = retain(path, source, e, limit);
    }
    if (!stored) {
        focus.next = focus.queued;
        if (e) return &e->thumb;
        /* Even a first selection may not fit at full size. */
        if (!idle && focus.lookup && compact_side)
            stored = retain(path, source, NULL, compact_side);
        if (!stored) return NULL;
    }
    if (focus.lookup) stored->pinned = limit == LNR_PREVIEW_W ? 2 : 1;
    return &stored->thumb;
}

static const Thumbnail *request(const char *path, int index)
{
    return request_size(path, index, focus.limit, 0);
}

/* No worker threads: render.c owns a single decoder scratch buffer.
 * Each idle slice can resolve at most one new item, with a gap between
 * slices for input polling. No redraw is needed for an off-screen image. */
int lnr_art_idle(void)
{
    if (!focus.lookup || spent || wake || !lnr_art_ready() || now < focus.after ||
        (focus.planned && focus.next >= focus.queued)) return 0;
    char path[PATH_CAP];
    if (!focus.lookup(focus.index, path, sizeof path) || strcmp(path, focus.path)) {
        lnr_art_leave();
        return 0;
    }
    plan_list();
    while (focus.next < focus.queued && !spent) {
        int position = focus.next++, row = focus.rows[position];
        if (!focus.lookup(row, path, sizeof path)) continue;
        int limit = list_limit(position);
        request_size(path, row, limit, 1);
    }
    focus.after = now + IDLE_GAP_MS;
    return spent;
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
