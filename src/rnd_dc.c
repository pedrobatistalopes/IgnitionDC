/* Software-only port: GPU operations are deliberately unavailable. */
#include <stdio.h>
#include <stdlib.h>
#include "rnd.h"
int rnd_init(void) { return 1; }
void rnd_shutdown(void) {  }
unsigned rnd_texture(int format, int w, int h, const void *pixels, int pitch) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_texture\n"); abort(); }
void rnd_texture_set(unsigned tex, int w, int h, const void *pixels, int pitch) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_texture_set\n"); abort(); }
void rnd_texture_free(unsigned tex) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_texture_free\n"); abort(); }
unsigned rnd_pages(const u8 *pixels, int count) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_pages\n"); abort(); }
unsigned rnd_target(unsigned color, int depth) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_target\n"); abort(); }
void rnd_target_free(unsigned target) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_target_free\n"); abort(); }
unsigned rnd_target_shared(unsigned color, unsigned other) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_target_shared\n"); abort(); }
void rnd_bind(unsigned target) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_bind\n"); abort(); }
void rnd_bind_screen(int w, int h) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_bind_screen\n"); abort(); }
void rnd_clear(const float *rgba, int depth) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_clear\n"); abort(); }
void rnd_read(int x, int y, int w, int h, int format, void *out, int pitch) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_read\n"); abort(); }
void rnd_copy(unsigned tex, int x, int y, int w, int h) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_copy\n"); abort(); }
void rnd_blit(unsigned src, unsigned dst, int sw, int sh, int dw, int dh) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_blit\n"); abort(); }
void rnd_scissor(int on, int x, int y, int w, int h) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_scissor\n"); abort(); }
void rnd_depth(int func, int write) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_depth\n"); abort(); }
void rnd_cull(int mode) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_cull\n"); abort(); }
void rnd_blend(int mode) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_blend\n"); abort(); }
void rnd_offset(int on) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_offset\n"); abort(); }
void rnd_use(int program) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_use\n"); abort(); }
void rnd_uniform(int id, const float *v) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_uniform\n"); abort(); }
void rnd_texture_unit(int unit, unsigned tex) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_texture_unit\n"); abort(); }
void rnd_stream(const float *verts, int count) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_stream\n"); abort(); }
void rnd_draw(int prim, int first, int count) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_draw\n"); abort(); }
void rnd_mesh_store(int count) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_mesh_store\n"); abort(); }
void rnd_mesh_write(int first, int count, const float *verts) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_mesh_write\n"); abort(); }
void rnd_draw_mesh(int first, int count) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_draw_mesh\n"); abort(); }
void rnd_present(void) {  }
int rnd_batch_copies(void) { return 0; }
void rnd_texture_size(unsigned tex, int *w, int *h) { fprintf(stderr, "Dreamcast: unsupported GPU call: rnd_texture_size\n"); abort(); }
