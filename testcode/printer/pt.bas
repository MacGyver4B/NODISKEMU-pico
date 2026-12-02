10 s$="print":gosub60000
20 open4,4:print#4,"hello":print#4,"nul";chr$(0);"x":close4
30 open4,4,7:print#4,"Mixed Case":close4
40 open4,4:print#4,"before pause";:t=ti+180
50 ifti<tthen50
60 print#4,"after pause":close4
70 open4,4,0:open5,4,7:print#4,"sa0";:print#5,"sa7";:print#4,"sa0 again":close5:close4
80 open4,4,0,"job2":print#4,"named job":close4
90 open4,4:cmd4:print"via cmd":print#4:close4
100 open15,11,15:open2,11,2,"0:ok,s,w":print#2,"drive ok":close2:input#15,e,e$:close15
105 t=ti+180
106 ifti<tthen106
107 open15,11,15,"cd:print":open3,11,3,"print002.prt,s,r":get#3,a$,b$,c$:close3:close15
110 s$="end"+str$(e)+str$(asc(c$+chr$(0))):gosub60000
120 goto120
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
