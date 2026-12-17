# Le52righe fisiche originali

**3superate,49non chiuse** nel registro al17 dicembre2026. Non sono tutte le funzioni: usare anche le26campagne della [guida](COLLAUDO_FUNZIONI.md) e i256criteri della [matrice](COLLAUDO_COPERTURA.md). Testi Dato/Quando/Atteso copiati dal piano originale; nessun nuovo esito introdotto da questa checklist. I risultati restano legati alle immagini citate.

La riga CPU resta formalmente aperta nel registro e ha una misura non conforme; non confonderla con «mai misurata». Le immagini bench/usb_echo e le versioni letterali dei criteri sono separate dal completo corrente.

## FND-05/3

- **Dato:** scheda caricata, monitor seriale (`idf.py -B build/board monitor`)
- **Quando:** avvio
- **Atteso originale:** riga `backbone firmware 0.1.0`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T00

## FND-07/1

- **Dato:** firmware `bench` sulla scheda
- **Quando:** scrivi `hello`
- **Atteso originale:** `OK`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## FND-07/2

- **Dato:** 
- **Quando:** scrivi `pippo`
- **Atteso originale:** `ERR unknown`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## HAL-03/1

- **Dato:** banco
- **Quando:** `time`
- **Atteso originale:** differenza 1 000 000 ± 1000
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## HAL-03/2

- **Dato:** banco
- **Quando:** `wdt_starve`
- **Atteso originale:** dopo ~1 s la scheda si riavvia; poi `reason` stampa `WATCHDOG`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## HAL-03/3

- **Dato:** banco
- **Quando:** `restart`, poi `reason`
- **Atteso originale:** `COMMAND`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## HAL-03/4

- **Dato:** banco
- **Quando:** `timer 10`
- **Atteso originale:** 10 000 ± 1
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T03

## CTX-01/2

- **Dato:** firmware sulla scheda
- **Quando:** 1 minuto acceso
- **Atteso originale:** nessun riavvio, `hal_cpu_load` < 5%
- **Stato:** NON SUPERATA:68–74% misurati sulla baseline; richiesto<5%
- **Campagne:** T01, T04, T24

## HAL-08/1

- **Dato:** `tools/usb_echo.py`
- **Quando:** 10 KB mandati
- **Atteso originale:** 10 KB ricevuti uguali
- **Stato:** SUPERATA nel registro originale
- **Campagne:** T02
- **Prova registrata:** 10240bytes sent/received identical;40blocks of256bytes;0.042856s; same SHA256; no crossbar accesses or eFuse writes
- **Riferimenti:** [physical-echo.json](evidence/2026-12-16-usb/physical-echo.json), [HARDWARE_USB_2026-12-16.md](HARDWARE_USB_2026-12-16.md)

## HAL-08/2

- **Dato:** cavo staccato e riattaccato
- **Quando:** coda del ricevitore
- **Atteso originale:** `USB_DISCONNECTED` poi `USB_CONNECTED`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T02

## HAL-10/1

- **Dato:** banco `kv_set 0x11 42`
- **Quando:** spegni e riaccendi, `kv_get 0x11`
- **Atteso originale:** 42
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T07

## HAL-10/2

- **Dato:** `part_write 1 0 ciao`
- **Quando:** `part_read 1 0 4`
- **Atteso originale:** `ciao`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T07

## HAL-10/3

- **Dato:** firmware scritto in `fw_1` e `hal_boot_slot(1, 1)`
- **Quando:** riavvio senza conferma, poi altro riavvio
- **Atteso originale:** torna a `fw_0`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T07

## HAL-10/4

- **Dato:** `retained_write abc`, poi `starve`
- **Quando:** dopo il riavvio `retained_read`
- **Atteso originale:** `abc`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T07

## HAL-04/1

- **Dato:** `PORT_A0` collegata a 3,3 V
- **Quando:** banco `pin_read 0`
- **Atteso originale:** 1
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T10

