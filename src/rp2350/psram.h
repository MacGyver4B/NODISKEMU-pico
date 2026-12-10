/* NODISKEMU-pico - petSD2: QSPI PSRAM on chip select 1 (Olimex XXL: GPIO 8)

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#ifndef PSRAM_H
#define PSRAM_H

#include <stdint.h>

/* start of the PSRAM in the address space (XIP window of chip select 1) */
#define PSRAM_BASE ((uint8_t *)0x11000000)
/* the same memory without the XIP cache */
#define PSRAM_BASE_NOCACHE ((uint8_t *)0x15000000)

/* Looks for a PSRAM on chip select 1 and sets it up: reads its ID, checks
   the size with test patterns and sets the timing from the current system
   clock.  Returns the usable size in bytes, 0 = no PSRAM. */
uint32_t psram_init(void);

/* the size found by psram_init(), 0 = none */
uint32_t psram_size(void);

/* Sets the timing again for the current system clock; call after the
   system clock was changed (over- or underclocking). */
void psram_retime(void);

#endif
