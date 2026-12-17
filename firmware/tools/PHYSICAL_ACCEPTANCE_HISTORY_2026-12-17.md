# Physical acceptance plan — 16 December 2026

**Aggiornamento corrente17 dicembre2026:** HAL-08/1, FW-01/1 e FW-02/1 provate fisicamente:3 righe superate,49 aperte. OTA sana, riavvio confermato, rollback automatico/FW_BOOT_FAILED e ripristino completo verificati; CPU e criteri comuni restano aperti. [Rapporto corrente](FW_READBACK_MMAP_2026-12-17.md), [piano JSON](physical_acceptance_plan.json). I checkpoint e i moduli successivi sono storici e non prevalgono su questi esiti.

**Ultimo esito USB30/CPU240 approvati:**600s/un solo Hello, ExitSafe,60s senza Flow, nuova eco10KiB e ciclo fisico USB/alimentazione superati. Firmware completo inIdle;1 riga fisica già accettata revalidata,51 aperte. CTX-01/2 non soddisfatto (CPU70–76%, atteso sotto5%). Il ciclo USB/alimentazione non prova il distacco a scheda alimentata separatamente. [Report e prove](USB_LINK_2026-12-16.md).

**Ultimo esito CPU240:** candidato non promosso a main; sessione600s fallita dopo256s, diagnosi distinta USB_DISCONNECTED transitorio. Scheda ripristinata usb_echo160MHz, eco10KiB superata. ExitSafe e fase senza Flow non eseguiti. Nessuna nuova riga originale chiusa; CTX-01/2 e criteri comuni restano aperti. [Report](CPU240_2026-12-16.md), [piano USB non approvato](../docs/architecture/PROPOSED_USB_CONNECTION.md). Le sezioni precedenti/successive mantengono i rispettivi checkpoint storici.

**Aggiornamento fisico 16 dicembre 2026:** HAL-08/1 superata sulla scheda USB-only
senza crossbar; 51 righe fisiche ancora aperte. Il piano JSON corrente contiene
il solo esito realmente misurato; il vecchio modulo vuoto consegnato resta
storico. [Report e prove](HARDWARE_USB_2026-12-16.md). Le affermazioni «tutto
non provato/nessun flash» sotto descrivono il checkpoint precedente.

**Aggiornamento della variante opzionale:** la stessa immagine riconosce U77
assente e comunica a Flow le funzioni non disponibili. La scheda ha restituito
le capacità corrette, ma Runtime non parte per mancanza di un blocco interno
contiguo da16KiB. La scheda è stata riportata a usb_echo, con eco10KiB verificata.
[Prove e stato attuale](MATRIX_VARIANT.md). La proposta di recupero memoria da
16KiB è stata approvata esplicitamente dall’utente dopo la spiegazione.
Implementazione e verifiche sono in corso; il pool da 24KiB resta non approvato.

Le immagini «healthy» e i conteggi nel checkpoint seguente sono storici,
precedenti alla variante opzionale. Per riprendere su questa scheda usare sorgenti
correnti e hash espliciti; non considerarli nuovi avvii provati. Le52 righe
originali nel JSON e il loro esito restano invariati da questo aggiornamento:
1 superata,51 aperte; le nuove osservazioni sono metadati separati.

This is the current plan and operator handoff. Of the 52 original physical
rows, HAL-08/1 has measured evidence and 51 remain open; the common gates also
remain open. Preserve raw logs, measurements, setup, instruments, board UID
and app SHA for every additional result in the current JSON operator record.

The local software and SDK evidence is in FINAL_VERIFICATION.md. The historical checkpoint prepared three
separate bench images, built and hash-checked: healthy 0.1.0,
healthy 0.1.1 and startup-stalled 0.1.2. Only the healthy baseline includes
initial setup bootloader/partition/OTA-data files; OTA uses the app bin only.
Confirm the UART expansion pin map and VPORT_SEL polarity before powered tests.
Keep data/calibration backups for the selected bench boards. The plan selects
no port, flashes no image and makes no irreversible provisioning change.



