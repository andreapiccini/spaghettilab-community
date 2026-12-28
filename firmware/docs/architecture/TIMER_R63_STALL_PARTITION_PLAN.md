# R63 — attribuzione accoppiata degli stalli residui dopo Flow

Piano registrato prima del codice. Delega temporale vigente e richiesta corrente:
prima causa, poi correzione fisica60s, picchi<10µs/media<5µs, nessuna perdita di
funzioni/risorse/protezioni. Base1653b724, Flow readback conservato. R62 read-only
flash non caricata resta nel checkout storico, nessuna sua modifica viene promossa.

Nuovo riferimento reale Flow+R50:41399campioni, media7.013116µs,max49µs,
422>10,0early/crash,41816.73giri/s,CPUaggregata89.6415%. Avvio incluso. R60/R61b
hanno escluso il cambio task/una lunga selezioneKernel nei massimi trattenuti;
R53 non attribuisce i massimi non-tick. Restano I_STALL_ALL e tempo a CINTLEVEL>0.
Non chiamarli già cache-miss o uno specifico interrupt.

Diagnostica temporanea defaultOFF, nessun cambio bootloader/QE/flash/configSDK,
priorità,clock,IRQmask,task,coda,heap o capacità. Usa i due PMcounter localiCore1
SDKXtensa già verificati nella diagnosi storica, non il contatore ICACHE_MISS che
sul SoC esterno non è stato validato. PM0=I_STALL_ALL a livello0,PM1=CPUcycles a
livello0. CCOUNT fornisce tutti i cicli. TRACELEVEL0/KRNLCNT0/INTEN0: cambia il
filtro di conteggio, NON il livello IRQ della CPU. PM/Core0 non toccati.

Configurazione/calibrazione lettura codice Flash soltanto a Load Runtime prima
Start, radio e protezioni originali. Nel callback originale GPTimer leggere PM0,
PM1,CCOUNT,target e sequenza, conservando esattamente il segnale originale. Nessun
reset dei campi IRQ vivi. Dopo il timestamp originale time_now leggere PM0/PM1 e
CCOUNT, poi raccogliere in helper Flash. Prima chiamata valida per sequenza IRQ,
proprietario contesto fissato dalla prima time_now del fixture; altri contesti
esplicitamente ignorati/contati. La coerenza sequenza viene ricontrollata. Snapshot
con sottrazioni32bit (intervalli brevi); metadata ambigui/overflow e campioni
ripetuti segnalati, non rimuovere ritardi dalla statistica VM originale.

Risultati: totale cicli IRQ→endpoint, cicli livello0, I_STALL_ALL, differenza fuori
livello0 e resto del lavoro livello0. Queste sono partizioni temporali osservate,
con errore di lettura/observer; I_STALL_ALL include più cause dei soli cachemiss,
fuori livello0 include IRQ E sezioni critiche. Non attribuire esclusivamente cache
o un ISR dal solo contatore. Conservare32peggiori e aggregati, copertura contro
conteggio originale VM, controlli PM e calibrazione. Report CE71 congelato dopo
Stop/Delete, zero log durante misura.

Limiti prima del flash: codice selezionato COMPLETO+literal+padding<=8192B; dati
statici diagnostici lordi<=4096B; callbackframe<=64B, helperFlash<=256B; stack
allocati invariati. Nessun aumento del tetto per far entrare la sonda. Misurare
anche overhead diagnostico, NON confrontarlo come normale miglioramento CPU.
64byte/decine istruzioni non costituiscono una prova finché l'ELF non è contato.

Una finestra fisica60s, stessofd32c056/240MHz/Wi-Fi+BLE READY, niente traffico/ADC
aggiuntivi. Host senza compilazioni nella finestra. Raw e fallimenti conservati.
Poi correggere solo la classe dimostrata; un candidato normale senza sonda deve
superare un nuovo60s contro il riferimento attuale in media/picchi/CPU/lavoro/RAM.
Nessuna adozione della sonda o di una modifica soltanto per un picco isolato.
Ripristino: binario Flow+R50 000ad34f… + sorgente1653b724, VMvuota/radioOFF/righe
isolate, contatori/archive conservati. Il branch Flow consegnato resta immutato.

