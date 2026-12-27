# Picco residuo: localizzazione e correzione degli slot watchpoint

**Esito:** nuova traccia appaiata, intervento locale, un minuto fisico senza
sonda e controlli debug mirati passati. Media 8,161 µs, massimo 80 µs,
calcolo concorrente +3,77%, nessun costo CPU osservato. Il target di tutti i
picchi sotto 10 µs resta **aperto**. La candidata è installata; flag OFF nei
default, nessuna promozione main/tag/v1.

## Dove si accumula il ritardo

Il singolo massimo storico di 84 µs non era registrato in una timeline e non è
ricostruibile retroattivamente. Una sonda successiva, sulla stessa R1, ha
riprodotto un **nuovo evento da 84 µs** e collegato scadenza, callback timer,
fasi dei servizi, programma pronto e clock VM sullo stesso evento.

| Otto massimi della sonda, µs extra | Tratto dominante dopo la scadenza |
|---|---|
| 87, 85, 84, 83, 78 | Giro watchpoint |
| 86, 80, 77 | Gestore delle righe |

Nel nuovo evento da 84 µs:

- callback timer circa **66,90 µs prima** della scadenza;
- tratto watchpoint: **64,56 µs dopo** la scadenza;
- successivo tratto notifiche debug: circa 8,70 µs;
- checkpoint e ripresa, fino alla lettura: circa 9,56 µs;
- dal punto «programma pronto» al clock VM: circa **5,47 µs**, incluso nel
  tratto precedente. Non sommare due volte questo valore.

La callback arriva quindi in anticipo: il ritardo maggiore, in questi eventi,
si accumula nel servizio già in corso. Il sorgente percorreva gli otto slot,
prendendo e rilasciando il lock e copiando lo stato anche quando il watchpoint
è disabilitato. La traccia localizza quel tratto, **non dimostra che il mutex
sia trattenuto per tutti i 65 µs**: sono tempi trascorsi, inclusivi di interrupt,
stall e costo della sonda. Le righe sono un secondo percorso distinto.

La sonda ha mantenuto tutte le collocazioni originali del codice. Non sono stati
spostati in Flash queue receive o trampoline per fare spazio. Statistiche:
34.828 attese, media extra 8,551711 µs, max87, cinque >80, zero >100 o anticipi.
Gli otto massimi sono tutti coerenti, flag0; 433 altre timeline non attribuibili
sono conservate nel contatore, non eliminate dalle statistiche del timer.
Zero unmatched. Dati e patch in
[evidenze diagnostiche](evidence/2026-12-27-native-phase/checkpoint.json).

La lettura debug è avvenuta soltanto dopo Stop/Delete/radio OFF; chunk ≤512 B,
halt massimo circa10,15 ms. Poi ripristino obbligatorio R1 protetta, conferma
SDK e guard10s PASS, boot707/crash0, **prima** della prova della correzione.
Nessun debugger durante misure o dopo quel ripristino.

## Correzione circoscritta

[Piano della sonda](../docs/architecture/PROPOSED_NATIVE_TIMER_PHASE_2026-12-27.md)
e [piano della correzione autorizzata](../docs/architecture/PROPOSED_WATCH_ROUND_MASK_2026-12-27.md)
precedono il codice. Nuova flag `SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK`, OFF per
default. Riutilizza la logica del bitmap atomico esistente, limitandola alla
scelta degli slot da visitare nel giro watchpoint.

La maschera viene aggiornata nei percorsi esistenti di init, add, rollback e
remove, sotto lo stesso lock. Runtime è il proprietario dell'aggiunta/rimozione:
nel giro vengono saltate soltanto le copie dei record disabilitati. Gli slot
attivi conservano il trattamento precedente, inclusi pausa, errori e catture.
La coda degli eventi è **sempre elaborata**, anche quando la maschera è zero.

Non è stata abilitata l'intera vecchia flag `DEBUG_EMPTY_GUARD`: nessun nuovo
shortcut nel callback di pubblicazione, nel controllo lifecycle o nelle
risposte debug. Capacità8, ordine, frequenze e protezioni restano invariati;
nessun servizio disattivato. La correzione del risveglio anticipato R1 resta ON.

## Confronto fisico da 60 secondi, senza sonda

Stesso banco UID `0x00001c2904c21524`, CPU240MHz, SDK5.5.4, flashDIO,
PSRAM80MHz, auto suspend/check status flashON e tSUS50µs. Wi-Fi e BLE READY,
**nessun traffico radio o ADC** nella fixture. Due PT: attese assolute1ms e
calcolo/pubblicazioni; pacchettoSHA256
`fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`.
Riferimento R1 precedente riusato sul medesimo banco/configurazione.

