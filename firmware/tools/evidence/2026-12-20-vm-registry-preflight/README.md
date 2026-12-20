# Registro vuoto — preflight completato, prova fisica in attesa

Piano DEC-VM-REGISTRY-EMPTY-TIMING approvato con «ok procedi». Inventario su
remote.c attuale: init/reset,allocazioni,errori invio,completamenti,timeout,
invalidazioni,DRIVER→REPLY. Due maschere8bit protette dallo stesso registry.lock;
solo i cicli completamente vuoti escono al primo lock. Con record presenti,
scansione originale completa;refresh_nodes,dispatch32device,cache/replay,
capacità/retry/tempi eprotezione invariati. Non è il vecchio esperimentoCPU
qualificato retroattivamente: il nuovo obiettivo è temporale/lavoro utile.

9gruppi mirati normali+9sanitizzati passati; dopo i primi9gruppi aggiunti due
casi di riattivazione: outgoing dopo successo→timeout→successo; incoming dopo
risposta→svuotamento→invalidazione identità→nuova risposta. Gruppi registry/
remote ripassati e l’intera selezione9sanitizzata comprende i nuovi casi.
Non sono misure di prestazioneMCU e non chiudonoCANfisica.

BuildSDK5.5.4protettaDebugOg/Performance,VM_TIMINGsoloON e altri6OFF,240MHz;
IRAM/immagine/config byte-identica passati. Statica+8B rispettoal riferimento
strumentato88B,totale96B su25d53. Testo+2960B,sotto8KiB;frame registroinvariati,
altri entro96B. Nessun task/heap/coda,stackallocati invariati. Margine stack
storico della sola sonda resta evidenza del suo hash, non nuova letturaR4.

Immagine congelata **1c00c8f3badfccd008e56c159c83978fd7952f3916ece17ee98fd626388f2ce7**,
1417536B. NON CARICATA,nessun confronto fisico o beneficio attestato. Sessione18
fallisce aHello prima di azioni; unica verifica read-only fallisce anch’essa,
porta chiusa. Richiesto ricollegamentoUSB5s,non altroflash. Ultimo firmware
confermato nella campagna precedente25d53/boot190; stato corrente non rilevato.

Per preservare la logica ordinaria mentre si attende,input candidato è archiviato
in experiment.patch (base4106fc8) e nuovi file:app/entry/vm_timing_probe.c/.h,
test/vm_timing/test_vm_timing.c+test.cmake,fixture timed_round.sbs/timed_clock.sbs.
Il decoder/test eIDlogF094–F097 sono già nella base. Per ricostruire usare copia
isolata,applicare patch e aggiungere i file nelle cartelle indicate; verificare
nuovo hash eSDK/config prima di usare un’immagine diversa. Manifest conserva
SHA dei sorgenti e dell’immagine provata soltanto in build. Binari/ELF locali,
nessun dumpRAM/flash o dato sensibile pubblicato.

Alla rispostaUSB dell’utente: identificare nuovamenteUID30962499065124 in sola
lettura; se sana,nuova sessione persistente con risultati nuovi. Piano già
approvato:caricamento/conferma,60s stesso wake_and_work della diagnosi/gateOFF,
poi originaleVM07100→600se promettente,idle e regressioni pertinenti. Nessuna
necessità di nuova approvazione dello stesso piano. Non promuovere prima dei
dati,non allargare1ms,ripristinare25d53/livelli log/righe isolate e USB alla fine.

Controller pronti sotto work/v1-vm-registry-empty-2026-12-20 nel progettoCodex;
leggere la ripresa per entrypoint e limiti. Nessun preparatore/test rimasto
attivo. Non eseguire file in evidence come entrypoint automatici:UID,porta,
percorsi,hash e contesto devono essere verificati. Non sovrascrivere risultati.
