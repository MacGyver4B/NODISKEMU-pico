Test of V (validate) in petsdsim/xpet.

1. Create the images with c1541 (four files a, b, c, d of 600, 1000,
   2000 and 500 bytes) - clean, lost, loop, cross, splatok, splatbad,
   twin, dirloop, art, artsplat as D64.
2. `python3 mk.py` damages them (see the comments).
3. Copy them and vt.prg (petcat of vt.bas, device 11) to the card, run it.
4. Expected: every V gives 00; clean.* unchanged byte for byte; lost 647
   blocks free; loop: c with 6 blocks; cross: d with 1 block; splatok: b
   closed with 4 blocks; splatbad: c deleted (655 free); twin: the
   unclosed second A deleted (649 free); dirloop: directory ends at 18/1; art: d left alone
   (shares b's blocks, 649 free: d's own blocks freed); artsplat: the
   unclosed d deleted (649 free).
   `cit --check` reports 0 problems for all of them.

Test programs write a status line (line 1, "#..." with TI) for the xpet
of VICE-LRE-SIMLINK: `-screenlog file -screenexit` logs it and ends VICE
at "#end" (or a BASIC error). Run with imager/run7.sh, which ends left-over
petsdsim/xpet processes first (two on the same bus hang both).

REL repair (step 2), vtrel.bas:

1. Base images with cit: a folder with `a.prg`, `daten[rs40].rel` (300
   records of 40 bytes) and `gross[rs254].rel` (200 records of 254 bytes,
   two side sectors), `cit --convert src base.d64` (also .d81, .d82).
2. `python3 relmk.py c_<case>.<ext> <case>` damages a copy:
   ssbad (record length in side sector 0), databad (data link to track
   200), both (the two together), grossss (number of the second side
   sector of "gross"), grossdata (data link of "gross" to track 200),
   bothfirst (first data block on track 200, side sector broken).
3. Run vtrel.prg (V on every image); compare each image with
   `cit --repair` of the same damaged copy.

Expected: every V gives 00, all 18 images byte-identical to CIT:
ssbad/grossss side sectors built anew, databad/grossdata data chain
linked anew from the side sectors, both/bothfirst data USR (or DEL on the
header, on D80/D82 with a block of its own), side sectors DEL "daten",
the listed data blocks as USR "daten.2".
