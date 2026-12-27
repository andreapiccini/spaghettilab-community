# Timer: conteggio oltre10µs e prova del prefissoIRQ

## Risposta misurata sul riferimento

Nuovo minuto fisico sul medesimo firmware b6e081da, senza ricaricarlo:

| Attese | Extra medio | Massimo | Oltre10µs | Oltre80µs | Oltre100µs |
|---:|---:|---:|---:|---:|---:|
|39048|7,508067µs|110µs|1673 (4.2845%)|2|1|

Circa una attesa su23.34 supera10µs,non10ms.
I valori sono aggiuntivi al millisecondo: massimo totale1,110ms. Zero anticipi,
crash o riavvii. Il precedente massimo89µs era osservato,non un limite assoluto.
Non ricostruire oltre10 dai precedenti conteggi50/80/100.

Fixture identica per istruzioni/mappa e390B,sola soglia informativa50→10.
Contatore principale letto dalla prima time_now dopo wait_until invariata;
nessuna misura filtrata. Due radioREADY e peer compute; non traffico/ADC.
La nuova soglia non è una modifica della soglia di accettazione o di sicurezza.

## Due esperimenti scartati

| Configurazione,60s | Campioni | Media extraµs | Maxµs | >10µs | >80µs | >100µs |
|---|---:|---:|---:|---:|---:|---:|
|Riferimento b6,prima|39048|7,508067|110|1673(4,2845%)|2|1|
|Solo dispatchIRQ inIRAM|38746|8,414752|111|3218(8,3054%)|3|1|
|Ritorno esattob6|39064|7,536683|91|1756(4,4952%)|2|0|
|Intero contextRuntime inIRAM,corpi trial/lifecycle Flash|38875|7,907653|93|2348(6,0399%)|2|0|
|Ritorno finale esattob6|39107|7,527604|78|1739(4,4468%)|0|0|

Zero anticipi/crash/riavvii nelle finestre. Entrambi gli esperimenti peggiorano
la media e la frequenza oltre10µs,quindi sono **scartati**,non ottimizzazioni
adottate. Il nuovo massimo78 di ritorno non cancella il precedente110 osservato
sulla stessa variante. I valori sono aggiuntivi al millisecondo.

[Piano dispatch](../docs/architecture/PROPOSED_PREFIX_IRQ_DISPATCH_IRAM_2026-12-27.md)
e [piano contesto](../docs/architecture/PROPOSED_RUNTIME_CONTEXT_IRAM_2026-12-27.md)
precedono il codice. Corpo C dispatch e contesto invariati; nel secondo
esperimento corpi trial/lifecycle condivisi,identici modulo spazi. Budget esatto
7967 e8143/8192B; zero dati statici nuovi; frame massimo aggiuntivo32B nel solo
ramo estratto. Le versioni sperimentali sono conservate nelle patch con base
b19eaea(dispatch) e9577b38(contesto); codice corrente ripristinato al riferimento.
Non lasciarne le nuove flag o i helper nel firmware corrente.

Il primo firmware_begin timeout non inviava chunk; Hello/tre campioni di stato
stabili hanno preceduto un solo tentativo nuovo,poi caricamento e confermaSDK
riusciti. Nessun reset/erase/eFuse o bypass. Le prove fallite sono conservate.

## Causa: limiti di ciò che sappiamo

La precedente sonda suR7 mostrava stall istruzioni e tempoIRQ/sezioni critiche;
non è attribuzione dell'attuale110µs o dei precedenti89µs. Le nuove prove
smentiscono la scorciatoia «basta collocare questi pezzi inIRAM». Spostare il
contesto fa crescere il suo codice da536 a644B e cambia le chiamate fra zone
di memoria: non è una copia neutra di byte né prova che ogni accessoIRAM sia
più conveniente. Non attribuire la differenza di latenza a un numero esatto di
cachemiss o interruzioni senza una nuova cattura accoppiata sul riferimento.
Il target di picchi sotto10µs resta aperto; la media normale è già sotto10.

## Stato finale e successiva istruzione

ConfermaSDK del BINb6e081da osservata dopo entrambi i ritorni,nessunJTAG.
Ultimo boot675/crash0,Standby,programma vuoto,16FREE,radioOFF,
archivio invariato. Owner153 esclusivo dopo38,inattivo senza altre prove.

Andrea richiede ora un ulteriore riordino di leggibilità: condizionali espliciti,
una voce per riga negli elenchi,spazio prima di cicli/funzioni. Completare e
pushare **prima** di riprendere il timer. Restano delega architetturale timing,
funzioni/capacità/protezioni da preservare e tetto8192B. Target utente: media e
picchi aggiuntivi sotto10µs; non dichiarato raggiunto. Contattare Claude tramite
il registro condiviso e distinguere proposte da nuove risposte effettive.

[Evidenze](evidence/2026-12-27-over10-dispatch/baseline-over10-physical.json).
