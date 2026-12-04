/* KallistiOS host. Timing stays in the engine's original 36 Hz scheduler. */
#include <kos.h>
#include "platform/platform.h"
#include "platform/common.h"
#include "app.h"
#include "game.h"
#include "race/init.h"
#ifdef IGN_DC_30FPS_TEST
#include "audio.h"
#include "race/race.h"
#endif
#include "../../platforms/dreamcast/features.h"
#include "../../platforms/dreamcast/controller.h"
#ifdef IGN_DC_UNLOCK_ALL
#include "frontend/frontend.h"
#include "menu/engine.h"
#include "menu/pages.h"
#include "settings.h"
#include "startup.h"
#endif


extern int g_menu_active;
extern void dc_audio_report(void);
int g_dc_scripted_input;
#ifdef IGN_DC_BOOT_DIAG
char g_dc_input_status[64];
#endif
static int quit;
static uint64_t epoch;
u32 plat_time_ms(void)
{
    uint64_t now = timer_ms_gettime64();
    if (!epoch) epoch = now;
    return (u32)(now - epoch);
}
int plat_window_open(const char *title, int w, int h, int fullscreen)
{ g_app_active = 1; return 1; }
void plat_window_size(int w, int h, int *ow, int *oh) { *ow=0; *oh=0; }
void plat_destroy_window(void) { }
void plat_drawable_size(int *w, int *h) { *w=640; *h=480; }
void plat_present(void) { }
static u32 controller_buttons(const cont_state_t *c)
{
    u32 b = 0;
    if (!c) return 0;
    if ((c->buttons & CONT_DPAD_LEFT) || c->joyx < -32) b |= PAD_LEFT;
    if ((c->buttons & CONT_DPAD_RIGHT) || c->joyx > 32) b |= PAD_RIGHT;
    if ((c->buttons & CONT_DPAD_UP) || c->joyy < -32) b |= PAD_UP;
    if ((c->buttons & CONT_DPAD_DOWN) || c->joyy > 32) b |= PAD_DOWN;
    if (c->buttons & CONT_A) b |= PAD_A;
    if (c->buttons & CONT_B) b |= PAD_B;
    if (c->buttons & CONT_X) b |= PAD_X;
    if (c->buttons & CONT_Y) b |= PAD_Y;
    if (c->buttons & CONT_START) b |= PAD_START;
    if (c->ltrig > 32) b |= PAD_L;
    if (c->rtrig > 32) b |= PAD_R;
    return b;
}

