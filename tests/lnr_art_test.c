/* Host tests for the actual resolver, thumbnail reader and idle scheduler.
 * Include the implementation here to check private cache invariants without
 * exposing test-only entry points in the shipped library. */
#include <assert.h>
#include <unistd.h>
#include "../lnr_art.c"
#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"

static int probes, stats, flaky;

int __real_access(const char *, int);
int __wrap_access(const char *path, int mode)
{
    probes++;
    if (flaky && strstr(path, "Retry.png")) {
        flaky = 0;
        errno = EIO;
        return -1;
    }
    return __real_access(path, mode);
}
int __real_stat(const char *, struct stat *);
int __wrap_stat(const char *path, struct stat *st)
{
    stats++;
    return __real_stat(path, st);
}

static void file(const char *path, const void *buf, size_t bytes)
{
    FILE *f = fopen(path, "wb");
    assert(f && fwrite(buf, 1, bytes, f) == bytes && !fclose(f));
}

static void png(const char *path)
{
    static const unsigned char rgba[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
        0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,0x00,0x1f,0x15,0xc4,
        0x89,0x00,0x00,0x00,0x0d,0x49,0x44,0x41,0x54,0x08,0xd7,0x63,0x60,0x58,0xf5,0xbf,
        0x03,0x00,0x04,0x89,0x02,0x32,0x9d,0xce,0x85,0x40,0x00,0x00,0x00,0x00,0x49,0x45,
        0x4e,0x44,0xae,0x42,0x60,0x82
    };
    file(path, rgba, sizeof rgba);
}

/* A uniform synthetic BGRA image. Keep the header valid for oversized
 * inputs as well, so preflight is exercised before any pixel reads. */
static void bmp(const char *path, int side, unsigned alpha)
{
    unsigned char hdr[54] = {'B', 'M', [10]=54, [14]=40, [26]=1, [28]=32};
    hdr[18] = hdr[22] = side;
    hdr[19] = hdr[23] = side >> 8;
    FILE *f = fopen(path, "wb");
    assert(f && fwrite(hdr, 1, sizeof hdr, f) == sizeof hdr);
    if (side <= 400) {
        unsigned char pixel[4] = {0, 0, 255, alpha};
        for (int p = 0; p < side * side; ++p)
            assert(fwrite(pixel, 1, sizeof pixel, f) == sizeof pixel);
    }
    assert(!fclose(f));
}

static void directory(const char *path) { assert(!mkdir(path, 0755)); }

static uint64_t clock_ms;
static const Thumbnail *cold(const char *path, int index, int mode)
{
    int before = probes, before_stats = stats;
    lnr_art_tick(++clock_ms);
    lnr_art_focus(path, index, 80, mode, 0);
    assert(!lnr_art_get(path, index));
    assert(!lnr_art_tick(clock_ms + 499));
    lnr_art_focus(path, index, 80, mode, 0);
    assert(!lnr_art_get(path, index));
    assert(probes == before && stats == before_stats);
    clock_ms += 500;
    assert(lnr_art_tick(clock_ms));
    lnr_art_focus(path, index, 80, mode, 0);
    return lnr_art_get(path, index);
}

#define D "./roms/32x/"
#define B D "media/boxes/"
#define I D "media/images/"
#define W D "media/wheels/"
#define R D ".res/"
#define GAME "BC Racers (USA)"

