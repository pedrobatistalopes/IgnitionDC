/* Self-contained real-asset smoke test, then A enters the game from GD-ROM. */
#include <kos.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include "pic.h"
#include "gfx.h"
#include "platform/platform.h"
#include "vfs.h"
#include "features.h"
#include "controller.h"
KOS_INIT_FLAGS(INIT_DEFAULT & ~INIT_NET);
extern unsigned char romdisk_data[];
KOS_INIT_ROMDISK(romdisk_data);
extern int ignition_main(int argc, char **argv);
_Static_assert(sizeof(void *) == 4, "Dreamcast pointers must be 32 bits");
_Static_assert(sizeof(long) == 4, "Dreamcast long must be 32 bits");
extern void dc_debug_init(void);
extern int g_dc_scripted_input;
int main(void)
{
#ifndef IGN_DC_QUIET
    dc_debug_init();
#endif
    FILE *f = fopen("/rd/boot.pic", "rb");
    long size;
    u8 *p;
    if (!f) { perror("/rd/boot.pic"); return 1; }
    fseek(f,0,SEEK_END); size=ftell(f); rewind(f);
    if (size < PIC_PIXELS) { fclose(f); return 1; }
    p=malloc(size);
    if (!p || fread(p,1,size,f)!=(size_t)size) return 1;
    fclose(f);
    int w=pic_width(p), h=pic_height(p);
    if (pic_u16(p,4)!=PIC_MAGIC || w<=0 || h<=0 || (size_t)w*h > (size_t)size-PIC_PIXELS) return 1;
#ifndef IGN_DC_QUIET
    printf("DC smoke: real CANADA.PIC %dx%d, %ld bytes; A starts game from /cd\n",w,h,size);
#endif
    if (!gfx_init()) return 1;
#ifndef IGN_DC_SMOKE_ONLY
    vfs_set_root("/cd");
#ifndef IGN_DC_QUIET
    DIR *dir = opendir("/cd");
    struct dirent *e;
    while (dir && (e=readdir(dir))) printf("CD entry: %s\n",e->d_name);
    if (dir) closedir(dir);
#endif
#endif
#ifndef IGN_DC_SMOKE_ONLY
    uint64_t shown = timer_ms_gettime64();
#endif
    for (;;) {
#ifndef IGN_DC_SMOKE_ONLY
        cont_state_t controller;
        bool ready = dc_controller_poll(0, &controller);
#endif
        gfx_draw_screen(pic_pixels(p),w,h,w,pic_palette(p),4.0f/3.0f);
#ifndef IGN_DC_SMOKE_ONLY
        if (ready && (controller.buttons & CONT_A)) break;
        if (timer_ms_gettime64()-shown > 3000) {
            FILE *disc = vfs_fopen("BALTAZAR/DATA/MENU.COL", "rb");
            if (disc) { fclose(disc); break; }
        }
#endif
        thd_sleep(10);
    }
    free(p);
#ifndef IGN_DC_SMOKE_ONLY
    /* Optional scripted test disc. Retail/prototype discs have no DC_TEST.TXT. */
    FILE *test = vfs_fopen("DC_TEST.TXT", "r");
    if (test) {
        g_dc_scripted_input = 1;
        printf("DC test: scheduled input only\n");
        unsigned ms, key, hold;
        char line[128];
        while (fgets(line, sizeof(line), test))
            if (sscanf(line, "%u %x %u", &ms, &key, &hold) == 3)
                plat_schedule_key(ms, key, hold);
        fclose(test);
    }
#ifndef IGN_DC_BOOT_DIAG
    dc_vmu_init();
#endif
    char *args[]={"ignition","--data","/cd","--soft3d","--res","0",NULL};
    return ignition_main(6,args);
#else
    return 0;
#endif
}
