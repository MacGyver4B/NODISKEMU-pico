Test of REL files in disk images and on FAT (petsdsim/xpet, device 11).

1. Empty images with c1541: r64.d64, r71.d71, r80.d80, r81.d81, r82.d82,
   r67.d67 (`c1541 -format r,01 d64 r64.d64` ...).
2. Copy them and rt.prg (`cit --basic crunch rt.bas rt.prg 0401`) to the
   card, `load"rt",11` and run (imager/run7.sh, -screenlog -screenexit).
3. rlog has one line per image: open error, records read back correctly,
   first byte and error of record 61 (empty record in the last block),
   error of record 64 (past the block: 50), error after writing record
   800 of a second file with 254 byte records.

Expected:

    R64.D64: 0 60 255 0 50 72     disk full before 720 blocks
    R71.D71: 0 60 255 0 50 52     no super side sector: 720 blocks at most
    R80.D80: 0 60 255 0 50 52
    R81.D81: 0 60 255 0 50 50     super side sector (50 from P stays)
    R82.D82: 0 60 255 0 50 50
    R67.D67: 31 ...               DOS 1 has no REL files
    FAT: 0 60 255 0 50 50         DOS 3 behaviour, empty records to 254

ct.bas: REL copy with `C` between drive 0 (card) and drive 1 (image),
see testcode/names/README.md. A path into an image (`C/X.D82/:A=B`)
is not possible (parse_path), two drives are the way.
