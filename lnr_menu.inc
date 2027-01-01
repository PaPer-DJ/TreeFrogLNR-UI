/* Retrowave uses the same SRow objects as the legacy section/folder UI.
 * Negative IDs are links to another page, never settings array indices. */
enum { LNR_RECENTS=-1, LNR_ADVANCED=-2, LNR_STYLE=-3, LNR_CLOCK=-4 };
static const int lnr_pages[][11] = {
    {ROW_MEDIA,ROW_SYSTEMS_VIEW,ROW_SYSTEM_ORDER,ROW_RETURN_LIST,ROW_FAV_FIRST,ROW_ICONS,ROW_HIDEEXT,ROW_HIDEEMPTY,ROW_SOURCE,LNR_RECENTS,LNR_ADVANCED},
    {ROW_THEME,ROW_FONT,ROW_SIZE,ROW_ANIM,ROW_NAMES,LNR_STYLE},
    {ROW_BRIGHT,ROW_VOLUME,ROW_SOUNDS,ROW_STOCKBAT,ROW_BATCOLOR},
    {ROW_RESUME,ROW_AUTO,ROW_GAME_AUDIO,ROW_GAME_ASPECT,ROW_LNR_TURBO,ROW_LNR_INPUT,LNR_CLOCK},
    {ROW_REMAP},
    {ROW_LANGUAGE,ROW_APPS,ROW_OPEN_APPS,ROW_SLEEP,ROW_LOG_LEVEL,ROW_VERSION},
    {ROW_SWITCHER,ROW_ROUND,ROW_RECENT},
    {ROW_OTG,ROW_CACHE,ROW_REBUILD},
    {ROW_CENTER,ROW_PILLS,ROW_LAYOUT,ROW_PALETTE,ROW_BG_PACK,ROW_BACKGROUNDS,ROW_DIM,ROW_WALL,ROW_FIT},
    {ROW_DATE,ROW_SYNC,ROW_BUMP}
};
static int lnr_group,lnr_inside,lnr_sub,lnr_cursors[10];
static int lnr_page_id(void) {return lnr_sub?5-lnr_sub:lnr_group;}
static int lnr_rows(int *rows) {
    int page=lnr_page_id(),n=0;
    for (int i=0;i<11 && lnr_pages[page][i];i++) {
        int id=lnr_pages[page][i];
        if (settings_row_available(id)) rows[n++]=id;
    }
    if (lnr_cursors[page]>=n) lnr_cursors[page]=n-1;
    return n;
}
static const char *lnr_setting_name(int id) {
    switch (id) {
    case LNR_RECENTS:return LNR_TEXT("Recientes","Recent games");
    case LNR_ADVANCED:return LNR_TEXT("Avanzado","Advanced");
    case LNR_STYLE:return LNR_TEXT("Personalizar","Customize");
    case LNR_CLOCK:return LNR_TEXT("Reloj emulado","Emulated clock");
    case ROW_FAV_FIRST:return LNR_TEXT("Favoritos primero","Favorites first");
    case ROW_LNR_INPUT:return LNR_TEXT("Velocidad Sondeo","Polling rate");
    case ROW_LNR_TURBO:return "Turbo LNR";
    case ROW_RETURN_LIST:return LNR_TEXT("Volver a la lista","Return to game list");
    case ROW_MEDIA:return LNR_TEXT("Imágenes de juego","Game images");
    case ROW_SYSTEM_ORDER:return LNR_TEXT("Ordenar sistemas","Sort systems");
    case ROW_SYSTEMS_VIEW:return LNR_TEXT("Vista de sistemas","Systems view");
    case ROW_GAME_AUDIO:return LNR_TEXT("Audio del juego","Game audio");
    case ROW_BUMP:return LNR_TEXT("Avance al reiniciar","Advance on restart");
    case ROW_GAME_ASPECT:return LNR_TEXT("Formato de pantalla","Game aspect ratio");
    case ROW_STOCKBAT:return LNR_TEXT("Indicador de batería","Battery indicator");
    case ROW_BATCOLOR:return LNR_TEXT("Color por nivel","Colour by level");
    case ROW_THEME:return LNR_TEXT("Tema","UI theme");
    case ROW_LAYOUT:return LNR_TEXT("Estilo de ajustes","Settings style");
    case ROW_PALETTE:return LNR_TEXT("Paleta","Theme colours");
    case ROW_PILLS:return LNR_TEXT("Resaltes","Decorative pills");
    case ROW_APPS:return LNR_TEXT("Apps en Ajustes","Apps in Settings");
    case ROW_OPEN_APPS:return LNR_TEXT("Abrir aplicaciones","Open Apps");
    case ROW_ROUND:return LNR_TEXT("Capturas redondeadas","Rounded screenshots");
    case ROW_SOURCE:return LNR_TEXT("Origen de ROMs","ROM source");
    case ROW_LOG_LEVEL:return LNR_TEXT("Registros","Logs");
    case ROW_VERSION:return LNR_TEXT("Versión del menú","Menu version");
    }
    if (lnr_es()) {
        switch(id) {
        case ROW_NAMES:return "Nombres de sistemas";
        case ROW_FONT:return "Fuente";
        case ROW_LANGUAGE:return "Idioma";
        case ROW_SOUNDS:return "Sonidos del menú";
        case ROW_VOLUME:return "Volumen";
        case ROW_AUTO:return "Autoguardado y carga";
        case ROW_DATE:return "Fecha y hora";
        case ROW_SLEEP:return "Desactivar suspensión";
        case ROW_REBUILD:return "Reconstruir caché";
        }
    }
    return tr(settings_rows[id].label);
}
static int lnr_editable(int id) {
    if(id<0) return 0;
    switch(settings_rows[id].type) {
    case RT_ORDER: case RT_HEADER: case RT_INFO: case RT_ACTION: case RT_CACHE_REBUILD:
    case RT_OPEN_APPS: case RT_RTC_TIME: case RT_RTC_SYNC: case RT_OTG_STATUS:return 0;
    default:return 1;
    }
}
static const char *lnr_help_for(int id) {
    switch(id) {
    case ROW_FAV_FIRST:return LNR_TEXT("Los favoritos encabezan cada lista","Pin favourites to the top of each list");
    case ROW_LNR_INPUT:
        return lnr_input_classic ? LNR_TEXT("Sondeo estándar de TreeFrogUI (8 ms)","Standard TreeFrogUI polling (8 ms)")
                                 : LNR_TEXT("Mejora tiempo de respuesta de los botones","Improves button response time");
    case ROW_LNR_TURBO:
        if (lnr_turbo==TURBO_AUTO) return LNR_TEXT("Solo FBA 2012 de CPS1 y Neo Geo","Only FBA 2012 for CPS1 and Neo Geo");
        if (lnr_turbo==TURBO_OFF) return LNR_TEXT("Audio y espera originales de PicoArch","Original audio and pacing in PicoArch");
        return LNR_TEXT("Audio y espera adaptativos en PicoArch","Adaptive audio and pacing in PicoArch");
    case ROW_RETURN_LIST:return LNR_TEXT("Al salir, se selecciona el mismo juego","On exit, highlight the same game");
    case ROW_MEDIA:
        if(lnr_media==LNR_ART_OFF)return LNR_TEXT("Sin lecturas de carátulas","Skip artwork lookups");
        if(lnr_media==LNR_ART_CLASSIC)return LNR_TEXT("Primero .res y luego las rutas clásicas","Use .res and legacy paths");
        return LNR_TEXT("Si falta, se busca en .res","Fall back to .res");
    case ROW_SOURCE:return otg_roms_available()?LNR_TEXT("Elige la unidad de juegos","Choose game storage"):LNR_TEXT("Conecta un disco OTG para cambiar","Connect OTG to switch storage");
    case ROW_LOG_LEVEL:
        if (!settings_log_level) return LNR_TEXT("Sin registros. Conserva tus partidas","No logs. Saves stay enabled");
        if (settings_log_level==1) return LNR_TEXT("Solo anota fallos al salir","Only log failed exits");
        if (settings_log_level==2) return LNR_TEXT("Mide en RAM y guarda al salir","Measure in RAM, save on exit");
        return LNR_TEXT("Incluye rutas y datos de diagnóstico","Includes paths and debug details");
    case ROW_SLEEP:return LNR_TEXT("Se aplica al reiniciar","Applied on restart");
    case ROW_LANGUAGE:
        if (language_index(lnr_es() ? "en_US" : "es_ES") >= 0)
            return LNR_TEXT("(A) English · Cambiar a inglés","(A) Español · Switch to Spanish");
        return LNR_TEXT("Se reinicia el menú al cambiar","Changing restarts the menu");
    case ROW_REMAP:return LNR_TEXT("(A) Asignar botones","(A) Map buttons");
    case ROW_HIDEEXT:return LNR_TEXT("Solo cambia el nombre mostrado","Display names only");
    case ROW_FONT:return LNR_TEXT("Se conservan los alfabetos adicionales","Extra scripts use fallback fonts");
    case ROW_ANIM:return LNR_TEXT("Transiciones y movimiento de selección","Transitions and selection motion");
    case ROW_REBUILD:return LNR_TEXT("Renueva las listas e imágenes","Refresh file and artwork lists");
    case ROW_BUMP:
        return d4_on_sf3500() ? LNR_TEXT("5 s · Mantén (X) para min o (Y) para h","5 s · Hold (X) for min or (Y) for hours")
                              : LNR_TEXT("Suma minutos al encender. 0 desactiva","Add minutes on startup. 0 turns it off");
    case ROW_DATE:return LNR_TEXT("(A) Editar la fecha y la hora","(A) Edit date and time");
    case ROW_SYNC:return LNR_TEXT("Sincroniza con un archivo USB","Sync from a USB file");
    case ROW_RESUME:return LNR_TEXT("Continúa al encender la consola","Continue at startup");
    case ROW_CACHE:return LNR_TEXT("Reutiliza las listas al volver","Reuse directory listings");
    case ROW_AUTO:return LNR_TEXT("Guarda al salir y carga al jugar","Save on exit and load on launch");
    case ROW_GAME_AUDIO:
        return lnr_audio ? LNR_TEXT("Mezcla ambos canales para el altavoz","Mix both channels for the speaker")
                         : LNR_TEXT("Canales separados para auriculares","Separate channels for headphones");
    case ROW_GAME_ASPECT:
        if(!settings_row_enabled(&settings_rows[id]))return LNR_TEXT("En GB350 se ajusta al pausar el juego","On GB350, adjust in the pause menu");
        if(lnr_aspect==1)return LNR_TEXT("PicoArch fuerza 4:3 al iniciar cada juego","PicoArch forces 4:3 at every launch");
        if(lnr_aspect==2)return LNR_TEXT("PicoArch fuerza 16:9 al iniciar cada juego","PicoArch forces 16:9 at every launch");
        return LNR_TEXT("Usa la proporción indicada por el núcleo","Use the aspect reported by the core");
    case ROW_NAMES:return LNR_TEXT("Nombres completos de las consolas","Use full system names");
    case ROW_THEME:return LNR_TEXT("Cambia el aspecto del lanzador","Choose the launcher theme");
    case ROW_SYSTEM_ORDER:return LNR_TEXT("Orden por familias o personalizado","Automatic by family or custom order");
    case ROW_SYSTEMS_VIEW:return LNR_TEXT("(Y) o (L2) alternan lista e iconos","(Y) or (L2) toggles list and icons");
    case ROW_ICONS:return LNR_TEXT("Para la lista y la rejilla de sistemas","For the systems list and grid");
    case ROW_STOCKBAT:
        if(settings_stock_battery)return LNR_TEXT("La consola lo actualiza al cambiar la carga","The device updates it as charge changes");
        if(frogui_battery_pct()<0)return LNR_TEXT("Sin lectura. Se conserva el original","No reading. Keeping the stock icon");
        return LNR_TEXT("LNR actualiza la carga cada minuto","LNR updates the charge every minute");
    case ROW_BATCOLOR:
        if(settings_stock_battery)return LNR_TEXT("Elige el indicador LNR para activarlo","Select the LNR indicator to enable it");
        if(frogui_battery_pct()<0)return LNR_TEXT("Sin lectura del sensor de batería","Battery sensor data unavailable");
        if(d4_on_sf3500()) return settings_battery_color ?
            LNR_TEXT("Rojo hasta 38 %, azul 39-69 %, verde 70 %+", "Red to 38%, blue 39-69%, green 70%+") :
            LNR_TEXT("Color del tema. Rojo al 38 % o menos","Theme colour. Red at 38% or below");
        return settings_battery_color ?
            LNR_TEXT("Rojo <30 %, azul 30-69 %, verde 70 %+", "Red <30%, blue 30-69%, green 70%+") :
            LNR_TEXT("Color del tema. Rojo con batería baja","Theme colour. Red for low battery");
    case ROW_VERSION:return "TreeFrogLNR   /   LaNaveRETRO";
    }
    if(id<0)return LNR_TEXT("(A) Abrir esta sección","(A) Open this section");
    if(!settings_row_enabled(&settings_rows[id]))return LNR_TEXT("Disponible en otros temas","Available with other themes");
    return lnr_setting_name(id);
}

