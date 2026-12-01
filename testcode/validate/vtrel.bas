10 open15,11,15:dim r$(30):n=0
20 readf$:iff$="x"then900
25 s$="v "+f$:gosub60000
30 print#15,"cd:"+f$:input#15,e
40 print#15,"v":input#15,e,e$,t,s
50 n=n+1:r$(n)=f$+":"+str$(e)+" "+e$
60 print#15,"cd:"+chr$(95):input#15,e
70 goto20
900 open4,11,4,"@:vlog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
910 s$="end":gosub60000
920 goto920
1000 data c_both.d64,c_both.d81,c_both.d82,c_bothfirst.d64
1004 data c_bothfirst.d81,c_bothfirst.d82,c_databad.d64,c_databad.d81
1008 data c_databad.d82,c_grossdata.d64,c_grossdata.d81,c_grossdata.d82
1012 data c_grossss.d64,c_grossss.d81,c_grossss.d82,c_ssbad.d64
1016 data c_ssbad.d81,c_ssbad.d82
1018 data x
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
