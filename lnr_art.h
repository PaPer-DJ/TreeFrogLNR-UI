#ifndef LNR_ART_H
#define LNR_ART_H

#include <stdint.h>
#include "render.h"

/* Stable values. Existing configurations default to boxes with classic fallback. */
enum {
    LNR_ART_CLASSIC = 0, LNR_ART_BOXES, LNR_ART_IMAGES, LNR_ART_WHEELS,
    LNR_ART_OFF, LNR_ART_COUNT
};
enum { LNR_ART_DELAY_MS = 500, LNR_ART_CACHE_BYTES = 768 * 1024 };
/* Largest usable Retrowave preview at 854 x 480, inside the frame. */
enum { LNR_PREVIEW_W = 348, LNR_PREVIEW_H = 330 };

/* Call every tick after handling input, even on quiet frames. A true return
 * requests a redraw. No filesystem operations take place in tick or focus. */
int lnr_art_tick(uint64_t now_ms);

/* At the beginning of each artwork redraw, supply the selected full path
 * (NULL for a directory), its absolute row and the number of items.
 * cells = 0 for list, -1 for Recents, columns * rows for a grid. */
void lnr_art_focus(const char *path, int index, int count, int mode, int cells);
int lnr_art_ready(void);

/* Call for each visible game, even during the delay. Cache hits draw at once.
 * The pointer is borrowed until the next artwork call. Never free it. */
const Thumbnail *lnr_art_get(const char *path, int index);

/* Leave the artwork screen, change/reorder the list, or fully reset artwork. */
void lnr_art_leave(void);
void lnr_art_relist(void);
void lnr_art_reset(void);

/* Internal decoder in render.c. Like load_thumbnail, but negative means an
 * I/O or allocation failure that should not enter the list's absence map. */
int lnr_art_probe_base(const char *base, Thumbnail *thumb);

#endif
