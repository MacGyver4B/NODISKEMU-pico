import sys
def geo(fmt):
    if fmt=='d64': return [21]*17+[19]*7+[18]*6+[17]*5, 18
    if fmt=='d81': return [40]*80, 40
    if fmt=='d82':
        z=[29]*39+[27]*14+[25]*11+[23]*13
        return z+z, 39
class D:
    def __init__(s,f):
        s.f=f; s.fmt=f[-3:]; s.spt,s.dt=geo(s.fmt); s.d=bytearray(open(f,'rb').read())
    def off(s,t,se): return (sum(s.spt[:t-1])+se)*256
    def save(s): open(s.f,'wb').write(s.d)
    def entries(s):
        t,se=s.dt,(3 if s.fmt=='d81' else 1); r=[]
        while t:
            o=s.off(t,se)
            for i in range(8): r.append(o+i*32)
            t,se=s.d[o],s.d[o+1]
        return r
    def entry(s,name):
        for o in s.entries():
            if s.d[o+2] and s.d[o+5:o+21].rstrip(b'\xa0')==name.upper().encode(): return o
    def chain(s,t,se):
        r=[]
        while t and len(r)<5000: r.append((t,se)); o=s.off(t,se); t,se=s.d[o],s.d[o+1]
        return r
    def index(s,o):
        t,se=s.d[o+0x15],s.d[o+0x16]; b=s.off(t,se)
        sup=None
        if s.d[b+2]==0xfe: sup=(t,se); t,se=s.d[b],s.d[b+1]
        return sup, s.chain(t,se)
f,case=sys.argv[1],sys.argv[2]
d=D(f)
if case in('ssbad','both'):
    o=d.entry('daten'); sup,ss=d.index(o); b=d.off(*ss[0]); d.d[b+3]^=0xff   # record length wrong
if case in('databad','both'):
    o=d.entry('daten'); ch=d.chain(d.d[o+3],d.d[o+4]); b=d.off(*ch[20]); d.d[b]=200; d.d[b+1]=1
if case=='grossss':
    o=d.entry('gross'); sup,ss=d.index(o); b=d.off(*ss[1]); d.d[b+2]=5       # number wrong
if case=='grossdata':
    o=d.entry('gross'); ch=d.chain(d.d[o+3],d.d[o+4]); b=d.off(*ch[130]); d.d[b]=200; d.d[b+1]=0
if case=='bothfirst':
    o=d.entry('daten'); d.d[o+3]=200; sup,ss=d.index(o); b=d.off(*ss[0]); d.d[b+3]^=0xff
d.save()
