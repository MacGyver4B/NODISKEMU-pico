import struct
def spt(t): return 21 if t<=17 else 19 if t<=24 else 18 if t<=30 else 17
def off(t,s): return (sum(spt(x) for x in range(1,t))+s)*256
class D:
    def __init__(s,f): s.f=f; s.d=bytearray(open(f,'rb').read())
    def save(s): open(s.f,'wb').write(s.d)
    def blk(s,t,se): o=off(t,se); return s.d[o:o+256]
    def setlink(s,t,se,lt,ls): o=off(t,se); s.d[o]=lt; s.d[o+1]=ls
    def entries(s):
        t,se=18,1; r=[]
        while t and len(r)<8*20:          # dirloop: stop after 20 blocks
            o=off(t,se)
            for i in range(8): r.append((o+i*32, s.d[o+i*32:o+i*32+32]))
            t,se=s.d[o],s.d[o+1]
        return r
    def entry(s,name):
        for o,e in s.entries():
            if e[5:5+16].rstrip(b'\xa0')==name.upper().encode(): return o
    def chain(s,o):
        t,se=s.d[o+3],s.d[o+4]; r=[]
        while t and len(r)<800: r.append((t,se)); b=s.blk(t,se); t,se=b[0],b[1]
        return r
    def bam_used(s,t,se):
        o=off(18,0)+4*t; return not (s.d[o+1+se//8]>>(se%8))&1
    def set_bam(s,t,se,used):
        o=off(18,0)+4*t; m=1<<(se%8)
        if used and s.d[o+1+se//8]&m: s.d[o+1+se//8]&=~m; s.d[o]-=1
        if not used and not s.d[o+1+se//8]&m: s.d[o+1+se//8]|=m; s.d[o]+=1
# lost: mark 3 extra blocks used
d=D('lost.d64'); [d.set_bam(30,x,True) for x in (1,2,3)]; d.save()
# loop: file c's 6th block links back to its 3rd
d=D('loop.d64'); o=d.entry('c'); ch=d.chain(o); d.setlink(*ch[5],*ch[2]); d.save()
# cross: file d's 1st block links into file b's 2nd block; d's 2nd block now lost
d=D('cross.d64'); ob=d.entry('b'); od=d.entry('d'); cb=d.chain(ob); cd=d.chain(od); d.setlink(*cd[0],*cb[1]); d.save()
# splatok: file b unclosed, chain complete
d=D('splatok.d64'); o=d.entry('b'); d.d[o+2]&=0x7f; d.d[o+30]=0; d.d[o+31]=0; d.save()
# splatbad: file c unclosed, last block link garbage (allocated block 25/5, free in BAM)
d=D('splatbad.d64'); o=d.entry('c'); ch=d.chain(o); d.d[o+2]&=0x7f; d.setlink(*ch[-1],25,5); d.save()
# twin: copy entry a into slot 5 (unused) as unclosed with same name pointing to d's chain (d entry removed)
d=D('twin.d64'); oa=d.entry('a'); od=d.entry('d'); d.d[od+2]=0x02; d.d[od+5:od+21]=d.d[oa+5:oa+21]; d.save()
# dirloop: dir block links to itself (18/1 -> 18/1)
d=D('dirloop.d64'); d.setlink(18,1,18,1); d.save()
# art: file d points to b's first block (directory art), d's own blocks get lost
d=D('art.d64'); ob=d.entry('b'); od=d.entry('d'); d.d[od+3:od+5]=d.d[ob+3:ob+5]; d.save()
# artsplat: as art, but d unclosed: deleted
d=D('artsplat.d64'); ob=d.entry('b'); od=d.entry('d'); d.d[od+3:od+5]=d.d[ob+3:ob+5]; d.d[od+2]&=0x7f; d.save()
for f in ('lost','loop','cross','splatok','splatbad','twin','dirloop','art','artsplat'):
    d=D(f+'.d64'); print(f, [(e[2], e[5:9].rstrip(b'\xa0'), e[30]) for o,e in d.entries()[:5]])
