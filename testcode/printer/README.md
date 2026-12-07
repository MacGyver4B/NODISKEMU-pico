Printer emulation (printer.c), petsdsim/xpet and psd2sim, device 11 + printer 4.

Card: NODISKEMU.CFG `11:0 = /` and `4 = printer:/PRINT`, directory /PRINT,
pt.prg (petcat of pt.bas). The program ends with "#end <e> <c>" in the
status line: e = error of a write to device 11, c = third byte of
PRINT002.PRT read back as SEQ through device 11 (78 = "N").

Result 2026-12-02, petSD+ (AVR) and petSD2 (Pico) identical, status
"#end 0 78":

    PRINT001.PRT  00 60 "HELLO" 0D "NUL" 00 00 "X" 0D
                  00 67 "<shift-M>IXED <shift-C>ASE" 0D
                  00 60 "BEFORE PAUSE" "AFTER PAUSE" 0D     (3 s pause:
                                                appended after the file
                                                was put on the card)
                  "SA0" 00 67 "SA7" 00 60 "SA0 AGAIN" 0D
    PRINT002.PRT  00 60 "NAMED JOB" 0D 0D "VIA CMD" 0D 0D
                                 (OPEN with a name starts a new file,
                                  CMD4 output appended after its CLOSE)

OPEN and CLOSE without a name never reach the bus, so lines 20 to 70 all
go into PRINT001. CMD4:LIST works in direct mode (in a program LIST ends
the program with the output still redirected, as on the PET).

The test waits 3 s before "#end": -screenexit stops the simulation at
once, the file is written to the card 2 s after the last byte.

## 30 s rule and clock names (p30.bas)

Prints "one", waits 32 s, then "two" and "three" (two nameless OPENs).
Result 2026-12-02 on the petSD+ (petsdsim with `-p`, so the panel and
its DS3231 run; PSD_RTC_START=1795370400) and the petSD2 (psd2sim):

    20261122-180013.PRT  00 60 "ONE" 0D
    20261122-180045.PRT  00 60 "TWO" 0D "THREE" 0D

Without a clock (petsdsim without `-p`): PRINT001.PRT and PRINT002.PRT
with the same contents. psd2sim always has a clock, so pt.bas finds no
PRINT002 there and reports 13 instead of 78; the print files themselves
match the petSD+.
