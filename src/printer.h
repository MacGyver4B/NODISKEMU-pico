/* NODISKEMU - SD/MMC to IEEE-488 interface/controller

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.

   printer.h: printer emulation, print jobs as files on the card
*/

#ifndef PRINTER_H
#define PRINTER_H

#include <stdint.h>
#include "ff.h"

#ifdef CONFIG_MULTIDRIVE

/* bus address of the printer, 0: none */
extern uint8_t prt_addr;

void prt_configure(FATFS *fs, uint32_t dir, uint8_t addr);
void prt_open(uint8_t sa);
void prt_data(uint8_t sa);
void prt_byte(uint8_t c);
void prt_close(void);
void prt_tick(void);
void prt_reset(void);

#else

#define prt_addr 0
static inline void prt_open(uint8_t sa) { (void)sa; }
static inline void prt_data(uint8_t sa) { (void)sa; }
static inline void prt_byte(uint8_t c) { (void)c; }
static inline void prt_close(void) {}
static inline void prt_tick(void) {}
static inline void prt_reset(void) {}

#endif

#endif