1. Identificare scheda, revisione, alimentazione, versione e hash del firmware;
   confermare pin e polarità. Preparare multimetro, oscilloscopio, generatore,
   carichi misurabili, sensori e le schede CAN necessarie.
2. Firmware bench: hello/pippo, tempo, timer e motivo di riavvio; quindi I2C e
   letture d’ingresso. Usare il profilo usb_echo per la prova binaria da 10 KiB,
   separato dalla console del banco e dal protocollo Flow.
3. Verificare gates e VPORT con alimentazione di banco limitata e misure dei due
   gate; poi tensione/corrente, impulsi, PWM, cattura, riferimento e LED.
4. IRQ: `irq 2` registra e osserva per 10 s, poi lascia l’interrupt registrato senza
   lettore. A comando concluso inviare il burst di 100 kHz per 1 ms; `irq_stats` deve mostrare
   perdite. Un nuovo `irq 2`, senza ulteriori impulsi, permette di contare le 64
   voci conservate. La durata ISR < 5 µs va misurata realmente dopo 1000 fronti.
5. CAN: confrontare la differenza di `can_count` prima/dopo `can_send 1000` su bus
   altrimenti quieto; poi perdita del cavo e risposta a hello. Seguire BENCH_CAN.
6. Firmware board/Flow: caricare i programmi, verificare sensori, dispositivi,
   Safety e l’esempio temperatura su A/LED su B; ripetere via radio reale.
7. Con una versione sana confermata, provare le immagini di aggiornamento con
   versioni distinguibili. La variante startup-stalled serve nello slot inattivo
   per la prova negativa di rollback; attendere il ritorno della versione sana e
   verificare FW_BOOT_FAILED. Immagini 0.1.0/0.1.1 e variante bloccata 0.1.2 pronte, senza flash eseguito.
8. Chiudere le prove di carico, memoria, stack, radio/ADC2 e persistenza,
   inclusi un’ora reale di funzionamento e 60 secondi di registrazione; per ogni
   riga registrare valori osservati, assetto, strumenti, UID, hash e log grezzi.

Non attribuire una prova fisica ai risultati del simulatore. La misura del
debug spento sotto l’1% riguarda il computer e non sostituisce le misure ESP.

Criteri comuni da chiudere

- COMMON-PINS: Confermare UART di espansione: la mappa specifica SPI su GPIO42/43/44/33; UART43/44 e console UART0 sono assunzioni sovrapposte. Confermare anche VPORT_SEL, assunto alto=5V.
- COMMON-MEMORY: Misurare heap interno libero/minimo/blocco massimo, PSRAM, picco e stack per task al massimo carico pubblicizzato, con cattura/recorder/CAN/radio e aggiornamento; verificare rilascio dopo stop/disconnessione. Il modello raw2MiB non è una misura ESP.
- COMMON-REALTIME: Misurare scadenze Safety/Runtime, spegnimento VPORT, IRQ e campionamento sotto carico simultaneo, senza modificare soglie per ottenere esiti positivi.
- COMMON-RADIO: Eseguire la sonda radio isolata e raccogliere memoria/carico/ADC2 radio-off, WiFi, BLE, entrambi e traffico. Verificare anche ADC1 e supervisione durante radio e recupero dopo disable.
- COMMON-SECURITY: Verificare su hardware reale cifratura persistente, stato di provisioning HMAC, assenza di chiavi in chiaro e protezioni BLE/SMP/GATT. Il firmware non provisiona eFuse automaticamente; nessuna modifica irreversibile è inclusa in questo piano.
- COMMON-NETWORK: Ripetere su schede reali identità, collisioni, presenza/perdita, dati senza eco, comandi remoti, tunnel, quote, aggiornamenti e guasti CAN; poi gli stessi flussi applicativi WiFi e BLE reali. I byte tra processi host non provano il bus o la radio fisici.
- COMMON-PERSISTENCE: Verificare conservazione di calibrazione e dati con riavvio, power loss, reset di fabbrica e aggiornamenti interrotti, mantenendo gli offset delle partizioni e conservando prima i dati del banco.
- COMMON-CI: Validare separatamente il workflow pubblicato e gli artefatti scaricabili; registrare commit, run ed esiti effettivi. Il workflow corrente non carica binari scaricabili, quindi quel criterio resta aperto.

