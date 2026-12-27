# Timer: intero contesto Runtime inIRAM, finanziato dai rami freddi

Piano prima del codice. SB-20/CTX-01/PRG-03/04. Delega timing esplicita valida.
Riferimento b6e081da: media7,508067µs e4,2845%oltre10 nel nuovo asset60s,
max110 osservato. DispatchIRQ inIRAM da solo peggiora(8,414752µs,8,3055%,111max)
e viene scartato: non estendere una falsa attribuzione causale.

## Esperimento

Una variante coerente di collocazione,defaultOFF. Collocare l'intera identica
contextRuntime inIRAM; è il codice che riprende direttamente dopo receive,
quindi evita il ritorno immediato inFlash prima dei checkpoint. Nessuna
riorganizzazione del giro o anticipo dei checkpoint rispetto ai completamenti.
La funzione include chiamate a servizi Flash: non è dichiarata cache-off safe.

Per finanziare536B circa di codice più letterali senza superare8192B,
estrarre in helper privati Flash soltanto gli identici corpi trial e
changed/fallback di program_manager_runtime_round. Frammenti condivisi:
inline nellaOFF,helper noninline nellaON. Il ramo trial è presente nei primi5s
e mantieneCAS,orologio,conferme/errori/restore; il fallback lifecycle rimane
immediato nella stessa chiamata e mantiene lock/stati/pubblicazioni.
Nessun servizio spostato temporalmente o fra core. Il solo Runtime possiede
status_input_cache; alias identico nel helper,medesimi quattro argomenti
count/loaded/executing/epoch,nessuna nuova cache o durata dei dati.

## Contratti, risorse e rischi

Nuova flag SBB_EXPERIMENT_RUNTIME_CONTEXT_IRAM richiede profiloheartbeat,
VM_STATUS_REVISION e PM_RUNTIME_IRAM; esclude la collocazioneIRQ scartata.
Zero nuovi dati statici/heap/task/code; stack allocati invariati. Verificare
assembly con incremento massimo64B per frame di ramo estratto e budget esatto
codice/letterali/padding<=8192B,altrimenti non caricare. Conservare FIFO,
completamenti,safety,watchdog,clock,tempi/capacità e codice SDK.
NessunaAPI pubblica/protocollo/persistenza/migrazione. Rischi: collocazione,
frame durante trial/lifecycle; corpi condivisi e regressioni pertinenti.

## Prova e ripristino

AuditSDK/config/macros/LED/IRAM/integrità prima del caricamento. Un60s sullo
stesso asset oltre10,senza filtri e includendo trial,radioREADY/peercompute.
Conservare soltanto media e distribuzione non peggiori con beneficio misurato;
se utile seconda60s e8regressioni/guardia10s. Altrimenti normaleOTA esattob6
con confermaSDK. Nessunmain/tag/eFuse/erase/soglia allargata. Ripristino della
prova precedente già accodato prima del nuovo esperimento,nessun test su
firmware d'identità incerta. No nuove qualifiche o obiettivi del backlog.
