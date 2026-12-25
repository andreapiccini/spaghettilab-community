> Stato successivo: [ripresa 25 dicembre](RESUME_2026-12-25.md). Le misure sotto restano storiche; leggere il limite JTAG/watchdog e la nuova campagna prima di riutilizzarle.

# Qualifica radio e acquisizioni — 24 dicembre 2026

**La qualifica non è completa.** I controlli brevi della variante R1 sono passati;
la prova combinata di un’ora è passata, così come GATT con Wi-Fi e ADC dopo
la conferma di abbinamento sul Mac. Restano la cattura digitale lunga e i criteri del
[piano restante](SINGLE_BOARD_REMAINING_2026-12-24.md).
Nessuna release, tag o chiusura globale dei 106 ticket / 256 criteri.

## Banco e causa della pausa Power

Una sola Backbone `1c2904c21524`, senza matrice, con USB e rete domestica;
nessun carico o segnale esterno noto. SDK 5.5.4, clock 240 MHz.

Il task Wi-Fi dell’SDK ha priorità 23: può eseguire circa 69 ms di calcolo
senza lasciare lavorare il timer SDK (22), Safety (5) e il worker I2C (4).
La diagnostica ha misurato l’inizio del calcolo a 11368817 µs e una durata di
68978 µs. Alla ripresa, Safety è intervenuta a 11441955 µs perché il campione
aveva 157457 µs. Il massimo intervallo fra giri Power era 78076 µs, con zero
errori e retry I2C. Questa è la causa temporale osservata, non un guasto del bus.

La correzione sperimentale abbassa soltanto la priorità del task SDK `wifi`:
stessi core, funzione, argomento, stack, handle e risultato della creazione.
Non cambiano calcolo crittografico, password, autenticazione o supporto WPA2/WPA3.
Non sono stati verificati collegamenti a una rete WPA3 dedicata.

Restano invariati periodo Power nominale di 100 ms, freschezza di 150 ms,
limite della coppia I2C di 3000 µs e tutte le altre protezioni e capacità.
[Piano e revisioni](../docs/architecture/EXPERIMENT_WIFI_SYSTEM_PRECEDENCE_2026-12-24.md),
[ticket Power](../docs/backlog/POWER_FRESHNESS_RADIO_RESTART.md).

## Immagini e scelta sperimentale

| Variante | SHA-256 del binario | Differenza |
|---|---|---|
| Riferimento | `d2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93` | Fix I2C precedente, senza nuova diagnostica |
| Diagnostica | `539e1dcecc80ad16159b4489c3a357d582a42213adcdd88ce81f1bf979a7ece0` | Osservazione, Wi-Fi ancora a 23 |
| R1 | `3375a16aa82d09cc880c476adfa23d5887cf263daf058f185cb54f704b452667` | Wi-Fi da 23 a 4 |
| R2 | `782c1275d801235d72c4566f6605930d4c8046f863aec64f03767546db223cab` | Wi-Fi da 23 a 2 |

Entrambe superano 3 + 10 cicli di riavvio delle radio con ADC. R2 non risolve
il caso digitale lungo per cui era stata provata: si torna quindi a R1,
meno invasiva per la radio. L’esatto binario R1 è stato ricaricato, con conferma
SDK e boot 467. Il sorgente ripristinato corrisponde al suo manifest: non è
stata dichiarata una nuova compilazione dello stesso artefatto.

Il flag `SBB_EXPERIMENT_WIFI_TASK_PRIORITY` resta OFF per impostazione iniziale,
con controllo della versione SDK. Non è ancora una scelta del profilo release.
La diagnostica facoltativa usa 660 byte di contatori più allineamento; non
aggiunge task, code, buffer funzionali o IRAM. Non ridurre stack o capacità
per far passare questa campagna.

## Esiti completati

| Prova | R1 | R2 |
|---|---|---|
| Riavvii Wi-Fi + Bluetooth con ADC | 3 + 10 cicli passati, nessun intervento Safety | 3 + 10 cicli passati, nessun intervento Safety |
| Primo screening senza debugger nel carico | Pausa massima Power 29261 µs; intervallo campioni 129148 µs | Pausa 26032 µs; intervallo campioni 111493 µs |
| ADC da 15000 campioni durante avvio Wi-Fi, Bluetooth già pronto | Passato | Passato |
| TCP per 60 s, Bluetooth pronto, tre ADC da 15000 campioni | Passato sul ritorno R1 | Passato, 49 risposte Status |
| Timer da 1 ms per 60 s | Con entrambe le radio pronte: 26781 attese, extra medio 52,849 µs, massimo 629 µs | Radio spente: 32993 attese, extra medio 45,446 µs, massimo 345 µs |
| Attese anticipate oppure oltre +1 ms | Nessuna osservata | Nessuna osservata |
| Stop ripetuto e tre configurazioni non valide | Rifiuti/comportamento previsto | Rifiuti/comportamento previsto |
| Annullamento connessione, timeout su rete assente, ritorno alla rete valida con ADC | Passati | Passati |
| ADC2 con entrambe le radio pronte | 10/10 letture singole riuscite; DMA rifiutato come previsto; pulizia confermata | Non ripetuto in questa campagna |
| VM, segnali/eventi, debug, impostazioni | Esiti precedenti sul riferimento, non attribuiti a R1 | 17 / 15 / 11 / 17 casi passati |
| GATT con Wi-Fi pronto | PASS: 60 s, 45 risposte Status, tre ADC15000; conferma PIN sul Mac | Collegamento chiuso prima dell’autenticazione, nessun PASS dati |

