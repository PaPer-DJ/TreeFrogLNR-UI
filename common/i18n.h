#ifndef TREEFROG_I18N_H
#define TREEFROG_I18N_H

/* PicoArch and the menu have independent translation tables.  When the host
 * loads this core RTLD_GLOBAL, its exported i18n_current_language and tr_or
 * must not interpose on the core's own calls.  Keep the helpers accessible
 * through the core handle for integration tests. */
#if defined(LNR_CORE_I18N) && defined(__GNUC__)
#pragma GCC visibility push(protected)
#endif

/* Shared FrogUI/PicoArch runtime language-pack loader. Packs are flat UTF-8
 * JSON at /mnt/sdcard/frogui/lang/builtin/<locale>.json. */
int i18n_init(const char *language);
int i18n_scan_languages(void);
int i18n_language_count(void);
const char *i18n_language_code_at(int index);
int i18n_init_from_settings(void);
const char *tr(const char *key);
const char *tr_or(const char *key, const char *fallback);
const char *get_default_language_font_name(const char *global_fallback);
const char *i18n_current_language(void);
const char *i18n_language_name(void);
int i18n_value_count(void);
const char *i18n_key_at(int index);
const char *i18n_value_at(int index);

#if defined(LNR_CORE_I18N) && defined(__GNUC__)
#pragma GCC visibility pop
#endif

#endif
