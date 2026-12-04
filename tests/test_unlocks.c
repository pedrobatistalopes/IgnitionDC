/* Loading a locked profile must not override opt-in completion mode, nor
 * change the normal profile or enable any of the visual cheat effects. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "frontend/frontend.h"
#include "settings.h"
#include "menu/pages.h"
#include "startup.h"
#include "vfs.h"

static int failed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); failed=1; } } while (0)

int main(void)
{
    char folder[]="/tmp/ignition-unlocks-XXXXXX", path[128];
    u8 saved[SETTINGS_SIZE], disk[SETTINGS_SIZE];
    FILE *fp;
    if (!mkdtemp(folder)) { perror("mkdtemp"); return 1; }
    snprintf(path,sizeof(path),"%s/ign_win.btz",folder);
    settings_defaults();
    settings_set(SET_SFX_VOLUME,37);
    settings_set(0x040,4);
    memcpy(saved,g_settings,sizeof(saved));
    fp=fopen(path,"wb");
    if (!fp) { perror(path); rmdir(folder); return 1; }
    CHECK(fwrite(saved,1,sizeof(saved),fp)==sizeof(saved));
    CHECK(fclose(fp)==0);
    vfs_set_root(folder);

    g_unlock_all=0;
    menu_setup();
    CHECK(settings_get(0x587)==0 && settings_get(0x58b)==0);
    CHECK(g_frontend_pages[15]->items[0].max==0);
    CHECK(settings_get(SET_SFX_VOLUME)==37);

    g_unlock_all=1;
    menu_setup();
    CHECK(settings_get(0x587)==3 && settings_get(0x58b)==1);
    CHECK(settings_get(SET_SFX_VOLUME)==37 && settings_get(0x040)==4);
    for (int lang=0; lang<MENU_LANGUAGES; lang++)
        CHECK(g_frontend_page_rows[lang][15]->items[0].max==3);
    for (int i=0; i<10; i++) CHECK(g_cheats[i]==0);
    for (int i=0; i<SETTINGS_SIZE; i++)
        if (i<0x587 || i>=0x58f) CHECK(g_settings[i]==saved[i] || (i>=0x507 && i<0x56b));

    /* A compact save preserves real progression without persisting the cheat. */
    settings_copy_save(disk,g_settings);
    s32 stored_completion,stored_bonus;
    memcpy(&stored_completion,disk+0x587,4);
    memcpy(&stored_bonus,disk+0x58b,4);
    CHECK(stored_completion==0 && stored_bonus==0);
    CHECK(settings_get(0x587)==3 && settings_get(0x58b)==1);
    CHECK(!memcmp(disk+SET_PLAYER1_NAME,g_settings+SET_PLAYER1_NAME,15));
    menu_refresh_unlocks();
    CHECK(g_car_count==11);
    for (int i=0;i<11;i++) CHECK(g_car_order[i]==i);
    CHECK(g_frontend_pages[6]->items[6].kind==1 && g_frontend_pages[6]->items[7].kind==1);
    g_unlock_all=0;
    menu_refresh_unlocks();
    CHECK(g_car_count==7);
    CHECK(settings_get(0x587)==0 && settings_get(0x58b)==0);
    CHECK(g_frontend_pages[6]->items[6].kind==0 && g_frontend_pages[6]->items[7].kind==0);
    g_unlock_all=1;
    menu_refresh_unlocks();
    CHECK(g_car_count==11);

    /* menu_setup itself must not overwrite the saved progression. */
    fp=fopen(path,"rb");
    CHECK(fp!=NULL);
    if (fp) {
        CHECK(fread(disk,1,sizeof(disk),fp)==sizeof(disk));
        CHECK(memcmp(disk,saved,sizeof(disk))==0);
        fclose(fp);
    }
    g_unlock_all=0;
    menu_setup();
    CHECK(settings_get(0x587)==0 && settings_get(0x58b)==0);
    CHECK(g_frontend_pages[15]->items[0].max==0);
    /* Disabling the switch preserves rewards earned before it was enabled. */
    settings_set(0x587,2);
    settings_set(0x58b,0);
    g_unlock_all=1;
    menu_refresh_unlocks();
    CHECK(g_car_count==11);
    g_unlock_all=0;
    menu_refresh_unlocks();
    CHECK(settings_get(0x587)==2 && settings_get(0x58b)==0);
    CHECK(g_car_count==9);
    CHECK(g_frontend_pages[15]->items[0].max==2);
    unlink(path);
    rmdir(folder);
    puts(failed ? "FAIL" : "test_unlocks: ok");
    return failed;
}
