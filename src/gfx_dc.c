/* Present the original indexed software surface with PVR; no 3D offload. */
#include <kos.h>
#include <dc/sq.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "gfx.h"

#if defined(IGN_DC_640X400) || defined(IGN_DC_640X480)
enum { TEX_W = 1024, TEX_H = 512 };
#elif defined(IGN_DC_640X240)
enum { TEX_W = 1024, TEX_H = 256 };
#else
enum { TEX_W = 512, TEX_H = 256 };
#endif
#if defined(IGN_DC_FPS) || (defined(IGN_DC_30FPS_TEST) && defined(IGN_DC_320X240))
enum { FRAME_TEXTURES = 2 };
#else
enum { FRAME_TEXTURES = 1 };
#endif
static pvr_ptr_t textures[FRAME_TEXTURES];
static pvr_poly_hdr_t headers[FRAME_TEXTURES];
static unsigned next_texture;
static int ready;
#ifdef IGN_DC_30FPS_TEST
static const pvr_filter_mode_t SCREEN_FILTER = PVR_FILTER_BILINEAR;
#else
static const pvr_filter_mode_t SCREEN_FILTER = PVR_FILTER_NEAREST;
#endif

int gfx_init(void)
{
    pvr_poly_cxt_t ctx;
    if (ready) return 1;
    vid_set_mode(DM_640x480, PM_RGB565);
    pvr_init_params_t params = {
        { PVR_BINSIZE_16, PVR_BINSIZE_0, PVR_BINSIZE_0, PVR_BINSIZE_0, PVR_BINSIZE_0 },
        128 * 1024, 0, 0, 0, 0, 0
    };
    if (pvr_init(&params) < 0) return 0;
    for (unsigned i = 0; i < FRAME_TEXTURES; ++i) {
        textures[i] = pvr_mem_malloc(TEX_W * TEX_H * 2);
        if (!textures[i]) {
            while (i > 0) pvr_mem_free(textures[--i]);
            return 0;
        }
        sq_set16(textures[i], 0, TEX_W * TEX_H * 2);
        pvr_poly_cxt_txr(&ctx, PVR_LIST_OP_POLY,
            PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED, TEX_W, TEX_H, textures[i], SCREEN_FILTER);
        ctx.gen.culling = PVR_CULLING_NONE;
        pvr_poly_compile(&headers[i], &ctx);
    }
    ready = 1;
    return 1;
}
void gfx_shutdown(void) { }
void gfx_begin_frame(int width, int height) { }
void gfx_set_overlay(unsigned overlay) { }
void gfx_draw_screen(const u8 *pixels, int w, int h, int pitch, const u8 *palette, float aspect)
{
    uint32_t colors[256];
    pvr_vertex_t v = {0};
    int x, y;
    if (w > TEX_W || h > TEX_H || w <= 0 || h <= 0) {
        fprintf(stderr, "Dreamcast: unsupported software surface %dx%d\n", w, h);
        abort();
    }
#ifndef IGN_DC_QUIET
    static int last_w, last_h;
    if (w != last_w || h != last_h) {
        printf("DC present: %dx%d, texture %dx%d\n",w,h,TEX_W,TEX_H);
        last_w=w; last_h=h;
    }
#endif
    /* RGB8 -> RGB565. Never reinterpret the byte palette as aligned words. */
    for (x = 0; x < 256; ++x)
        colors[x] = ((palette[x*3] >> 3) << 11) |
                    ((palette[x*3+1] >> 2) << 5) | (palette[x*3+2] >> 3);
#ifdef IGN_DC_30FPS_TEST
    /* Once the last queued scene starts rendering, the older texture is
     * free. With a single texture we must wait until rendering finishes. */
    if (pvr_wait_ready() < 0 || (FRAME_TEXTURES == 1 && pvr_wait_render_done() < 0)) return;
#else
    pvr_wait_ready();
#endif
    /* Convert directly into the SH-4's 32-byte store queues. Only visible
     * rows/columns are transferred; texture padding is initialized once.
     * At most 1 MiB is addressed under one SQ lock, as in KOS sq_cpy. */
    uint32_t *sq = sq_lock(textures[next_texture]);
    for (y = 0; y < h; ++y) {
        const u8 *src = pixels + y * pitch;
        for (x = 0; x + 16 <= w; x += 16) {
            volatile uint32_t *dst = sq + (y * TEX_W + x) / 2;
            const u8 *block = src + x;
            /* Eight full words per SQ: no per-pixel bounds checks. */
            dst[0] = colors[block[0]] | (colors[block[1]] << 16);
            dst[1] = colors[block[2]] | (colors[block[3]] << 16);
            dst[2] = colors[block[4]] | (colors[block[5]] << 16);
            dst[3] = colors[block[6]] | (colors[block[7]] << 16);
            dst[4] = colors[block[8]] | (colors[block[9]] << 16);
            dst[5] = colors[block[10]] | (colors[block[11]] << 16);
            dst[6] = colors[block[12]] | (colors[block[13]] << 16);
            dst[7] = colors[block[14]] | (colors[block[15]] << 16);
            sq_flush((void *)dst);
        }
        if (x < w) {
            volatile uint32_t *dst = sq + (y * TEX_W + x) / 2;
            int j;
            for (j = 0; j < 8; ++j) {
                int at = x + j * 2;
                uint32_t lo = at < w ? colors[src[at]] : 0;
                uint32_t hi = at + 1 < w ? colors[src[at + 1]] : 0;
                dst[j] = lo | (hi << 16);
            }
            sq_flush((void *)dst);
        }
    }
    sq_wait();
    sq_unlock();
    pvr_scene_begin();
    pvr_list_begin(PVR_LIST_OP_POLY);
    pvr_prim(&headers[next_texture], sizeof(headers[next_texture]));
    float inset = SCREEN_FILTER == PVR_FILTER_BILINEAR ? 0.5f : 0.0f;
    float u0 = inset / TEX_W, u1 = (w - inset) / TEX_W;
    float v0 = inset / TEX_H, v1 = (h - inset) / TEX_H;
    v.flags = PVR_CMD_VERTEX; v.z = 1; v.argb = 0xffffffff;
    v.x=0; v.y=0; v.u=u0; v.v=v0; pvr_prim(&v,sizeof(v));
    v.x=640; v.u=u1; pvr_prim(&v,sizeof(v));
    v.x=0; v.y=480; v.u=u0; v.v=v1; pvr_prim(&v,sizeof(v));
    v.flags=PVR_CMD_VERTEX_EOL; v.x=640; v.u=u1; pvr_prim(&v,sizeof(v));
    pvr_list_finish();
    pvr_scene_finish();
    next_texture = (next_texture + 1) % FRAME_TEXTURES;
}
void gfx_draw_layers(unsigned layer, const u8 *pixels, const u8 *snapshot, int w, int h,
                     int pitch, const u8 *palette, float aspect)
{ fprintf(stderr,"Dreamcast: GPU layers requested\n"); abort(); }
void gfx_draw_index_texture(unsigned tex, const u8 *palette, float aspect)
{ fprintf(stderr,"Dreamcast: GPU texture requested\n"); abort(); }
void gfx_read_rgb(int w, int h, u8 *rgb) { memset(rgb, 0, (size_t)w*h*3); }
