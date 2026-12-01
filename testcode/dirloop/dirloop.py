"""Host test of the directory chain walk (loop detection, end at sector 0)
with the real nextdirentry/dir_walk_* code from src/d64ops.c."""
import re, subprocess, tempfile, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]

def function(text, name):
    m = re.search(r'^[^\n;{}]*\b' + name + r'\([^;{}]*\)\s*\{', text, re.M)
    pos = text.index('{', m.start()) + 1; depth = 1
    while depth:
        depth += (text[pos] == '{') - (text[pos] == '}'); pos += 1
    return text[m.start():pos]

src = (ROOT/'src/d64ops.c').read_text()
hdr = (ROOT/'src/dirent.h').read_text()
d64dh = hdr[hdr.index('struct d64dh {'):hdr.index('};', hdr.index('struct d64dh {'))+2]
types = '\n'.join(x for x in (ROOT/'src/d64ops.h').read_text().splitlines() if x.startswith('#define D64_TYPE_'))
c = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
''' + types + '\n' + d64dh + r'''
typedef struct { uint8_t part; union { struct d64dh d64; } dir; } dh_t;
typedef struct { uint8_t part; struct { struct { uint8_t track, sector; } dxx; } dir; } path_t;
struct { uint8_t imagetype; } partition[1];
enum { LAST_TRACK, DIR_TRACK };
#define ERROR_ILLEGAL_TS_LINK 67
static uint8_t img[200][40][256];   /* [track][sector] */
static uint8_t last_track, spt;
static uint8_t ops_scratch[256];
static int err, err_t, err_s;
static void set_error_ts(uint8_t e, uint8_t t, uint8_t s) { err = e; err_t = t; err_s = s; }
static uint8_t get_param(uint8_t p, int what) { return last_track; }
static uint8_t sectors_per_track(uint8_t p, uint8_t t) { return spt; }
static uint8_t checked_read(uint8_t p, uint8_t t, uint8_t s, uint8_t *b, uint16_t len, uint8_t e) {
  memcpy(b, img[t][s], len); return 0; }
static uint8_t image_read(uint8_t p, uint32_t off, uint8_t *b, uint16_t len) {
  memcpy(b, &img[off >> 16][(off >> 8) & 0xff][off & 0xff], len); return 0; }
static uint32_t sector_offset(uint8_t p, uint8_t t, uint8_t s) { return ((uint32_t)t << 16) | (s << 8); }
static uint8_t read_entry(uint8_t p, struct d64dh *dh, uint8_t *b) {
  memcpy(b, img[dh->track][dh->sector] + dh->entry * 32, 32); return 0; }
''' + function(src, 'dir_walk_start') + function(src, 'dir_walk_step') + function(src, 'nextdirentry') \
    + function(src, 'd64_opendir') + r'''
