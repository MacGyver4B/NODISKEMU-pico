Test of V (validate) in petsdsim/xpet.

1. Create the images with c1541 (four files a, b, c, d of 600, 1000,
   2000 and 500 bytes) - clean, lost, loop, cross, splatok, splatbad,
   twin, dirloop, art, artsplat as D64, clean also as D80 and D81.
2. `python3 mk.py` damages them (see the comments).
3. Copy them and vt.prg (petcat of vt.bas, device 11) to the card, run it.
4. Expected: every V gives 00; clean.* unchanged byte for byte; lost 647
   blocks free; loop: c with 6 blocks; cross: d with 1 block; splatok: b
   closed with 4 blocks; splatbad: c deleted (655 free); twin: the
   unclosed second A deleted (649 free); dirloop: directory ends at 18/1; art: d left alone
   (shares b's blocks, 649 free: d's own blocks freed); artsplat: the
   unclosed d deleted (649 free).
   `cit --check` reports 0 problems for all of them.