/* Return true for a consumed navigation key. Keep original action handlers,
 * including the remapping wizard, RTC editing and storage selection. */
static int lnr_navigate(bool up,bool down,bool *left,bool *right) {
    int a=input_was_pressed(FROG_BTN_A), b=input_was_pressed(FROG_BTN_B);
    int rows[11], n=lnr_rows(rows), page=lnr_page_id();
    if(!(a||b||up||down||*left||*right))return 1;
    ++lnr_settings_rev;
    if(!lnr_inside){
        if(b){settings_folder_section=-1;settings_menu_idx=ROW_MEDIA;return 0;}
        if(up||down)lnr_group=(lnr_group+(down?1:5))%6;
        if(a||*right)lnr_inside=1;
        n=lnr_rows(rows);page=lnr_page_id();
    }else if(b){
        if(lnr_sub)lnr_sub=0;else lnr_inside=0;
        return 1;
    }else if(up||down){
        lnr_cursors[page]=(lnr_cursors[page]+(down?1:n-1))%n;
    }else{
        int id=rows[lnr_cursors[page]];
        if(id<0){
            if(a||*right)lnr_sub=id;
            return 1;
        }
        settings_menu_idx=id;
        if(!settings_row_enabled(&settings_rows[id]))return 1;
        if(a&&lnr_editable(id)){
            if(id==ROW_THEME)return 1;
            *right=true;
        }
        if(a && id==ROW_VERSION)return 1;
        return 0;
    }
    int id=rows[lnr_cursors[page]];
    settings_menu_idx=id>=0?id:ROW_MEDIA;
    return 1;
}