/* walk a directory, return entries read; *res = last result */
static int walk(uint8_t t, uint8_t s, int *res) {
  dh_t dh; path_t path = { 0, { { t, s } } }; int n = 0;
  err = 0;
  d64_opendir(&dh, &path);
  while ((*res = nextdirentry(&dh)) == 0)
    if (++n > 100000) { *res = 99; break; }
  return n;
}
static void chain(int type, const int *ts, int n) {  /* link ts pairs, last ends 0/ff */
  memset(img, 0, sizeof(img));
  partition[0].imagetype = type;
  for (int i = 0; i < n; i++) {
    uint8_t *b = img[ts[2*i]][ts[2*i+1]];
    if (i + 1 < n) { b[0] = ts[2*i+2]; b[1] = ts[2*i+3]; } else { b[0] = 0; b[1] = 0xff; }
    for (int e = 0; e < 8; e++) b[e*32 + 2] = 0x82;
  }
}
static int fails;
static void check(const char *name, int got_n, int got_res, int n, int res, int e, int et, int es) {
  int ok = got_n == n && got_res == res && err == e && (e == 0 || (err_t == et && err_s == es));
  printf("%-52s %s (entries %d, result %d, error %d %d/%d)\n", name, ok ? "ok" : "FAIL", got_n, got_res, err, err_t, err_s);
  fails += !ok;
}
int main(void) {
  int res, n;
  /* D64: 18/1 18/4 18/7 */
  last_track = 35; spt = 19;
  { int c[] = {18,1, 18,4, 18,7}; chain(D64_TYPE_D41, c, 3); }
  n = walk(18, 1, &res); check("D64 normal chain", n, res, 24, -1, 0, 0, 0);
  img[18][7][0] = 18; img[18][7][1] = 0;              /* link to the BAM */
  n = walk(18, 1, &res); check("D64 link to 18/0 ends the directory", n, res, 24, -1, 0, 0, 0);
  img[18][7][0] = 18; img[18][7][1] = 4;              /* loop back */
  n = walk(18, 1, &res); check("D64 18/7 -> 18/4 loop", n, res, 24, 2, 67, 18, 4);
  img[18][7][0] = 18; img[18][7][1] = 7;              /* self loop */
  n = walk(18, 1, &res); check("D64 18/7 -> 18/7 self loop", n, res, 24, 2, 67, 18, 7);
  /* dir leaving track 18 (some tools do), then looping there */
  { int c[] = {18,1, 18,4, 19,0, 19,3}; chain(D64_TYPE_D41, c, 4); }
  n = walk(18, 1, &res); check("D64 dir continues on 19/0 and 19/3", n, res, 32, -1, 0, 0, 0);
  img[19][3][0] = 19; img[19][3][1] = 0;
  n = walk(18, 1, &res); check("D64 loop 19/3 -> 19/0 off the dir track (Brent)", n, res, 40, 2, 67, 19, 3);
  /* D80: 39/1 39/4 ... all 29 sectors except 0 */
  last_track = 77; spt = 29;
  { int c[56], k = 0; for (int s = 1; s < 29; s++) { c[k++] = 39; c[k++] = (s*3) % 29 ? (s*3) % 29 : 28; }
    /* interleave 3 over 1..28 */
    int ord[28], m = 0, x = 1; uint8_t used[29] = {0};
    for (int i = 0; i < 28; i++) { while (used[x] || x == 0) x = (x + 1) % 29; used[x] = 1; ord[m++] = x; x = (x + 3) % 29; }
    for (int i = 0; i < 28; i++) { c[2*i] = 39; c[2*i+1] = ord[i]; }
    chain(D64_TYPE_D80, c, 28);
    n = walk(39, 1, &res); check("D80 full directory, 28 blocks", n, res, 224, -1, 0, 0, 0);
    img[39][ord[27]][0] = 39; img[39][ord[27]][1] = 0;
    n = walk(39, 1, &res); check("D80 last block -> 39/0 header ends", n, res, 224, -1, 0, 0, 0);
    img[39][ord[27]][0] = 39; img[39][ord[27]][1] = 1;
    n = walk(39, 1, &res); check("D80 last block -> 39/1 loop", n, res, 224, 2, 67, 39, 1);
  }
  /* DNP: header 1/1 links to first dir block; dir blocks on x/0 are valid */
  last_track = 100; spt = 256 > 40 ? 40 : 40;
  { int c[] = {1,1, 1,34, 10,0, 11,0, 2,5}; chain(D64_TYPE_DNP, c, 5); }
  n = walk(1, 1, &res); check("DNP dir on 1/34 10/0 11/0 2/5 (x/0 valid)", n, res, 32, -1, 0, 0, 0);
  img[2][5][0] = 10; img[2][5][1] = 0;
  n = walk(1, 1, &res); check("DNP loop 2/5 -> 10/0 (Brent)", n, res, 48, 2, 67, 2, 5);
  /* long DNP chain with a late loop: Brent must stop within two rounds */
  { static int c[2*1000]; int k = 0;
    for (int t = 2; t < 27; t++) for (int s = 0; s < 40; s++) { c[k++] = t; c[k++] = s; }
    int blocks = k / 2; chain(D64_TYPE_DNP, c, blocks);
    img[26][39][0] = 20; img[26][39][1] = 0;          /* back to block 720 of 1000 */
    n = walk(2, 0, &res);
    int ok = res == 2 && n <= 8 * (blocks + 2 * (blocks - 720));
    printf("%-52s %s (entries %d, loop of %d blocks)\n", "DNP 1000 blocks, loop of 280: stops", ok ? "ok" : "FAIL", n, blocks - 720);
    fails += !ok; }
  printf(fails ? "%d FAILED\n" : "all ok\n", fails);
  return fails != 0;
}
'''
d = Path(tempfile.mkdtemp())
(d/'t.c').write_text(c)
r = subprocess.run(['gcc', '-Wall', '-Wextra', '-Wno-unused-parameter', '-Wno-unused-function', '-o', str(d/'t'), str(d/'t.c')], capture_output=True, text=True)
if r.returncode: print(r.stderr); sys.exit(1)
sys.exit(subprocess.run([str(d/'t')]).returncode)
