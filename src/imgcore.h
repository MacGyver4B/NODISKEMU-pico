/* NODISKEMU-pico - petSD2: disk images through the CIT core (ext/cit/core)

   The core asks for blocks of 256 bytes by their linear number; this file
   gives it a small block cache in front of image_read()/image_write().
   Only the Pico build uses it, the petSD+ (AVR) keeps d64ops.c.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#ifndef IMGCORE_H
#define IMGCORE_H

#include <stdint.h>

/* an image as the core sees it: the partition it is mounted on */
typedef struct imgcore_s {
  uint8_t part;     /* partition (drive) of the mounted image file */
  int     type;     /* image_type of the core */
  uint8_t error;    /* first error of a block access, 0 = none */
} imgcore_t;

#define CBMIMG_HANDLE imgcore_t
#include "../ext/cit/core/cbmimg.h"

/* blocks kept at a time; the core needs CBMIMG_MIN_BLOCKS of them, the
   rest holds directory and BAM blocks between calls */
#define IMGCORE_CACHE_BLOCKS 8

/* writes the changed blocks of a partition back to the card; returns 0 or
   an error number */
uint8_t imgcore_flush(uint8_t part);

/* forgets the blocks of a partition without writing them (unmount,
   another image) */
void imgcore_forget(uint8_t part);

#endif