I timer R1 e R2 hanno carichi diversi: **non sono un confronto puro di priorità**.
I relativi PASS riguardano il criterio dello script, non ogni requisito temporale.
I massimi cumulativi letti dopo un arresto del debugger possono comprendere
quell’arresto: confrontare sempre i timestamp con le finestre effettive.
Nessun debugger è stato usato durante i carichi funzionali.

## Difetto digitale ancora aperto

Il [ticket FW-DIG-RAD-01](../docs/backlog/DIGITAL_CAPTURE_DUAL_RADIO.md) conserva
questi controlli sullo stesso avvio R2:

| Cattura digitale a 1 MHz | Radio spente | Solo Wi-Fi pronto | Entrambe pronte |
|---|---|---|---|
| 15000 campioni | Passata | Passata | Passata |
| 150000 campioni | Passata | Passata | Interrotta con HAL_IO |

La cattura da 150000 campioni durante l’associazione fallisce sia con R1 sia
con R2. L’ADC da 15000 campioni passa nello stesso scenario.
Il bit `sampler_dma_failure=0x0f08`, scritto esclusivamente dall’ISR di errore
descrittore, conferma il percorso DMA. Resta da misurare perché il consumatore
non riesca a liberare i descrittori in tempo. Nessun errore viene nascosto.
Non è ancora dimostrato se il difetto esistesse già sul riferimento d241:
serve il confronto identico prima di classificarlo come regressione.

## RAM e stack osservati

R1, dopo carichi TCP/VM/ADC e avvii radio, entrambe le radio pronte ma nessuna
cattura attiva:

| Memoria | Libera | Blocco massimo allocabile | Somma conservativa dei minimi per regione |
|---|---:|---:|---:|
| Interna ordinaria | 15283 B | 11776 B | 9131 B |
| PSRAM | 126648 B | 124928 B | 118272 B |

I minimi per regione non sono necessariamente simultanei. I 7788 B di RTC
sono separati e non vengono sommati alla RAM ordinaria. Non è un margine
garantito per qualsiasi programma o carico.

Il censimento di 25 task corrisponde alle liste RTOS. Tutti i task del progetto
osservati, Wi-Fi e Bluetooth hanno almeno 1024 B di prefisso stack ancora libero:
la scansione è limitata a 1024 B, quindi è un **limite inferiore**, non il valore
esatto. Prefissi esatti più piccoli: IDLE1 744 B, IDLE0 688 B, sys_evt 604 B,
ipc0 384 B, ipc1 216 B. Conservare questi stack SDK. Non sono stati osservati
overflow; restano da coprire percorsi non esercitati, inclusi carichi più intensi di quelli provati. `stack_range_bytes` indica l’intervallo nel TCB, non una nuova misura
della dimensione richiesta. Non sono state misurate nuove percentuali CPU per core.

## Errori degli strumenti, conservati separatamente

Il primo TCP ha usato il vecchio IP DHCP ed è scaduto. Dopo aver letto l’IP
dalla scheda, la ripetizione è passata. I gruppi dipendenti non erano partiti;
alcuni wrapper hanno prodotto errori di pulizia su prerequisiti mancanti.
Sono errori degli script, non test firmware eseguiti.

La prima misura stack ha incontrato un conteggio esadecimale; la successiva
usava `min()`, non supportato dall’interprete Jim. Entrambe hanno ripreso i core
e confermato la pulizia. Lo script corretto è stato verificato nello stesso
interprete senza target e poi sul dispositivo: `memory-stack-corrected` è passato.
I tentativi precedenti non sono stati sovrascritti.

## Ora combinata e passi restanti

**SUPERATA nel carico dichiarato:** 3604,569 s, 719 catture (359 ADC, 360 digitali), VM a 10/20 ms,
Wi-Fi e Bluetooth pronti, ADC da 1000 e digitale da 15000 campioni alternati,
circa 5 s fra catture. Nessun traffico TCP/GATT simultaneo e nessun debugger.
Alla fine sono stati confermati zero eventi Safety, zero failure/retry Power,
zero scadenze della lease I2C, boot467/crash0 invariati, programma rimosso,
16 righe isolate e radio spente. La porta è stata chiusa. Il massimo di memoria
pubblicato era93,962%. Questo carico non prova il digitale lungo fallito;
il GATT è stato provato separatamente per60s il25dicembre, sullo stesso R1.

I massimi Power cumulativi dopo l’ora includono sonde precedenti al carico: non
dimostrano il margine temporale nell’ora. Non ripetere una qualifica sana solo
per leggere quel massimo: nella prossima finestra partire da un boot pulito
e leggere i metadati prima di altre sonde. Il PASS dell’ora si fonda sui dati
e contatori effettivi, non su un massimo attribuito alla finestra sbagliata.

Restano inoltre guasti/watchdog/OTA negativi non coperti, altri massimi,
overflow e qualità previsti dal piano originale. Precisione ADC, segnali noti,
bus/periferiche, corrente/gate e guasti I2C elettrici richiedono strumenti;
CAN richiede altre schede, la matrice una variante hardware diversa.
Le evidenze sono in `tools/evidence/2026-12-24-wifi-system-precedence/`;
ogni esito va collegato al proprio binario. Nessun main, tag, eFuse o erase.
