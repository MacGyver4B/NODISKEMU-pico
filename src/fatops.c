/* NODISKEMU - SD/MMC to IEEE-488 interface/controller
   Copyright (C) 2007-2026  Ingo Korb <ingo@akana.de>
   ASCII/PET conversion Copyright (C) 2008 Jim Brain <brain@jbrain.com>

   NODISKEMU is a fork of sd2iec by Ingo Korb (et al.), http://sd2iec.de

   Inspired by MMC2IEC by Lars Pontoppidan et al.

   FAT filesystem access based on code from ChaN and Jim Brain, see ff.c|h.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA


   fatops.c: FAT operations

*/

#include <ctype.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "config.h"
#include "buffers.h"
#include "d64ops.h"
#include "diskchange.h"
#include "diskio.h"
#include "display.h"
#include "doscmd.h"
#include "errormsg.h"
#include "ff.h"
#include "fileops.h"
#include "flags.h"
#include "led.h"
#include "p00cache.h"
#include "parser.h"
#include "progmem.h"
#include "uart.h"
#include "utils.h"
#include "ustring.h"
#include "wrapops.h"
#include "fatops.h"
#include "imgcache.h"
#include "menu.h"

#define P00_HEADER_SIZE       26
#define P00_CBMNAME_OFFSET    8
#define P00_RECORDLEN_OFFSET  25

#define BOOTSECTOR_FILE       "bootsect.128"

static const PROGMEM char p00marker[] = "C64File";
#define P00MARKER_LENGTH 7

typedef enum { EXT_UNKNOWN, EXT_IS_X00, EXT_IS_TYPE } exttype_t;

uint8_t file_extension_mode;

/* ------------------------------------------------------------------------- */
/*  Utility functions                                                        */
/* ------------------------------------------------------------------------- */

/**
 * parse_error - translates a ff FRESULT into a commodore error message
 * @res     : FRESULT to be translated
 * @readflag: Flags if it was a read operation
 *
 * This function sets the error channel according to the problem given in
 * res. readflag specifies if a READ ERROR or WRITE ERROR should be used
 * if the error is FR_RW_ERROR.
 */
void parse_error(FRESULT res, uint8_t readflag) {
  switch (res) {
  case FR_OK:
    set_error(ERROR_OK);
    break;

  case FR_NO_FILE:
    set_error_ts(ERROR_FILE_NOT_FOUND,res,0);
    break;

  case FR_NO_PATH:
  case FR_NOT_DIRECTORY:
    set_error_ts(ERROR_FILE_NOT_FOUND_39,res,0);
    break;

  case FR_INVALID_NAME:
    set_error_ts(ERROR_SYNTAX_JOKER,res,0);
    break;

  case FR_NOT_READY:
  case FR_INVALID_DRIVE:
  case FR_NOT_ENABLED:
  case FR_NO_FILESYSTEM:
    set_error_ts(ERROR_DRIVE_NOT_READY,res,0);
    break;

  case FR_RW_ERROR:
    /* Just a random READ ERROR */
    if (readflag)
      set_error_ts(ERROR_READ_NOHEADER,res,0);
    else
      set_error_ts(ERROR_WRITE_VERIFY,res,0);
    break;

  case FR_WRITE_PROTECTED:
    set_error_ts(ERROR_WRITE_PROTECT,res,0);
    break;

  case FR_EXIST:
    set_error_ts(ERROR_FILE_EXISTS,res,0);
    break;

  case FR_DIR_NOT_EMPTY:
    // FIXME: What do the CMD drives return when removing a non-empty directory?
    set_error_ts(ERROR_FILE_EXISTS,res,0);
    break;

  case FR_DENIED:
    set_error_ts(ERROR_DISK_FULL,res,0);
    break;

  case FR_IS_READONLY:
  case FR_IS_DIRECTORY:
    set_error_ts(ERROR_FILE_EXISTS,res,0);
    break;

  case FR_INVALID_OBJECT:
    set_error_ts(ERROR_DRIVE_NOT_READY,res,0);
    break;

  default:
    set_error_ts(ERROR_SYNTAX_UNABLE,res,99);
    break;
  }
}

/**
 * check_extension - check for known file-type-based name extensions
 * @name: pointer to the file name
 * @ext : pointer to pointer to the file extension
 *
 * This function checks if the given file name has an extension that
 * indicates a specific file type like PRG/SEQ/P00/S00/... The ext
 * pointer will be set to the first character of the extension if
 * any is present or NULL if not. Returns EXT_IS_X00 for x00,
 * EXT_IS_TYPE for PRG/SEQ/... or EXT_UNKNOWN for an unknown file extension.
 */
static exttype_t check_extension(uint8_t *name, uint8_t **ext) {
  uint8_t f,s,t;

  /* Search for the file extension */
  if ((*ext = ustrrchr(name, '.')) != NULL) {
    f = *(++(*ext));
    s = *(*ext+1);
    t = *(*ext+2);
    if ((f == 'P' || f == 'S' ||
         f == 'U' || f == 'R') &&
        isdigit(s) && isdigit(t))
      return EXT_IS_X00;
    else if ((f=='P' && s == 'R' && t == 'G') ||
             (f=='S' && s == 'E' && t == 'Q') ||
             (f=='R' && s == 'E' && t == 'L') ||
             (f=='U' && s == 'S' && t == 'R'))
      return EXT_IS_TYPE;
  }
  return EXT_UNKNOWN;
}

/**
 * check_imageext - check for a known image file extension
 * @name: pointer to the file name
 *
 * This function checks if the given file name has an extension that
 * indicates a known image file type. Returns IMG_IS_DISK for
 * D64/D41/D71/D81 files or IMG_UNKNOWN for an unknown file extension.
 */
imgtype_t check_imageext(uint8_t *name) {
  uint8_t f,s,t;
  uint8_t *ext = ustrrchr(name, '.');

  if (ext == NULL)
    return IMG_UNKNOWN;

  if (ustrlen(ext) != 4)
    return IMG_UNKNOWN;

  f = toupper(*++ext);
  s = toupper(*++ext);
  t = toupper(*++ext);

  if (f == 'D') {
    if ((s == '6' && t == '4') ||               // D64
        (s == 'N' && t == 'P') ||               // DNP
        (s == '6' && t == '7') ||               // D67 (2040 DOS 1)
        ((s == '4' || s == '7' || s == '8') &&  // D41, D71, D81
         (t == '1'))           ||
        (s == '8' && (t == '0' || t == '2'))) { // D80, D82
      return IMG_IS_DISK;
    }
  }

  return IMG_UNKNOWN;
}

/**
 * should_save_raw - check if the file should be saved header-free
 * @name: pointer to the file name
 *
 * This function checks if the file of the given name should be saved
 * without any header for improved PC compatiblity.
 */
static bool should_save_raw(uint8_t* name) {
  if (check_imageext(name) != IMG_UNKNOWN)
    return true;

  uint8_t* ext = ustrrchr(name, '.');
  if (ext == NULL)
    return false;

  ext++;

  if (*ext == 't' || *ext == 'T')
    ext++;

  if (ustrlen(ext) != 3)
    return false;

  uint8_t ucext[3];

  for (int i = 0; i < 3; i++) {
    ucext[i] = toupper(*ext++);
  }

  if (ucext[0] == 'C' && ucext[1] == 'R' && ucext[2] == 'T')
    return true;

  return false;
}

/**
 * pet2asc - convert string from PETSCII to ASCII
 * @buf: pointer to the string to be converted
 *
 * This function converts the string in the given buffer from PETSCII to
 * ASCII in-place.
 */
void pet2asc(uint8_t *buf) {
  uint8_t ch;
  while (*buf) {
    ch = *buf;
    if (ch > (128+64) && ch < (128+91))
      ch -= 128;
    else if (ch > (96-32) && ch < (123-32))
      ch += 32;
    else if (ch > (192-128) && ch < (219-128))
      ch += 128;
    else if (ch == 255)
      ch = '~';
    *buf = ch;
    buf++;
  }
}

/**
 * is_valid_fat_char - checks if a character is valid on FAT
 * @c: character to check
 *
 * This function checks if @c is a valid character for a FAT
 * file name. Returns true if it is, false if not.
 */
static bool is_valid_fat_char(const uint8_t c) {
  if (c < 32 || c > 126) return false;
  /* < > | are rejected by FatFs as well, so they must be encoded too */
  return (strchr("\"*,/\\:=?@<>|", c) == NULL ? true : false);
}

/**
 * fat_fit_name - copy a file name, shortened to a CBM name if needed
 * @dst: destination, CBM_NAME_LENGTH+1 bytes
 * @src: long or short file name
 *
 * A name longer than 16 characters keeps its beginning, a '~' (shown as
 * the pi character), the last four characters before the extension and
 * the extension, e.g. "Waterloo2-Language-No6702-1.d64" becomes
 * "Waterlo~02-1.d64", so that numbered disks of a set still differ.
 * (Andy)
 */
void fat_fit_name(uint8_t *dst, const uint8_t *src) {
  uint8_t len = ustrlen(src);

  if (len <= CBM_NAME_LENGTH) {
    ustrcpy(dst, src);
    return;
  }
  uint8_t extlen = (len >= 6 && src[len - 4] == '.') ? 4 : 0;
  uint8_t head   = CBM_NAME_LENGTH - extlen - 5;
  memcpy(dst, src, head);
  dst[head] = '~';
  memcpy(dst + head + 1, src + len - extlen - 4, 4 + extlen);
  dst[CBM_NAME_LENGTH] = 0;
}

