/* KOS/AICA PCM output for the existing software mixer. */
#include <kos.h>
#include <dc/sound/stream.h>
#include <stdatomic.h>
#include <stdio.h>
#include "platform/platform.h"

#ifdef IGN_DC_DIAG_NO_AUDIO
/* Isolate the AICA stream and its DMA transfers on physical hardware. */
int plat_audio_open(s32 rate, plat_audio_fn cb, void *user) { return 0; }
void plat_audio_close(void) { }
void dc_audio_report(void) { }
#else
#ifdef IGN_DC_AUDIO_22KHZ_TEST
enum { CHANNEL_BYTES = 4096 };
#else
enum { CHANNEL_BYTES = 8192 };
#endif
enum { MIX_FRAMES = 512, PCM_FRAMES = CHANNEL_BYTES / 4 };
static float mixed[MIX_FRAMES * 2] __attribute__((aligned(32)));
static int16_t pcm[PCM_FRAMES * 2] __attribute__((aligned(32)));
static snd_stream_hnd_t stream = SND_STREAM_INVALID;
static kthread_t *worker;
static atomic_int running;
static plat_audio_fn mix_callback;
static void *mix_user;
#ifndef IGN_DC_QUIET
static volatile unsigned blocks, frames_sent, nonzero_samples, clipped_samples, poll_errors;
static volatile unsigned peak_sample;
#endif
#if defined(IGN_DC_30FPS_TEST) && !defined(IGN_DC_QUIET)
static atomic_uint mix_us;
#endif

/* KOS 2.2.3 snd_stream_fill passes BYTES, despite the callback header's
 * sample wording: stereo PCM16 has four bytes per frame. */
static void *fill(snd_stream_hnd_t handle, int bytes_requested, int *bytes_received)
{
    int frames = bytes_requested / 4;
#ifndef IGN_DC_QUIET
    unsigned peak = 0, nonzero = 0, clipped = 0;
#endif
    if (bytes_requested <= 0 || bytes_requested % 4 || frames > PCM_FRAMES) {
        *bytes_received = 0;
        return NULL;
    }
#if defined(IGN_DC_30FPS_TEST) && !defined(IGN_DC_QUIET)
    uint64_t started = timer_us_gettime64();
#endif
    for (int at = 0; at < frames; ) {
        int n = frames-at > MIX_FRAMES ? MIX_FRAMES : frames-at;
        mix_callback(mixed, n, mix_user);
        for (int i=0; i<n*2; i++) {
            float v=mixed[i];
#ifndef IGN_DC_QUIET
            if (v > 1.0f || v < -1.0f) clipped++;
#endif
            if (v > 1.0f) v=1.0f;
            if (v < -1.0f) v=-1.0f;
            int value=(int)(v * 32767.0f);
#ifndef IGN_DC_QUIET
            unsigned amplitude=value < 0 ? (unsigned)-value : (unsigned)value;
            if (amplitude > peak) peak=amplitude;
            if (value) nonzero++;
#endif
            pcm[at*2+i]=(int16_t)value;
        }
        at += n;
    }
#ifndef IGN_DC_QUIET
    peak_sample=peak;
    nonzero_samples+=nonzero;
    clipped_samples+=clipped;
    frames_sent+=(unsigned)frames;
    blocks++;
#endif
#if defined(IGN_DC_30FPS_TEST) && !defined(IGN_DC_QUIET)
    atomic_fetch_add(&mix_us, (unsigned)(timer_us_gettime64() - started));
#endif
    *bytes_received=frames*4;
    return pcm;
}

static void *audio_worker(void *unused)
{
    while (atomic_load(&running)) {
#ifndef IGN_DC_QUIET
        if (snd_stream_poll(stream) < 0) poll_errors++;
#else
        snd_stream_poll(stream);
#endif
        thd_sleep(5);
    }
    return NULL;
}

int plat_audio_open(s32 rate, plat_audio_fn cb, void *user)
{
    if (worker) return 1;
    if (!cb || rate <= 0) return 0;
    mix_callback=cb;
    mix_user=user;
    if (snd_stream_init_ex(2, CHANNEL_BYTES) < 0) return 0;
    stream=snd_stream_alloc(fill, CHANNEL_BYTES);
    if (stream == SND_STREAM_INVALID) {
        snd_stream_shutdown();
        return 0;
    }
    snd_stream_start(stream, (uint32_t)rate, 1);
    atomic_store(&running, 1);
    worker=thd_create(false, audio_worker, NULL);
    if (!worker) {
        atomic_store(&running, 0);
        snd_stream_stop(stream);
        snd_stream_destroy(stream);
        stream=SND_STREAM_INVALID;
        snd_stream_shutdown();
        return 0;
    }
    thd_set_label(worker, "ignition-audio");
    thd_set_prio(worker, PRIO_DEFAULT-1);
#ifndef IGN_DC_QUIET
    printf("DC audio: AICA PCM16 stereo %ld Hz, %d bytes/channel\n",(long)rate,CHANNEL_BYTES);
#endif
    return 1;
}

void plat_audio_close(void)
{
    if (!worker) return;
    atomic_store(&running, 0);
    thd_join(worker, NULL);
    worker=NULL;
    snd_stream_stop(stream);
    snd_stream_destroy(stream);
    stream=SND_STREAM_INVALID;
    snd_stream_shutdown();
}

/* Called only from the main thread; counters are diagnostic snapshots. */
#ifndef IGN_DC_QUIET
void dc_audio_report(void)
{
    static uint32_t last;
    uint32_t now=plat_time_ms();
    if (worker && now-last >= 5000) {
        printf("DC audio: blocks=%u frames=%u nonzero=%u clipped=%u peak=%u poll_errors=%u\n",
               blocks,frames_sent,nonzero_samples,clipped_samples,peak_sample,poll_errors);
#ifdef IGN_DC_30FPS_TEST
        printf("DC audio mix: %u us in %lu ms\n", atomic_exchange(&mix_us, 0),
               (unsigned long)(now - last));
#endif
        last=now;
    }
}
#endif
#endif