Righe originali ancora da verificare

FND-05/3
  Dato: scheda caricata, monitor seriale (`idf.py -B build/board monitor`)
  Quando: avvio
  Atteso: riga `backbone firmware 0.1.0`
  Esito: DA ESEGUIRE

FND-07/1
  Dato: firmware `bench` sulla scheda
  Quando: scrivi `hello`
  Atteso: `OK`
  Esito: DA ESEGUIRE

FND-07/2
  Dato: 
  Quando: scrivi `pippo`
  Atteso: `ERR unknown`
  Esito: DA ESEGUIRE

HAL-03/1
  Dato: banco
  Quando: `time`
  Atteso: differenza 1 000 000 ± 1000
  Esito: DA ESEGUIRE

HAL-03/2
  Dato: banco
  Quando: `wdt_starve`
  Atteso: dopo ~1 s la scheda si riavvia; poi `reason` stampa `WATCHDOG`
  Esito: DA ESEGUIRE

HAL-03/3
  Dato: banco
  Quando: `restart`, poi `reason`
  Atteso: `COMMAND`
  Esito: DA ESEGUIRE

HAL-03/4
  Dato: banco
  Quando: `timer 10`
  Atteso: 10 000 ± 1
  Esito: DA ESEGUIRE

CTX-01/2
  Dato: firmware sulla scheda
  Quando: 1 minuto acceso
  Atteso: nessun riavvio, `hal_cpu_load` < 5%
  Esito: DA ESEGUIRE

HAL-08/1
  Dato: `tools/usb_echo.py`
  Quando: 10 KB mandati
  Atteso: 10 KB ricevuti uguali
  Esito: SUPERATA 16 dicembre 2026 — 10240 byte identici; vedere HARDWARE_USB_2026-12-16.md

HAL-08/2
  Dato: cavo staccato e riattaccato
  Quando: coda del ricevitore
  Atteso: `USB_DISCONNECTED` poi `USB_CONNECTED`
  Esito: DA ESEGUIRE

HAL-10/1
  Dato: banco `kv_set 0x11 42`
  Quando: spegni e riaccendi, `kv_get 0x11`
  Atteso: 42
  Esito: DA ESEGUIRE

HAL-10/2
  Dato: `part_write 1 0 ciao`
  Quando: `part_read 1 0 4`
  Atteso: `ciao`
  Esito: DA ESEGUIRE

HAL-10/3
  Dato: firmware scritto in `fw_1` e `hal_boot_slot(1, 1)`
  Quando: riavvio senza conferma, poi altro riavvio
  Atteso: torna a `fw_0`
  Esito: DA ESEGUIRE

HAL-10/4
  Dato: `retained_write abc`, poi `starve`
  Quando: dopo il riavvio `retained_read`
  Atteso: `abc`
  Esito: DA ESEGUIRE

HAL-04/1
  Dato: `PORT_A0` collegata a 3,3 V
  Quando: banco `pin_read 0`
  Atteso: 1
  Esito: DA ESEGUIRE

HAL-04/2
  Dato: `PORT_A1` a 1,65 V da alimentatore
  Quando: banco `mv 1`
  Atteso: 1650 ± 30
  Esito: DA ESEGUIRE

HAL-04/3
  Dato: banco `stream 1 10000 10000`
  Quando: fine
  Atteso: 10 000 campioni, media 1650 ± 30
  Esito: DA ESEGUIRE

