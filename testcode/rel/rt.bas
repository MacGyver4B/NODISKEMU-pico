10 open15,11,15:dim r$(30):n=0
20 readf$:iff$="x"then200
25 s$="rel "+f$:gosub60000
30 iff$<>"fat"thenprint#15,"cd:"+f$:input#15,e
40 open2,11,2,"r,l,"+chr$(40):input#15,e,e$:o$=str$(e)
45 ife<>0thenclose2:goto180
47 s$="write "+f$:gosub60000
50 c=2:fori=1to60:r=i:gosub500:print#2,"rec"+str$(i):next
55 s$="read "+f$:gosub60000
60 ok=0:fori=1to60:r=i:gosub500:input#2,a$:ifa$="rec"+str$(i)thenok=ok+1
70 next
80 r=61:gosub500:get#2,a$:input#15,e:p$=str$(asc(a$+chr$(0)))+str$(e)
90 r=64:gosub500:get#2,a$:input#15,e:p$=p$+str$(e)
95 s$="big "+f$:gosub60000
100 close2:open3,11,3,"b,l,"+chr$(254):c=3:r=800:gosub500:print#3,"z":input#15,e:b$=str$(e)
110 close3
180 n=n+1:r$(n)=f$+":"+o$+str$(ok)+p$+b$
190 iff$<>"fat"thenprint#15,"cd:"+chr$(95):input#15,e
195 goto20
200 rem copies between card and image: ct.bas (two drives)
210 goto900
500 print#15,"p"+chr$(96+c)+chr$(r-int(r/256)*256)+chr$(int(r/256))+chr$(1):return
600 open2,11,2,n$+",l,"+chr$(40):input#15,e:ok=0:c=2
610 fori=1to60:r=i:gosub500:input#2,a$:ifa$="rec"+str$(i)thenok=ok+1
620 next:close2:n=n+1:r$(n)=x$+" ok"+str$(ok)+" open"+str$(e):return
900 open4,11,4,"@:rlog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
910 s$="end":gosub60000
920 goto920
1000 data r64.d64,r71.d71,r80.d80,r81.d81,r82.d82,r67.d67,fat,x
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