static void test_selection(void)
{
    const char *one = D GAME ".zip", *two = D "Another.zip";
    png(W GAME ".png");
    bmp(B GAME ".bmp", 160, 255);
    bmp(I GAME ".bmp", 97, 255);
    bmp(R GAME ".bmp", 100, 255);
    png(B "Another.png");

    /* Moving the cursor even at 499 ms cancels the previous request. */
    lnr_art_tick(clock_ms = 10);
    lnr_art_focus(two, 1, 80, LNR_ART_BOXES, 0);
    assert(!lnr_art_get(two, 1));
    clock_ms += 498;
    const Thumbnail *t = cold(one, 0, LNR_ART_BOXES);
    assert(t && t->width == 160 && !t->alpha && probes == 4);
    assert(!lnr_art_tick(++clock_ms));
    lnr_art_focus(two, 1, 80, LNR_ART_BOXES, 0);
    assert(!lnr_art_get(two, 1));
    assert(!lnr_art_tick(++clock_ms));
    lnr_art_focus(one, 0, 80, LNR_ART_BOXES, 0);
    assert(lnr_art_get(one, 0) == t && probes == 4);
    assert(!lnr_art_tick(clock_ms += 500));
    lnr_art_leave();
    lnr_art_focus(one, 0, 80, LNR_ART_BOXES, 0);
    assert(lnr_art_get(one, 0) == t && probes == 4);

    t = cold(one, 0, LNR_ART_IMAGES);
    assert(t && t->width == 97);
    t = cold(one, 0, LNR_ART_WHEELS);
    assert(t && t->width == 1 && t->alpha && t->alpha[0] == 136);
    t = cold(one, 0, LNR_ART_CLASSIC);
    assert(t && t->width == 100);
    int before = probes;
    lnr_art_focus(one, 0, 80, LNR_ART_OFF, 0);
    assert(!lnr_art_get(one, 0));
    assert(!lnr_art_tick(clock_ms += 1000));
    assert(!lnr_art_get(one, 0) && probes == before);
    assert(!cold(D "BC Racers (Europe).zip", 7, LNR_ART_BOXES));
    assert(!lnr_art_tick(clock_ms += 1000));
    lnr_art_relist();

    /* Repeated fast scrolling produces no I/O until the last selection. */
    before = probes;
    for (int i = 0; i < 20; ++i) {
        const char *path = i % 2 ? two : one;
        assert(!lnr_art_tick(clock_ms += 60));
        lnr_art_focus(path, i % 2, 80, LNR_ART_BOXES, 0);
        assert(!lnr_art_get(path, i % 2));
    }
    assert(probes == before && lnr_art_tick(clock_ms += 500));
    assert(lnr_art_get(two, 1) && probes == before + 1);
    puts("PASS 500 ms, cancellation, immediate hits, media choice, transparency");
}

static void test_fallbacks(void)
{
    lnr_art_reset();
    file(B "R.2 (España).png", "broken", 6);
    png(R "R.2 (España).png");
    assert(cold(D "R.2 (España).zip", 2, LNR_ART_BOXES));
    bmp(B "Large.bmp", 8192, 255);
    bmp(R "Large.bmp", 75, 255);
    const Thumbnail *t = cold(D "Large.zip", 3, LNR_ART_BOXES);
    assert(t && t->width == 75);
    /* A high-resolution cover must retain enough detail for a full-height
     * preview instead of being downsampled to the old 250 px limit. */
    bmp(B "Full.bmp", 400, 136);
    t = cold(D "Full.zip", 11, LNR_ART_BOXES);
    assert(t && t->width == LNR_PREVIEW_H && t->height == LNR_PREVIEW_H);
    assert(t->alpha && t->alpha[t->width*t->height - 1] == 136);
    assert(allocated + sizeof cache <= LNR_ART_CACHE_BYTES);
    png(D "Imgs/Pista.png");
    assert(cold(D "Pista.zip", 4, LNR_ART_BOXES));
    png(R "Title-screenshot.png");
    assert(cold(D "Title.zip", 5, LNR_ART_BOXES));
    static unsigned char raw[250*250*2];
    file(R "Raw.rgb565", raw, sizeof raw);
    t = cold(D "Raw.zip", 6, LNR_ART_BOXES);
    assert(t && t->width == 250 && !t->alpha);
    png(B "A/Nested.png");
    assert(cold(D "A/Nested.zip", 7, LNR_ART_BOXES));
    assert(!cold(D "B/Nested.zip", 8, LNR_ART_BOXES));
    png(D "Port.png");
    assert(cold(D "Port.sh", 9, LNR_ART_BOXES));

    /* I/O errors must not poison the negative map. */
    png(B "Retry.png");
    flaky = 1;
    assert(!cold(D "Retry.zip", 10, LNR_ART_BOXES));
    lnr_art_leave();
    assert(cold(D "Retry.zip", 10, LNR_ART_BOXES));
    lnr_art_reset();
    char long_name[2048];
    memset(long_name, 'a', sizeof long_name);
    long_name[sizeof long_name - 1] = 0;
    lnr_art_focus(long_name, 0, 1, LNR_ART_IMAGES, 0);
    assert(!lnr_art_get(long_name, 0));
    assert(!lnr_art_tick(clock_ms += 500));
    puts("PASS legacy paths, oversized, malformed, long paths, accents, retries");
}

