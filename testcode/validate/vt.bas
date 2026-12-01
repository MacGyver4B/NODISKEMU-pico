10 open15,11,15:dim r$(20):n=0
20 readf$:iff$="x"then90
30 print#15,"cd:"+f$:input#15,e
40 print#15,"v":input#15,e,e$,t,s
50 n=n+1:r$(n)=f$+":"+str$(e)+" "+e$+str$(t)+str$(s)
60 print#15,"cd:"+chr$(95):input#15,e
70 goto20
90 open4,11,4,"@:vlog,s,w":fori=1ton:print#4,r$(i):next:close4:close15:end
100 data clean.d64,lost.d64,loop.d64,cross.d64,splatok.d64,splatbad.d64
110 data twin.d64,dirloop.d64,clean.d80,clean.d81,art.d64,artsplat.d64,x
