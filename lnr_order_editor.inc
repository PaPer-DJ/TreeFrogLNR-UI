/* Included after the browser and settings helpers in frogui_libretro.c.
 * No cursor, registry or ROM-list mutations until START commits the draft. */
static struct {
    LnrOrder saved, draft;
    const char *path;
    int cursor, first, held, automatic, changed;
} order_edit;

static void order_edit_close(void) {
    lnr_order_free(&order_edit.draft);
    lnr_order_free(&order_edit.saved);
    memset(&order_edit,0,sizeof order_edit);
}
static int order_name_cmp(const void *left,const void *right) {
    return lnr_name_compare(*(char *const *)left,*(char *const *)right);
}
static void order_edit_sort(int automatic) {
    LnrOrder empty={0};
    order_edit.automatic=automatic;
    lnr_sort_order=automatic ? &empty : &order_edit.saved;
    qsort(order_edit.draft.names,order_edit.draft.count,sizeof *order_edit.draft.names,order_name_cmp);
    lnr_sort_order=NULL;
    order_edit.cursor=order_edit.first=order_edit.held=0;
}

static void order_edit_open(void) {
    if (!d4_on_sf3500() || SCREEN_HEIGHT<480) return;
    if (lnr_listing_dirty) resolve_roms_root();
    const char *path=lnr_order_file();
    if (!lnr_order_load(&order_edit.saved,path)) {
        ui_toast_show(LNR_TEXT("No se pudo leer el orden","Could not read system order"));
        return;
    }
    /* Settings can be reached from inside a game folder, Recent or Apps.
     * Never borrow the browser's entries, cached root or thumbnail queue. */
    DIR *dir=opendir(ROMS_PATH);
    char full[MAX_PATH_LEN];
    snprintf(full,sizeof full,"%s/ports",ROMS_PATH);
    int have_ports=!access(full,F_OK), ok=dir!=NULL;
    while (ok) {
        errno=0;
        struct dirent *e=readdir(dir);
        if (!e) { if (errno) ok=0; break; }
        const char *name=e->d_name;
        if (*name=='.' || dirent_is_dir(ROMS_PATH,e)!=1 || lnr_root_hidden(name,have_ports)) continue;
        if (settings_hide_empty) {
            int n=snprintf(full,sizeof full,"%s/%s",ROMS_PATH,name);
            if (n<0 || (size_t)n>=sizeof full || !folder_has_games(full,0)) continue;
        }
        ok=lnr_order_find(&order_edit.draft,name)==LNR_MAX_FOLDERS &&
           lnr_order_add(&order_edit.draft,name);
    }
    if (dir) closedir(dir);
    if (!ok || !order_edit.draft.count) {
        order_edit_close();
        ui_toast_show(ok ? LNR_TEXT("No hay sistemas visibles","No visible systems") :
                           LNR_TEXT("No se pudo abrir la lista","Could not open system list"));
        return;
    }
    order_edit.path=path;
    order_edit_sort(!order_edit.saved.count);
    ++lnr_settings_rev;
}

static void order_edit_input(void) {
    int delta=input_repeat(FROG_BTN_UP) ? -1 : input_repeat(FROG_BTN_DOWN) ? 1 :
              input_repeat(FROG_BTN_LEFT) ? -LNR_PICK_ROWS :
              input_repeat(FROG_BTN_RIGHT) ? LNR_PICK_ROWS : 0;
    if (input_was_pressed(FROG_BTN_B)) {
        order_edit_close();
        ui_toast_show(LNR_TEXT("Edición cancelada","Order unchanged"));
    } else if (input_was_pressed(FROG_BTN_START)) {
        if (order_edit.changed) {
            mkdir(SETTINGS_DIR,0777);
            if (!lnr_order_save(order_edit.path,&order_edit.saved,&order_edit.draft,order_edit.automatic)) {
                ui_toast_show(LNR_TEXT("No se pudo guardar el orden","Could not save order"));
                return;
            }
            lnr_listing_dirty=1;
        }
        ui_toast_show(order_edit.automatic ? LNR_TEXT("Orden automático","Automatic order") :
                                           LNR_TEXT("Orden guardado","Order saved"));
        order_edit_close();
    } else if (input_was_pressed(FROG_BTN_X)) {
        order_edit_sort(1);
        order_edit.changed=1;
    } else if (input_was_pressed(FROG_BTN_A)) {
        order_edit.held=!order_edit.held;
    } else if (delta) {
        int to=order_edit.cursor+delta;
        if (to<0) to=0;
        if (to>=order_edit.draft.count) to=order_edit.draft.count-1;
        if (to==order_edit.cursor) return;
        if (order_edit.held) {
            lnr_order_move(&order_edit.draft,order_edit.cursor,to);
            order_edit.automatic=0;
            order_edit.changed=1;
        }
        order_edit.cursor=to;
        if (to<order_edit.first) order_edit.first=to;
        if (to>=order_edit.first+LNR_PICK_ROWS) order_edit.first=to-LNR_PICK_ROWS+1;
    } else return;
    ++lnr_settings_rev;
}

static void order_edit_draw(void) {
    LnrPicker v={.title=LNR_TEXT("SISTEMAS","SYSTEMS"),.current=order_edit.cursor,
                 .total=order_edit.draft.count,.first=order_edit.first,
                 .order_mode=order_edit.held ? 2 : 1};
    v.subject=order_edit.held ? LNR_TEXT("Mueve con la cruceta y pulsa (A) para soltar","Move with the D-pad and press (A) to drop") :
              order_edit.automatic ? LNR_TEXT("Automático por familias   ·   (A) Mover","Automatic by family   ·   (A) Move") :
                                     LNR_TEXT("Personalizado   ·   (A) Mover","Custom order   ·   (A) Move");
    for (int i=0;i<LNR_PICK_ROWS && i+v.first<v.total;++i) {
        const char *name=order_edit.draft.names[i+v.first];
        const char *label=system_display_name(name);
        if (!strcmp(name,label)) snprintf(v.lines[i],sizeof v.lines[i],"%02d   %s",i+v.first+1,name);
        else snprintf(v.lines[i],sizeof v.lines[i],"%02d   %s   ·   %s",i+v.first+1,label,name);
    }
    lnr_view_picker(framebuffer,&v);
}
