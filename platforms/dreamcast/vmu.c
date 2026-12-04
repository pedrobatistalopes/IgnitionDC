/* Compact, checksummed profile save. LCD artwork occupies no VMU blocks. */
#include <kos.h>
#include <dc/vmu_pkg.h>
#include <dc/vmufs.h>
#include <dc/vmu_fb.h>
#include <dc/maple/vmu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "features.h"
#include "save_codec.h"
#if __has_include("assets.h")
#include "assets.h"
#define DC_VMU_ART 1
#endif
#include "settings.h"
#include "frontend/frontend.h"
#include "frontend/state.h"
#include "menu/engine.h"
#include "game.h"
#include "vfs.h"

extern int g_menu_active;

enum { RAW_SIZE=SETTINGS_SIZE+13, PACK_SIZE=RAW_SIZE+32 };
static unsigned char s_previous[RAW_SIZE];
static int s_have_previous,s_dirty,s_loaded,s_blocks,s_user_request;
static uint64_t s_changed;
#ifdef DC_VMU_ART
static uint64_t s_lcd;
static unsigned s_lcd_mask;
#endif
static char s_status[64]="VMU: AGUARDANDO";
static const char s_filename[]="IGNITION_BR";

static void wr16(unsigned char *p,unsigned n) {p[0]=n;p[1]=n>>8;}
static unsigned rd16(const unsigned char *p) {return p[0]|p[1]<<8;}
static void wr32(unsigned char *p,uint32_t n) {for(int i=0;i<4;i++)p[i]=n>>(8*i);}
static uint32_t rd32(const unsigned char *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}

