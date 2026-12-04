/* Inspectable guest log for emulators whose Windows serial console stalls. */
#include <kos.h>
#include <string.h>
#include <stdio.h>
struct dc_log_buffer {
    unsigned used;
    char text[65536];
};
volatile struct dc_log_buffer g_dc_log;
extern dbgio_handler_t dbgio_scif;
static int log_char(int c)
{
    unsigned n = g_dc_log.used;
    if (n < sizeof(g_dc_log.text)-1) {
        g_dc_log.text[n] = (char)c;
        g_dc_log.text[n+1] = 0;
        g_dc_log.used = n+1;
    }
    return 1;
}
static int log_buffer(const uint8 *data, int len, int xlat)
{ for (int i=0;i<len;i++) log_char(data[i]); return len; }
static int log_flush(void) { return 0; }
void dc_debug_init(void)
{
    dbgio_scif.write = log_char;
    dbgio_scif.write_buffer = log_buffer;
    dbgio_scif.flush = log_flush;
    dbgio_dev_select("scif");
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    printf("DC guest log started\n");
}
