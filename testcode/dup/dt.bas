10 open15,11,15:n=0:dim r$(30)
20 s$="count":gosub60000
30 c$="$":gosub800:c$="$:a*":gosub800:c$="$:nope":gosub800
40 c$="$9.0":gosub800:c$="$9.0:*=s":gosub800:c$="$9.1":gosub800
50 c$="$10.0":gosub800:c$="$:*=x":gosub800
60 s$="dup":gosub60000
70 c$="d9.1=9.0":gosub800:c$="$9.1":gosub800:c$="$9.1:*=s":gosub800
80 c$="d9.0=9.0":gosub800:c$="d10.0=9.0":gosub800:c$="d11.0=9.0":gosub800
90 c$="d9.1":gosub800:c$="d7.0=9.0":gosub800:c$="d9.0=11.0":gosub800
100 open3,11,3,"9.1:seq1,s,r":input#3,a$:input#15,e:close3:n=n+1:r$(n)="read "+a$+str$(e)
110 open16,9,15,"d1=0":input#16,e,e$:close16:n=n+1:r$(n)="dev9 d1=0"+str$(e)+" "+e$
120 open4,11,4,"@0:dlog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
130 s$="end":gosub60000
140 goto140
800 print#15,c$:input#15,e,e$,t,s:n=n+1:r$(n)=c$+":"+str$(e)+","+e$+","+str$(t*256+s):return
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
