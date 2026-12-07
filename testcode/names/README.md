File names on FAT (petsdsim/xpet, device 11, imager/run7.sh).

ft.bas: card with `pc[rs20].rel` (5 records of 20 bytes) and `hello.seq`
from the PC; writes SEQ/PRG/REL with the default (x00), then with XE0:
`a/b` (SEQ), `x.seq` (PRG), `prg2`, `case` and `Case`, `sp ^\` (USR),
`Ab` (SEQ), REL `rel2`; reads all back. Expected on the card:
SEQ1.S00, PRG1.P00, REL1.R00, `A{$2F}B.SEQ`, `x{$2E}seq`, PRG2,
CASE.SEQ, `sp {$5E}{$5C}.USR`, `{$C1}B.SEQ`, `rel2[rs40].rel`; every
read gives its data ("Case" finds "case", FAT matching ignores case,
so its write gives 63 as for an existing file).

testcode/rel/ct.bas: REL copy between drive 0 (card) and drive 1 (D81)
with NODISKEMU.CFG `11:0 = /` and `11:1 = /r81.d81`; all four directions
give 60 correct records with XE2 and with XE0.