## HAL-04/2

- **Dato:** `PORT_A1` a 1,65 V da alimentatore
- **Quando:** banco `mv 1`
- **Atteso originale:** 1650 ± 30
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T10

## HAL-04/3

- **Dato:** banco `stream 1 10000 10000`
- **Quando:** fine
- **Atteso originale:** 10 000 campioni, media 1650 ± 30
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T10

## HAL-05/1

- **Dato:** INA226 su I2C interno a 0x40
- **Quando:** banco `i2c 0 0x40 0xFF 2`
- **Atteso originale:** `0x22 0x60` (id del costruttore del datasheet)
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T11

## HAL-05/2

- **Dato:** indirizzo senza chip
- **Quando:** banco `i2c 1 0x55 0x00 1`
- **Atteso originale:** `ERR 0x0F03` (`HAL_NO_ACK`)
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T11

## HAL-05/3

- **Dato:** transazione lunga in corso
- **Quando:** banco `bus_return_time`
- **Atteso originale:** < 50 µs
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T11

## HAL-06/1

- **Dato:** banco `pulse_square 0 10 500`
- **Quando:** oscilloscopio
- **Atteso originale:** 1 kHz, 10 impulsi
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T12

## HAL-06/3

- **Dato:** DS18B20 sulla riga 0
- **Quando:** banco `onewire_reset 0`
- **Atteso originale:** risposta di presenza (basso 60–240 µs) negli elementi
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T12

## HAL-07/1

- **Dato:** banco `pwm 0 1000 500`
- **Quando:** oscilloscopio
- **Atteso originale:** 1 kHz ± 0,1%, duty 50%
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## HAL-07/2

- **Dato:** banco `pwm 0 1000000 500`
- **Quando:** oscilloscopio
- **Atteso originale:** 1 MHz
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## HAL-07/3

- **Dato:** 10 kHz da generatore sulla riga 1
- **Quando:** banco `capture 1 10`
- **Atteso originale:** 200 ± 2 fronti
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## HAL-07/4

- **Dato:** banco `ref 1650`
- **Quando:** multimetro sull'uscita del filtro
- **Atteso originale:** 1650 mV ± 50
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## HAL-09/1

- **Dato:** due schede collegate
- **Quando:** `can_send 1000` sulla prima
- **Atteso originale:** `can_count` sulla seconda = 1000
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T19

## HAL-09/2

- **Dato:** cavo staccato
- **Quando:** `can_send 1`
- **Atteso originale:** `ERR` con codice, la scheda risponde ancora a `hello`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T19

## HAL-12/1

- **Dato:** pulsante sulla riga 2
- **Quando:** banco `irq 2` e pressione
- **Atteso originale:** evento con `network` `0x0012` e ora
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T14

## HAL-12/2

- **Dato:** generatore a 100 kHz per 1 ms, nessuno legge
- **Quando:** `irq_stats`
- **Atteso originale:** persi > 0, nell'anello 64
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T14

## HAL-12/3

- **Dato:** banco `irq_stats`
- **Quando:** dopo 1000 fronti
- **Atteso originale:** durata massima < 5 µs
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T14

## HAL-13/1

- **Dato:** banco `leds 255 0 0`
- **Quando:** guarda la scheda
- **Atteso originale:** 16 LED rossi
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T16

## HAL-13/2

- **Dato:** banco `leds_rainbow 10`
- **Quando:** 10 s
- **Atteso originale:** nessun tremolio, carico < 5%
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T16

## VM-07/2

- **Dato:** stesso programma sulla scheda
- **Quando:** 10 s
- **Atteso originale:** stessa sequenza di valori, ore entro ± 1 ms
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T05

## PWR-01/1

- **Dato:** carico da 100 mA su VPORT
- **Quando:** lettura
- **Atteso originale:** 100 mA ± 2 mA rispetto al multimetro
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T09

## ROW-01/1

