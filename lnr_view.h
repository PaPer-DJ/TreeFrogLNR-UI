#ifndef LNR_VIEW_H
#define LNR_VIEW_H
#include "render.h"

#define LNR_ITEMS 8
#define LNR_GROUPS 6
#define LNR_PICK_ROWS 6
typedef struct {
    const char *title, *subject;
    int total, current, first;
    unsigned sections;
    int order_mode; /* 0 core picker, 1 choose a system, 2 moving */
    char lines[LNR_PICK_ROWS][96];
} LnrPicker;
void lnr_view_picker(uint16_t *fb, const LnrPicker *v);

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
    const char *title;
    int count, first, current, split, can_search, can_select, remove, root, apps;
    int game, can_fav, missing, grid;
    char rows[LNR_ITEMS][320];
    unsigned dirs, stars, dark_icons;
    const Thumbnail *image;
    Thumbnail icons[LNR_ITEMS];
} LnrList;

void lnr_view_home(uint16_t *fb, int current, int count, int reboot);
void lnr_view_options(uint16_t *fb, const LnrOptions *view);
void lnr_view_list(uint16_t *fb, const LnrList *view);
void lnr_view_fit(uint16_t *fb, const char *text, int x, int center_y, int width,
                  int size, uint16_t color, int alignment);
int lnr_view_split_label(const char *source, char *first, size_t first_size,
                              char *second, size_t second_size, int max_width);
void lnr_view_release(void);
#endif
