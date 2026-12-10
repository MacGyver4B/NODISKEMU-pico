/* NODISKEMU-pico - petSD2: disk images in the PSRAM (see imgcache.h)

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#include <string.h>
#include "config.h"
#include "ff.h"
#include "fatops.h"
#include "d64ops.h"
#include "parser.h"
#include "psram.h"
#include "imgcache.h"

#define PAGE          4096u
#define MAX_PAGES     2048u          /* pool and map: 8 MB */
#define RESERVE       (512u * 1024u) /* PSRAM kept for the firmware */
#define NOPART        0xff
#define PG_PIN        0x01

typedef struct {
  uint8_t  part;                     /* owner, NOPART = free */
  uint8_t  flags;
  uint16_t ipage;                    /* page number in the image */
  uint32_t used;                     /* for least recently used */
} page_t;

typedef struct {
  FATFS   *fs;                       /* identity of the image file */
  DWORD    clust;
  DWORD    size;
  DWORD    pos;                      /* position for offset (DWORD)-1 */
  uint16_t pages;                    /* pages of the image */
  uint16_t quota;                    /* pages it may hold */
  uint16_t held;                     /* pages it holds */
  uint16_t bg;                       /* next page for the background */
  uint8_t  active;
} img_t;

static uint8_t *pool;
static uint16_t npool;               /* pages in the pool */
static uint16_t quota_total;         /* sum of the quotas */
static uint32_t clock_now;
static page_t   pg[MAX_PAGES];
static uint16_t map[CONFIG_MAX_PARTITIONS][MAX_PAGES];   /* pool index + 1 */
static img_t    img[CONFIG_MAX_PARTITIONS];

uint32_t imgcache_init(void) {
  uint32_t size = psram_init();

  for (uint16_t i = 0; i < MAX_PAGES; i++)
    pg[i].part = NOPART;
  if (size <= RESERVE)
    return 0;
  npool = (uint16_t)((size - RESERVE) / PAGE > MAX_PAGES ? MAX_PAGES : (size - RESERVE) / PAGE);
  pool = PSRAM_BASE;
  return (uint32_t)npool * PAGE;
}

void imgcache_forget(uint8_t part) {
  img_t *st;

  if (pool == NULL || part >= CONFIG_MAX_PARTITIONS)
    return;
  st = &img[part];
  for (uint16_t i = 0; i < npool; i++)
    if (pg[i].part == part)
      pg[i].part = NOPART;
  memset(map[part], 0, sizeof(map[part]));
  if (st->active)
    quota_total -= st->quota;
  memset(st, 0, sizeof(*st));
}

void imgcache_forget_all(void) {
  for (uint8_t p = 0; p < CONFIG_MAX_PARTITIONS; p++)
    imgcache_forget(p);
}

/* the state of the image now open on the partition, NULL = not cached */
static img_t *sync_image(uint8_t part) {
  FIL *fh;
  img_t *st;

  if (pool == NULL || part >= CONFIG_MAX_PARTITIONS)
    return NULL;
  fh = &partition[part].imagehandle;
  st = &img[part];
  if (st->active && st->fs == fh->fs && st->clust == fh->org_clust) {
    if (fh->fsize > st->size) {      /* the image grew (D64 extension) */
      st->size  = fh->fsize;
      st->pages = (uint16_t)((st->size + PAGE - 1) / PAGE);
    }
    return st;
  }

  /* another image: give back the pages of the old one, take the new one */
  imgcache_forget(part);
  if (fh->fs == NULL || fh->org_clust == 0 || fh->fsize == 0 ||
      (fh->fsize + PAGE - 1) / PAGE > MAX_PAGES)
    return NULL;                     /* nothing or too large for the map */
  st->fs     = fh->fs;
  st->clust  = fh->org_clust;
  st->size   = fh->fsize;
  st->pos    = fh->fptr;
  st->pages  = (uint16_t)((st->size + PAGE - 1) / PAGE);
  st->quota  = st->pages;
  if (st->quota > npool - quota_total)
    st->quota = npool - quota_total; /* the rest of the pool, as a cache */
  quota_total += st->quota;
  st->active = 1;
  return st;
}

static uint8_t direct_read(uint8_t part, DWORD off, void *buf, UINT n) {
  FIL *fh = &partition[part].imagehandle;
  UINT got;
  FRESULT res = f_lseek(fh, off);

  if (res == FR_OK)
    res = f_read(fh, buf, n, &got);
  if (res != FR_OK) {
    parse_error(res, 1);
    return 2;
  }
  return got == n ? 0 : 1;
}