/* PETSCII characters that stand for themselves in a FAT name; every other
   one is written as {$xx} (see fat_encode_name) */
static bool fat_name_char_ok(uint8_t c) {
  if (c >= 'A' && c <= 'Z')             /* PETSCII lower case: a-z */
    return true;
  if (c >= 0xc1 && c <= 0xda)           /* PETSCII upper case: A-Z */
    return true;
  if (c == ']')
    return true;
  return c >= 32 && c <= 63 && is_valid_fat_char(c);
}

static uint8_t hexdigit(uint8_t v) {
  return v < 10 ? '0' + v : 'A' + v - 10;
}

/**
 * fat_encode_name - PETSCII name as a FAT name without x00 header
 * @dst: buffer for the FAT name (at least 5 * CBM_NAME_LENGTH + 1 bytes)
 * @src: PETSCII name
 *
 * Every character without an exact FAT counterpart (PETSCII graphics,
 * $A0, pound, arrows, characters FAT forbids, a blank or dot at the start
 * or end, and "[" so that a [rsNN] tag stays unique) is written as {$xx}
 * with its PETSCII code, never replaced by a similar looking character.
 * fat_decode_name gives the name back exactly. Same rules as CIT.
 */
static uint8_t fat_encode_name_x(uint8_t *dst, const uint8_t *src, uint8_t shifted) {
  uint8_t n = ustrlen(src), o = 0;

  for (uint8_t i = 0; i < n; i++) {
    uint8_t c = src[i];
    if (fat_name_char_ok(c) && !(shifted && c >= 0xc1) &&
        !((i == 0 || i == n - 1) && (c == ' ' || c == '.'))) {
      if (c >= 'A' && c <= 'Z')
        c += 32;
      else if (c >= 0xc1 && c <= 0xda)
        c -= 128;
      dst[o++] = c;
    } else {
      dst[o++] = '{';
      dst[o++] = '$';
      dst[o++] = hexdigit(c >> 4);
      dst[o++] = hexdigit(c & 15);
      dst[o++] = '}';
    }
  }
  dst[o] = 0;
  return o;
}

/* would FatFs store this name as 8.3 only (no LFN)? Then the case of the
   letters is lost: they all come back as upper case (make_dirfile in ff.c) */
static bool fat_fits_83(const uint8_t *name) {
  uint8_t n = 0, e = 0, dots = 0;

  for (; *name; name++) {
    uint8_t c = *name;
    if (c == ' ' || c == '+' || c == ',' || c == ';' || c == '=' ||
        c == '[' || c == ']')
      return false;
    if (c == '.') {
      if (dots++ || n == 0)
        return false;
      continue;
    }
    if (dots)
      e++;
    else
      n++;
  }
  return n <= 8 && e <= 3;
}

static uint8_t fat_encode_name(uint8_t *dst, const uint8_t *src) {
  uint8_t len = fat_encode_name_x(dst, src, 0);

  /* PETSCII upper case (shifted letters) only survives in a long name: in
     a name kept as 8.3 they are written as {$xx} as well */
  if (fat_fits_83(dst)) {
    for (const uint8_t *p = src; *p; p++)
      if (*p >= 0xc1 && *p <= 0xda)
        return fat_encode_name_x(dst, src, 1);
  }
  return len;
}

static uint8_t asc2pet_char(uint8_t ch) {
  if (ch > 64 && ch < 91)
    return ch + 128;
  if (ch > 96 && ch < 123)
    return ch - 32;
  if (ch > 192 && ch < 219)
    return ch - 128;
  if (ch == '~')
    return 255;
  return ch;
}

