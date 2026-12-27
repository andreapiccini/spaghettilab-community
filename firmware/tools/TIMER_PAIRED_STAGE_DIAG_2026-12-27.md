# Picchi timer: localizzazione sullo stesso evento

27 dicembre 2026. **Indagine conclusa, nessuna correzione funzionale adottata.**
Richiesta: identificare dove si accumula il ritardo prima di scegliere un altro
intervento. Il criterio resta aperto; non sono state allargate soglie né tolte
funzioni. [Evidenze e checkpoint](evidence/2026-12-27-paired-stages/patch-base.json).

## Risultato che orienta la prossima correzione

La sonda dettagliata R8 ha collegato scadenza, interrupt, passaggi Runtime,
programma pronto e prima lettura del tempo dello **stesso evento**. Tutti i cinque
casi oltre 100 µs della finestra sono passati da questo ramo:

1. Il timer anticipa intenzionalmente il risveglio di 64 µs. L'accoppiamento fra
   due contatori indipendenti può farlo arrivare anche un poco prima.
2. `hal_deadline_ack()` trova la scadenza ancora lontana **più di 64 µs**. La breve
   attesa prevista opera soltanto con tempo residuo positivo e non oltre 64 µs;
   in questo caso non viene eseguita, poi il flag pending viene azzerato.
3. Il controllo torna al Runtime quando il programma non è ancora scaduto. Il
   timer può essere riarmato dalla successiva refresh: non è una perdita
   permanente della scadenza. Intanto il flusso può rientrare nelle manutenzioni.
4. Il programma viene ripreso al checkpoint successivo, dopo quel lavoro.

Il controllo leggero con **collocazione originale del codice** conferma che il
ramo esiste anche fuori dalla sonda: **49 eventi su 35.759 attese**, circa 0,137%
(uno ogni 730 nella singola finestra). Questa è la frequenza del ramo anticipato,
**non** la frequenza dei picchi oltre 100 µs: molti eventi recuperano in tempo.
Quel controllo ha osservato un solo picco oltre 100 µs, massimo 104 µs, media
8,220728 µs. Non associa individualmente il proprio massimo al ramo: l'appaiamento
è disponibile nella sonda R8, con i limiti descritti sotto.

## Un picco ricostruito: 132 µs extra

Tempi relativi alla scadenza effettiva, non all'inizio dell'attesa. Gli intervalli
CCOUNT sono convertiti a 240 MHz; piccoli scarti rispetto al clock intero sono
previsti. Il blocco nominale da 1 ms misura 1,132 ms in questo evento.

| Confine osservato R8 | Tempo relativo alla scadenza |
|---|---:|
| Interrupt | −69 µs |
| Ritorno dalla prima conferma del risveglio | −63,62 µs |
| Fine del tratto wake/selezione e coda checkpoint | +4,41 µs |
| Fine capture e ritorno della sua coda vuota | +31,35 µs |
| Fine recorder e passaggi della sua coda | +85,27 µs |
| Fine frequency e stream | +122,25 µs |
| Checkpoint successivo, selezione e prima lettura VM | circa +132 µs |

Il tratto **programma pronto → lettura VM è circa 6 µs** in tutti gli otto
massimi registrati. Il grosso di questi eventi precede quindi lo stato pronto.
Il tempo nel tratto wake/selezione comprende anche ritorni e refresh: non va
attribuito tutto alla sola funzione `wake_waits()`.

Altri picchi R8: 111/111/110/109 µs, tutti con il ramo anticipato; fra questi
compaiono Meter, RowManager e Registry. I due eventi da 100 e 99 µs senza quel
flag attraversano invece il tratto **debug dopo la ricezione della coda**,
rispettivamente circa 82,94 e 89,35 µs. Non è dimostrato che sia un'attesa del
mutex: la sola ricezione occupa circa 7,62 µs nel primo caso. Questo percorso
resta una seconda indagine distinta. Non attribuire retroattivamente ogni
massimo storico a una di queste cause.

