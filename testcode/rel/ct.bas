10 open15,11,15:n=0:dim r$(20):print#15,"xe0"
20 s$="make fat":gosub60000:f$="0:r":gosub700
30 s$="make img":gosub60000:f$="1:q":gosub700
40 s$="copy fat>img":gosub60000:print#15,"c1:r3=0:r":gosub800:f$="1:r3":gosub600
50 s$="copy img>fat":gosub60000:print#15,"c0:r4=1:q":gosub800:f$="0:r4":gosub600
60 s$="copy img>img":gosub60000:print#15,"c1:r5=1:q":gosub800:f$="1:r5":gosub600
70 s$="copy fat>fat":gosub60000:print#15,"c0:r6=0:r":gosub800:f$="0:r6":gosub600
80 s$="len diff":gosub60000:open2,11,2,"1:r7,l,"+chr$(20):input#15,e:close2
85 print#15,"c1:r7=0:r":gosub800
90 open4,11,4,"@0:clog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
95 s$="end":gosub60000
96 goto96
500 print#15,"p"+chr$(96+2)+chr$(r-int(r/256)*256)+chr$(int(r/256))+chr$(1):return
600 open2,11,2,f$+",l,"+chr$(40):input#15,e:ok=0
610 forr=1to60:gosub500:input#2,a$:ifa$="rec"+str$(r)thenok=ok+1
620 next:close2:n=n+1:r$(n)=f$+" open"+str$(e)+" ok"+str$(ok):return
700 open2,11,2,f$+",l,"+chr$(40):input#15,e
710 forr=1to60:gosub500:print#2,"rec"+str$(r):next:close2
720 n=n+1:r$(n)="make "+f$+str$(e):return
800 input#15,e,e$:n=n+1:r$(n)=s$+":"+str$(e)+" "+e$:return
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