static int8_t hexval(uint8_t c) {
  if (c >= '0' && c <= '9') return c - '0';
  c &= 0xdf;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

/* FAT name back to PETSCII, in place: {$xx} as the code, the rest as
   asc2pet (long names) or as it is (8.3 names, always upper case) */
static void fat_decode_name(uint8_t *s, uint8_t convert) {
  uint8_t *o = s;

  while (*s) {
    if (s[0] == '{' && s[1] == '$' && hexval(s[2]) >= 0 &&
        hexval(s[3]) >= 0 && s[4] == '}') {
      *o++ = (hexval(s[2]) << 4) | hexval(s[3]);
      s += 5;
    } else {
      *o++ = convert ? asc2pet_char(*s) : *s;
      s++;
    }
  }
  *o = 0;
}

/* a trailing [rsNN] tag (record length, decimal, 1-254): removed, value
   returned; 0 if there is none */
static uint8_t take_rs_tag(uint8_t *name) {
  uint8_t  l = ustrlen(name);
  uint8_t *open;
  uint16_t v = 0;

  if (l < 5 || name[l - 1] != ']')
    return 0;
  open = ustrrchr(name, '[');
  if (open == NULL || (open[1] | 0x20) != 'r' || (open[2] | 0x20) != 's' ||
      open + 3 == name + l - 1)
    return 0;
  for (uint8_t *p = open + 3; p < name + l - 1; p++) {
    if (!isdigit(*p))
      return 0;
    v = v * 10 + (*p - '0');
    if (v > 254)
      return 0;
  }
  if (v == 0)
    return 0;
  *open = 0;
  return v;
}

/**
 * build_name - convert PETSCII file name to valid FAT name
 * @name     : PETSCII file name, converted in place (buffer of at least
 *             5 * CBM_NAME_LENGTH + 12 bytes)
 * @type     : file type
 * @recordlen: record length of a REL file
 * @force_x00: write an x00 file whatever the mode (name collision)
 *
 * x00 (PC64) files in mode 2, in mode 1 for all but PRG and when forced.
 * Otherwise the name is encoded with {$xx} and gets its type as
 * extension: .SEQ/.USR (modes 0 = default, 3, 4), .PRG (mode 4), REL
 * always as name[rsNN].rel (the record length is in the name, the data
 * follow without header, as CIT writes it). Disk images and CRTs stay raw.
 * Returns a pointer to the last character of the x00 extension or NULL.
 */
static uint8_t* build_name(uint8_t *name, uint8_t type, uint8_t recordlen,
                           uint8_t force_x00) {
  uint8_t cbm[CBM_NAME_LENGTH + 1];
  uint8_t len;

  len = ustrlen(name);
  if (len > CBM_NAME_LENGTH)
    len = CBM_NAME_LENGTH;
  memcpy(cbm, name, len);
  cbm[len] = 0;

  /* known disk-image extensions are always without header or suffix */
  if (type == TYPE_PRG) {
    pet2asc(name);
    if (should_save_raw(name))
      return NULL;
  }

  if (force_x00 || cbm[0] == 0 ||
      (file_extension_mode == 1 && type != TYPE_PRG) ||
      file_extension_mode == 2) {
      uint8_t *x00ext;

      /* the real name is in the header; FAT name: invalid characters as _ */
      ustrcpy(name, cbm);
      pet2asc(name);
      while (*name) {
        if (is_valid_fat_char(*name)) {
          name++;
        } else {
          *name++ = '_';
        }
      }
      *name++ = '.';
      *name++ = pgm_read_byte(filetypes+3*type);
      *name++ = '0';
      x00ext = name;
      *name++ = '0';
      *name   = 0;

      return x00ext;
  }

  len = fat_encode_name(name, cbm);

  if (type == TYPE_REL) {
    /* name[rsNN].rel */
    uint8_t *p = name + len;
    *p++ = '[';
    *p++ = 'r';
    *p++ = 's';
    if (recordlen >= 100)
      *p++ = '0' + recordlen / 100;
    if (recordlen >= 10)
      *p++ = '0' + (recordlen / 10) % 10;
    *p++ = '0' + recordlen % 10;
    *p++ = ']';
    *p++ = '.';
    *p++ = 'r';
    *p++ = 'e';
    *p++ = 'l';
    *p   = 0;
    return NULL;
  }

  if (type != TYPE_PRG || file_extension_mode == 4) {
    /* type suffix */
    name[len] = '.';
    memcpy_P(name + len + 1, filetypes + TYPE_LENGTH * (type & EXT_TYPE_MASK), TYPE_LENGTH);
    name[len + 4] = 0;
    return NULL;
  }

  /* PRG without suffix: a name that looks like NAME.SEQ or NAME.P00
     would be read as that type, so its dot is written as {$2E} */
  uint8_t *ext, up[6];
  uint8_t *dot = ustrrchr(name, '.');
  if (dot != NULL && ustrlen(dot) == 4) {
    for (uint8_t i = 0; i < 5; i++)
      up[i] = toupper(dot[i]);
  } else
    up[0] = 0;
  if (up[0] && check_extension(up, &ext) != EXT_UNKNOWN) {
    memmove(dot + 5, dot + 1, ustrlen(dot + 1) + 1);
    memcpy(dot, "{$2E}", 5);
  }
  return NULL;
}

/* ------------------------------------------------------------------------- */
/*  Callbacks                                                                */
/* ------------------------------------------------------------------------- */

/**
 * fat_file_read - read the next data block into the buffer
 * @buf: buffer to be worked on
 *
 * This function reads the next block of data from the associated file into
 * the given buffer. Used as a refill-callback when reading files
 */
static uint8_t fat_file_read(buffer_t *buf) {
  FRESULT res;
  UINT bytesread;

  uart_putc('#');

  buf->fptr = buf->pvt.fat.fh.fptr - buf->pvt.fat.headersize;

  res = f_read(&buf->pvt.fat.fh, buf->data+2, (buf->recordlen ? buf->recordlen : 254), &bytesread);
  if (res != FR_OK) {
    parse_error(res,1);
    free_buffer(buf);
    return 1;
  }

  /* The bus protocol can't handle 0-byte-files */
  if (bytesread == 0) {
    bytesread = 1;
    /* Experimental data suggests that this may be correct */
    buf->data[2] = (buf->recordlen ? 255 : 13);
  }

  buf->position = 2;
  buf->lastused = bytesread+1;
  if(buf->recordlen) // strip nulls from end of REL record.
    while(!buf->data[buf->lastused] && --(buf->lastused) > 1);
  if (bytesread < 254
      || (buf->pvt.fat.fh.fsize - buf->pvt.fat.fh.fptr) == 0
      || buf->recordlen
     )
    buf->sendeoi = 1;
  else
    buf->sendeoi = 0;

  return 0;
}

/**
 * write_data - write the current buffer data
 * @buf: buffer to be worked on
 *
 * This function writes the current contents of the given buffer into its
 * associated file.
 */
static uint8_t write_data(buffer_t *buf) {
  FRESULT res;
  UINT byteswritten;

  uart_putc('/');

  if(!buf->mustflush)
    buf->lastused = buf->position - 1;

  if(buf->recordlen > buf->lastused - 1)
    memset(buf->data + buf->lastused + 1,0,buf->recordlen - (buf->lastused - 1));

  if(buf->recordlen)
    buf->lastused = buf->recordlen + 1;

  res = f_write(&buf->pvt.fat.fh, buf->data+2, buf->lastused-1, &byteswritten);
  if (res != FR_OK) {
    uart_putc('r');
    parse_error(res,1);
    f_close(&buf->pvt.fat.fh);
    free_buffer(buf);
    return 1;
  }

  if (byteswritten != buf->lastused-1U) {
    uart_putc('l');
    set_error(ERROR_DISK_FULL);
    f_close(&buf->pvt.fat.fh);
    free_buffer(buf);
    return 1;
  }

  mark_buffer_clean(buf);
  buf->mustflush = 0;
  buf->position  = 2;
  buf->lastused  = 2;
  buf->fptr      = buf->pvt.fat.fh.fptr - buf->pvt.fat.headersize;

  return 0;
}

/**
 * fat_file_write - refill-callback for files opened for writing
 * @buf: target buffer
 *
 * This function writes the contents of buf to the associated file.
 */
/**
 * fat_rel_pad - fill the last block of a REL file with empty records
 * @buf: buffer of the REL file
 *
 * The CBM drives keep REL files in blocks of 254 bytes and fill the rest of
 * the last block with empty records ($FF, then zeros), so records exist up
 * to the end of that block (no 50 RECORD NOT PRESENT before it). The same
 * is done here on the file data (without the P00 header). Records are
 * limited to 65535, below the size a super side sector allows (DOS 3).
 * The file pointer is left where it was.
 */
static uint8_t fat_rel_pad(buffer_t *buf) {
  FIL     *fh   = &buf->pvt.fat.fh;
  uint32_t keep = fh->fptr;
  uint32_t size = fh->fsize - buf->pvt.fat.headersize;
  uint32_t end  = size ? (size + 253) / 254 * 254 : 254;
  uint8_t  len  = buf->recordlen;
  FRESULT  res;
  UINT     bw;

  if (size + len > end)
    return 0;
  res = f_lseek(fh, fh->fsize);
  buf->data[2] = 255;
  memset(buf->data + 3, 0, 253);
  while (res == FR_OK && size + len <= end) {
    res = f_write(fh, buf->data + 2, len, &bw);
    size += len;
  }
  if (res == FR_OK)
    res = f_lseek(fh, keep);
  if (res != FR_OK) {
    parse_error(res, 1);
    return 1;
  }
  return 0;
}

static uint8_t fat_file_write(buffer_t *buf) {
  FRESULT res = FR_OK;
  uint32_t fptr;
  uint32_t i = 0;

  fptr = buf->pvt.fat.fh.fsize - buf->pvt.fat.headersize;

  // on a REL file, the fptr will be be at the end of the record we just read.  Reposition.
  if (buf->fptr != fptr) {
    res = f_lseek(&buf->pvt.fat.fh, buf->pvt.fat.headersize + buf->fptr);
    if (res != FR_OK) {
      parse_error(res,1);
      f_close(&buf->pvt.fat.fh);
      free_buffer(buf);
      return 1;
    }
  }

  if(buf->fptr > fptr)
    i = buf->fptr - fptr;

  if (res == FR_OK) {
    if (write_data(buf))
      return 1;
  }

  if(i) {
    // we need to fill bytes.
    // position to old end of file.
    res = f_lseek(&buf->pvt.fat.fh, buf->pvt.fat.headersize + fptr);
    buf->mustflush = 0;
    buf->fptr = fptr;
    buf->data[2] = (buf->recordlen?255:0);
    memset(buf->data + 3,0,253);
    while(res == FR_OK && i) {
      if (buf->recordlen)
        buf->lastused = buf->recordlen;
      else
        buf->lastused = (i>254 ? 254 : (uint8_t) i);

      i -= buf->lastused;
      buf->position = buf->lastused + 2;

      if(write_data(buf))
        return 1;
    }
    res = f_lseek(&buf->pvt.fat.fh, buf->pvt.fat.fh.fsize);
    if (res != FR_OK) {
      uart_putc('r');
      parse_error(res,1);
      f_close(&buf->pvt.fat.fh);
      free_buffer(buf);
      return 1;
    }
    buf->fptr = buf->pvt.fat.fh.fptr - buf->pvt.fat.headersize;
  }

  /* REL file grown: empty records up to the end of its last block */
  if (buf->recordlen && buf->pvt.fat.fh.fsize - buf->pvt.fat.headersize > fptr)
    return fat_rel_pad(buf);

  return 0;
}

/**
 * fat_file_seek - callback for seek
 * @buf     : buffer to be worked on
 * @position: offset to seek to
 * @index   : offset within the record to seek to
 *
 * This function seeks to the offset position in the file associated
 * with the given buffer and sets the read pointer to the byte given
 * in index, effectively seeking to (position+index) for normal files.
 * Returns 1 if an error occured, 0 otherwise.
 */
uint8_t fat_file_seek(buffer_t *buf, uint32_t position, uint8_t index) {
  uint32_t pos = position + buf->pvt.fat.headersize;

  if (buf->dirty)
    if (fat_file_write(buf))
      return 1;

  if (buf->write && !buf->recordlen) {
    /* file open for writing: the next block goes to the new offset,  */
    /* fat_file_write fills a gap beyond the end with zeros           */
    if (buf->pvt.fat.fh.fsize >= pos)   // fat_file_write only seeks when
      if (f_lseek(&buf->pvt.fat.fh, pos) != FR_OK) // fptr != end of file
        return 1;
    buf->fptr     = position;
    buf->position = 2;
    buf->lastused = 2;
    return 0;
  }

  /* a REL record exists only if all of it is in the file: a record that
     starts exactly at the end is missing (50) as on the drives, not an
     empty one (a copy got one record more and grew by a block) */
  if (buf->pvt.fat.fh.fsize >= pos + (buf->recordlen ? buf->recordlen : 0)) {
    FRESULT res = f_lseek(&buf->pvt.fat.fh, pos);
    if (res != FR_OK) {
      parse_error(res,0);
      f_close(&buf->pvt.fat.fh);
      free_buffer(buf);
      return 1;
    }

    if (fat_file_read(buf))
      return 1;
  } else {
    buf->data[2]  = (buf->recordlen ? 255:13);
    buf->lastused = 2;
    buf->fptr     = position;
    set_error(ERROR_RECORD_MISSING);
  }

  buf->position = index + 2;
  if(index + 2 > buf->lastused)
    buf->position = buf->lastused;

  return 0;
}

/**
 * fat_file_sync - synchronize the current REL file.
 * @buf: buffer to be worked on
 *
 */
static uint8_t fat_file_sync(buffer_t *buf) {
  return fat_file_seek(buf,buf->fptr + buf->recordlen,0);
}

/**
 * fat_file_close - close the file associated with a buffer
 * @buf: buffer to be worked on
 *
 * This function closes the file associated with the given buffer. If the buffer
 * was opened for writing the data contents will be stored if required.
 * Additionally the buffer will be marked as free.
 * Used as a cleanup-callback for reading and writing.
 */
static uint8_t fat_file_close(buffer_t *buf) {
  FRESULT res;

  if (!buf->allocated) return 0;

  if (buf->write) {
    /* Write the remaining data using the callback */
    if (buf->refill(buf))
      return 1;

    /* The file is complete: remove the unclosed mark (* in the listing). */
    /* REL files never get it, CBM DOS doesn't mark them either.          */
    if (buf->recordlen == 0) {
      res = f_fchmod(&buf->pvt.fat.fh, 0, AM_SYS);
      if (res != FR_OK) {
        parse_error(res, 0);
        return 1;
      }
    }
  }

  res = f_close(&buf->pvt.fat.fh);
  lcd_note_file(NULL);
  parse_error(res,1);
  buf->cleanup = callback_dummy;

  if (res != FR_OK)
    return 1;
  else
    return 0;
}

/* ------------------------------------------------------------------------- */
/*  Internal handlers for the various operations                             */
/* ------------------------------------------------------------------------- */

/**
 * fat_open_read - opens a file for reading
 * @path: path of the file
 * @dent: pointer to cbmdirent with name of the file
 * @buf : buffer to be used
 *
 * This functions opens a file in the FAT filesystem for reading and sets up
 * buf to access it.
 */
void fat_open_read(path_t *path, cbmdirent_t *dent, buffer_t *buf) {
  FRESULT res;
  uint8_t *name;

  pet2asc(dent->name);
  if (dent->pvt.fat.realname[0])
    name = dent->pvt.fat.realname;
  else
    name = dent->name;

  part_fatfs(path->part)->curr_dir = path->dir.fat;
  res = f_open(part_fatfs(path->part),&buf->pvt.fat.fh, name, FA_READ | FA_OPEN_EXISTING);
  if (res != FR_OK) {
    parse_error(res,1);
    return;
  }

  if (dent->opstype == OPSTYPE_FAT_X00) {
    /* It's a [PSUR]00 file, skip the header */
    /* If anything goes wrong here, refill will notice too */
    f_lseek(&buf->pvt.fat.fh, P00_HEADER_SIZE);
    buf->pvt.fat.headersize = P00_HEADER_SIZE;
  }

  lcd_note_file(dent->name);            // device view: the name the PET sees
  buf->read      = 1;
  buf->cleanup   = fat_file_close;
  buf->refill    = fat_file_read;
  buf->seek      = fat_file_seek;

  stick_buffer(buf);

  /* Call the refill once for the first block of data */
  buf->refill(buf);
}

/**
 * create_file - creates a file
 * @path     : path of the file
 * @dent     : name of the file
 * @type     : type of the file
 * @buf      : buffer to be used
 * @recordlen: length of record, if REL file.
 *
 * This function opens a file in the FAT filesystem for writing and sets up
 * buf to access it. type is ignored here because FAT has no equivalent of
 * file types.
 */
FRESULT create_file(path_t *path, cbmdirent_t *dent, uint8_t type, buffer_t *buf, uint8_t recordlen) {
  FRESULT res;
  uint8_t *name, *x00ext;

  x00ext = NULL;

  ustrcpy(ops_scratch, dent->name);
  x00ext = build_name(ops_scratch, type, recordlen, 0);
  name = ops_scratch;

  part_fatfs(path->part)->curr_dir = path->dir.fat;

  res = f_open(part_fatfs(path->part), &buf->pvt.fat.fh,
               name, FA_WRITE | FA_CREATE_NEW | (recordlen ? FA_READ : 0));
  if (x00ext == NULL && res == FR_EXIST) {
    /* the FAT name exists already, though the CBM name does not (FAT does
       not tell A from a): this file as x00 then */
    ustrcpy(ops_scratch, dent->name);
    x00ext = build_name(ops_scratch, type, recordlen, 1);
    res = f_open(part_fatfs(path->part), &buf->pvt.fat.fh,
                 name, FA_WRITE | FA_CREATE_NEW | (recordlen ? FA_READ : 0));
  }
  while (x00ext != NULL && res == FR_EXIST) {
    /* File exists, increment extension */
    *x00ext += 1;
    if (*x00ext == '9'+1) {
      *x00ext = '0';
      *(x00ext-1) += 1;
      if (*(x00ext-1) == '9'+1)
        break;
    }

    res = f_open(part_fatfs(path->part), &buf->pvt.fat.fh,
                 name, FA_WRITE | FA_CREATE_NEW | (recordlen ? FA_READ : 0));
  }

  if (res != FR_OK)
    return res;

  if (x00ext != NULL) {
    UINT byteswritten;

    /* Write a [PSUR]00 header; without x00 a REL file keeps its record
       length in the name ([rsNN]) and has no header */
    memset(ops_scratch, 0, P00_HEADER_SIZE);
    ustrcpy_P(ops_scratch, p00marker);
    memcpy(ops_scratch+P00_CBMNAME_OFFSET, dent->name, CBM_NAME_LENGTH);
    if(recordlen)
      ops_scratch[P00_RECORDLEN_OFFSET] = recordlen;
    buf->pvt.fat.headersize = P00_HEADER_SIZE;
    res = f_write(&buf->pvt.fat.fh, ops_scratch, buf->pvt.fat.headersize, &byteswritten);
    if (res != FR_OK || byteswritten != buf->pvt.fat.headersize) {
      return res;
    }
  }

  return FR_OK;
}

/**
 * fat_open_write - opens a file for writing
 * @path  : path of the file
 * @dent  : name of the file
 * @type  : type of the file
 * @buf   : buffer to be used
 * @append: Flags if the new data should be appended to the end of file
 *
 * This function opens a file in the FAT filesystem for writing and sets up
 * buf to access it. type is ignored here because FAT has no equivalent of
 * file types.
 */
void fat_open_write(path_t *path, cbmdirent_t *dent, uint8_t type, buffer_t *buf, uint8_t append) {
  FRESULT res;

  if (append) {
    part_fatfs(path->part)->curr_dir = path->dir.fat;
    res = f_open(part_fatfs(path->part), &buf->pvt.fat.fh, dent->pvt.fat.realname, FA_WRITE | FA_OPEN_EXISTING);
    if (dent->opstype == OPSTYPE_FAT_X00)
      /* It's a [PSUR]00 file */
      buf->pvt.fat.headersize = P00_HEADER_SIZE;
    if (res == FR_OK)
      res = f_lseek(&buf->pvt.fat.fh, buf->pvt.fat.fh.fsize);
    buf->fptr = buf->pvt.fat.fh.fsize - buf->pvt.fat.headersize;
  } else
    res = create_file(path, dent, type, buf, 0);

  /* Mark the file as unclosed until CLOSE, like the * of CBM DOS: the */
  /* system attribute, which nothing else on a card uses. A file that   */
  /* is never closed keeps it and is listed as *PRG, *SEQ and so on.   */
  if (res == FR_OK)
    res = f_fchmod(&buf->pvt.fat.fh, AM_SYS, AM_SYS);

  if (res != FR_OK) {
    parse_error(res,0);
    return;
  }

  lcd_note_file(dent->name);            // device view: the name the PET sees
  mark_write_buffer(buf);
  buf->position  = 2;
  buf->lastused  = 2;
  buf->cleanup   = fat_file_close;
  buf->refill    = fat_file_write;
  buf->seek      = fat_file_seek;

  /* If no data is written the file should end up with a single 0x0d byte */
  buf->data[2] = 13;
}

/**
 * fat_open_rel - creates a rel file.
 * @path  : path of the file
 * @dent  : name of the file
 * @buf   : buffer to be used
 * @length: record length
 * @mode  : select between new or existing file
 *
 * This function opens a rel file and prepares it for access.
 * If the mode parameter is 0, create a new file. If it is != 0,
 * open an existing file.
 */
void fat_open_rel(path_t *path, cbmdirent_t *dent, buffer_t *buf, uint8_t length, uint8_t mode) {
  FRESULT res;
  UINT bytesread;

  if(!mode) {
    res = create_file(path, dent, TYPE_REL, buf, length);
    bytesread = 1;
    ops_scratch[0] = length;
  } else {
    part_fatfs(path->part)->curr_dir = path->dir.fat;
    res = f_open(part_fatfs(path->part), &buf->pvt.fat.fh, dent->pvt.fat.realname, FA_WRITE | FA_READ | FA_OPEN_EXISTING);
    if (res == FR_OK) {
      if (dent->opstype == OPSTYPE_FAT_X00) {
        res = f_lseek(&buf->pvt.fat.fh, P00_RECORDLEN_OFFSET);
      }
      if (res == FR_OK && dent->opstype == OPSTYPE_FAT &&
          dent->pvt.fat.recordlen) {
        /* name[rsNN].rel: record length from the name, no header */
        ops_scratch[0] = dent->pvt.fat.recordlen;
        bytesread = 1;
      } else if(res == FR_OK)
        /* read record length */
        res = f_read(&buf->pvt.fat.fh, ops_scratch, 1, &bytesread);
      if(!length)
        length = ops_scratch[0];
    }
  }

  if (res != FR_OK || bytesread != 1) {
    parse_error(res,0);
    return;
  }

  buf->pvt.fat.headersize = (uint8_t)buf->pvt.fat.fh.fptr;
  buf->recordlen  = length;

  /* a new file starts with one block of empty records, as on the drives */
  if (!mode && fat_rel_pad(buf))
    return;
  mark_write_buffer(buf);
  buf->read      = 1;
  buf->cleanup   = fat_file_close;
  buf->refill    = fat_file_sync;
  buf->seek      = fat_file_seek;

  /* read the first record */
  if (!fat_file_read(buf) && length != ops_scratch[0])
    set_error(ERROR_RECORD_MISSING);
}

/* ------------------------------------------------------------------------- */
/*  External interface for the various operations                            */
/* ------------------------------------------------------------------------- */

uint8_t fat_opendir(dh_t *dh, path_t *path) {
  FRESULT res;

  lcd_note_drive(path->part);           // device view: this drive was used
  res = l_opendir(part_fatfs(path->part), path->dir.fat, &dh->dir.fat);
  dh->part = path->part;
  if (res != FR_OK) {
    parse_error(res,1);
    return 1;
  }
  return 0;
}

/**
 * fat_readdir - readdir wrapper for FAT
 * @dh  : directory handle as set up by opendir
 * @dent: CBM directory entry for returning data
 *
 * This function reads the next directory entry into dent.
 * Returns 1 if an error occured, -1 if there are no more
 * directory entries and 0 if successful.
 */
int8_t fat_readdir(dh_t *dh, cbmdirent_t *dent) {
  FRESULT res;
  FILINFO finfo;
  uint8_t *ptr,*nameptr;
  uint8_t typechar;

  finfo.lfn = ops_scratch;

  do {
    res = f_readdir(&dh->dir.fat, &finfo);
    if (res != FR_OK) {
      parse_error(res,1);
      return 1;
    }
  } while ((finfo.fname[0] && (finfo.fattrib & AM_VOL)) ||
           (finfo.fname[0] == '.' && finfo.fname[1] == 0) ||
           (finfo.fname[0] == '.' && finfo.fname[1] == '.' && finfo.fname[2] == 0));

  memset(dent, 0, sizeof(cbmdirent_t));

  if (!finfo.fname[0])
    return -1;

  dent->opstype = OPSTYPE_FAT;

  /* Copy name */
  ustrcpy(dent->pvt.fat.realname, finfo.fname);

  /* LFNs are converted to PETSCII further down ({$xx} decoded), after the
     type extension and a [rsNN] tag are taken off; 8.3 names stay as they are */
  nameptr = finfo.lfn[0] ? finfo.lfn : finfo.fname;

  /* File type */
  if (finfo.fattrib & AM_DIR) {
    dent->typeflags = TYPE_DIR;
    /* Hide directories starting with . */
    if (*nameptr == '.')
      dent->typeflags |= FLAG_HIDDEN;

  } else {
    /* Search for the file extension */
    exttype_t ext = check_extension(finfo.fname, &ptr);
    if (ext == EXT_IS_X00) {
      /* [PSRU]00 file - try to read the internal name */
      uint8_t *name = p00cache_lookup(dh->part, finfo.clust);
      typechar = *ptr;

      if (name != NULL) {
        /* lookup successful */
        memcpy(dent->name, name, CBM_NAME_LENGTH);
      } else {
        /* read name from file */
        UINT bytesread;

        res = l_opencluster(part_fatfs(dh->part), &partition[dh->part].imagehandle, finfo.clust);
        if (res != FR_OK)
          goto notp00;

        res = f_read(&partition[dh->part].imagehandle, ops_scratch, P00_HEADER_SIZE, &bytesread);
        if (res != FR_OK)
          goto notp00;

        if (memcmp_P(ops_scratch, p00marker, P00MARKER_LENGTH))
          goto notp00;

        /* Copy the internal name - dent->name is still zeroed */
        ustrcpy(dent->name, ops_scratch + P00_CBMNAME_OFFSET);

        /* Some programs pad the name with 0xa0 instead of 0 */
        ptr = dent->name;
        for (uint8_t i=0;i<16;i++,ptr++)
          if (*ptr == 0xa0)
            *ptr = 0;

        /* add name to cache */
        p00cache_add(dh->part, finfo.clust, dent->name);
      }
      finfo.fsize -= P00_HEADER_SIZE;
      dent->opstype = OPSTYPE_FAT_X00;

    } else if (ext == EXT_IS_TYPE && (globalflags & EXTENSION_HIDING)) {
      /* Type extension */
      typechar = *ptr;
      uint8_t *dot = ustrrchr(nameptr, '.');
      if (dot != NULL)
        *dot = 0;
      /* REL: record length in a [rsNN] tag (as CIT writes it) */
      if (typechar == 'R')
        dent->pvt.fat.recordlen = take_rs_tag(nameptr);

    } else { /* ext == EXT_UNKNOWN or EXT_IS_TYPE but hiding disabled */
      /* Unknown extension: PRG; a print file of the printer emulation
         (.PRT) is SEQ, so the PET can read it back */
      uint8_t *dot = ustrrchr(nameptr, '.');
      typechar = 'P';
      if (dot && (dot[1] | 0x20) == 'p' && (dot[2] | 0x20) == 'r' &&
          (dot[3] | 0x20) == 't' && !dot[4]) {
        typechar = 'S';
        if (globalflags & EXTENSION_HIDING)
          *dot = 0;                       /* like .SEQ */
      }
    }

  notp00:
    /* Set the file type */
    switch (typechar) {
    case 'P':
      dent->typeflags = TYPE_PRG;
      break;

    case 'S':
      dent->typeflags = TYPE_SEQ;
      break;

    case 'U':
      dent->typeflags = TYPE_USR;
      break;

    case 'R':
      dent->typeflags = TYPE_REL;
      break;
    }
  }

  /* Copy file name into dirent, long names shortened to 16 characters
     (after {$xx} is decoded: PC -> card -> CBM name) */
  if (dent->opstype != OPSTYPE_FAT_X00) {
    fat_decode_name(nameptr, nameptr == finfo.lfn);
    fat_fit_name(dent->name, nameptr);

    ptr = dent->name;
    while (*ptr) {
      if (*ptr == '~') *ptr = 0xff;
      ptr++;
    }
  }

  if (finfo.fsize > 16255746)
    /* File too large -> size 63999 blocks */
    dent->blocksize = 63999;
  else
    dent->blocksize = (finfo.fsize+253) / 254;

  dent->remainder = finfo.fsize % 254;

  /* Read-Only and hidden flags */
  if (finfo.fattrib & AM_RDO)
    dent->typeflags |= FLAG_RO;

  if (finfo.fattrib & AM_HID)
    dent->typeflags |= FLAG_HIDDEN;

  /* System attribute: written but never closed, listed with a * */
  if (finfo.fattrib & AM_SYS)
    dent->typeflags |= FLAG_SPLAT;

  /* Cluster number */
  dent->pvt.fat.cluster = finfo.clust;

  /* Date/Time */
  dent->date.year  = (finfo.fdate >> 9) + 80;
  dent->date.month = (finfo.fdate >> 5) & 0x0f;
  dent->date.day   = finfo.fdate & 0x1f;

  dent->date.hour   = finfo.ftime >> 11;
  dent->date.minute = (finfo.ftime >> 5) & 0x3f;
  dent->date.second = (finfo.ftime & 0x1f) << 1;

  return 0;
}

/**
 * fat_delete - Delete a file/directory on FAT
 * @path: path to the file/directory
 * @dent: pointer to cbmdirent with name of the file/directory to be deleted
 *
 * This function deletes the file filename in path and returns
 * 0 if not found, 1 if deleted or 255 if an error occured.
 */
uint8_t fat_delete(path_t *path, cbmdirent_t *dent) {
  FRESULT res;
  uint8_t *name;

  set_dirty_led(1);
  if (dent->pvt.fat.realname[0]) {
    name = dent->pvt.fat.realname;
    p00cache_invalidate();
  } else {
    name = dent->name;
    pet2asc(name);
  }
  part_fatfs(path->part)->curr_dir = path->dir.fat;
  res = f_unlink(part_fatfs(path->part), name);

  update_leds();

  parse_error(res,0);
  if (res == FR_OK)
    return 1;
  else if (res == FR_NO_FILE)
    return 0;
  else
    return 255;
}

/**
 * fat_chdir - change directory in FAT and/or mount image
 * @path: path object for the location of dirname
 * @dent: Name of the directory/image to be changed into,
 *        NULL to move one directory up (left arrow)
 *
 * This function changes the directory of the path object to dirname.
 * If dirname specifies a file with a known extension (e.g. D64), the
 * current(!) directory will be changed to the directory of the file and
 * it will be mounted as an image file. Returns 0 if successful,
 * 1 otherwise.
 */
uint8_t fat_chdir(path_t *path, cbmdirent_t *dent) {
  FRESULT res;

  part_fatfs(path->part)->curr_dir = path->dir.fat;

  /* A NULL dirent (left arrow) moves one directory up */
  if (dent == NULL) {
    FILINFO finfo;

    /* going up in the root dir is a no-op */
    if (path->dir.fat == 0)
      return 0;

    ops_scratch[0] = '.';
    ops_scratch[1] = '.';
    ops_scratch[2] = 0;

    res = f_stat(part_fatfs(path->part), ops_scratch, &finfo);
    if (res != FR_OK) {
      parse_error(res,1);
      return 1;
    }

    path->dir.fat = finfo.clust;
    return 0;
  }

  if (dent->name[0] == 0) {
    /* Empty string moves to the root dir */
    path->dir.fat = 0;
    return 0;
  }

  if ((dent->typeflags & TYPE_MASK) == TYPE_DIR) {
    /* It's a directory, change to its cluster */
    path->dir.fat = dent->pvt.fat.cluster;
  } else {
    /* Changing into a file, could be a mount request */
    if (check_imageext(dent->pvt.fat.realname) != IMG_UNKNOWN) {
      /* D64 mount request */
      free_multiple_buffers(FMB_DEV_USER_CLEAN);
      /* Open image file */
      res = f_open(part_fatfs(path->part),
                   &partition[path->part].imagehandle,
                   dent->pvt.fat.realname, FA_OPEN_EXISTING|FA_READ|FA_WRITE);

      /* Try to open read-only if medium or file is read-only */
      if (res == FR_DENIED || res == FR_WRITE_PROTECTED)
        res = f_open(part_fatfs(path->part),
                     &partition[path->part].imagehandle,
                     dent->pvt.fat.realname, FA_OPEN_EXISTING|FA_READ);

      if (res != FR_OK) {
        parse_error(res,1);
        return 1;
      }

      if (d64_mount(path, dent->pvt.fat.realname))
        return 1;
      partition[path->part].fop = &d64ops;

      return 0;
    }
  }
  return 0;
}

/* Create a new directory */
void fat_mkdir(path_t *path, uint8_t *dirname) {
  FRESULT res;

  part_fatfs(path->part)->curr_dir = path->dir.fat;
  pet2asc(dirname);
  res = f_mkdir(part_fatfs(path->part), dirname);
  parse_error(res,0);
}

/**
 * fat_getvolumename - Get the volume label
 * @part : partition to request
 * @label: pointer to the buffer for the label (16 characters+zero-termination)
 *
 * This function reads the FAT volume label and stores it zero-terminated
 * in label. Returns 0 if successfull, != 0 if an error occured.
 */
static uint8_t fat_getvolumename(uint8_t part, uint8_t *label) {
  DIR dh;
  FILINFO finfo;
  FRESULT res;
  uint8_t i,j;

  finfo.lfn = NULL;
  memset(label, 0, CBM_NAME_LENGTH+1);

  res = l_opendir(part_fatfs(part), 0, &dh);

  if (res != FR_OK) {
    parse_error(res,0);
    return 1;
  }

  while ((res = f_readdir(&dh, &finfo)) == FR_OK) {
    if (!finfo.fname[0]) break;
    if ((finfo.fattrib & (AM_VOL|AM_SYS|AM_HID)) == AM_VOL) {
      i=0;
      j=0;
      while (finfo.fname[i]) {
        /* Skip dots */
        if (finfo.fname[i] == '.') {
          i++;
          continue;
        }
        label[j++] = finfo.fname[i++];
      }
      return 0;
    }
  }
  return 0;
}

/**
 * fat_getdirlabel - Get the directory label
 * @path : path object of the directory
 * @label: pointer to the buffer for the label (16 characters)
 *
 * This function reads the FAT volume label (if in root directory) or FAT
 * directory name (if not) and stored it space-padded
 * in the first 16 bytes of label.
 * Returns 0 if successfull, != 0 if an error occured.
 */
uint8_t fat_getdirlabel(path_t *path, uint8_t *label) {
  DIR dh;
  FILINFO finfo;
  FRESULT res;
  uint8_t *name = ops_scratch;

  finfo.lfn = ops_scratch;
  memset(label, ' ', CBM_NAME_LENGTH);

  res = l_opendir(part_fatfs(path->part), path->dir.fat, &dh);
  if (res != FR_OK)
    goto gl_error;

  while ((res = f_readdir(&dh, &finfo)) == FR_OK) {
    if(finfo.fname[0] == '\0' || finfo.fname[0] != '.') {
      res = fat_getvolumename(path->part, name);
      break;
    }
    if(finfo.fname[0] == '.' && finfo.fname[1] == '.' && finfo.fname[2] == 0) {
      if((res = l_opendir(part_fatfs(path->part),finfo.clust,&dh)) != FR_OK) // open .. dir.
        break;
      while ((res = f_readdir(&dh, &finfo)) == FR_OK) {
        if(finfo.fname[0] == '\0')
          break;
        if (finfo.clust == path->dir.fat) {
          /* long names as in directory listings: up to 20 characters */
          if(!*name || ustrlen(name) > CBM_NAME_LENGTH+4)
            name = finfo.fname;
          else
            asc2pet(name);
          break;
        }
      }
      break;
    }
  }

  /* the label has CBM_NAME_LENGTH characters, a long name may be longer */
  if (*name) {
    uint8_t len = ustrlen(name);
    memcpy(label, name, len > CBM_NAME_LENGTH ? CBM_NAME_LENGTH : len);
  }

  if (res == FR_OK)
    return 0;

gl_error:
  parse_error(res,0);
  return 1;
}

/**
 * fat_getid - "Read" a disk id
 * @path: path object
 * @id  : pointer to the buffer for the id (5 characters)
 *
 * This function creates a disk ID from the FAT type (12/16/32)
 * and the usual " 2A" of a 1541 in the first 5 bytes of id.
 * Always returns 0 for success.
 */
uint8_t fat_getid(path_t *path, uint8_t *id) {
  switch (part_fatfs(path->part)->fs_type) {
  case FS_FAT12:
    *id++ = '1';
    *id++ = '2';
    break;

  case FS_FAT16:
    *id++ = '1';
    *id++ = '6';
    break;

  case FS_FAT32:
    *id++ = '3';
    *id++ = '2';
    break;
  }

  *id++ = ' ';
  *id++ = '2';
  *id++ = 'A';
  return 0;
}

/* Free space of the last fat_freeblocks() in 1/100 percent, set when
   more than 65535 blocks are free (the listing shows it then) */
uint16_t fat_free_pct;

/* Returns the number of free 254-byte blocks, at most 65535 */
uint16_t fat_freeblocks(uint8_t part) {
  FATFS *fs = part_fatfs(part);
  DWORD free, total;

  /* FSInfo (FAT32) or the last count make this quick; otherwise the
     whole FAT is counted once, the result is kept until unmounted */
  if (l_getfree(fs, NULLSTRING, &free, 0) != FR_OK)
    return 0;

  /* free * cluster size / 254 < 65535 <=> free * csize < 32513 */
  if (free < (32513UL + fs->csize - 1) / fs->csize)
    return free * fs->csize * 256 / 127;

  total = fs->max_clust - 2;
  while (total > 400000UL) {             /* keep free * 10000 in 32 bit */
    total >>= 1;
    free  >>= 1;
  }
  fat_free_pct = total ? free * 10000UL / total : 0;
  return 65535;
}


/**
 * fat_readwrite_sector - simulate direct sector access
 * @buf   : target buffer
 * @part  : partition number
 * @track : track to read
 * @sector: sector to read
 * @rwflag: read/write flag
 *
 * This function allows access to a file called bootsect.128
 * as track 1 sector 0 to enable the auto-boot function of
 * the C128 on FAT directories. If rwflag is false (0),
 * the sector will be written; otherwise it will be read.
 */
static void fat_readwrite_sector(buffer_t *buf, uint8_t part,
                                 uint8_t track, uint8_t sector, uint8_t rwflag) {
  FRESULT res;
  UINT bytes;
  uint8_t mode;

  if (track != 1 || sector != 0) {
    set_error_ts(ERROR_READ_NOHEADER, track, sector);
    return;
  }

  if (rwflag)
    mode = FA_OPEN_EXISTING | FA_READ;
  else
    mode = FA_OPEN_ALWAYS   | FA_WRITE;

  /* since this is fatops, the imagehandle is currently unused       */
  /* (saves a noticable chunk of stack compared to a local variable) */
  res = f_open(part_fatfs(part),
               &partition[part].imagehandle,
               (const UCHAR *)BOOTSECTOR_FILE,
               mode);
  if (res != FR_OK) {
    parse_error(res, rwflag);
    return;
  }

  if (rwflag)
    res = f_read(&partition[part].imagehandle, buf->data, 256, &bytes);
  else
    res = f_write(&partition[part].imagehandle, buf->data, 256, &bytes);

  if (res != FR_OK || bytes != 256)
    parse_error(res, rwflag);

  res = f_close(&partition[part].imagehandle);
  if (res != FR_OK)
    parse_error(res, rwflag);

  return;
}

/**
 * fat_read_sector - simulate direct sector reads
 * @buf   : target buffer
 * @part  : partition number
 * @track : track to read
 * @sector: sector to read
 *
 * Wrapper for fat_readwrite_sector in read mode
 */
void fat_read_sector(buffer_t *buf, uint8_t part, uint8_t track, uint8_t sector) {
  fat_readwrite_sector(buf, part, track, sector, 1);
}

/**
 * fat_write_sector - simulate direct sector writes
 * @buf   : source buffer
 * @part  : partition number
 * @track : track to write
 * @sector: sector to write
 *
 * Wrapper for fat_readwrite_sector in write mode
 */
void fat_write_sector(buffer_t *buf, uint8_t part, uint8_t track, uint8_t sector) {
  fat_readwrite_sector(buf, part, track, sector, 0);
}


/**
 * fat_rename - rename a file
 * @path   : path object
 * @dent   : pointer to cbmdirent with old file name
 * @newname: new file name
 *
 * This function renames the file in dent in the directory referenced by
 * path to newname.
 */
void fat_rename(path_t *path, cbmdirent_t *dent, uint8_t *newname) {
  uint8_t *ext;
  FRESULT res;
  UINT byteswritten;

  part_fatfs(path->part)->curr_dir = path->dir.fat;

  if (dent->opstype == OPSTYPE_FAT_X00) {
    /* [PSUR]00 rename, just change the internal file name */
    p00cache_invalidate();

    res = f_open(part_fatfs(path->part), &partition[path->part].imagehandle,
                 dent->pvt.fat.realname, FA_WRITE|FA_OPEN_EXISTING);
    if (res != FR_OK) {
      parse_error(res,0);
      return;
    }

    res = f_lseek(&partition[path->part].imagehandle, P00_CBMNAME_OFFSET);
    if (res != FR_OK) {
      parse_error(res,0);
      return;
    }

    /* Copy the new name into dent->name so we can overwrite all 16 bytes */
    memset(dent->name, 0, CBM_NAME_LENGTH);
    ustrcpy(dent->name, newname);

    res = f_write(&partition[path->part].imagehandle, dent->name, CBM_NAME_LENGTH, &byteswritten);
    if (res != FR_OK || byteswritten != CBM_NAME_LENGTH) {
      parse_error(res,0);
      return;
    }

    res = f_close(&partition[path->part].imagehandle);
    if (res != FR_OK) {
      parse_error(res,0);
      return;
    }
  } else {
    switch (check_extension(dent->pvt.fat.realname, &ext)) {
    case EXT_IS_TYPE:
      /* Keep type extension (and [rsNN] of a REL file) */
      ustrcpy(ops_scratch, newname);
      {
        uint8_t mode = file_extension_mode;
        file_extension_mode = 4;
        build_name(ops_scratch, dent->typeflags & TYPE_MASK, dent->pvt.fat.recordlen, 0);
        file_extension_mode = mode;
      }
      res = f_rename(part_fatfs(path->part), dent->pvt.fat.realname, ops_scratch);
      if (res != FR_OK)
        parse_error(res, 0);
      break;

    default:
      /* Normal rename, the new name encoded as when writing ({$xx}) */
      fat_encode_name(ops_scratch, newname);
      res = f_rename(part_fatfs(path->part), dent->pvt.fat.realname, ops_scratch);
      if (res != FR_OK)
        parse_error(res, 0);
      break;
    }
  }
}

/**
 * fatops_init - Initialize fatops module
 * @preserve_path: Preserve the current directory if non-zero
 *
 * This function will initialize the fatops module and force
 * mounting of the card. It can safely be called again if re-mounting
 * is required.
 */
void fatops_init(uint8_t preserve_path) {
  FRESULT res;
  uint8_t realdrive,drive,part;

#ifdef CONFIG_MULTIDRIVE
  /* Legacy mode: every partition gets its own volume structure */
  for (part = 0; part < CONFIG_MAX_PARTITIONS; part++)
    part_fatfs(part) = &fatvol[part < CONFIG_MAX_VOLUMES ? part : 0];
#endif

  max_part = 0;
  drive = 0;
  part = 0;
  while (max_part < CONFIG_MAX_VOLUMES && drive < MAX_DRIVES) {
    partition[max_part].fop = &fatops;

    /* Map drive numbers in just one place */
    realdrive = map_drive(drive);
    res=f_mount((realdrive * 16) + part, part_fatfs(max_part));

    if (!preserve_path)
      partition[max_part].current_dir.fat = 0;

    if (res == FR_OK)
      max_part++;

    if (res != FR_NOT_READY && res != FR_INVALID_OBJECT && part < 15 &&
        /* Don't try to mount partitions on an unpartitioned medium */
        !(res == FR_OK && part == 0))
      /* Try all partitions */
      part++;
    else {
      /* End of extended partition chain, try next drive */
      part = 0;
      drive++;
    }
  }

  if (!preserve_path) {
    current_part = 0;
    display_current_part(0);
    // FIXME: set_changelist(NULL, NULLSTRING);
    previous_file_dirent.name[0] = 0; // clear '*' file
  }

  /* Invalidate some caches */
  d64_invalidate();
  p00cache_invalidate();

#ifndef HAVE_HOTPLUG
  if (!max_part) {
    set_error_ts(ERROR_DRIVE_NOT_READY,0,0);
    return;
  }
#endif
}

/**
 * image_unmount - generic unmounting function for images
 * @part: partition number
 *
 * This function will clear all buffers, close the image file and
 * restore file operations to fatops. It can be used for unmounting
 * any image file types that don't require special cleanups.
 * Returns 0 if successful, 1 otherwise.
 */
uint8_t image_unmount(uint8_t part) {
  FRESULT res;

  free_multiple_buffers(FMB_DEV_USER_CLEAN);

  /* call D64 unmount function to handle BAM refcounting etc. */
  // FIXME: ops entry?
  if (partition[part].fop == &d64ops)
    d64_unmount(part);

  if (display_found) {
    /* Send current path to display */
    path_t path;

    path.part    = part;
    path.dir.fat = partition[part].current_dir.fat;
    fat_getdirlabel(&path, ops_scratch);
    display_current_directory(part, ops_scratch);
  }

  partition[part].fop = &fatops;
  res = f_close(&partition[part].imagehandle);
  if (res != FR_OK) {
    parse_error(res,0);
    return 1;
  }
  return 0;
}

/**
 * image_chdir - generic chdir for image files
 * @path: path object of the location of dirname
 * @dent: directory to be changed into, NULL to leave the image
 *
 * This function will ignore any dirent except NULL (left arrow)
 * and unmount the image in that case. It can be used as
 * chdir for all image types that don't support subdirectories
 * themselves. Returns 0 if successful, 1 otherwise.
 */
uint8_t image_chdir(path_t *path, cbmdirent_t *dent) {
  if (dent == NULL) {
    /* Unmount request */
    return image_unmount(path->part);
  }
  return 1;
}

/**
 * image_mkdir - generic mkdir for image files
 * @path   : path of the directory
 * @dirname: name of the directory to be created
 *
 * This function only sets an error message.
 */
void image_mkdir(path_t *path, uint8_t *dirname) {
  (void)path;
  (void)dirname;

  set_error(ERROR_SYNTAX_UNABLE);
  return;
}

/**
 * image_read - Seek to a specified image offset and read data
 * @part  : partition number
 * @offset: offset to be seeked to
 * @buffer: pointer to where the data should be read to
 * @bytes : number of bytes to read from the image file
 *
 * This function seeks to offset in the image file and reads bytes
 * byte into buffer. It returns 0 on success, 1 if less than
 * bytes byte could be read and 2 on failure.
 */
uint8_t image_read(uint8_t part, DWORD offset, void *buffer, uint16_t bytes) {
  FRESULT res;
  UINT bytesread;

#ifdef CONFIG_IMGCACHE
  return imgcache_read(part, offset, buffer, bytes);
#endif

  if (offset != (DWORD)-1) {
    res = f_lseek(&partition[part].imagehandle, offset);
    if (res != FR_OK) {
      parse_error(res,1);
      return 2;
    }
  }

  res = f_read(&partition[part].imagehandle, buffer, bytes, &bytesread);
  if (res != FR_OK) {
    parse_error(res,1);
    return 2;
  }

  if (bytesread != bytes)
    return 1;

  return 0;
}

/**
 * image_write - Seek to a specified image offset and write data
 * @part  : partition number
 * @offset: offset to be seeked to
 * @buffer: pointer to the data to be written
 * @bytes : number of bytes to read from the image file
 * @flush : Flags if written data should be flushed to disk immediately
 *
 * This function seeks to offset in the image file and writes bytes
 * byte into buffer. It returns 0 on success, 1 if less than
 * bytes byte could be written and 2 on failure.
 */
uint8_t image_write(uint8_t part, DWORD offset, void *buffer, uint16_t bytes, uint8_t flush) {
  FRESULT res;
  UINT byteswritten;

#ifdef CONFIG_IMGCACHE
  return imgcache_write(part, offset, buffer, bytes, flush);
#endif

  if (offset != (DWORD)-1) {
    res = f_lseek(&partition[part].imagehandle, offset);
    if (res != FR_OK) {
      parse_error(res,0);
      return 2;
    }
  }

  res = f_write(&partition[part].imagehandle, buffer, bytes, &byteswritten);
  if (res != FR_OK) {
    parse_error(res,1);
    return 2;
  }

  if (byteswritten != bytes)
    return 1;

  if (flush)
    f_sync(&partition[part].imagehandle);

  return 0;
}

/* ------------------------------------------------------------------------- */
/*  N: creates a disk image in the FAT directory                             */
/* ------------------------------------------------------------------------- */

/* Image types N: can create: extension (2nd/3rd letter after the D), size  */
/* in blocks of 256 bytes, 0 for the hard disks (size from the heads).      */
static const PROGMEM struct {
  uint8_t  e1, e2;
  uint16_t blocks;   /* 0: D9060/D9090, heads in e2 position below */
} newimage_types[] = {
  { '6','4',  683 }, { '4','1',  683 }, { '6','7',  690 }, { '7','1', 1366 },
  { '8','1', 3200 }, { '8','0', 2083 }, { '8','2', 4166 },
  { '6','0',    0 }, { '9','0',    0 },
};

#define HD_TRACKS   153  /* track 0 to 152 */
#define HD_DIRTRACK 76

/* Mark a block as used in the BAM block for tracks low..low+tpb-1 */
static void hd_mark_used(uint8_t *bam, uint8_t heads, uint8_t low, uint8_t tpb,
                         uint8_t track, uint8_t sector) {
  if (track < low || track >= low + tpb)
    return;
  uint8_t *e = bam + 16 + ((track - low) * heads + sector / 32) * 5;
  e[0]--;
  e[1 + (sector & 31) / 8] &= (uint8_t)~(1 << (sector & 7));
}

/**
 * hd_quickformat - write the structure of an empty D9060/D9090 image
 * @part : partition whose imagehandle holds the new file
 * @heads: 4 (D9060) or 6 (D9090)
 * @label: disk name (PETSCII, zero-terminated)
 * @id   : two characters
 * @data : 256 bytes work area
 *
 * DOS 3.0 layout (as CIT and VICE write it, see CIT image.c): 0/0 points to
 * the first directory block 76/10, the header 76/20 and the first BAM block,
 * 0/1 is the empty bad sector list ($FF), the BAM is a chain of blocks on
 * track 1, 9, 17 ... (D9090) or 1, 13, 25 ... (D9060), sector 0, each for
 * 240 / (heads * 5) tracks with five bytes per track and head (free count,
 * 32 bits). A sector number is head * 32 + sector. Quick format: the data
 * blocks are left as they are.
 */
static uint8_t hd_quickformat(uint8_t part, uint8_t heads, uint8_t *label,
                              uint8_t *id, uint8_t *data) {
  uint16_t spt = heads * 32;
  uint8_t  tpb = 240 / (heads * 5);
  uint8_t  blocks = (HD_TRACKS + tpb - 1) / tpb;
  uint8_t  i, j;
#define HD_OFFSET(t,s) (((uint32_t)(t) * spt + (s)) * 256)
#define HD_BAMTRACK(n) ((uint8_t)((n) * tpb + 1) >= HD_TRACKS ? (n) * tpb : (n) * tpb + 1)

  /* 0/0: directory, header, BAM, id */
  memset(data, 0, 256);
  data[1]  = 1;
  data[3]  = 0xff;
  data[4]  = HD_DIRTRACK;
  data[5]  = 10;
  data[6]  = HD_DIRTRACK;
  data[7]  = 20;
  data[8]  = HD_BAMTRACK(0);
  data[10] = id[0];
  data[11] = id[1];
  if (image_write(part, HD_OFFSET(0, 0), data, 256, 0))
    return 1;

  /* 0/1: no bad sectors */
  memset(data, 0xff, 256);
  if (image_write(part, HD_OFFSET(0, 1), data, 256, 0))
    return 1;

  /* header 76/20, linked to the directory */
  memset(data, 0, 256);
  data[0] = HD_DIRTRACK;
  data[1] = 10;
  memset(data + 6, 0xa0, 0x21 - 6);
  for (i = 0; i < 16 && label[i]; i++)
    data[6 + i] = label[i];
  data[0x18] = id[0];
  data[0x19] = id[1];
  data[0x1b] = '3';
  data[0x1c] = 'A';
  if (image_write(part, HD_OFFSET(HD_DIRTRACK, 20), data, 256, 0))
    return 1;

  /* empty directory 76/10 */
  memset(data, 0, 256);
  data[1] = 0xff;
  if (image_write(part, HD_OFFSET(HD_DIRTRACK, 10), data, 256, 0))
    return 1;

  /* BAM chain: next, previous ($FF $FF at the ends), first track, last + 1 */
  for (i = 0; i < blocks; i++) {
    uint8_t low  = i * tpb;
    uint8_t high = (low + tpb > HD_TRACKS) ? HD_TRACKS : low + tpb;

    memset(data, 0, 256);
    data[0] = (i + 1 < blocks) ? HD_BAMTRACK(i + 1) : 0xff;
    data[1] = (i + 1 < blocks) ? 0 : 0xff;
    data[2] = (i > 0) ? HD_BAMTRACK(i - 1) : 0xff;
    data[3] = (i > 0) ? 0 : 0xff;
    data[4] = low;
    data[5] = high;
    for (j = 0; j < (high - low) * heads; j++) {
      data[16 + j * 5] = 32;
      memset(data + 17 + j * 5, 0xff, 4);
    }

    hd_mark_used(data, heads, low, tpb, 0, 0);
    hd_mark_used(data, heads, low, tpb, 0, 1);
    hd_mark_used(data, heads, low, tpb, HD_DIRTRACK, 20);
    hd_mark_used(data, heads, low, tpb, HD_DIRTRACK, 10);
    for (j = 0; j < blocks; j++)
      hd_mark_used(data, heads, low, tpb, HD_BAMTRACK(j), 0);

    if (image_write(part, HD_OFFSET(HD_BAMTRACK(i), 0), data, 256, 0))
      return 1;
  }
  return 0;
#undef HD_OFFSET
#undef HD_BAMTRACK
}

/**
 * new_image_type - type of image N: would create for this name
 * @name: file name (PETSCII)
 *
 * Returns 0 if the extension is none N: can create, else the entry of
 * newimage_types plus one. Unlike check_imageext() this knows the hard
 * disk images (D60/D90), which can't be mounted, and not DNP.
 */
uint8_t new_image_type(uint8_t *name) {
  uint8_t *ext = ustrrchr(name, '.');
  uint8_t i;

  if (ext == NULL || ustrlen(ext) != 4 || (ext[1] & 0x7f) != 'D')
    return 0;
  for (i = 0; i < sizeof(newimage_types) / sizeof(newimage_types[0]); i++)
    if (pgm_read_byte(&newimage_types[i].e1) == ext[2] &&
        pgm_read_byte(&newimage_types[i].e2) == ext[3])
      return i + 1;
  return 0;
}

/**
 * fat_create_image - N:NAME.D80,ID creates and formats a disk image
 * @part : partition (drive)
 * @name : file name with a known image extension (PETSCII)
 * @id   : disk id (two characters), NULL is an error
 * @mount: 1 to mount the new image (the drive emulated a disk before),
 *         0 to leave the drive in its FAT directory
 *
 * The file is created in the current FAT directory of the partition; if an
 * image is mounted there, in the directory of that image, which is
 * unmounted first. The disk name is the file name without the extension.
 * Floppy images get a full format (all blocks cleared, like N:name,id on a
 * mounted image), D9060/D9090 images only their structure. Those two can
 * be created everywhere but not mounted yet; they stay unmounted.
 */
void fat_create_image(uint8_t part, uint8_t *name, uint8_t *id, uint8_t mount) {
  uint8_t  label[CBM_NAME_LENGTH + 1];
  uint8_t  *ext = ustrrchr(name, '.');
  uint8_t  i, heads = 0;
  uint32_t size = 0;
  FRESULT  res;
  path_t   path;
  buffer_t *buf;

  i = new_image_type(name);
  if (i == 0 || id == NULL || ustrlen(id) < 2) {
    /* no image N: can create (DNP has no fixed size), or no id */
    set_error(ERROR_SYNTAX_UNKNOWN);
    return;
  }
  size = pgm_read_word(&newimage_types[i - 1].blocks) * 256L;
  if (size == 0) {
    heads = (ext[2] == '6') ? 4 : 6;
    size  = (uint32_t)HD_TRACKS * heads * 32 * 256;
  }

  /* disk name: the file name without the extension */
  memset(label, 0, sizeof(label));
  for (i = 0; i < CBM_NAME_LENGTH && name + i < ext; i++)
    label[i] = name[i];

  path.part    = part;
  path.dir.fat = partition[part].current_dir.fat;
  part_fatfs(part)->curr_dir = path.dir.fat;
  pet2asc(name);

  /* an existing file is never touched, the mounted image stays */
  FILINFO finfo;
  if (f_stat(part_fatfs(part), name, &finfo) == FR_OK) {
    set_error(ERROR_FILE_EXISTS);
    return;
  }

  buf = alloc_buffer();
  if (buf == NULL)
    return;

  if (partition[part].fop == &d64ops && image_unmount(part))
    goto out;
  part_fatfs(part)->curr_dir = path.dir.fat;

  res = f_open(part_fatfs(part), &partition[part].imagehandle, name,
               FA_CREATE_NEW | FA_READ | FA_WRITE);
  if (res != FR_OK) {
    parse_error(res, 0);
    goto out;
  }

  /* reserve the whole image, the card may be too small */
  res = f_lseek(&partition[part].imagehandle, size);
  if (res != FR_OK || partition[part].imagehandle.fsize != size) {
    f_close(&partition[part].imagehandle);
    f_unlink(part_fatfs(part), name);
    set_error(res != FR_OK ? ERROR_DRIVE_NOT_READY : ERROR_DISK_FULL);
    goto out;
  }

  if (heads) {
    /* hard disk images can't be mounted yet: when a disk was wanted, */
    /* say so - the drive is left in the directory of the new image   */
    if (hd_quickformat(part, heads, label, id, buf->data) == 0)
      set_error(mount ? ERROR_IMAGE_INVALID : ERROR_OK);
    f_close(&partition[part].imagehandle);
    goto out;
  }

  /* floppy: mount it and let the image code format it */
  free_buffer(buf);
  buf = NULL;
  if (d64_mount(&path, name)) {
    f_close(&partition[part].imagehandle);
    return;
  }
  partition[part].fop = &d64ops;
  set_error(ERROR_OK);
  format(part, label, id);

  if (mount) {
    update_current_dir(&path);
  } else {
    uint8_t error = current_error;
    image_unmount(part);
    if (current_error == ERROR_OK)
      set_error(error);
  }

 out:
  if (buf)
    free_buffer(buf);
}

/* N: on a FAT directory: create a disk image if the name says which */
void format_dummy(uint8_t drive, uint8_t *name, uint8_t *id) {
  fat_create_image(drive, name, id, 0);
}

const PROGMEM fileops_t fatops = {  // These should be at bottom, to be consistent with d64ops
  &fat_open_read,
  &fat_open_write,
  &fat_open_rel,
  &fat_delete,
  &fat_getvolumename,
  &fat_getdirlabel,
  &fat_getid,
  &fat_freeblocks,
  &fat_read_sector,
  &fat_write_sector,
  &format_dummy,
  &fat_opendir,
  &fat_readdir,
  &fat_mkdir,
  &fat_chdir,
  &fat_rename
};