static const char *lnr_layout_label(void) {
    if(settings_explore_layout==STYLE_SYSTEM) return LNR_TEXT("Iconos","Icons");
    if(settings_explore_layout==STYLE_HORIZONTAL) return LNR_TEXT("Carrusel","Carousel");
    return LNR_TEXT("Lista","List");
}

static void rtc_bump_label(char *out,size_t cap) {
    int s=settings_rtc_bump_seconds;
    if (!d4_on_sf3500()) snprintf(out,cap,"%d min",s/60);
    else if (!s) snprintf(out,cap,"%s",LNR_TEXT("0 s · Desactivado","0 s · Off"));
    else if (s<60) snprintf(out,cap,"%d s",s);
    else if (s%3600==0) snprintf(out,cap,"%d h",s/3600);
    else if (s<3600) snprintf(out,cap,"%d min %02d s",s/60,s%60);
    else snprintf(out,cap,"%02d:%02d:%02d",s/3600,s/60%60,s%60);
}

static const char *lnr_input_label(void) {
    return lnr_input_classic ? LNR_TEXT("Clásica (Stock)","Classic (Stock)")
                             : LNR_TEXT("Rápida (LNR)","Fast (LNR)");
}

static void lnr_option_value(int id,char *out,size_t cap) {
    const SRow *r=&settings_rows[id];
    const char *s="";
    char key[64];
    switch(r->type) {
    case RT_INFO:s=LNR_RELEASE;break;
    case RT_MEDIA:s=lnr_media_name();break;
    case RT_CHOICE:
        if(id==ROW_LNR_INPUT) s=lnr_input_label();
        if(id==ROW_LNR_TURBO) {
            static const char *const es[]={"Activado","Automático","Desactivado"};
            static const char *const en[]={"Enabled","Automatic","Disabled"};
            s=(lnr_es()?es:en)[lnr_turbo];
        }
        if(id==ROW_LOG_LEVEL) {
            static const char *const es[]={"Apagados","Solo errores","Rendimiento","Completo"};
            static const char *const en[]={"Off","Errors only","Performance","Full"};
            s=(lnr_es()?es:en)[settings_log_level];
        }
        if(id==ROW_SYSTEMS_VIEW) s=lnr_layout_label();
        if(id==ROW_GAME_AUDIO) s=lnr_audio?"Mono":LNR_TEXT("Estéreo","Stereo");
        if(id==ROW_GAME_ASPECT) s=!settings_row_enabled(r)?LNR_TEXT("En pausa","On pause"):
                                lnr_aspect?lnr_aspect_keys[lnr_aspect]:LNR_TEXT("Núcleo","Core");
        break;
    case RT_UI_THEME:s=ui_theme_name(ui_theme_index());break;
    case RT_SETTINGS_LAYOUT:s=lnr_es()?(settings_layout?"Carpetas":"Secciones"):settings_layout_names[settings_layout];break;
    case RT_FONT:
        s=font_count?font_disp[settings_font_idx]:"-";
        if (!strcmp(s,"AtkinsonHyperlegible-Bold"))s="Atkinson Bold";
        break;
    case RT_PALETTE:s=theme_get_name(settings_theme_idx);break;
    case RT_THEME_PACK:s=theme_pack_disp[settings_theme_pack_idx];break;
    case RT_ICON_PACK:s=icon_pack_disp[settings_icon_pack_idx];break;
    case RT_WALLPAPER:
        s=wallpaper_label();
        if(lnr_es() && !strcmp(s,"None"))s="Ninguno";
        break;
    case RT_WALLFIT:{
        static const char *const es[WALL_FIT_N]={"Rellenar","Ajustar","Estirar","Centrar","Mosaico"};
        s=lnr_es()?es[settings_wallpaper_fit]:wallpaper_fit_names[settings_wallpaper_fit];
        break;
    }
    case RT_LANGUAGE:
        snprintf(key,sizeof key,"language.%s",i18n_language_code_at(settings_language));
        s=tr_or(key,i18n_language_code_at(settings_language));break;
    case RT_ROM_SOURCE:s=settings_rom_source && otg_roms_available()?"OTG":"microSD";break;
    case RT_OTG_STATUS:s=tr(otg_roms_available()?"value.connected":"value.not_connected");break;
    case RT_TOGGLE:
        if(id==ROW_STOCKBAT) s=*r->val?LNR_TEXT("Original","Stock"):"LNR";
        else if(id==ROW_BATCOLOR && settings_stock_battery) s="-";
        else s=lnr_es()?(*r->val?"Sí":"No"):tr(*r->val?"value.on":"value.off");
        break;
    case RT_RANGE:
        if(id==ROW_BUMP) rtc_bump_label(out,cap);
        else snprintf(out,cap,id==ROW_SIZE?"%d":"%d%%",*r->val);
        return;
    case RT_RTC_TIME:{
        struct tm value=settings_rtc_edit_time;
        if(!settings_rtc_edit_active){time_t t=time(NULL);localtime_r(&t,&value);}
        int fields[]={value.tm_year+1900,value.tm_mon+1,value.tm_mday,value.tm_hour,value.tm_min};
        size_t used=0;
        for(int i=0;i<RTC_FIELD_COUNT && used<cap;i++) {
            int on=settings_rtc_edit_active && i==settings_rtc_edit_field;
            used+=snprintf(out+used,cap-used,"%s%s%02d%s",!i?"":i<3?"-":i==3?" ":":",
                           on?"[":"",fields[i],on?"]":"");
        }
        return;
    }
    default:break;
    }
    if(lnr_es() && !strcmp(s,"Default"))s="Por defecto";
    snprintf(out,cap,"%s",s);
}

