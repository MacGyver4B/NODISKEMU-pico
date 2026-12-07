Duplicate (D) and the $ command (petsdsim/xpet, device 11, imager/run7.sh).

Card: NODISKEMU.CFG `11:0 = /`, `9:0 = /a.d64` (3 files, one SEQ "seq1"
with "hello"), `9:1 = /b.d64` (empty), `10:0 = /c.d80`, plus abc.prg,
axe.prg and dt.prg (petcat of dt.bas). Results go to "dlog" (DLOG.S00).

Result 2026-12-02, all as expected:

    $: 0,65535 BLOCKS FREE. 97.32%, 7
    $:A*: 0,65535 BLOCKS FREE. 97.32%, 3
    $:NOPE: 0,65535 BLOCKS FREE. 97.32%, 0
    $9.0: 0,661 BLOCKS FREE., 3
    $9.0:*=S: 0,661 BLOCKS FREE., 1
    $9.1: 0,664 BLOCKS FREE., 0
    $10.0: 0,2052 BLOCKS FREE., 0
    $:*=X: 31,SYNTAX ERROR, 0
    D9.1=9.0: 0,OK, 0
    $9.1: 0,661 BLOCKS FREE., 3        (the cached BAM of b is gone)
    $9.1:*=S: 0,661 BLOCKS FREE., 1
    D9.0=9.0: 64,FILE TYPE MISMATCH, 0
    D10.0=9.0: 64,FILE TYPE MISMATCH, 0   (D80 and D64)
    D11.0=9.0: 64,FILE TYPE MISMATCH, 0   (FAT)
    D9.1: 31,SYNTAX ERROR, 0
    D7.0=9.0: 74,DRIVE NOT READY, 0
    D9.0=11.0: 64,FILE TYPE MISMATCH, 0
    READ hello 0                         (seq1 read from 9.1)
    DEV9 D1=0 0 OK                       (CBM form on device 9)

b.d64 was byte-identical to a.d64 afterwards.

## Copy all files: C1=0 (ct.bas)

Same card setup with fresh a.d64/b.d64/c.d80 and ct.prg, results in
"clog" (CLOG.S00). Result 2026-12-02, all as expected:

    C9.1=9.0: 0,OK, 0
    $9.1: 0,661 BLOCKS FREE., 3
    C9.1=9.0: 63,FILE EXISTS, 0
    C10.0=9.0: 0,OK, 0                   (D64 to D80)
    $10.0: 0,2049 BLOCKS FREE., 3
    $11.0: 0,65535 BLOCKS FREE. 97.33%, 5
    C11.0=9.0: 0,OK, 0                   (D64 to FAT: SEQ1.S00, PROG1/2.P00)
    $11.0: 0,65535 BLOCKS FREE. 97.31%, 8
    C9.0=9.0: 64,FILE TYPE MISMATCH, 0
    C9.1=7.0: 74,DRIVE NOT READY, 0
    C9.1=9.0:SEQ1: 31,SYNTAX ERROR, 0    (before filters, now copies SEQ1)
    READ 9.1:SEQ1 hello 0
    READ 10.0:SEQ1 hello 0
    READ 11.0:SEQ1 hello 0
    DEV9 C1=0 63 FILE EXISTS             (CBM form on device 9)

## Copy with pattern and type filter (cf.bas)

Fresh card as above with cf.prg, results in "flog" (FLOG.S00).
Result 2026-12-02, all as expected:

    C9.1=9.0:SEQ1: 0,OK, 0
    $9.1: 0,663 BLOCKS FREE., 1
    C9.1=9.0:PROG*: 0,OK, 0
    $9.1: 0,661 BLOCKS FREE., 3
    C10.0=9.0:*=S: 0,OK, 0
    $10.0: 0,2051 BLOCKS FREE., 1
    C10.0=9.0:NOPE*: 62,FILE NOT FOUND, 0
    C10.0=9.0:*=X: 31,SYNTAX ERROR, 0
    C9.1=9.0: 63,FILE EXISTS, 0
    C11.0=9.0:*=P: 0,OK, 0
    $11.0:PROG*: 0,65535 BLOCKS FREE. 97.32%, 2
    READ 9.1:SEQ1 hello 0
    READ 10.0:SEQ1 hello 0
    DEV9 C1=0:PROG1 63 FILE EXISTS

## petSD2 (Pico, psd2sim)

dt, ct and cf run on the Pico firmware (psd2sim, 256 MB FAT32 card) with
device 12 instead of 9 (`sed 's/9\.\([01]\)/12.\1/g'`, `open16,12`) and
NODISKEMU.CFG `11:0 = /`, `12:0 = /a.d64`, `12:1 = /b.d64`, `10:0 = /c.d80`:
on the petSD2, address 9 is the IEC relay (`relay_ieee_unit`), which
takes precedence over device 9 lines of NODISKEMU.CFG. Result 2026-12-02:
all lines as on the petSD+ (above), except the count of "$" on the card
root (8 instead of 7: the petSD2 keeps PETSD2.EEP there) and 99.66% free.
The duplicated image was byte-identical.

Since 2026-12-02 (later) a device of NODISKEMU.CFG at the relay address
takes precedence over the IEC relay: dt.bas with device 9 runs on the
petSD2 unchanged, all lines as on the petSD+.
