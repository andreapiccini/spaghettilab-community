# R25 — contatore non valido per escludere cache

39431campioni60s,media7,069742µs,max1512,344oltre10,un evento>1000.
Evento maggiore a5003741µs dall'inizio,conservato senza filtro. IRQ−60,36µs,
READY+1507,31µs,READY→clock4,18µs. Correlazione con conferma trialFlash
non dimostrata dai log:non attestare quella causa dal solo tempo vicino5s.
PM0ICACHE_MISSdelta0 per tutti i massimi. SDKESP32S3 dichiara
XCHAL_ICACHE_SIZE=0/DCACHE_SIZE=0:cacheSoCesterna. Contatore non validato,
gli zero non escludono stallFlash. R26 aggiunge calibrazione positiva e
I_STALL_ALL,senza chiamarlo contatorecacheesclusivo.
IRAM8178/8192B;nessuna soglia/protezione/capacità alterata.
