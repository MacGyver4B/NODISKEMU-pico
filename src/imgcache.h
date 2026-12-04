/* NODISKEMU-pico - petSD2: disk images in the PSRAM

   A pool of 4 KB pages in the PSRAM below image_read()/image_write().
   Every mounted image gets a quota of pages: its whole size if the pool
   still has room, else what is left, used as a cache (least recently used
   page of the same image goes first).  Pages are loaded on demand and in
   the background from the main loop; writes go to the card at once and
   into the page as well (write-through).  Without a PSRAM nothing changes.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#ifndef IMGCACHE_H
#define IMGCACHE_H

#include <stdint.h>
#include "ff.h"

#ifdef CONFIG_IMGCACHE

/* looks for the PSRAM and sets up the pool; returns its size in bytes */
uint32_t imgcache_init(void);

/* reads/writes through the pool; same meaning as image_read/image_write */
uint8_t imgcache_read(uint8_t part, DWORD offset, void *buffer, uint16_t bytes);
uint8_t imgcache_write(uint8_t part, DWORD offset, void *buffer, uint16_t bytes, uint8_t flush);

/* the image of a partition is unmounted: give its pages back */
void imgcache_forget(uint8_t part);

/* the card was changed: forget everything */
void imgcache_forget_all(void);

/* loads one page in the background; call from the main loop */
void imgcache_background(void);

/* keeps a range of an image in the pool (BAM, directory) */
void imgcache_pin(uint8_t part, DWORD offset, DWORD length);

#else

#define imgcache_forget(part)    do {} while (0)
#define imgcache_forget_all()    do {} while (0)
#define imgcache_background()    do {} while (0)

#endif

#endif
