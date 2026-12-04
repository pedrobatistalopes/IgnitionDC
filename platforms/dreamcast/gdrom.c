/* KOS 2.2.3 fs_iso9660 asks for the CD TOC, even on a GD-ROM. Select
 * the high-density session for GD media; preserve MIL-CD behavior. */
#include <kos.h>
int __real_cdrom_read_toc(CDROM_TOC *toc, bool high_density);
int __wrap_cdrom_read_toc(CDROM_TOC *toc, bool high_density)
{
    int status, type;
    if (!cdrom_get_status(&status, &type) && type == CD_GDROM)
        high_density = true;
    return __real_cdrom_read_toc(toc, high_density);
}

/* Conservative bootstrap path: avoid the GD DMA IRQ wait seen with the
 * Flycast 2.7 HLE BIOS. PIO also removes DMA buffer/cache constraints. */
int __real_cdrom_read_sectors_ex(void *buffer, int sector, int count, int mode);
int __wrap_cdrom_read_sectors_ex(void *buffer, int sector, int count, int mode)
{
    unsigned char *out = buffer;
    while (count > 0) {
        int n = count > 16 ? 16 : count;
        int result = __real_cdrom_read_sectors_ex(out, sector, n, CDROM_READ_PIO);
        if (result != ERR_OK) return result;
        sector += n;
        count -= n;
        out += n * 2048;
    }
    return ERR_OK;
}
