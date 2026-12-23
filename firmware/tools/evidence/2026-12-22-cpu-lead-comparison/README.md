# Confronto fisico CPU16/32 —22dicembre2026

Una sola schedaUSB, UID30962499065124, nessun dispositivo. Programma con una
cadenza assoluta1ms, incremento e pubblicazione1Hz; nessunaI/O.60s steady dopo
trial5s e warmup dichiarato. Non è latenza né CPUidle/produzione senza observer.
Contatori Idle FreeRTOS percore, tabella task disattivata in entrambe leimmagini.
ISR eventualmente addebitate al task interrotto. NessunSDKbuild oGDB nellefinestre.

|Prova|Core0 occupato|Core1 occupato|Copertura valida|Esito|
|---|---:|---:|---:|---|
|32prima|61,9684%|95,5290%|56,777812s|Banco fermato prima di snapshot|
|32retry|59,1611%|92,0791%|56,620182s|Completa,61393incrementi|
|16|62,0191%|94,0152%|59,021480s|Completa,61393incrementi|

Primo fallimento preservato: chiedeva28finestre nonostante27complete coprissero
oltre56s. Retry corregge solo numero arbitrario, non copertura, perdite, sequenza,
progresso o cleanup. Decoder senza errori. Non chiamare la prima prova qualifica
funzionale completa: snapshot mancante. Variabilità sulla stessa immagine32
maggiore della differenza16/32: nessuna attribuzione causale alla lead.

Confronti completati: programma fermato/eliminato, INFO ripristinato,16righe
isolate, boot earchivio invariati, crashcounter0. Nessuna funzione rimossa.
Dato da risolvere: Core1 elevato con unsolo1kHz nel profilo strumentato.
Diagnosi successiva con profiler12fasi esistente prima di modificare cadenze.
Nessun criterio globale chiuso/main/tag. Tutti glihash nei manifest allegati.