static void lnr_draw_battery(void) {
    int pct=frogui_battery_pct();
    if(pct<0)return;
    char text[8];
    snprintf(text,sizeof text,"%d%%",pct);
    lnr_view_fit(framebuffer,text,SCREEN_WIDTH-PADDING-UI_S(29)-62,17,54,17,frogui_battery_low(pct)?0xfa89:COLOR_TEXT,2);
    font_set_render_scale(100);
    render_battery(framebuffer,pct);
}

static void lnr_draw_settings(void) {
    LnrOptions v={.group={LNR_TEXT("Biblioteca","Library"),LNR_TEXT("Apariencia","Appearance"),
        LNR_TEXT("Pantalla y sonido","Screen & sound"),LNR_TEXT("Partidas","Gameplay"),
        LNR_TEXT("Controles","Controls"),LNR_TEXT("Sistema","System")},
        .inside=lnr_inside,.category=lnr_group,.edit_time=settings_rtc_edit_active};
    int rows[11];
    v.total=lnr_rows(rows);
    v.cursor=lnr_cursors[lnr_page_id()];
    v.start=v.cursor<6?0:v.cursor-5;
    for(int i=0;i+v.start<v.total&&i<6;i++) {
        LnrOption *item=&v.rows[i];
        int id=rows[v.start+i];
        item->name=lnr_setting_name(id);
        item->enabled=id<0 || (settings_row_enabled(&settings_rows[id]) &&
                      (id!=ROW_SOURCE||otg_roms_available()) && id!=ROW_OTG);
        item->editable=lnr_editable(id)&&item->enabled;
        if(id>=0)lnr_option_value(id,item->value,sizeof item->value);
    }
    int id=rows[v.cursor];
    if(id==ROW_MEDIA) {
        static const char *const paths[]={"","media/boxes","media/images","media/wheels",""};
        v.source=paths[lnr_media];
    }
    v.help=settings_rtc_edit_active?LNR_TEXT("Cruceta · (A) Guardar · (B) Cancelar","D-pad to edit. (A) Save (B) Cancel"):lnr_help_for(id);
    lnr_view_options(framebuffer,&v);
    lnr_draw_battery();
}

