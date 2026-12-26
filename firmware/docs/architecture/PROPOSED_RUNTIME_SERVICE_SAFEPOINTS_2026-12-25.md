# DEC-RUNTIME-SERVICE-SAFEPOINTS-20261225 — confini Registry/Debug

Autorizzazione utente: censire gli sforamenti e correggere la causa osservata,
prove fisiche60s, nessuna soglia/funzione peggiorata. Base a5d9f75/1bb4.

## Evidenza e ipotesi precisa

CensimentoR2:31426riprese;2836oltre100us al primo resume, nessun non attribuito,
overflow o saturazione.1138di questi IRQ arrivano nelle fasi Registry/Debug,
52con publish attivo. Notifica nell'ISR2,022us medi, massimo7: non è il collo
principale e non viene modificata. Sono dati strumentati, non prestazioni normali.
Il contesto all'IRQ non prova da solo il lavoro esclusivo fino alla ripresa.

Il sorgente mostra un tratto Registry→Debug→ingresso Scheduler senza checkpoint
fra i primi due servizi. Gli altri servizi Runtime hanno già il checkpoint
esistente al ritorno. Il primo esperimento chiude questo intervallo: checkpoint
esistente dopo il primo Registry e dopo Debug, prima di entrare nello Scheduler.
La prova normale verificherà se riduce gli extra, senza estrapolare dai tempi
strumentati o attribuire ogni sforamento a questo intervallo.

## Contratto, risorse e compatibilità

Nessun servizio omesso, rallentato o diradato. Stesse chiamate Registry/Debug/
Scheduler e stesse funzioni di sicurezza. Il checkpoint esistente ammette il
lavoro urgente con le medesime guardie, wake/eventi, contesti/PC/stack e gestione
di Stop/epoch; nessuna reentrancy, IRQ utente o lock trattenuto al nuovo confine.
Nessuna ISA, formato, protocollo, persistenza o migrazione. Flag defaultOFF,
richiede RuntimeR2/deadline. Nessuna RAM/PSRAM/heap/task/coda aggiunta, nessuna
variazione di stack o clock. Limite logico D10 invariato.

I nuovi confini possono distribuire diversamente le istruzioni VM nel giro:
verificare avanzamento concorrente, debug/comandi e servizi sotto carico dopo
un beneficio misurato; non dichiarare garantiti32timer simultanei entro100us.
Percorsi già in esecuzione non vengono interrotti a metà e i loro lock restano
invariati. Nessun successo anticipato o consegna differita.

## Verifica e ripristino

Compilare normale con TUTTE le sonde OFF, SDK identico, flag del solo candidato
aggiunto. OTA ordinaria/conferma SDK dopo le letture JTAG, poi stessa fixture,
Wi-Fi/BLE READY e60s MCU. Contare media/max/oltre100/500/800/1000/anticipi e peer.
Non sommare due finestre come se fossero una garanzia. Se non migliora, conservare
patch e misure e ripristinare1bb4. Dopo beneficio: prove fisiche mirate debug,
VM/lifecycle, ADC/digitale con radio, regressioni logiche e concorrenza pertinenti.
La checklist20/20 storica resta distinta e CAN resta in pausa.

## Esito e ripristino

Esperimento non adottato: beneficio complessivo non verificato rispetto al normale
clock corretto. Patch conservata nel resoconto; codice/test sperimentali rimossi.
Non cambiano capacità, soglie o frequenze. Vedere tools/TIMER_CLOCK_CAUSE_2026-12-25.md.
