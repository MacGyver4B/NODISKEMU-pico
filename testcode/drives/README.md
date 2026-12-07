Drives of other addresses (`address.drive:`), petsdsim/xpet, device 11.

NODISKEMU.CFG: `11:0 = /` and `9:0 = /r81.d81`. xd.bas, sent to 11 only:
REL files on 9.0 and 0, `C0:R4=9.0:Q`, `C9.0:R5=0:R`, `C9.0:R6=9.0:Q`,
each read back (60 records), `$9.0` (directory of the D81), `7.0:`
(74,DRIVE NOT READY), `9.1:` (device 9 has no drive 1: drive 0, as `1:`
on a single drive, 62 for a missing file). All as expected.