static void snapshot(unsigned char *raw)
{
    settings_copy_save(raw,g_settings);
    memcpy(raw+SETTINGS_SIZE,g_settings+SET_RENDERER,12);
    raw[SETTINGS_SIZE+12]=g_unlock_all!=0;
}
static void restore_overlay(const unsigned char *raw)
{
    FILE *f=vfs_fopen("ign_win.btz","wb");
    if(f){fwrite(raw,1,SETTINGS_SIZE,f);fclose(f);}
    f=vfs_fopen("ign_port.cfg","wb");
    if(f){fwrite(raw+SETTINGS_SIZE,1,12,f);fclose(f);}
    g_unlock_all=raw[SETTINGS_SIZE+12]!=0;
}
void dc_vmu_init(void)
{
    maple_device_t *dev=maple_enum_type(0,MAPLE_FUNC_MEMCARD);
    void *file=NULL; int size=0; vmu_pkg_t pkg;
    if(!dev){snprintf(s_status,sizeof(s_status),"SEM VMU - PROGRESSO NA RAM");return;}
    if(vmufs_read(dev,s_filename,&file,&size)<0){snprintf(s_status,sizeof(s_status),"VMU: NOVO PERFIL");return;}
    unsigned char raw[RAW_SIZE];
    if(size >= (int)sizeof(vmu_hdr_t) && vmu_pkg_parse(file,size,&pkg)==0 && !strcmp(pkg.app_id,"IGNITION_BR")
        && pkg.data_len>=16
        && (!memcmp(pkg.data,"IGNBR001",8) || !memcmp(pkg.data,"IGNBR002",8))
        && rd16(pkg.data+8)==RAW_SIZE && rd16(pkg.data+10)==(unsigned)pkg.data_len-16
        && dc_save_unpack(pkg.data+16,pkg.data_len-16,raw,sizeof(raw))
        && dc_save_checksum(raw,sizeof(raw))==rd32(pkg.data+12)
        && rd32(raw)==SETTINGS_VERSION && raw[SETTINGS_SIZE+12]<=1) {
#ifdef IGN_DC_PTBR
        if (!memcmp(pkg.data, "IGNBR001", 8) && rd32(raw + SET_LANGUAGE) == 0)
            wr32(raw + SET_LANGUAGE, LANGUAGE_BRAZIL);
#endif
        restore_overlay(raw); s_loaded=1; s_blocks=(size+511)/512;
        snprintf(s_status,sizeof(s_status),"VMU: PERFIL CARREGADO (%d BLOCOS)",s_blocks);
        printf("DC VMU: loaded profile, %d blocks, name=%.14s\n",s_blocks,raw+SET_PLAYER1_NAME);
    } else {
        /* Preserve an unreadable existing save until a deliberate save request. */
        s_loaded=-1;
        snprintf(s_status,sizeof(s_status),"VMU: SAVE INVALIDO - Y PARA SALVAR");
        printf("DC VMU: invalid save preserved\n");
    }
    free(file);
}
void dc_vmu_changed(const char *name)
{
    if(!strcasecmp(name,"ign_win.btz") || !strcasecmp(name,"ign_port.cfg")) {
        s_dirty=1; s_changed=timer_ms_gettime64();
    }
}
void dc_vmu_request(void)
{
    s_loaded=0; s_dirty=1; s_changed=0; s_have_previous=0; s_user_request=1;
}
const char *dc_vmu_status(void) {return s_status;}
void dc_vmu_poll(void)
{
#ifdef IGN_DC_BOOT_DIAG
    return;
#else
    /* Keep synchronous Maple storage operations out of language selection
     * and the opening movie. */
    if (g_menu_active && (g_menu_view.page == g_frontend_pages[21] || fe_4be850 != 0.0))
        return;
    uint64_t now=timer_ms_gettime64();
#ifdef DC_VMU_ART
    if(now-s_lcd>3000 || !s_lcd) {
        maple_device_t *lcd;
        unsigned connected=0;
        for(int i=0;(lcd=maple_enum_type(i,MAPLE_FUNC_LCD))!=NULL;i++) {
            unsigned bit=1u << (lcd->port*6+lcd->unit);
            connected|=bit;
            if(!(s_lcd_mask&bit)) {
                vmufb_t fb;
                memcpy(fb.data,dc_vmu_logo,sizeof(dc_vmu_logo));
                vmufb_present(&fb,lcd);
            }
        }
        s_lcd_mask=connected;
        s_lcd=now;
    }
#endif
    if(!g_menu_active || settings_get(SET_VERSION)!=SETTINGS_VERSION) return;
    unsigned char raw[RAW_SIZE];snapshot(raw);
    if (!s_have_previous && !s_dirty) {
        memcpy(s_previous, raw, sizeof(raw));
        s_have_previous = 1;
        return;
    }
    if(!s_have_previous || memcmp(raw,s_previous,sizeof(raw))) {
        memcpy(s_previous,raw,sizeof(raw));s_have_previous=1;
        if(!s_dirty) s_dirty=1;
        if (!s_user_request) s_changed=now;
    }
    if(!s_dirty || s_loaded<0 || now-s_changed<3000) return;
    maple_device_t *dev=maple_enum_type(0,MAPLE_FUNC_MEMCARD);
    if(!dev){
        snprintf(s_status,sizeof(s_status),"SEM VMU - PROGRESSO NA RAM");
        if(s_user_request)menu_message("SEM VMU",72.0);
        s_user_request=0;return;
    }
    unsigned char payload[PACK_SIZE+16];
    size_t packed=dc_save_pack(raw,sizeof(raw),payload+16,PACK_SIZE);
    if(!packed) return;
    memcpy(payload,"IGNBR002",8);wr16(payload+8,RAW_SIZE);wr16(payload+10,packed);
    wr32(payload+12,dc_save_checksum(raw,sizeof(raw)));
    vmu_pkg_t pkg;memset(&pkg,0,sizeof(pkg));
    strcpy(pkg.desc_short,"IGNITION BR");strcpy(pkg.desc_long,"Perfil, recordes e opcoes");strcpy(pkg.app_id,"IGNITION_BR");
    pkg.data=payload;pkg.data_len=packed+16;pkg.eyecatch_type=VMUPKG_EC_NONE;
    uint8_t *file=NULL;int size=0;
    if(vmu_pkg_build(&pkg,&file,&size)<0) return;
    /* Preflight space before KOS replaces the game's own file. */
    void *old=NULL;int old_size=0,old_blocks=0;
    if(vmufs_read(dev,s_filename,&old,&old_size)==0)old_blocks=(old_size+511)/512;
    free(old);
    int needed=(size+511)/512,free_blocks=vmufs_free_blocks(dev);
    int result=free_blocks+old_blocks>=needed ? vmufs_write(dev,s_filename,file,size,VMUFS_OVERWRITE) : -1;
    free(file);
    if(result==0) {
        s_dirty=0;s_loaded=1;s_blocks=needed;
        restore_overlay(raw);
        snprintf(s_status,sizeof(s_status),"VMU: SALVO (%d BLOCOS)",needed);
        if(s_user_request)menu_message("SALVO NO VMU",72.0);
        printf("DC VMU: saved %d bytes, %d blocks, name=%.14s\n",size,needed,raw+SET_PLAYER1_NAME);
    } else {
        snprintf(s_status,sizeof(s_status),"VMU: FALHA OU ESPACO INSUFICIENTE");
        s_dirty=0; /* Retry on the next change or explicit request. */
        if(s_user_request)menu_message("FALHA NO VMU",72.0);
        printf("DC VMU: save failed, free=%d needed=%d\n",free_blocks,needed);
    }
    s_user_request=0;
#endif
}
