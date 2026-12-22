# DEC-R2-INSTRUCTION-IRQ-POLL-ONLY-20261222

Piano prima del codice, delega timing in corso. Controllo e10qualificato,
nessuna adozione implicita o riduzione di funzioni. Nuovo flag defaultOFF,
incompatibile con combined ordinary IRQ preempt e col vecchio safepoints.

## Perché separare il tentativo

La variante combined15b6 modifica due elementi: frequenza del controllo pending
nel loop interrompibile e riarmamento/preemption del frammento ordinario del
checkpoint. Funzionali positivi ma MCU peggiore: 1msmax+3708µs,10msmax+8105µs,
7sforamenti su2250; esclusa e ripristino e10richiesto. Non attribuire la causa
al solo polling, alla CPU o al timer hardware senza separarli.

## Un solo cambiamento

Attivare soltanto il controllo pending fra ogni istruzione nel loop VM GIÀ
interrompibile; almeno una istruzione per ingresso, preservando continuazione,
PC, stack e budget D10. Scheduler mantiene esattamente il percorso e10:
nessun riarmamento aggiuntivo, nessuna nuova interrompibilità del suo frammento
ordinario, nessuna ricorsione o callback fra servizi. Flag combinedOFF,
hintON,indice/IRAM/osservatoriOFF. Nessuna syscall o lock interrotti a metà;
ISR continua soltanto a notificare. Capacità, tempi di protezione, servizi,
frequenze, task/core/priorità e protocolli invariati.

L'assetto è un'ablazione per capire quale componente abbia impatto, non una
nuova garanzia che ogni operazione successiva a un timer sia immediata.
Conserva i limiti dell'e10 per il frammento ordinario del checkpoint e per
le syscall lente. Nessuna frequenza di misure o funzionalità viene ridotta.

## Budget e prove

Zero nuovi statici/heap/IRAM, massimo32B aggiuntivi per frame e nessun nuovo
livello di chiamata; testo massimo2KiB, budget R2 globali invariati. Riutilizzare
la stessa implementazione del poll, con flag esplicito, non duplicare loop VM.
La regressione esistente del gap fra due publish deve passare; il caso del
riarmamento resta attivo soltanto per combined, perché è proprio il componente
che qui manca. Controllo negativo con vecchio Interpreter deve fallire il gap
senza cambiare Scheduler. Mantenere confronto integrale di stato/budget/ripresa
nella prova di pending persistente, con avanzamento1→2. DefaultOFF invariato.
ASan/UBSan mirati, nativi pertinenti, SDK/audit e confronto dei flag reali.

Un caricamento e60s stessiasset/USB/INFO:30s assoluto1ms+30s concorrenti1/10/100ms
con compute. Confrontare distribuzioni, sforamenti/anticipi, throughput e integrità.
Nessuna adozione con nuovi sforamenti o mancato progresso; se utile, VM07originale
600/60s,32contesti,risorse MCU,reset dopo debugger e ripetizione mirata. Se la
precisione migliora ma diminuisce lavoro utile, riportare il compromesso senza
chiamarlo risparmio CPU e mantenere sperimentale fino a scelta qualificata.
Se non utile/regressivo,ripristino esatto e10,SDKconfirmation e salute verificati.
Risultati negativi conservati, nessunmain/tag/release/nuovaCI o criteriooriginale
chiuso, nessuna tolleranza allargata. Il costo del confronto precedente e i suoi
fallimenti restano storici, non sono nuove prove di questa ablazione.

## Esito fisico

f2197d/ELF6a1c01,SDKboot340,60s:singolo max527µs,concorrenti1msmax2920(2oltre),10msmax8059(6oltre),100msmax4218(1oltre). Compute34219,27iter/s,simile e10. Scartato: il solo polling basta a riprodurre il peggioramento,senza nuove istruzioni Scheduler (oggetti codice/literal verificati identici). Non è ancora prova del meccanismo hardware che causa i picchi. Ripristino e10richiesto.
