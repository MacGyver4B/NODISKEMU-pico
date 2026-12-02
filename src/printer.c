/* NODISKEMU - SD/MMC to IEEE-488 interface/controller

   NODISKEMU is a fork of sd2iec by Ingo Korb (et al.), http://sd2iec.de

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA


   printer.c: printer emulation, print jobs as files on the card

   A line "4 = printer:/PRINT" in PETSD2.CFG makes address 4 a printer.
   Everything sent to it goes into files PRINT001.PRT, PRINT002.PRT, ...
   in that directory: an OPEN with a name starts a new file (OPEN and
   CLOSE without a name never reach the bus), everything else, also after
   a CLOSE, is appended to the last one. After two seconds without data
   the file is closed, so a print job that never ends with a CLOSE is on
   the card all the same; further data is appended.

   The files hold the bytes as sent, PETSCII with all control codes,
   with one escape: 0x00 0x00 is a 0 byte, 0x00 0x60+n says that the
   following bytes came on secondary address n (0 upper case/graphics,
   7 upper/lower case on the Commodore printers). It is written at the
   start of a file and whenever the secondary address changes.

   Like a real printer it never talks: there is no error channel.
*/

#include <stdbool.h>
#include <string.h>
#include "config.h"
#include "buffers.h"
#include "ff.h"
#include "timer.h"
#include "printer.h"

#define PRT_IDLE           MS_TO_TICKS(2000)
#define BUFFER_SYS_PRINTER (BUFFER_SEC_SYSTEM + 5)
#define PRT_MAX_JOBS       999

uint8_t prt_addr;                  /* bus address, 0: no printer */

static FATFS    *prt_fs;
static uint32_t  prt_dir;          /* directory of the job files */
static uint16_t  prt_num;          /* current job file, 0: none yet */
static uint16_t  prt_next;         /* first number for a new job, 0: search */
static uint8_t   prt_sa = 0xff;    /* secondary address last written */
static buffer_t *prt_buf;          /* open job file, NULL: closed */
static tick_t    prt_last;         /* time of the last byte */

static uint8_t   prt_name[] = "PRINT000.PRT";

static void set_name(uint16_t n) {
  prt_name[5] = '0' + n / 100;
  prt_name[6] = '0' + n / 10 % 10;
  prt_name[7] = '0' + n % 10;
}

/* the buffer may have been freed under us (card change) */
static bool file_is_open(void) {
  if (prt_buf && prt_buf->allocated && prt_buf->secondary == BUFFER_SYS_PRINTER)
    return true;
  prt_buf = NULL;
  return false;
}

static void put(uint8_t c) {
  UINT n;

  prt_buf->data[prt_buf->position++] = c;
  if (prt_buf->position == 0)                  /* 256 bytes collected */
    f_write(&prt_buf->pvt.fat.fh, prt_buf->data, 256, &n);
}

static void file_close(void) {
  UINT n;

  if (!file_is_open())
    return;
  if (prt_buf->position)
    f_write(&prt_buf->pvt.fat.fh, prt_buf->data, prt_buf->position, &n);
  f_close(&prt_buf->pvt.fat.fh);
  free_buffer(prt_buf);
  prt_buf = NULL;
}

/* open job file prt_num: a new one or the existing one to append */
static FRESULT file_open(bool create) {
  buffer_t *b;
  FRESULT   res;

  b = alloc_system_buffer();
  if (b == NULL)
    return FR_DENIED;
  b->secondary = BUFFER_SYS_PRINTER;
  b->sticky    = 1;                  /* survives the cleanup after UNLISTEN */
  b->position  = 0;
  prt_fs->curr_dir = prt_dir;
  set_name(prt_num);
  res = f_open(prt_fs, &b->pvt.fat.fh, prt_name,
               FA_WRITE | (create ? FA_CREATE_NEW : FA_OPEN_EXISTING));
  if (res == FR_OK && !create)
    res = f_lseek(&b->pvt.fat.fh, b->pvt.fat.fh.fsize);
  if (res != FR_OK) {
    free_buffer(b);
    return res;
  }
  prt_buf  = b;
  prt_last = getticks();
  return FR_OK;
}

static void new_job(void) {
  FILINFO fi;

  file_close();
  if (prt_next == 0) {
    /* first job since start or card change: first free number */
    fi.lfn = NULL;
    prt_fs->curr_dir = prt_dir;
    for (prt_next = 1; prt_next <= PRT_MAX_JOBS; prt_next++) {
      set_name(prt_next);
      if (f_stat(prt_fs, prt_name, &fi) != FR_OK)
        break;
    }
  }
  while (prt_next <= PRT_MAX_JOBS) {
    prt_num = prt_next++;
    if (file_open(true) != FR_EXIST)
      break;
  }
  prt_sa = 0xff;
}

void prt_configure(FATFS *fs, uint32_t dir, uint8_t addr) {
  file_close();
  prt_fs   = fs;
  prt_dir  = dir;
  prt_addr = addr;
  prt_num  = 0;
  prt_next = 0;
}

/* OPEN: a new print job */
void prt_open(uint8_t sa) {
  if (!prt_fs)
    return;
  new_job();
  prt_data(sa);
}

/* data on secondary address sa follows */
void prt_data(uint8_t sa) {
  if (!prt_fs)
    return;
  if (!file_is_open()) {
    if (prt_num == 0 || file_open(false) != FR_OK)
      new_job();
    if (!file_is_open())
      return;
  }
  if ((sa & 15) != prt_sa) {
    prt_sa = sa & 15;
    put(0);
    put(0x60 | prt_sa);
  }
}

void prt_byte(uint8_t c) {
  if (!file_is_open())
    return;
  put(c);
  if (c == 0)
    put(0);
  prt_last = getticks();
}

/* CLOSE: the file is complete for now, more data is appended */
void prt_close(void) {
  file_close();
}

/* from the main loop: a pause in the data puts the file on the card */
void prt_tick(void) {
  if (prt_buf && time_after(getticks(), prt_last + PRT_IDLE))
    file_close();
}

/* card change: the buffers are gone, numbers start again */
void prt_reset(void) {
  prt_buf  = NULL;
  prt_num  = 0;
  prt_next = 0;
}
