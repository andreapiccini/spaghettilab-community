# DEC-R2-OPERAND-CACHE-20261222 — piano prima del codice

Delega timing esplicita rinnovata dall'utente22dicembre: procedere senza ulteriori
conferme, documentando e conservando solo benefici fisici. Ticket VM-03/VM-06,
TIMING_CONSOLIDATION, manuale7, D10 e contratto Runtime R2 invariati.

## Problema e intervento

Riferimento e10, prova sostenuta26566attese: media extra173µs,max885µs;
obiettivo100µs ancora aperto. Ogni istruzione VM legge operand_bytes dalla tabella
canonica Flash, record5byte. Ipotesi di costo, non causalità provata dei picchi.
Sperimentare copia privata256byte DRAM del solo operand_bytes, derivata dalla
stessa opcode_table per tutti256opcode, inclusi invalidi. Riempire ad ogni Load
riuscito prima di pubblicare contesti eseguibili; non serve un flag ready né un
nuovo contratto pubblico. Debug e loop normale condividono il medesimo accesso.
Non modificare la tabella generata, ISA/verifier, instruction count, D10,
controlli operand/end/errorPC, preemption, timer o priorità. Driver creati solo
sul package caricato riusano la copia immutabile. Load/Start restano serializzati
nel Runtime; nessun nuovo lettore ISR o writer concorrente.

File:CMakeLists,interpreter.c,turn_loop.inc,test_interpreter.c. DefaultOFF,
SBB_EXPERIMENT_R2_OPERAND_CACHE richiede R2firstresume. Poll-only/combined/index/
IRAM/osservatoriOFF; unico cambiamento sperimentale contro e10. Alternativa:
spostare tutta la tabella in DRAM1280byte,costo maggiore; nessuna modifica preferita
se il beneficio non emerge. Non cambiare risorse DMA o diminuire servizi.

## Budget, verifiche e recupero

256byte statici aggiuntivi,zeroheap/IRAM,frame<=+32byte,testo<=2KiB;
budget globali R2 invariati. Inizializzazione anticipata sicura anche su Load
ripetuti senza Init; Load fallito non espone nuovi contesti. Copiare sentinella
OPCODE_INVALID senza normalizzarla. Testare tutte le istruzioni invalide o con
operandi troncati in un capitolo di1byte, su Load ripetuti; mantenere trap/PC
originali. ASan/UBSan Interpreter/Scheduler/Verifier/debug e servizi Runtime,
nativi pertinenti/defaultOFF; SDK stesso config/protezioni,256byte realmente
in DRAM,istruzioni di lookup controllate nel disassemblato.

Un caricamento,60s stessiasset1/10/100ms+compute e integrità; se non regredisce
ed emerge beneficio,prova sostenuta60s identica e10,VM07originale,32contesti e
risorse/avvio. Non adottare una mediana migliore con nuovi picchi oltre1ms,
né dichiarare CPU libera tramite throughput. Ripristinare esatto e10 se negativo,
con confermaSDK e salute. Nessunmain/tag/release/CI o criteriooriginale chiuso.

## Esito della ripresa fisica

Variante identificata su boot 343, riavvio controllato e salute su boot 344.
Singolo 1 ms: mediana aggiuntiva 202 µs, p99 449 µs, massimo 543 µs,
zero anticipi/oltre +1 ms. Compute 33500,23 iter/s contro 34223,85/34231,54
(circa −2,1%). Nessun beneficio osservato: variante esclusa.
La cattura concorrente è incompleta per perdita USB Errno 6; non costituisce
un risultato temporale. Riapertura con boot 344 invariato e compute ancora
attivo: nessun reboot MCU osservato, causa USB non identificata. Cleanup del
solo test, INFO/archivio conservati, ripristino esatto e10 con conferma SDK,
boot 345 e 10 s salutari. Default OFF conservato; nessuna adozione.
Prove: tools/evidence/2026-12-22-r2-operand-cache/resumed-board.
