#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "features.h"
#if defined(IGN_DC_PTBR) && __has_include("assets.h")
#include "assets.h"
#define DC_CONTROLLER_ART 1
#endif
#include "frontend/frontend.h"
#include "frontend/state.h"
#include "menu/engine.h"
#include "menu/menu.h"
#include "lisa/font.h"
#include "canvas.h"
#include "settings.h"
#include "startup.h"
#include "video.h"
#include "ptbr.h"

const char *dc_translate(const char *text)
{
#ifdef IGN_DC_PTBR
    if(text && g_menu_language==LANGUAGE_BRAZIL) {
        size_t lo=0,hi=sizeof(translations)/sizeof(translations[0]);
        while(lo<hi) {
            size_t mid=lo+(hi-lo)/2;int c=strcmp(text,translations[mid].en);
            if(!c)return translations[mid].pt;
            if(c<0)hi=mid;else lo=mid+1;
        }
    }
#endif
    return text;
}
int dc_snprintf(char *dst,size_t cap,const char *fmt,...)
{
    va_list args;va_start(args,fmt);
    int result=vsnprintf(dst,cap,dc_translate(fmt),args);
    va_end(args);return result;
}
#ifdef IGN_DC_PTBR
static unsigned nearest(const u8 *palette,int r,int g,int b)
{
    unsigned best=0;long distance=1L<<30;
    for(unsigned i=1;i<256;i++) {
        long dr=palette[3*i]-r,dg=palette[3*i+1]-g,db=palette[3*i+2]-b;
        long d=dr*dr+dg*dg+db*db;
        if(d<distance){distance=d;best=i;}
    }
    return best;
}
#endif
void dc_brazil_flag(u8 *pixels,const u8 *palette,int lit)
{
#ifdef IGN_DC_PTBR
    int k=lit?255:180;
    unsigned green=nearest(palette,0,155*k/255,58*k/255);
    unsigned yellow=nearest(palette,255*k/255,223*k/255,0);
    unsigned blue=nearest(palette,3,95,146);
    unsigned white=nearest(palette,k,k,k);
    for(int y=0;y<53;y++)for(int x=0;x<61;x++) {
        int dx=x-30,dy=y-26;
        if(dx*dx*324+dy*dy*484>484*324)continue;
        unsigned c=green;
        if(abs(dx)*13+abs(dy)*19<19*13)c=yellow;
        if(dx*dx+dy*dy<81) {
            c=blue;
            if(abs(dy+dx/4)<1)c=white;
            if((dx==2&&dy==4)||(dx==-3&&dy==2))c=white;
        }
        pixels[y*61+x]=c;
    }
#else
    (void)pixels;(void)palette;(void)lit;
#endif
}
#ifdef IGN_DC_PTBR
static int s_controls_open;
#endif
int dc_ui_key(int key)
{
#ifdef IGN_DC_PTBR
    if(s_controls_open) {
        if(key==0x1c || key==0x01) s_controls_open=0;
        return 1;
    }
    if(key==0x1c && !g_menu_view.edit &&
       (g_menu_view.page==g_frontend_pages[11] || g_menu_view.page==g_frontend_pages[12]) &&
       (g_menu_view.selected==2 || g_menu_view.selected==4)) {
        s_controls_open=1;
        printf("DC controls guide shown\n");
        return 1;
    }
#else
    (void)key;
#endif
    return 0;
}
void dc_ui_setup(void)
{
#ifdef IGN_DC_PTBR
    s_controls_open=0;
    /* Keep NAME, gearbox, controller, auto acceleration and a single guide. */
    for(int lang=0;lang<MENU_LANGUAGES;lang++)for(int slot=11;slot<=12;slot++) {
        struct menu_page *p=g_frontend_page_rows[lang][slot];
        p->count=5;
        if(p->selected<0 || p->selected>=5)p->selected=0;
        p->items[2].min=p->items[2].max=0;
    }
    settings_set(0x123,0);
    settings_set(0x127,0);
    char *name=(char *)g_settings+SET_PLAYER1_NAME;
    if(!strcmp(name,"PL1") || !strcmp(name,"PLAYER1"))strcpy(name,"JOGADOR1");
    name=(char *)g_settings+SET_PLAYER2_NAME;
    if(!strcmp(name,"PL2") || !strcmp(name,"PLAYER2"))strcpy(name,"JOGADOR2");
#endif
}
static void line(const char *text,int x,int y)
{
    int f=g_fonts_menu[6],align=g_fonts[f].align;
    g_fonts[f].align=FONT_ALIGN_LEFT;text_draw(text,f,x,y);g_fonts[f].align=align;
}
int dc_ui_draw(void)
{
#ifdef IGN_DC_PTBR
    struct menu_page *p=g_menu_view.page;
    if(fe_4be850>0 && fe_4be850<1335.6)return 0;
    if(s_controls_open) {
        canvas_clear(g_menu_screen,0,64000);
#ifdef DC_CONTROLLER_ART
        static u8 colors[256],palette[768];
        static int have_palette;
        if(!have_palette || memcmp(palette,g_menu_palette,sizeof(palette))) {
            for(int i=1;i<256;i++)colors[i]=nearest(g_menu_palette,(i>>5)*255/7,((i>>2)&7)*255/7,(i&3)*255/3);
            memcpy(palette,g_menu_palette,sizeof(palette));have_palette=1;
        }
        for(int y=0;y<136;y++)for(int x=0;x<140;x++) {
            unsigned c=dc_controller_rgb332[y*140+x];
            if(c)g_menu_screen[(y+30)*320+x+3]=colors[c];
        }
#endif
        line(g_menu_language == LANGUAGE_BRAZIL ? "CONTROLE DREAMCAST" : "DREAMCAST CONTROLLER",65,8);
        line(g_menu_language == LANGUAGE_BRAZIL ? "A: ACELERAR / CONFIRMAR" : "A: ACCELERATE / CONFIRM",148,35);
        line(g_menu_language == LANGUAGE_BRAZIL ? "X: FREAR" : "X: BRAKE",148,49);
        line(g_menu_language == LANGUAGE_BRAZIL ? "B: TURBO / VOLTAR" : "B: BOOST / BACK",148,63);
        line(g_menu_language == LANGUAGE_BRAZIL ? "Y: OLHAR PARA TRAS" : "Y: LOOK BACK",148,77);
        line(g_menu_language == LANGUAGE_BRAZIL ? "START: PAUSAR" : "START: PAUSE",148,91);
        line(g_menu_language == LANGUAGE_BRAZIL ? "L/R: TROCAR MARCHA" : "L/R: CHANGE GEAR",148,105);
        line(g_menu_language == LANGUAGE_BRAZIL ? "ESQ./DIR.: VIRAR" : "LEFT/RIGHT: STEER",148,119);
        line(g_menu_language == LANGUAGE_BRAZIL ? "CIMA/BAIXO: MENUS" : "UP/DOWN: MENUS",148,133);
        line(g_menu_language == LANGUAGE_BRAZIL ? "A OU B: VOLTAR" : "A OR B: BACK",90,166);
        line(dc_vmu_status(),4,188);
        return 1;
    }
    if(g_menu_view.edit==1 || g_menu_view.edit==2) {
        line(g_menu_language == LANGUAGE_BRAZIL ? "CIMA/BAIXO: LETRA | DIR.: ADICIONAR" : "UP/DOWN: LETTER | RIGHT: ADD",6,172);
        line(g_menu_language == LANGUAGE_BRAZIL ? "ESQ./X: APAGAR | A: OK | B: CANCELAR" : "LEFT/X: DELETE | A: OK | B: CANCEL",6,184);
    } else if(p==g_frontend_pages[0] && fe_4be598<1080.0) {
        line(g_menu_language == LANGUAGE_BRAZIL ? "Y: SALVAR NO VMU" : "Y: SAVE TO VMU",6,178);
        line(dc_vmu_status(),6,190);
    }
#endif
    return 0;
}

