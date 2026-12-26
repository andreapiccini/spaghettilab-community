# DEC-LATENCY-PEAK-SPANS-20261225 — attribuzione dei picchi

Autorizzazione esplicita: prima causa/correzione del picco299us,60s fisici, poi
media<10us. Delega timing21dicembre registrata inAGENTS; nessuna soglia ampliata.
Normale qualificato28669d0e/deb18c8; una schedaUSB/rete,radiodueREADY,fixture1ms
con peer aritmetico invariata. CAN, eFuse/chiavi/erase e main/tag/release esclusi.

## Sonda temporanea, non modifica funzionale

Estendere LIGHT (soloflagdiagnosticoOFFdefault) con otto campioni peggiori:
due/IRQ/READY/resume/valore/fase/sottofase coerenti. Il valore della VM viene
letto prima della registrazione; nessuna lettura retrodatata. L'IRQ conserva la
sottofase del soloRuntime, senza log, lock, heap o puntatori utente. Marker
IRAM rilasciano solo un codice atomico, non campionano il tempo per ogni call.
Sottofasi ProgramManager(manuale,riconfigurazione,trial,preparazione,status take,
submit,lockpubblicazione) e Meter(cattura,recorder,frequenza,stream). La fase
principale resta quella esistente; marker viene azzerato al cambio fase.

Il codice osservato non viene saltato o spostato. Nessuna lettura EPC grezza
interpretata come PC affidabile: l'SDK salva un frame interrupt, e le eccezioni
possono rendere fuorviante una lettura tardiva del registro in C. Si misura
prima la sottofase, poi solo il tratto identificato. Correlazione su scadenza
esatta, overflow/saturazione/coerenza dichiarati. Max2KiB dati diagnostici e
max1KiB IRAM aggiuntivi rispetto normale, tetto clusterR2 8192B invariato.

## Procedura

Read-onlyidentità/stato;OTA/confermaSDK della sonda,60s,Stop/Delete/radioOFF.
LetturaJTAG soltanto strutture nominate eSHAELF,halt<50ms;normaleOTA dopoJTAG
per ripristinare watchdog. Dati diagnostici separati dai tempi normali.
Conservare il picco realmente osservato: non affermare di aver spiegato
retroattivamente il campione299us senza sua traccia.

La correzione funzionale sarà locale al tratto misurato e documentata prima
del codice;60s normale senza sonde, accettare soltanto beneficio senza regressioni.
Rollback28669d0e disponibile congelato; dopo beneficio controlli mirati, senza
nuovaora o riapertura checklist. Media<10us resta fase successiva.

## R2 mirata Scheduler — risultato prima cattura

31226attese diagnostiche,975oltre100us,seen/late identici al bytecode,nessuna
attribuzione noncoerente/anticipo/saturazione. Tre peggiori259/241/210us tutti
fase4Scheduler. Per259:IRQ-30us,IRQ→READY281us,READY→resume6us,valore2us.
Non prova il vecchio299us retroattivamente; riproduce e attribuisce la coda.
Aggiungere soli marker diagnostici alle sottofasiScheduler e attornoSYSCALL
(id codificato,non argomenti): comando,refresh,guard,wake,turno,contabilità.
Stessi limiti2KiBdati/1KiBIRAM,nessun dato/ISA/servizio modificato. Una seconda
finestra60s seleziona il tratto specifico prima della correzione funzionale.

## R3 — pubblicazione e milestone dopoIRQ

R2:30713attese,734oltre100us,0unmatched/anticipi/saturazioni. Picchi300/295/290/257us,
cinque degli8peggiori IRQ inSYSCALL0x0400publish; altri due inwake_waits prima
del percorso successivo. Non attribuire300us a wake_waits da sola.
Aggiungere marker soltanto al publisherVM(immediate=1, unicoRuntime): controllo
proprietario,mapping,trylock,ricerca,commit,scansione256iscrizioni,unlock,callback,
inoltro,risvegli. Nessun callbacksaltato. Fino16milestone(timestamp/codice) dopo
IRQ, possedute soltantoRuntime e salvate dopo lettura originale del clock per
il solo campione massimo; coerenza suIRQ e scadenza, nessun log durante misura.
Budget2KiBstatici/1KiBIRAM temporanei invariato, verificareELFprimaOTA.
