/* Software bridge; avoid retaining the desktop GPU caches in 16 MB RAM. */
#include <stdio.h>
#include <stdlib.h>
#include "gl3d.h"
#include "soft3d/soft3d.h"
static const u8 *s_pages;
void gl3d_begin(int w, int h) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_begin\n"); abort(); }
void gl3d_draw(const struct scene *sc, struct scene_obj *const *objs, int count, double ox,
               double oy) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_draw\n"); abort(); }
void gl3d_view_begin(int w, int h, double vw, double vh) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_view_begin\n"); abort(); }
void gl3d_set_tables(const u8 *shd, const u8 *fixed) {  }
void gl3d_set_dynamic(const s32 *begin, const s32 *end) {  }
void gl3d_set_particles(const s32 *begin, const s32 *end) {  }
unsigned gl3d_particle_texture(void) { return 0; }
void gl3d_view_fill(double y0, double y1, int index) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_view_fill\n"); abort(); }
void gl3d_mesh_changed(const s32 *mesh) {  }
void gl3d_view_resume(void) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_view_resume\n"); abort(); }
void gl3d_view_columns(double x0, double x1) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_view_columns\n"); abort(); }
void gl3d_view_end(void) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_view_end\n"); abort(); }
unsigned gl3d_view_texture(void) { return 0; }
int gl3d_surface_begin(u8 *key, int lw, int lh) { return 0; }
void gl3d_surface_end(void) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_surface_end\n"); abort(); }
void gl3d_end(u8 *screen, int pitch) { fprintf(stderr,"Dreamcast: GPU 3D requested: gl3d_end\n"); abort(); }
void gl3d_raster_pages(const u8 *pixels, int count) { s_pages = pixels; }
void gl3d_raster(u8 *target, int w, int h, int pitch, const struct raster_cmd *cmds, int count) { soft3d_raster(target, w, h, pitch, cmds, count, s_pages); }
void gl3d_flush(void) { s_pages = NULL; }