Raffinamento di implementazione prima del build/flash: per il tettoIRAM, il
percorso time_now conserva solo il timestamp originale e un CCOUNT subito dopo;
i PMcounter sono letti nell'helper Flash. Si conserva l'intero intervallo
CCOUNT(endpoint)→fine letture come readerTail. L'analisi NON lo assegna al
programma: produce intervalli inferiori/superiori, sottraendo al massimo quel
tail dal totale di ogni classe. Se il tail rende ambigua la classe, non si
dichiara una causa. Nel callback i PMcounter livello0 sono fermi per tutta la
ISR, quindi non serve un secondo baselinepre-read per quei due contatori.
Metadata raw:extra,due,value,IRQseq,wallCycles,normalCycles,IstallCycles,
readerTailCycles,flags,endpointCC,IRQCC,snapshotCC. Header32+32record*12=416word.
La sonda non campiona il PC alla scadenza: prima partiziona il ritardo, poi il
PC/ISR specifico soltanto se indicato dalla classe robusta. Nessuna prova QIO
prima di un'evidenza o di un confronto separato con backup verificato.

Primo build completo:8221B, respinto prima del flash (dati1696B,callback32B,helper112B).
Per ridurre soltanto il costo della sonda, i campi condivisi IRQ diventano
atomici32bit lock-free con store/load relaxed; pubblicazione della sequenza
release e letture acquire prima/dopo copia. Un solo writer ISR Core1; nessun
reset dei campi vivi. I memw serializzanti dei singoli volatile non servono
fra questi campi: la pubblicazione finale resta ordinata. Non cambia nessun
atomico/lock/controllo del firmware funzionale. PM0/PM1 letti con unico indirizzo
ERI+4 nello stesso asm per evitare un secondo literal. Ricontare tutto; niente
caricamento se supera8192. Nessuna soglia/stack o funzione rimossa.

XtensaGCC dichiara ATOMIC_INT_LOCK_FREE=1 (anche RMW), quindi l'assert generico2
ha fermato il build prima del flash. Il contratto richiede soltanto load/store
32bit allineati: assert sizeof/alignment più audit obbligatorio ELF delle singole
istruzioni, senza __atomic helper o lock nei percorsi della sonda. Non eliminare
nessun controllo funzionale. Aggiunta somma extra nel report: count,somma,max e
quote devono coincidere con le statistiche originali VM prima di attribuire cause.

AtomicC ha peggiorato il layout a8245B: GCC emette memw e indirizzi distinti
anche per relaxed. Nessun flash. Versione compatta esclusivamente della sonda:
un singolo asm Xtensa legge PM0/PM1/CCOUNT e scrive i32bit allineati; un MEMW
prima dell'ultimo store pubblica lo stamp. Non tocca active/pending originali.
Lo stamp è CCOUNT stesso, NON un contatore IRQ: letture acquire prima/dopo,
reader-tail e intervallo assoluto<100ms escludono un giro completo di CCOUNT
(17.9s a240MHz) durante uno snapshot valido. Altrimenti metadataINVALID.
Non azzerare gli stamp vivi. Caricamento solo dopo audit istruzioni/target e
conteggio completo<=8192. Dati/algoritmi funzionali invariati.

Layout compatto8193B ancora respinto prima del flash. Confronto solo compilatore
sull'oggetto svc_time_now:Os55B,O2/O354B. UsareO2 soltanto per la funzione
strumentata (defaultOFF), nessun flag SDK o modifica del percorso originale.
Ricontare codice,literal,padding effettivi: il risparmio oggetto non è un PASS.

O2 non risparmia nel link finale8193B: rimosso, niente vantaggio attribuito.
L'assembler aveva allargato due istruzioni density della sola copia diagnostica
a3byte per layout. Fissare i formati Xtensa density espliciti (_addi.n,_s32i.n),
registri/immediati/offset supportati, nel singolo asm senza branch/literal.
Non cambiano istruzioni SDK, workaround del silicio,barriere o flag globali.
Helper IRQ spostato dal publicheader al solo fileHALcallback. Audit delle
istruzioni reali prima del flash, oltre al budget completo invariato8192.

Density esplicita non riduce il totale: l'assembler compensa nel resto della
funzione,8193B ancora FAIL. Confronto oggetto mostra7B risparmiabili facendo
lo STESSO push prima dell'osservazione, dopo timestamp eCCOUNT; in caso overflow
ritorna lo stesso errore senza registrare un'operazione fallita. Nessun puntatore
VM modificato dall'osservatore, solo confronto dell'identità. Native-only, altre
sonde dichiarate incompatibili, percorsoOFF originale. Ricontare prima del flash.

Il bound del tail usa anche una seconda lettura monotona dopo i PMcounter:
(snapshotTime-originalTime+1µs)*240, massimo con il deltaCC. Include eventuali
IRQ fra lettura SYSTIMER e CCOUNT e il costo del push/osservatore. Le partizioni
sono INTERVALLI: i contributi successivi al timestamp non sono attribuiti con
certezza al ritardo utente. Intervallo assoluto>100ms rende invalidi i metadata.