HAL-05/1
  Dato: INA226 su I2C interno a 0x40
  Quando: banco `i2c 0 0x40 0xFF 2`
  Atteso: `0x22 0x60` (id del costruttore del datasheet)
  Esito: DA ESEGUIRE

HAL-05/2
  Dato: indirizzo senza chip
  Quando: banco `i2c 1 0x55 0x00 1`
  Atteso: `ERR 0x0F03` (`HAL_NO_ACK`)
  Esito: DA ESEGUIRE

HAL-05/3
  Dato: transazione lunga in corso
  Quando: banco `bus_return_time`
  Atteso: < 50 µs
  Esito: DA ESEGUIRE

HAL-06/1
  Dato: banco `pulse_square 0 10 500`
  Quando: oscilloscopio
  Atteso: 1 kHz, 10 impulsi
  Esito: DA ESEGUIRE

HAL-06/3
  Dato: DS18B20 sulla riga 0
  Quando: banco `onewire_reset 0`
  Atteso: risposta di presenza (basso 60–240 µs) negli elementi
  Esito: DA ESEGUIRE

HAL-07/1
  Dato: banco `pwm 0 1000 500`
  Quando: oscilloscopio
  Atteso: 1 kHz ± 0,1%, duty 50%
  Esito: DA ESEGUIRE

HAL-07/2
  Dato: banco `pwm 0 1000000 500`
  Quando: oscilloscopio
  Atteso: 1 MHz
  Esito: DA ESEGUIRE

HAL-07/3
  Dato: 10 kHz da generatore sulla riga 1
  Quando: banco `capture 1 10`
  Atteso: 200 ± 2 fronti
  Esito: DA ESEGUIRE

HAL-07/4
  Dato: banco `ref 1650`
  Quando: multimetro sull'uscita del filtro
  Atteso: 1650 mV ± 50
  Esito: DA ESEGUIRE

HAL-09/1
  Dato: due schede collegate
  Quando: `can_send 1000` sulla prima
  Atteso: `can_count` sulla seconda = 1000
  Esito: DA ESEGUIRE

HAL-09/2
  Dato: cavo staccato
  Quando: `can_send 1`
  Atteso: `ERR` con codice, la scheda risponde ancora a `hello`
  Esito: DA ESEGUIRE

HAL-12/1
  Dato: pulsante sulla riga 2
  Quando: banco `irq 2` e pressione
  Atteso: evento con `network` `0x0012` e ora
  Esito: DA ESEGUIRE

HAL-12/2
  Dato: generatore a 100 kHz per 1 ms, nessuno legge
  Quando: `irq_stats`
  Atteso: persi > 0, nell'anello 64
  Esito: DA ESEGUIRE

HAL-12/3
  Dato: banco `irq_stats`
  Quando: dopo 1000 fronti
  Atteso: durata massima < 5 µs
  Esito: DA ESEGUIRE

HAL-13/1
  Dato: banco `leds 255 0 0`
  Quando: guarda la scheda
  Atteso: 16 LED rossi
  Esito: DA ESEGUIRE

HAL-13/2
  Dato: banco `leds_rainbow 10`
  Quando: 10 s
  Atteso: nessun tremolio, carico < 5%
  Esito: DA ESEGUIRE

VM-07/2
  Dato: stesso programma sulla scheda
  Quando: 10 s
  Atteso: stessa sequenza di valori, ore entro ± 1 ms
  Esito: DA ESEGUIRE

PWR-01/1
  Dato: carico da 100 mA su VPORT
  Quando: lettura
  Atteso: 100 mA ± 2 mA rispetto al multimetro
  Esito: DA ESEGUIRE

ROW-01/1
  Dato: riga A0
  Quando: VCC, poi GND, poi Hi-Z
  Atteso: multimetro: 5 V / 0 V / flottante
  Esito: DA ESEGUIRE