void plat_pump_events(void)
{
    u32 buttons[2] = {0};
#ifdef IGN_DC_30FPS_TEST
    static bool was_paused, suppress_confirm[2];
    bool paused = g_race_running == 1 && r_494990;
#endif
#ifdef IGN_DC_BOOT_DIAG
    bool primary_ready = false;
    unsigned primary_buttons = 0;
#endif
    for (int port = 0; port < 2; port++) {
        cont_state_t controller;
        bool ready = !g_dc_scripted_input && dc_controller_poll(port, &controller);
        struct plat_stick *stick = &g_plat_sticks[port];
        stick->present = ready;
        if (ready) {
            buttons[port] = controller_buttons(&controller);
#ifdef IGN_DC_30FPS_TEST
            /* A switches from accelerator to confirm on pause. Require a
             * release before an already held accelerator can resume play. */
            if (!paused || !(buttons[port] & PAD_A)) suppress_confirm[port] = false;
            else if (!was_paused) suppress_confirm[port] = true;
            if (suppress_confirm[port]) buttons[port] &= ~PAD_A;
#endif
            stick->x = controller.joyx * 100 / 128;
            stick->y = (g_race_running == 1 && r_494990 == 0 && r_5530a8 == 0)
                     ? 0 : controller.joyy * 100 / 128;
            stick->buttons[0] = !!(buttons[port] & PAD_A);
            stick->buttons[1] = !!(controller.buttons & CONT_X);
#ifdef IGN_DC_BOOT_DIAG
            if (port == 0) {
                primary_ready = true;
                primary_buttons = controller.buttons;
            }
#endif
        }
    }
#ifdef IGN_DC_30FPS_TEST
    was_paused = paused;
#endif
    u32 b = buttons[0];
#ifndef IGN_DC_QUIET
    static u32 last_buttons;
    if (b != last_buttons) {
        printf("DC Maple buttons: %08lx at %lu ms\n",(unsigned long)b,(unsigned long)plat_time_ms());
        last_buttons=b;
    }
#endif
#ifdef IGN_DC_BOOT_DIAG
    static unsigned last_pressed;
    if (primary_buttons) last_pressed = primary_buttons;
    snprintf(g_dc_input_status, sizeof(g_dc_input_status),
             "CONTROLE %s  ULTIMO %04X  TEMPO %03lu", primary_ready ? "OK" : "SEM SINAL",
             last_pressed, (unsigned long)(plat_time_ms() / 1000 % 1000));
#endif
    plat_pad_update_pair(b, buttons[1]);
    plat_run_scheduled();
}
int plat_run_with(int (*frame)(void *), void *user)
{
    while (!quit) {
        plat_pump_events();
        if (!frame(user)) break;
        thd_pass();
    }
    plat_audio_close();
    return 0;
}
static int tick(void *user)
{
#ifndef IGN_DC_QUIET
    static int last_menu=-1, last_load=-1, last_race=-1;
#endif
#ifdef IGN_DC_30FPS_TEST
    static uint64_t next_race_frame;
    static int last_pause;
    if (g_race_running == 1) {
        const uint64_t interval = 1000000 / 30;
        uint64_t now = timer_us_gettime64();

        if (now < next_race_frame) {
            return 1;
        }
        if (!next_race_frame || now - next_race_frame >= interval) {
            next_race_frame = now;
        }
        next_race_frame += interval;
    } else {
        next_race_frame = 0;
    }
#endif
    int result = app_tick();
#ifdef IGN_DC_30FPS_TEST
    int paused = g_race_running == 1 && r_494990 && g_race_net.mode == NET_MODE_NONE;
    if (paused != last_pause) {
        audio_voices_pause(paused);
        last_pause = paused;
#ifndef IGN_DC_QUIET
        printf("DC test: race effects %s at %lu ms\n", paused ? "paused" : "resumed",
               (unsigned long)plat_time_ms());
#endif
    }
#endif
#ifndef IGN_DC_QUIET
    if (g_menu_active != last_menu || g_race_load_stage != last_load || g_race_running != last_race) {
        printf("DC state: menu=%d load=%d race=%d ms=%lu\n",g_menu_active,g_race_load_stage,g_race_running,(unsigned long)plat_time_ms());
        if (g_race_running && last_race != 1) malloc_stats();
        last_menu=g_menu_active; last_load=g_race_load_stage; last_race=g_race_running;
    }
#ifdef IGN_DC_UNLOCK_ALL
    static const struct menu_page *last_page;
    if (g_menu_active && g_menu_view.page != last_page) {
        int page_index=-1;
        for (int i=0;i<MENU_PAGE_TABLE;i++)
            if (g_frontend_pages[i]==g_menu_view.page) page_index=i;
        printf("Unlock menu: page=%d cars=%ld car_choice=%ld track_choice=%ld effects=%ld%ld%ld%ld%ld\n",
               page_index,(long)g_car_count,(long)settings_get(0x040),(long)settings_get(0x0f3),
               (long)g_cheats[0],(long)g_cheats[3],(long)g_cheats[4],(long)g_cheats[5],(long)g_cheats[6]);
        last_page=g_menu_view.page;
    }
#endif
    dc_audio_report();
#endif
    dc_vmu_poll();
    return result;
}
int plat_run(void) { return plat_run_with(tick, NULL); }
void plat_request_quit(void) { quit=1; }
const char *plat_host_pref_dir(void) { return "/ram"; }
const char *plat_host_exe_dir(void) { return "/cd"; }
int plat_net_open(u16 port) { return 0; }
void plat_net_close(void) { }
int plat_net_send(const struct plat_net_addr *to,const void *buf,int size) { return 0; }
int plat_net_recv(struct plat_net_addr *from,void *buf,int size) { return 0; }
void plat_net_wait(u32 ms) { thd_sleep(ms); }
int plat_net_resolve(const char *name,u32 *ip) { return 0; }

/* KOS newlib has no access(); CD discovery only tests readability. */
int access(const char *path, int mode)
{
    struct stat st;
    return stat(path, &st);
}
