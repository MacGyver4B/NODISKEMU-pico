10 open15,11,15:n=0:dim r$(20)
20 s$="make":gosub60000:f$="9.0:q":gosub700:f$="0:r":gosub700
30 s$="copies":gosub60000
40 print#15,"c0:r4=9.0:q":gosub800:f$="0:r4":gosub600
50 print#15,"c9.0:r5=0:r":gosub800:f$="9.0:r5":gosub600
60 print#15,"c9.0:r6=9.0:q":gosub800:f$="9.0:r6":gosub600
70 s$="dir":gosub60000:open3,11,0,"$9.0":input#15,e:b=0:fori=1to40:get#3,a$:ifa$="r"thenb=i
75 next:close3:n=n+1:r$(n)="dir"+str$(e)+" r at"+str$(b)
80 open3,11,3,"7.0:x,s,r":input#15,e,e$:close3:n=n+1:r$(n)="dev7"+str$(e)+" "+e$
85 open3,11,3,"9.1:x,s,r":input#15,e,e$:close3:n=n+1:r$(n)="9.1"+str$(e)+" "+e$
90 open4,11,4,"@0:xlog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
95 s$="end":gosub60000
96 goto96
500 print#15,"p"+chr$(96+2)+chr$(r-int(r/256)*256)+chr$(int(r/256))+chr$(1):return
600 open2,11,2,f$+",l,"+chr$(40):input#15,e:ok=0
610 forr=1to60:gosub500:input#2,a$:ifa$="rec"+str$(r)thenok=ok+1
620 next:close2:n=n+1:r$(n)=f$+" open"+str$(e)+" ok"+str$(ok):return
700 open2,11,2,f$+",l,"+chr$(40):input#15,e
710 forr=1to60:gosub500:print#2,"rec"+str$(r):next:close2
720 n=n+1:r$(n)="make "+f$+str$(e):return
800 input#15,e,e$:n=n+1:r$(n)="copy:"+str$(e)+" "+e$:return
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