static void lnr_system_icons(LnrList *v);
static void lnr_draw_browser(void) {
    LnrList v = {0};
    v.apps = viewing_apps || apps_browsing;
    v.root = !v.apps && !viewing_recents && !viewing_favourites && !viewing_search &&
             !strcmp(current_path,ROMS_PATH);
    v.can_search = !viewing_recents && !viewing_favourites && !viewing_search && !v.apps;
    v.can_select = v.can_search && entry_count;
    v.title = viewing_search ? LNR_TEXT("BÚSQUEDA","SEARCH") :
        viewing_favourites ? LNR_TEXT("FAVORITOS","FAVORITES") :
        viewing_recents ? LNR_TEXT("RECIENTES","RECENT") :
        v.root ? LNR_TEXT("SISTEMAS","SYSTEMS") :
        viewing_apps ? "APPS" : system_display_name(get_basename(current_path));
    v.count=entry_count;
    if (selected_index<0 || selected_index>=entry_count) selected_index=0;
    v.current=selected_index;
    v.first=scroll_offset;
    if(v.current<v.first) v.first=v.current;
    if(v.current>=v.first+LNR_ITEMS)v.first=v.current-LNR_ITEMS+1;
    if(v.first>entry_count-LNR_ITEMS)v.first=entry_count-LNR_ITEMS;
    if(v.first<0)v.first=0;
    v.grid=v.root && settings_explore_layout==STYLE_SYSTEM;
    if(v.grid) v.first=v.current/LNR_ITEMS*LNR_ITEMS;
    scroll_offset=v.first;
    int use_path=!v.apps&&!viewing_favourites&&!viewing_recents&&!viewing_search;
    for(int i=0;i<LNR_ITEMS && i+v.first<entry_count;i++){
        int id=v.first+i;
        const DirEntry *e=&entries[id];
        const char *name=entry_label(e);
        if(v.root && !strcmp(name,FAVOURITES_ENTRY_NAME)) {
            name=LNR_TEXT("Favoritos","Favourites");
            v.stars |= 1u<<i;
        }
        if(e->is_dir){
            v.dirs|=1u<<i;
            if(v.root) name=system_display_name(e->name);
            else if(viewing_apps)name=app_label(e->name);
        }
        snprintf(v.rows[i],sizeof v.rows[i],"%s",name);
        if(!e->is_dir && !v.apps && !viewing_recents && !viewing_favourites) {
            char stem[256];
            snprintf(stem,sizeof stem,"%s",e->name);
            char *dot=strrchr(stem,'.');
            if(dot && dot!=stem) {
                if(!e->title && (settings_hide_extensions || !strcasecmp(dot,".sh")))
                    v.rows[i][dot-stem]=0;
                *dot=0;
            }
            if(viewing_search && id<search_results_count && favorites_has_path(search_results[id].path))
                v.stars|=1u<<i;
            if(use_path && favorites_get_count()>0) {
                char full[MAX_PATH_LEN];
                int len=snprintf(full,sizeof full,"%s/%s",current_path,e->name);
                if(len>0 && (size_t)len<sizeof full && favorites_has_path(full))v.stars|=1u<<i;
            }
        }
    }
    const char *path=NULL;
    char normal[1024];
    if(entry_count && !v.apps && !entries[v.current].is_dir) {
        const char *n=entries[v.current].name;
        if(viewing_favourites && v.current<favorites_get_count())
            path=favorites_get_list()[v.current].full_path;
        else if(viewing_recents && v.current<recent_games_get_count())
            path=recent_games_get_list()[v.current].full_path;
        else if(viewing_search && v.current<search_results_count)
            path=search_results[v.current].path;
        else if(use_path && strcmp(n,SETTINGS_ENTRY_NAME) && strcmp(n,RECENTS_ENTRY_NAME) &&
                strcmp(n,FAVOURITES_ENTRY_NAME)) {
            snprintf(normal,sizeof normal,"%s/%s",current_path,n);
            path=normal;
        }
    }
    if(v.grid || (v.root && entry_count && entries[v.current].is_dir)) {
        lnr_art_leave();
        v.split=!v.grid;
        lnr_system_icons(&v);
    } else if(path) {
        v.game=1;
        v.can_fav=use_path||viewing_search;
        v.remove=viewing_favourites || !!(v.stars&(1u<<(v.current-v.first)));
        v.split=lnr_media!=LNR_ART_OFF;
        lnr_list_focus(path,v.current,v.count);
        v.image=lnr_art_get(path,v.current);
        v.missing=!v.image && lnr_art_ready();
    } else lnr_art_leave();
    lnr_view_list(framebuffer,&v);
    lnr_draw_battery();
}
