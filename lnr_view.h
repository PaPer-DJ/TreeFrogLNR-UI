#ifndef LNR_VIEW_H
#define LNR_VIEW_H
#include "render.h"

#define LNR_ITEMS 8
#define LNR_GROUPS 6
typedef struct {
    const char *name;
    char value[128];
    int enabled, editable;
} LnrOption;
typedef struct {
    const char *group[LNR_GROUPS], *help, *source;
    int category, inside, cursor, total, start, edit_time;
    LnrOption rows[6];
} LnrOptions;
typedef struct {
    const char *title, *source, *caption;
    int count, first, current, split, can_search, can_select, remove, root, apps;
    int game, can_fav, missing;
    char rows[LNR_ITEMS][320];
    unsigned dirs, stars;
    const Thumbnail *image;
} LnrList;

void lnr_view_home(uint16_t *fb, int current, int count, int reboot);
void lnr_view_options(uint16_t *fb, const LnrOptions *view);
void lnr_view_list(uint16_t *fb, const LnrList *view);
void lnr_view_fit(uint16_t *fb, const char *text, int x, int center_y, int width,
                  int size, uint16_t color, int alignment);
void lnr_view_release(void);
#endif
