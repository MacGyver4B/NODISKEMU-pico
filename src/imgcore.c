/* NODISKEMU-pico - petSD2: block cache for the CIT core (see imgcore.h)

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#include <string.h>
#include "config.h"
#include "errormsg.h"
#include "fatops.h"
#include "imgcore.h"

typedef struct {
  uint8_t  part;
  uint8_t  valid;
  uint8_t  dirty;
  uint32_t lba;
  uint32_t used;          /* for replacing the least recently used one */
  uint8_t  data[256];
} cblock_t;

static cblock_t cache[IMGCORE_CACHE_BLOCKS];
static uint32_t use_count;
static uint8_t  dummy[256];   /* answer after a read error, never written back */

static uint8_t write_back(cblock_t *b) {
  if (b->valid && b->dirty) {
    if (image_write(b->part, (DWORD)b->lba * 256, b->data, 256, 0) >= 2)
      return ERROR_WRITE_VERIFY;
    b->dirty = 0;
  }
  return ERROR_OK;
}

unsigned char *cbm_block(const cbm_img_t *image, unsigned int lba, bool write) {
  imgcore_t *img = (imgcore_t *)image;
  cblock_t *victim = NULL;

  for (uint8_t i = 0; i < IMGCORE_CACHE_BLOCKS; i++) {
    cblock_t *b = &cache[i];
    if (b->valid && b->part == img->part && b->lba == lba) {
      b->used  = ++use_count;
      b->dirty |= write;
      return b->data;
    }
    if (victim == NULL || !b->valid || (victim->valid && b->used < victim->used))
      victim = b;
  }

  if (write_back(victim) != ERROR_OK && img->error == 0)
    img->error = ERROR_WRITE_VERIFY;
  victim->valid = 0;
  if (image_read(img->part, (DWORD)lba * 256, victim->data, 256) >= 2) {
    if (img->error == 0)
      img->error = ERROR_READ_NOHEADER;
    memset(dummy, 0, sizeof(dummy));
    return dummy;
  }
  victim->part  = img->part;
  victim->lba   = lba;
  victim->valid = 1;
  victim->dirty = write;
  victim->used  = ++use_count;
  return victim->data;
}

uint8_t imgcore_flush(uint8_t part) {
  uint8_t res = ERROR_OK;

  for (uint8_t i = 0; i < IMGCORE_CACHE_BLOCKS; i++) {
    if (cache[i].valid && cache[i].part == part) {
      uint8_t r = write_back(&cache[i]);
      if (res == ERROR_OK)
        res = r;
    }
  }
  return res;
}

void imgcore_forget(uint8_t part) {
  for (uint8_t i = 0; i < IMGCORE_CACHE_BLOCKS; i++)
    if (cache[i].part == part)
      cache[i].valid = 0;
}

/* an impossible block found by the core: 66, ILLEGAL TRACK OR SECTOR */
void cbmimg_fatal(int what, int track, int sector) {
  (void)what;
  set_error_ts(ERROR_ILLEGAL_TS, (uint8_t)track, (uint8_t)sector);
}