static void test_absences(void)
{
    lnr_art_reset();
    int before = probes;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 80; ++i) {
            char path[80];
            snprintf(path, sizeof path, D "Missing %d.zip", i);
            if (!pass) {
                assert(!cold(path, i, LNR_ART_BOXES));
            } else {
                assert(!lnr_art_tick(clock_ms += 500));
                lnr_art_focus(path, i, 80, LNR_ART_BOXES, 0);
                assert(!lnr_art_get(path, i));
            }
        }
        if (!pass) { assert(probes > before); before = probes; }
        else assert(probes == before);
    }
    assert(absent && map_count == 80);
    for (int i = 0; i < 10; ++i) assert(absent[i] == 255);
    lnr_art_relist();
    png(B "Missing 79.png");
    assert(cold(D "Missing 79.zip", 79, LNR_ART_BOXES));
    puts("PASS 80 cold misses in ten bytes, quiet second pass, relist");
}

static void test_grid(void)
{
    char paths[64][80];
    lnr_art_reset();
    bmp(B "Grid0.bmp", 250, 136);
    for (int i = 0; i < 64; ++i) {
        char path[80];
        snprintf(paths[i], sizeof paths[i], D "Grid%d.zip", i);
        snprintf(path, sizeof path, B "Grid%d.bmp", i);
        if (i) assert(!link(B "Grid0.bmp", path));
    }
    /* First seed one large list entry to test in-place RGBA resizing. */
    const Thumbnail *t = cold(paths[0], 0, LNR_ART_BOXES);
    assert(t && t->width == 250 && t->alpha[62499] == 136);
    int before = probes;
    for (int frame = 0; frame < 64; ++frame) {
        int due = lnr_art_tick(clock_ms += 500);
        assert(due == (frame != 0));
        lnr_art_focus(paths[63], 63, 64, LNR_ART_BOXES, 64);
        int ready = 0;
        for (int i = 0; i < 64; ++i) {
            t = lnr_art_get(paths[i], i);
            if (i == 63 && frame == 1) assert(t);
            if (!t) continue;
            ++ready;
            assert(t->data[0] == 0xf800 && t->width < 100);
            assert(t->alpha && t->alpha[t->width*t->height - 1] == 136);
        }
        assert(allocated + sizeof cache <= LNR_ART_CACHE_BYTES);
        assert(ready == frame + 1 && probes == before + frame * 4);
    }
    assert(!lnr_art_tick(++clock_ms));
    printf("PASS full 8x8 grid, selected first, %zu bytes with metadata\n",
           allocated + sizeof cache);
    /* A large preview needs multiple victims after a dense grid. */
    bmp(B "LargeList.bmp", 250, 136);
    t = cold(D "LargeList.zip", 70, LNR_ART_BOXES);
    assert(t && t->width == 250 && allocated + sizeof cache <= LNR_ART_CACHE_BYTES);
    lnr_art_reset();
    for (int i = 0; i < 4; ++i) {
        t = cold(paths[i], i, LNR_ART_BOXES);
        assert(t && t->width == 250);
    }
    lnr_art_focus(paths[0], 0, 80, LNR_ART_BOXES, 0);
    assert(lnr_art_get(paths[0], 0));
    assert(cold(paths[4], 4, LNR_ART_BOXES));
    assert(find(paths[0]) && !find(paths[1]) && find(paths[2]));
    lnr_art_reset();
    assert(!allocated && !absent);
    puts("PASS LRU byte eviction and cleanup");
}

int main(void)
{
    directory("roms"); directory(D); directory(D "media");
    directory(B); directory(I); directory(W); directory(R);
    directory(B "A"); directory(D "Imgs");
    test_selection();
    test_fallbacks();
    test_absences();
    test_grid();
    return 0;
}
