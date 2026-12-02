10 s$="p30":gosub60000
20 open4,4:print#4,"one":close4:t=ti+1920
30 ifti<tthen30
40 open4,4:print#4,"two":close4
50 open4,4:print#4,"three":close4:t=ti+180
60 ifti<tthen60
100 s$="end":gosub60000
110 goto110
60000 s$=s$+" ti="+mid$(str$(ti),2):poke32768,32
60010 forq=2to40:z=32:ifq-1<=len(s$)thenz=asc(mid$(s$,q-1,1))
60020 ifz>=64andz<96thenz=z-64
60030 ifz>=192thenz=z-128
60040 poke32767+q,z:next:poke32768,35:return
