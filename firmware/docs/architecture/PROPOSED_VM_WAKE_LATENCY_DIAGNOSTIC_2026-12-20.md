# DEC-VM-WAKE-LATENCY-DIAG-20261220 — proposta di sola diagnosi

**APPROVATA il20dicembre2026 («ok procedi»), prova conclusa.**
Variante bancoR2+sonda db7a29cd,stesso boot/carico:60s gateOFF e60s gateON.
SondaON:−1,8391% lavoro utile,+0,6452puntiCPUaggregata,59intervalli validi.
56scadenze già superate prima della coda; tutte le6riprese osservate oltre1ms
sono in quel gruppo. Coda6–39µs,manutenzione precedente175–717µs.
Non attribuire la parte precedente alla coda a una funzione specifica né i
valori elapsed a CPU esclusiva. Sono peggiori campioni per intervallo, non
una registrazione di tutti gli eventi. Budget88Bstatic,+2680Btesto; Runtime
16377B osservabili/13032B watermark liberi, snapshot separato dalle misure.

Codice bancoR2/sonda rimosso dalla produzione e conservato come patch+file.
Restano decoder/test e IDlog append-onlyF094–F097, non nuovi servizi attivi.
Ripristinata25d53,OTA/confermaavvio,60s e programma/cleanup passati,boot190.
[Evidenze e limiti](../../tools/evidence/2026-12-20-vm-wake-diag/README.md).
[Prossimo esperimento locale da approvare](PROPOSED_VM_REGISTRY_EMPTY_TIMING_2026-12-20.md).

## Perché misurare prima di cambiare ancora

[R2](PROPOSED_VM_TIMED_WAKE_R2_2026-12-20.md):100/100entro1ms,max954µs; nella
finestra successiva dello stesso programma9/600oltre,max1308µs. Calcolo utile
−19,38% sul riferimentoOFF fresco. Non promossa, ripristinata25d53.

Un secondo bytecode di banco registra il primo time_now a ogni ripresa e la
pubblicazione del contatore: su600campioniR2, attesa precedente87–1124µs,
tratto successivo88–184µs. Nei11eventi oltre1ms gran parte è già trascorsa
prima del time_now. Con il solo timer, sul riferimento25d53,7/100oltre1ms,
massimo1787µs (1685prima del time_now). Sono programmi diagnostici differenti
rispetto all’accettazione, non prove equivalenti né CPU esclusiva delle fasi.
[Evidenze](../../tools/evidence/2026-12-20-vm-timed-r2/README.md).

HAL arrotonda le attese della coda a tick; SDK corrente ha tick1ms.
Questo è un percorso da verificare, non la dimostrazione che spieghi i ritardi
con un protothread busy, dove l’attesa richiesta può essere zero. Restano da
separare manutenzione Runtime, guardie/lock e preemption/IRQ. Non attribuire
l’intero ritardo a un singolo servizio o cambiare priorità alla cieca.

## Esperimento concreto

Riprendere solo nella variante di banco il codiceR2 conservato. Aggiungere un
flag `SBB_DIAG_VM_TIMING` defaultOFF, esclusivo rispetto agli altri sei flag
di profiling; nessuna osservazione o registrazione extra nel prodottoOFF.

Misurare sullo stesso giro Runtime:

- entrata e ritorno dall’attesa della coda, con attesa richiesta/esito;
- istante prima dello scheduler, dopo la manutenzione precedente;
- entrata scheduler e istante prima del turnoVM temporizzato;
- termine del turno, correlato alla scadenza effettiva di quel contesto.

La sonda riguarda soltanto il protothread0 del programma di banco noto.
Non limita i32contesti né sostiene di misurare tutti gli applicativi.
Scheduler conserva in una variabile locale separatamente valida la scadenza
WAIT_TIME diPT0 prima che resume la cancelli; non altera il contesto per
nascondervi dati diagnostici. Un callback Runtime-owned registrato all’avvio,
compilato soltanto col flag, riceve gli stadi e legge/scrive solo la sonda.
Nessun consumo di topic/token, lock applicativo, I/O o log nel callback.
Invalidare campioni con epoch/contesto incompatibili e dichiarare quelli
mancanti. Conservare il peggior ritardo osservato nell’intervallo di1s e
pubblicare a fine giro al massimo4record/s aggiuntivi,64B/s, con nuoviID
append-only su LogRecord16B e decoder che gestisce sequenza/perdite/wrap.
Non fare streaming per istruzione o scrivere continuamente su flash.

## Risorse, confini e compatibilità

Moduli/file: Entry/contexts.c, Scheduler e header, opzioniCMake/generatori
pertinenti, definizioneIDlog, decoder e test. Nessun nuovo servizioISA,
comandoFlow, formato persistente o modifica ai reference originali.

Sola sondaON: massimo96B RAM statica aggiuntiva rispetto aR2; zero heap/task/
code/IRQ/timer hardware; massimo96B aggiuntivi per frame rispetto a25d53,
comprendendoR2, entro gli stack allocati attuali. Testo complessivo entro8KiB
rispetto a25d53. Verificare ELF e margine degli stack; fermarsi se il budget
non è rispettato, senza ridurre stack o protezioni. OFF: nessuna nuovaRAM e
nessuna chiamata/branch della sonda nel percorso istruzioni/scheduling.

Clock240MHz, tickSDK1ms, core/priorità, turni/capacità, atteseR2, Power10Hz,
ISR/watchdog/assertion/rollback e stato sicuro rimangono invariati. Tempi
misurati sono trascorsi, includono eventuale attesa/IRQ: non chiamarli CPU
esclusiva né dedurre automaticamente quale lock è responsabile.

## Prove, scelta e ripristino

Test mirati della sonda e integrazione normale/sanitizzata, perdita/epoch,
validità e wrap32/64; buildSDK e budget/config/IRAM. Sulla schedaUSB vuota,
stessa immagine/boot/carico:60s con osservazione disattiva e60s attiva, tramite
il gate diagnostico esistente senza disabilitare servizi funzionali.
Misurare perturbazione su ritardi e lavoro utile; i datiON non qualificano il
requisito±1000µs del prodotto. Se la sonda altera troppo il caso, conservarne
il fallimento e ridisegnarla prima di concludere, senza nascondere outlier.

Il risultato deve indicare quali intervalli contengono i ritardi e cosa resta
indistinto. Solo dopo si presenta un piano funzionale mirato. Questa proposta
non approva modifiche a wakeupHAL, polling, priorità, code o manutenzione.

Alla fine ripristinare25d53, confermare avvio e integrità/righe isolate,
ripristinare i livelli log e rilasciareUSB; salvare immagini/hash/log e stato.
Nessun tag, nessuna tolleranza aggiuntiva; VM07 resta aperto. Alternativa:
fermarsi con i dati attuali e dichiarare il limite, senza promuovereR1/R2.