/* Native 3x5 lettering replaces the English words baked into HUD sprites. */
void dc_hud_caption(const char *text,int x,int y,int scale)
{
    static const char *const letters[26]={
        "010101111101101","110101110101110","011100100100011",
        "110101101101110","111100110100111","111100110100100",
        "011100101101011","101101111101101","111010010010111",
        "001001001101010","101101110101101","100100100100111",
        "101111111101101","110101101101101","010101101101010",
        "110101110100100","010101101111011","110101110101101",
        "011100010001110","111010010010010","101101101101111",
        "101101101101010","101101111111101","101101010101101",
        "101101010010010","111001010100111"};
    unsigned color=nearest(g_video_palette,255,230,0);
    for(;*text;text++,x+=4*scale) {
        if(*text<'A'||*text>'Z')continue;
        const char *glyph=letters[*text-'A'];
        for(int gy=0;gy<5;gy++)for(int gx=0;gx<3;gx++)if(glyph[gy*3+gx]=='1')
            for(int yy=0;yy<scale;yy++)for(int xx=0;xx<scale;xx++) {
                int px=x+gx*scale+xx,py=y+gy*scale+yy;
                if(px>=0&&px<g_screen_width&&py>=0&&py<g_screen_height)
                    g_back_buffer[py*g_screen_width+px]=color;
            }
    }
}
