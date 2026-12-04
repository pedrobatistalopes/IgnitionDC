/*
 * vorbis.c - stb_vorbis (public domain), for the GOG and Steam releases'
 * music, which is Ogg Vorbis. The decoder's own warnings are not ours.
 */

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#endif

#ifdef IGN_DREAMCAST
/* KOS's legacy typedefs collide with stb_vorbis's private names. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define int8 stb_int8
#define uint8 stb_uint8
#define int16 stb_int16
#define uint16 stb_uint16
#define int32 stb_int32
#define uint32 stb_uint32
#endif
#define STB_VORBIS_NO_PUSHDATA_API
#include "third_party/stb_vorbis.c"