- **Dato:** riga A0
- **Quando:** VCC, poi GND, poi Hi-Z
- **Atteso originale:** multimetro: 5 V / 0 V / flottante
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T09

## ROW-01/2

- **Dato:** qualsiasi sequenza
- **Quando:** oscilloscopio sui gate
- **Atteso originale:** mai P e N accesi insieme
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T09

## ROW-04/1

- **Dato:** righe in Hi-Z
- **Quando:** 3,3 V
- **Atteso originale:** VPORT 3,3 V misurato
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T09

## LED-01/2

- **Dato:** tetto 10%
- **Quando:** tutti bianchi
- **Atteso originale:** corrente LED misurata sotto il tetto
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T16

## SAF-02/1

- **Dato:** corto vero su una riga in VCC
- **Quando:** —
- **Atteso originale:** riga staccata entro ~1 ms dall'allarme, `SAF_SHORT_CIRCUIT`
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T09

## IO-02/1

- **Dato:** riga in ingresso a 2 V
- **Quando:** `pin_voltage`
- **Atteso originale:** 2 V ± 30 mV
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T10

## IO-03/5

- **Dato:** sensore reale su Qwiic
- **Quando:** 100 letture
- **Atteso originale:** tutte con valore plausibile
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T11

## IO-04/2

- **Dato:** sensore a un filo
- **Quando:** lettura
- **Atteso originale:** dati validi
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T12

## DRV-01/1

- **Dato:** sensore su Qwiic
- **Quando:** pacchetto caricato
- **Atteso originale:** temperatura plausibile visibile al PC ogni intervallo
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T11

## MEAS-01/1

- **Dato:** riga a 1,2 V
- **Quando:** `measure` tensione
- **Atteso originale:** 1,2 V ± 30 mV
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T10

## MEAS-02/1

- **Dato:** onda quadra 1 kHz
- **Quando:** frequenza
- **Atteso originale:** 1 kHz ± 0,1%
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## GEN-01/1

- **Dato:** riferimento 1,0 V su riga 4
- **Quando:** —
- **Atteso originale:** 1,0 V ± 50 mV misurato e pubblicato
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13, T25

## GEN-02/1

- **Dato:** 10 kHz 30%
- **Quando:** —
- **Atteso originale:** oscilloscopio 10 kHz, 30%
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T13

## FW-01/1

- **Dato:** immagine valida
- **Quando:** aggiornamento
- **Atteso originale:** riavvio sulla nuova versione
- **Stato:** SUPERATA nel registro originale
- **Campagne:** T20
- **Prova registrata:** 0.4.0→0.4.1 complete healthy image,2812ACK,End26.7811s<30s,new version/notice/60s and SDK VALID after warm reset
- **Riferimenti:** [manifest.json](evidence/2026-12-17-fw-readback-mmap/manifest.json), [FW_READBACK_MMAP_2026-12-17.md](FW_READBACK_MMAP_2026-12-17.md)

## FW-02/1

- **Dato:** firmware che si blocca all'avvio
- **Quando:** —
- **Atteso originale:** torna alla versione precedente, `FW_BOOT_FAILED` a Flow
- **Stato:** SUPERATA nel registro originale
- **Campagne:** T20
- **Prova registrata:** 0.4.2 stalled startup observed; TaskWDT reset; SDK automatically returned to0.4.1 and Flow FW_BOOT_FAILED0x0e02;60s stable
- **Riferimenti:** [manifest.json](evidence/2026-12-17-fw-readback-mmap/manifest.json), [FW_READBACK_MMAP_2026-12-17.md](FW_READBACK_MMAP_2026-12-17.md)

## FW-04/2

- **Dato:** trasferimento completo
- **Quando:** —
- **Atteso originale:** nuova versione confermata
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T21

## RAD-01/1

- **Dato:** spike chiuso
- **Quando:** —
- **Atteso originale:** nota nel vault con proposta e rischi
- **Stato:** DA ESEGUIRE / NON CHIUSA
- **Campagne:** T22, T23
