#ifndef IGN_DC_CONTROLLER_H
#define IGN_DC_CONTROLLER_H

#include <kos.h>

/* maple_dev_status() waits for the first DMA response. Poll the last
 * completed sample instead, so a missing response cannot stop the game. */
static inline bool dc_controller_poll(int port, cont_state_t *state)
{
    irq_mask_t irq = irq_disable();
    maple_device_t *dev = maple_enum_dev(port, 0);
    bool ready = dev && dev->valid && (dev->info.functions & MAPLE_FUNC_CONTROLLER)
              && dev->status_valid && dev->status;

    if (ready)
        *state = *(const cont_state_t *)dev->status;
    irq_restore(irq);
    return ready;
}

#endif