## Prove fisiche da 60 secondi

Stessa scheda UID `0x00001c2904c21524`, USB, CPU 240 MHz, flash DIO, PSRAM 80 MHz,
SDK 5.5.4, protezioni normali. Wi-Fi e BLE READY; **nessun traffico radio o ADC**
in questa fixture. Un programma attende `time_now + 1000`, l'altro calcola e
pubblica. Pacchetto SHA256
`fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`.
La lettura originale del tempo precede il collettore diagnostico.

| Assetto | Attese | Media extra µs | Max µs | >10 µs | >80 µs | >100 µs |
|---|---:|---:|---:|---:|---:|---:|
| Riferimento normale precedente | 35.683 | 8,269904 | 112 | 2.963 | 6 | 1 |
| R5 stessa sonda, registrazione OFF | 35.071 | 9,181033 | 93 | 3.895 | 3 | 0 |
| R5 registrazione ON | 32.613 | 9,700978 | 78 | 3.946 | 0 | 0 |
| R8 stessa sonda, registrazione OFF | 34.321 | 9,440955 | 150 | 4.071 | 44 | 8 |
| R8 registrazione ON | 31.491 | 9,665809 | 132 | 3.720 | 12 | 5 |
| Contatore ACK, collocazione normale | 35.759 | 8,220728 | 104 | 2.843 | 4 | 1 |

Zero anticipi di esecuzione, crash e casi oltre 1 ms extra in queste finestre;
pulizia Stop/Delete/radio OFF completata. Non sono qualifiche di stabilità o
worst case. I massimi rari di due finestre non costituiscono da soli una prova
statistica di miglioramento. Queste varianti servono a diagnosticare, non sono
candidate prestazionali promosse.

R5: 8 massimi validi, cinque nel Meter, uno debug, uno righe, uno Registry.
15 timeline incoerenti conservate nel contatore, zero unmatched/overflow.
R8: 8 massimi validi, flag `[4,4,4,4,4,0,0,4]`; bit4 indica il ramo anticipato,
non un record invalido. 144 eventi anticipati complessivi, 19 timeline incoerenti
conservate, zero unmatched/overflow. I cinque strettamente oltre100 hanno bit4.
Gli intervalli dei record incoerenti non sono usati per attribuire costi.

CPU osservata tramite topic esistente a 1 Hz: **media occupata dei due core**,
non costo del singolo servizio o carico per core. Nel controllo nativo:
91,132% aggregato sotto il carico della fixture, calcolo 35.100,27 giri/s;
riferimento precedente 91,434% e 35.017,07 giri/s. Nessuna ottimizzazione CPU
è dimostrata da una differenza tanto piccola fra finestre.

## Limiti della sonda e risorse

Gli intervalli sono tempi trascorsi, includono eventuali interrupt, stall,
preemption, sezioni critiche e costo della sonda. Non separano cache da IRQ né
provano che un mutex sia stato trattenuto per l'intero intervallo.

Per far entrare la sonda dettagliata nel tetto IRAM autorizzato, **soltanto R5/R8**
hanno `hal_queue_receive` e il trampoline `context_task` in flash. Le funzioni
SDK e `hal_runtime_receive` mantengono le proprie collocazioni. Questo impedisce
di trasferire automaticamente ogni costo R8 al firmware normale. Il controllo
ACK finale mantiene entrambe le funzioni nella collocazione normale e non
registra timeline. È la verifica indipendente della ricorrenza del ramo.

| Immagine | RAM statica extra B | IRAM selezionata totale B / 8192 | Stack extra massimo esaminato B |
|---|---:|---:|---:|
| R5 | 3232 | 8169 | 384 |
| R8 | 3240 | 8189 | 384 |
| Contatore ACK nativo | 48 | 8171 | Nessun nuovo collettore annidato |

