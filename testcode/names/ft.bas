10 open15,11,15:n=0:dim r$(30)
20 s$="xe default":gosub60000:print#15,"xe+":input#15,e
30 f$="seq1":t$="s":gosub500
40 f$="prg1":t$="p":gosub500
50 r$="rel1":gosub600
60 print#15,"xe0":input#15,e:s$="xe0":gosub60000
70 f$="a/b":t$="s":gosub500
80 f$="x.seq":t$="p":gosub500
90 f$="prg2":t$="p":gosub500
100 f$="case":t$="s":gosub500
110 f$=chr$(195)+"ase":t$="s":gosub500
120 f$="sp "+chr$(94)+chr$(92):t$="u":gosub500
125 f$=chr$(193)+"b":t$="s":gosub500
130 r$="rel2":gosub600
140 s$="read":gosub60000
150 f$="seq1":t$="s":gosub700:f$="prg1":t$="p":gosub700
160 f$="a/b":t$="s":gosub700:f$="x.seq":t$="p":gosub700:f$="prg2":t$="p":gosub700
170 f$="case":t$="s":gosub700:f$=chr$(195)+"ase":t$="s":gosub700
180 f$="sp "+chr$(94)+chr$(92):t$="u":gosub700:f$=chr$(193)+"b":t$="s":gosub700
190 r$="rel1":gosub800:r$="rel2":gosub800:r$="pc":gosub800
200 f$="hello":t$="s":gosub700
210 open4,11,4,"@:flog,s,w":fori=1ton:print#4,r$(i):next:close4:close15
220 s$="end":gosub60000
230 goto230
500 open2,11,2,f$+","+t$+",w":input#15,e:print#2,"data "+f$:close2:n=n+1:r$(n)="w "+f$+str$(e):return
600 open2,11,2,r$+",l,"+chr$(40):input#15,e:print#15,"p"+chr$(98)+chr$(3)+chr$(0)+chr$(1):print#2,"rec3 "+r$:close2
610 n=n+1:r$(n)="wl "+r$+str$(e):return
700 open2,11,2,f$+","+t$+",r":input#15,e:a$="":ife=0theninput#2,a$
710 close2:n=n+1:r$(n)="r "+f$+str$(e)+" "+a$:return
800 open2,11,2,r$+",l":input#15,e:print#15,"p"+chr$(98)+chr$(3)+chr$(0)+chr$(1):input#2,a$:input#15,e2
810 close2:n=n+1:r$(n)="rl "+r$+str$(e)+str$(e2)+" "+a$:return
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
