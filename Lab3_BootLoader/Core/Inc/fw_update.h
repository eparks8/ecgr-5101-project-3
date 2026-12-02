#ifndef FW_UPDATE_H
#define FW_UPDATE_H

#include <stdbool.h>
#include <stdint.h>

/* Application region, must match Lab3_Application's linker script. */
#define FW_APP_START     0x08010000UL
#define FW_APP_END       0x08100000UL   /* exclusive */
#define FW_APP_MAX_SIZE  (FW_APP_END - FW_APP_START)

/* Called from boot_protocol.c. Each returns false on an error, and the
 * transfer is then aborted with a NAK. */
bool fw_update_begin(uint32_t image_size);   /* check the size, erase the app region */
bool fw_update_write(uint8_t byte);          /* program the next image byte */
bool fw_update_finish(void);                 /* write the last bytes and the vector table */

#endif