R1 aveva selettore callback errato; R2/R3/R4 eccedevano il tetto (8333/8229/8201),
R6/R7 eccedevano ancora (8201/8193). **Mai caricate.** R5/R8 superano audit
esatto codice+letterali+allineamenti; il tetto non è stato alzato. Registrazione
OFF/ON confrontata sulla stessa immagine; l'effetto statico della sonda resta
presente anche OFF. Nessun programma, ordine, capacità, priorità o guardia è
stato deliberatamente modificato dall'indagine.

## Riproduzione e checkpoint

Base sorgente `8f257bf27de4122922265c0c20b25dea050f6258`. Tre patch indipendenti,
hash e file congelati in `patch-base.json`; applicarne **una sola** alla base.
R5 e R8 richiedono `SBB_DIAG_TIMER_PAIRED_STAGES=ON` e ACK histogram OFF.
Il controllo nativo richiede soltanto `SBB_DIAG_DEADLINE_ACK_HISTOGRAM=ON` e
paired stages OFF: la sua patch non è una sonda dettagliata riabilitabile.

Usare preset `timer-precision-candidate` con le cinque opzioni ON:
`SBB_EXPERIMENT_VM_CODE_FAST_TAIL`, `SBB_EXPERIMENT_RUNTIME_PREFIX_IRAM`,
`SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT`,
`SBB_EXPERIMENT_RUNTIME_PREFIX_WAIT_IRAM`,
`SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT`.
I file SDK effettivi sono congelati per ciascuna immagine: non sostituirli
con i soli default, in particolare auto suspend/check status flash sono ON,
tSUS 50 µs. Altre sonde OFF, lead192 OFF. Rifare gli audit prima di caricare;
un ELF ricompilato non eredita automaticamente il PASS dell'immagine osservata.
Raw report, sintesi, config, hash, budget e risultati sono nell'evidence dir.
Non sono inclusi credenziali, binari, payload o letture generiche della memoria.

Hash BIN:

- R5: `1bbdf5f58ade7e46ee205815215d44a739db73b8c888eedb482ff9805fcf3559`.
- R8: `5c53c1a7771bdb1da07b21977be02a3005d6bec6a21a7cac06b004aac5e87906`.
- Contatore nativo: `7e37a197618d4ba8324584915fd94990cbc6a69e9d8eaa2807b35c85a36bd6d7`.

Le letture debug sono avvenute **dopo** Stop/Delete/radio OFF. Esse alterano i
watchdog SDK al resume: dopo ciascuna lettura è stata ripristinata via OTA
l'immagine normale protetta e confermata SDK prima di ogni altra prova.
Nessun debugger durante la misura; nessun bootloader, QE, eFuse o chiave toccati.

## Ripristino e intervento mirato successivo

Normale ripristinato dopo l'ultimo debug, SHA256
`63a96de5c4c8f5025119c9512897daf2fd19e1d450d0756532fa8ac57b45386e`.
Conferma SDK e guard10s PASS, **boot704/crash0/Standby/programma vuoto/16FREE/**
**radioOFF/logINFO originali**. Nessun debug successivo. Sorgente attivo normale;
sonde archiviate nelle patch, non adottate. Owner154 esclusivo inattivo dopo31,
prossimo comando32: riusarlo, non aprire una seconda porta seriale.

La prossima correzione va progettata sul **passaggio fra risveglio anticipato e
scadenza reale**: evitare il rientro nei servizi lunghi in quella finestra,
senza consumare la correlazione target/epoch e senza saltare comandi o
completamenti. Non basta togliere il limite64, aumentarlo alla cieca o introdurre
un'attesa attiva illimitata. Prima un piano locale con limiti espliciti, poi
confronto fisico60s con stesso carico e progressi del programma concorrente.
Il tratto debug senza flag resta separato; nessun obiettivo timer dichiarato chiuso.