/* the page ip of the image, loaded if load is set; NULL = not in the pool */
static uint8_t *get_page(uint8_t part, img_t *st, uint16_t ip, uint8_t load) {
  uint16_t idx = map[part][ip];
  uint16_t slot = 0xffff;

  if (idx) {
    pg[idx - 1].used = ++clock_now;
    return pool + (uint32_t)(idx - 1) * PAGE;
  }
  if (!load || st->quota == 0)
    return NULL;

  if (st->held < st->quota) {
    for (uint16_t i = 0; i < npool; i++)
      if (pg[i].part == NOPART) {
        slot = i;
        break;
      }
  }
  if (slot == 0xffff) {              /* replace our own oldest page */
    for (uint16_t i = 0; i < npool; i++)
      if (pg[i].part == part && !(pg[i].flags & PG_PIN) &&
          (slot == 0xffff || pg[i].used < pg[slot].used))
        slot = i;
    if (slot == 0xffff)
      return NULL;
    map[part][pg[slot].ipage] = 0;
    st->held--;
  }

  DWORD off = (DWORD)ip * PAGE;
  UINT n = (st->size - off < PAGE) ? (UINT)(st->size - off) : PAGE;
  uint8_t *data = pool + (uint32_t)slot * PAGE;
  if (direct_read(part, off, data, n) != 0)
    return NULL;                     /* the slot stays free */

  pg[slot].part  = part;
  pg[slot].flags = 0;
  pg[slot].ipage = ip;
  pg[slot].used  = ++clock_now;
  map[part][ip]  = slot + 1;
  st->held++;
  return data;
}

uint8_t imgcache_read(uint8_t part, DWORD offset, void *buffer, uint16_t bytes) {
  img_t *st = sync_image(part);
  uint8_t *out = buffer;
  DWORD off;
  uint8_t res = 0;

  if (st == NULL) {
    FIL *fh = &partition[part].imagehandle;
    return direct_read(part, offset == (DWORD)-1 ? fh->fptr : offset, buffer, bytes);
  }
  off = (offset == (DWORD)-1) ? st->pos : offset;

  while (bytes > 0) {
    uint16_t ip = (uint16_t)(off / PAGE);
    uint16_t in = (uint16_t)(off % PAGE);
    uint16_t n  = (bytes < PAGE - in) ? bytes : (uint16_t)(PAGE - in);
    uint8_t *p  = NULL;

    if (off + n <= st->size)
      p = get_page(part, st, ip, 1);
    if (p != NULL) {
      memcpy(out, p + in, n);
    } else {
      res = direct_read(part, off, out, n);
      if (res != 0) {
        off += n;                    /* as f_read: the position moves on */
        break;
      }
    }
    out   += n;
    off   += n;
    bytes -= n;
  }
  st->pos = off;
  return res;
}

uint8_t imgcache_write(uint8_t part, DWORD offset, void *buffer, uint16_t bytes, uint8_t flush) {
  FIL *fh = &partition[part].imagehandle;
  img_t *st = sync_image(part);
  DWORD off = (offset != (DWORD)-1) ? offset : (st ? st->pos : fh->fptr);
  UINT done;
  FRESULT res;

  /* write-through: the card first */
  res = f_lseek(fh, off);
  if (res == FR_OK)
    res = f_write(fh, buffer, bytes, &done);
  if (res != FR_OK) {
    parse_error(res, 0);
    return 2;
  }
  if (flush)
    f_sync(fh);
  if (st == NULL)
    return done == bytes ? 0 : 1;

  /* then the pages that hold this range */
  sync_image(part);                  /* size may have grown */
  for (DWORD o = off; o < off + done; ) {
    uint16_t ip = (uint16_t)(o / PAGE);
    uint16_t in = (uint16_t)(o % PAGE);
    DWORD n = PAGE - in;
    if (n > off + done - o)
      n = off + done - o;
    if (map[part][ip])
      memcpy(pool + (uint32_t)(map[part][ip] - 1) * PAGE + in,
             (uint8_t *)buffer + (o - off), n);
    o += n;
  }
  st->pos = off + done;
  return done == bytes ? 0 : 1;
}

void imgcache_pin(uint8_t part, DWORD offset, DWORD length) {
  img_t *st = sync_image(part);

  if (st == NULL || length == 0)
    return;
  for (DWORD o = offset - offset % PAGE; o < offset + length && o < st->size; o += PAGE) {
    uint16_t ip = (uint16_t)(o / PAGE);
    if (get_page(part, st, ip, 1) != NULL)
      pg[map[part][ip] - 1].flags |= PG_PIN;
  }
}

void imgcache_background(void) {
  static uint8_t next;

  if (pool == NULL)
    return;
  for (uint8_t i = 0; i < CONFIG_MAX_PARTITIONS; i++) {
    uint8_t part = (uint8_t)((next + i) % CONFIG_MAX_PARTITIONS);
    img_t *st = &img[part];

    if (!st->active || st->held >= st->quota)
      continue;
    /* only while this image is still the one on the partition */
    if (partition[part].fop != &d64ops ||
        partition[part].imagehandle.fs != st->fs ||
        partition[part].imagehandle.org_clust != st->clust) {
      imgcache_forget(part);
      continue;
    }
    while (st->bg < st->pages && map[part][st->bg])
      st->bg++;
    if (st->bg >= st->pages)
      continue;
    get_page(part, st, st->bg, 1);   /* one page per call */
    st->bg++;
    next = (uint8_t)(part + 1);
    return;
  }
}