| Misura | R1 precedente | R1 + maschera watchpoint |
|---|---:|---:|
| Attese | 35.704 | 36.935 |
| Media extra µs | 8,311954 | **8,161365** |
| Massimo extra µs | 84 | **80** |
| Casi >10µs | 2.894 (8,11%) | **2.760 (7,47%)** |
| Casi >80µs | 1 | **0** |
| Casi >100µs / >1ms extra | 0 / 0 | **0 / 0** |
| Anticipi / crash | 0 / 0 | **0 / 0** |
| Calcolo concorrente, giri/s MCU | 35.016,83 | **36.335,97** |
| CPU occupata aggregata | 91,113% | **90,630%** |

La media migliora di circa0,151µs; il programma concorrente fa **+3,77%** di
lavoro nello stesso tempo. CPU misurata come media occupata dei due core, sotto
questo carico, non per-core o a riposo. Campioni1Hz fra3e59s:53 nel riferimento,
54 nella candidata. Il delta di −0,484punti è piccolo e quantizzato: non basta
per dichiarare un risparmio CPU generale. Non si osserva un peggioramento CPU,
mentre l'aumento del lavoro utile è misurato dal contatore MCU.

Il massimo osservato equivale a1,080ms totali per l'attesa nominale1ms.
Non allargare le soglie o interpretare zero >80 come zero eventi **uguali** a80.
Un minuto non garantisce assenza di picchi rari. Il massimo80 della nuova
candidata non è appaiato: non è già dimostrato che provenga dalle righe. Nella
sonda R1 quel percorso era distinto e produceva86/80/77; è il prossimo bersaglio
fondato per una diagnosi separata, non una causa assegnata automaticamente.
Il target di tutti i picchi <10 non è raggiunto: 2.760 attese sono ancora >10.

## Controlli funzionali pertinenti dopo il beneficio

Otto casi sulla candidata: breakpoint condizionale e conteggio, snapshot fermi,
progresso del peer durante pausa, step, breakpoint solo log, rifiuto di due
condizioni non valide, watchpoint float che avvia cattura digitale1MHz/10.000
campioni. Il watchpoint attivo ha prodotto40blocchi/20.000B con generazione1.
Dopo remove/clear è stato ricreato: generazione2, nuova cattura completa con
lo stesso risultato. Questo verifica la riattivazione dopo maschera vuota.

Prove con sola USB, radio OFF durante i controlli debug, trigger generato dalla
VM e ingresso statico riga2: non attestano accuratezza dei pin con strumenti
esterni. Stop/Delete, pulizia e guard10s finali passati; nessun fault o riavvio.
Non sono una nuova qualifica di tutte le funzioni del firmware.

## Risorse, ripresa e checkpoint

Variabile4B, incremento BSS effettivo **8B** per allineamento; zero heap o nuovi
task. ENTRY del giro watchpoint invariata fra le immagini. IRAM selezionata
**8007/8192B**, identica a R1. SDKconfig identica, unica macro aggiuntiva rispetto
a R1: `SBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK=1`; tutte le sonde OFF.
Audit ISR LED e controllo di stile passati. La sonda rimossa è archiviata
separatamente:2936B statici, IRAM8181/8192B inclusa callback completa.

Candidata BIN1442928B, SHA256
`951c8b3669d65e03cc81624c1b80b69beae3167d8cb9ffa6a69e8659551fd0a0`.
OTA/avvio confermato SDK, stato finale **boot708/crash0/Standby/programma vuoto/**
**16FREE/radioOFF/logINFO originali**, nessunJTAG dopo il ripristino precedente.
Nessun bootloader/QE/eFuse/chiave/main/tag modificati. La candidata resta sul
banco; non descrivere R1 come già ripristinata dopo questa prova.

[Evidenze, configurazione e checkpoint indipendente su0cca8b2](evidence/2026-12-27-watch-round-mask/checkpoint.json).
Per ricompilare: profilo effettivo e cinque flag aggiuntive ON già documentati
per R1, `EARLY_WAKE_HANDOFF=ON` e `WATCH_ROUND_ACTIVE_MASK=ON`; sonde OFF.
I default lasciano le nuove flag OFF: un nuovo build non eredita automaticamente
il PASS fisico. Rollback alla R1 protetta SHA256
`4b72e12498226f47fcb5b32e3b3c2e6c2c3cb3eac3cfb0e1654b9be2315a0197`.
Owner154 esclusivo inattivo dopo45, prossimo46; non aprire un secondo clientUSB.
