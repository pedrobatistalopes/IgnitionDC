#ifndef IGN_DC_FEATURES_H
#define IGN_DC_FEATURES_H
#include "types.h"
#include <stddef.h>
const char *dc_translate(const char *text);
int dc_snprintf(char *dst,size_t cap,const char *fmt,...);
void dc_ui_setup(void);
void dc_hud_caption(const char *text,int x,int y,int scale);
int dc_ui_draw(void);
int dc_ui_key(int key);
void dc_brazil_flag(u8 *pixels, const u8 *palette, int lit);
#ifdef IGN_DC_BOOT_DIAG
extern char g_dc_input_status[64];
#endif
void dc_vmu_init(void);
void dc_vmu_poll(void);
void dc_vmu_changed(const char *name);
const char *dc_vmu_status(void);
void dc_vmu_request(void);
#endif