ROW-01/2
  Dato: qualsiasi sequenza
  Quando: oscilloscopio sui gate
  Atteso: mai P e N accesi insieme
  Esito: DA ESEGUIRE

ROW-04/1
  Dato: righe in Hi-Z
  Quando: 3,3 V
  Atteso: VPORT 3,3 V misurato
  Esito: DA ESEGUIRE

LED-01/2
  Dato: tetto 10%
  Quando: tutti bianchi
  Atteso: corrente LED misurata sotto il tetto
  Esito: DA ESEGUIRE

SAF-02/1
  Dato: corto vero su una riga in VCC
  Quando: —
  Atteso: riga staccata entro ~1 ms dall'allarme, `SAF_SHORT_CIRCUIT`
  Esito: DA ESEGUIRE

IO-02/1
  Dato: riga in ingresso a 2 V
  Quando: `pin_voltage`
  Atteso: 2 V ± 30 mV
  Esito: DA ESEGUIRE

IO-03/5
  Dato: sensore reale su Qwiic
  Quando: 100 letture
  Atteso: tutte con valore plausibile
  Esito: DA ESEGUIRE

IO-04/2
  Dato: sensore a un filo
  Quando: lettura
  Atteso: dati validi
  Esito: DA ESEGUIRE

DRV-01/1
  Dato: sensore su Qwiic
  Quando: pacchetto caricato
  Atteso: temperatura plausibile visibile al PC ogni intervallo
  Esito: DA ESEGUIRE

MEAS-01/1
  Dato: riga a 1,2 V
  Quando: `measure` tensione
  Atteso: 1,2 V ± 30 mV
  Esito: DA ESEGUIRE

MEAS-02/1
  Dato: onda quadra 1 kHz
  Quando: frequenza
  Atteso: 1 kHz ± 0,1%
  Esito: DA ESEGUIRE

GEN-01/1
  Dato: riferimento 1,0 V su riga 4
  Quando: —
  Atteso: 1,0 V ± 50 mV misurato e pubblicato
  Esito: DA ESEGUIRE

GEN-02/1
  Dato: 10 kHz 30%
  Quando: —
  Atteso: oscilloscopio 10 kHz, 30%
  Esito: DA ESEGUIRE

FW-01/1
  Dato: immagine valida
  Quando: aggiornamento
  Atteso: riavvio sulla nuova versione
  Esito: DA ESEGUIRE

FW-02/1
  Dato: firmware che si blocca all'avvio
  Quando: —
  Atteso: torna alla versione precedente, `FW_BOOT_FAILED` a Flow
  Esito: DA ESEGUIRE

FW-04/2
  Dato: trasferimento completo
  Quando: —
  Atteso: nuova versione confermata
  Esito: DA ESEGUIRE

RAD-01/1
  Dato: spike chiuso
  Quando: —
  Atteso: nota nel vault con proposta e rischi
  Esito: DA ESEGUIRE

Altri punti aperti

FND-03/1: pending_hosted_CI_run. job `sim` rosso, nel log il nome del test e la riga
FND-03/2: pending_hosted_CI_run. job `sim` e `board` verdi, `backbone.bin` scaricabile
PRG-01/2: conflicting_authoritative_requirements. `PRG_TOO_LARGE`

## Esito successivo DEC-MEM-RMT-20261216

Il recupero per-riga approvato è implementato:16384 byte da ELF, Runtime ora creato sul core1. Le suite149/149 normali/sanitizzate e38/38 native per entrambi i profili, quattro build e controlli immagine/IRAM sono superati. La prova senza debugger mostra ancora riavvii watchdog System, quindi nessuna nuova riga fisica viene chiusa. La scheda è tornata a usb_echo,10KiB identici in0.15934s e5s senza dati inattesi. [Report autorevole corrente](RMT_MEMORY_2026-12-16.md). Le note precedenti su proposta ancora in corso o ultimo profilo board sono checkpoint storici.
