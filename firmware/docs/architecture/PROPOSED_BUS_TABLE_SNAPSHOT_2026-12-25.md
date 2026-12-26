# DEC-BUS-TABLE-SNAPSHOT-20261225

Autorizzazione timing21dicembre e richiesta corrente: target100us/poi10us,
una modifica isolata e60s fisici, invarianti e protezioni immutate.

La scansione publish usa subscriptions/subscribers come macro che rileggono
un puntatore atomico a ogni accesso. Sotto il mutex bus, l'arena non viene
riallocata, liberata o sostituita: cold viene pubblicato solo init pretask.
Ogni lettura implicita seq_cst richiede barriere; non è uno stato delrecord.

Variante defaultOFF BUS_TABLE_SNAPSHOT: dopo l'acquisizione dello stesso
mutex acquisire una volta i due indirizzi tramite le macro esistenti
(seq_cst conservato), conservare snapshot
locale fino all'unlock, usare le stesse256iscrizioni e48destinatari.
Nessun indice/cache di record, nessun bypass di filtro/ownership/eventi/
qualità/callback/notifiche; stesso ordine,commit e timestamp. Non modifica
la protezione della tabella o l'atomicità della pubblicazione iniziale.
La reinizializzazione concorrente non è supportata già dalmodello originale;
non estendere durata puntatore oltrelock né conservarlo in stato persistente.

Fileinternal_bus.c eCMake defaultOFF.0Bstatici/heap/PSRAM/nuovi task,
massimo16Bstack aggiunti,IRAM0 attesa. VerificareconfigSDK/sondeOFF,
collocazioneLED ecap8192, disassembly per barriera fuori dalfor invece
che adogniiterazione. Confronto60s stessoasset e riferimento132b;
non sommare vantaggi teorici. Dopo eventualebeneficio regressioni bus
capacità256,filtri,eventi/ordine/wake e annullamento primaadozione.
Rollback flagOFF e immagine congelata,nessuna migrazione o ISA/protocollo.

Errore prima build: macro subscriptions/subscribers espanse anche nei nomi
dei campi di publication_table. Corretto usando le due macro originali
una sola volta prima del ciclo; fallimento conservato, nessun flash.
