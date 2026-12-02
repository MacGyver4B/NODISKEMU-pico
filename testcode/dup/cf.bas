10 open15,11,15:n=0:dim r$(30)
20 s$="copyfilter":gosub60000
30 c$="c9.1=9.0:seq1":gosub800:c$="$9.1":gosub800
40 c$="c9.1=9.0:prog*":gosub800:c$="$9.1":gosub800
50 c$="c10.0=9.0:*=s":gosub800:c$="$10.0":gosub800
60 c$="c10.0=9.0:nope*":gosub800:c$="c10.0=9.0:*=x":gosub800:c$="c9.1=9.0":gosub800
70 c$="c11.0=9.0:*=p":gosub800:c$="$11.0:prog*":gosub800
80 f$="9.1:seq1":gosub700:f$="10.0:seq1":gosub700
90 open16,9,15,"c1=0:prog1":input#16,e,e$:close16:n=n+1:r$(n)="dev9 c1=0:prog1"+str$(e)+" "+e$
100 open4,11,4,"@0:flog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
110 s$="end":gosub60000
120 goto120
700 open3,11,3,f$+",s,r":input#3,a$:input#15,e:close3:n=n+1:r$(n)="read "+f$+" "+a$+str$(e):return
800 print#15,c$:input#15,e,e$,t,s:n=n+1:r$(n)=c$+":"+str$(e)+","+e$+","+str$(t*256+s):return
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
