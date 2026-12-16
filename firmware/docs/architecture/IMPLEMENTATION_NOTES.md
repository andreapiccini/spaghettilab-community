# Registro di implementazione e differenze rispetto al manuale

Riconciliazione del 16 dicembre 2026, baseline codice `2b00657`. Documenta fatti
già presenti; non introduce nuove regole di esecuzione né approva retroattivamente
scelte architetturali. La conferma a un piano è obbligatoria prima di nuovi
interventi che impattano l'architettura. In questa revisione cambiano solo documenti.

## Precisazioni e sviluppi presenti nel codice

| ID | Implementazione osservata e motivo | Riferimenti e stato |
|---|---|---|
| IMP-01 | `row_adc` porta i middleware da17 iniziali a18. Condivide snapshot coerente del guadagno di fabbrica, senza task o cache duplicata; evita correzioni divergenti o doppie | Già annotato nel manuale struttura. `middleware/row_adc/CALIBRATION.md`, `definitions/system.yaml`; accuratezza e range restano fisici |
| IMP-02 | Console UART e USB dedicata a Flow; variante `usb_echo` separata. Il testo iniziale «console USB» non descrive più la configurazione reale | `sdkconfig.defaults`, `platform/esp32s3/main_esp32s3.c`, `tools/USB_ECHO.md`. Documentare questo assetto; non cambiare pin/mezzo senza piano |
| IMP-03 | Cinque contesti firmware più ISR; worker privati Platform/SDK per operazioni hardware. LED usa worker3072B/priorità2/core0; BLE lifecycle/host4096B/priorità3/core0 | `app/entry/contexts.c`, `tools/LED_DRIVER.md`, `tools/RADIO_BLE.md`. Non sono nuovi contesti applicativi; heap/stack MCU ancora da misurare |
| IMP-04 | Radio Wi-Fi/BLE realizzate, core portabile byte-stream, autenticazione e controllo USB inseriti nei percorsi esistenti; «radio futura» è storico | `middleware/flow_channel/radio_flow.c`, `platform/radio_core/`, `platform/esp32s3/radio_ble.c`, `tools/RADIO_TCP.md`, `tools/RADIO_BLE.md`, `definitions/flow.proto`. Integrazione software verificata, RF/ADC2/GATT fisici aperti |
| IMP-05 | Correzione ExitSafeMode: Attesa e codice caricato fermo; flag persistente contro commit parziale | Ripristina la macchina a stati, non la sostituisce. `tools/SAFE_EXIT.md`, `app/mode_manager/`, `app/program_manager/`; prove software e nuova immagine registrate |
| IMP-06 | SIM riallineata a rollback SDK: cambiare slot richiede verifica anche con trial=0; conferma esplicita | D79, `tools/BOOT_POLICY.md`, HAL system/storage. Non cambia la politica target; journal completo/power-loss/rollback fisico aperti |
| IMP-07 | I2C target conserva16handle per bus ma li riusa; registro32 dispositivi non limitato artificialmente a16 indirizzi. SIM rappresenta il dominio7bit | `tools/I2C_CACHE.md`, `platform/esp32s3/hal_bus_esp32s3.c`. Non aumenta cache MCU o scadenze; costi reali da misurare |
| IMP-08 | Timeout diagnostico non libera richieste ancora possedute da HAL; backend e comandi mantengono buffer/token e completamenti correlati | `tools/BENCH_BUS.md`, `tools/BUS_HAL.md`, `tools/BENCH_DIAGNOSTICS.md`, `tools/LED_DRIVER.md`; correzioni di durata e gestione errori |
| IMP-09 | Codice/protocolli generati da YAML/protobuf/DSDL; cache DSDL include provenienza e hash. Alcune rigenerazioni cambiano solo metadati | `tools/gen/`, `lib/generated/`. Non editare output o aggiornare hash senza confronto/revisione; dettagli in `tools/FINAL_VERIFICATION.md` |
| IMP-10 | La suite è cresciuta dai22 test dello scheletro ai146 attuali e37 casi nativi; CI seleziona tutti gli `_threads$` e rifiuta selezione vuota | `test/`, `.github/workflows/ci.yml`. I conteggi iniziali non sono limiti finali; nessun esito CI remota attestato |

## Difformità e requisiti da decidere

| ID | Problema attuale | Azione ammessa adesso / arresto richiesto |
|---|---|---|
| OPEN-01 | PRG-01 contiene rifiuto70KB e capacità128KiB totali/64KiB codice | Mantieni il comportamento corrente, segnala il conflitto; nessuna riduzione né riscrittura del test originale senza piano confermato |
| OPEN-02 | UART_EXP43/44 è provvisoria e sovrapposta a SPI e console | Richiedi schema/pinout; non inventare pin o dichiarare coesistenza |
| OPEN-03 | VPORT_SEL alto=5V è un'ipotesi non misurata | Conferma elettrica sul banco prima di accettazione o cambiamento del BSP |
| OPEN-04 | Range conservativo3100mV di alcune letture vs riferimenti3.3V nel manuale | Nessun clipping o modifica arbitraria; misure e piano se cambia un contratto |
| OPEN-05 | La regola1 di struttura vieta HAL in app salvo entry, ma la stessa tabella assegna storage/platform_services ad altri moduli; codice usa anche hal_system | Incoerenza normativa preesistente esplicita. Non autorizza nuovi accessi e non va rimossa con refactor automatico; proposta di chiarimento/migrazione da approvare |
| OPEN-06 | Grafo astratto app/middleware aciclico; grafo di link target include il legame HAL→Platform→entry e richiede più scansioni | Non confondere cicli del linker con dipendenze logiche consentite. Commenti legacy in row_adc/CALIBRATION.md e CMake parlano di «Settings/Flow/meter cycle», ma l'estrazione attuale dei REQUIRES app/middleware non trova cicli. Non aggiungerne e non rifare il linking senza piano |
| OPEN-07 | «Da ogni contesto» nel manuale è un elenco ristretto; le API implementate hanno precisazioni operative ulteriori | Leggi contratto e chiamanti, non inferire thread safety. Chiarimenti o estensioni della proprietà richiedono piano |
| OPEN-08 | Margini memoria/stack, IRQ/cache, RF/ADC2, quote distribuite simultanee e merge di componenti CAN disconnessi non certificati | Conserva limiti documentati e prove aperte. Non sostituire i criteri reali con un modello host |

Il controllo del grafo in questa revisione legge i `sbb_module(REQUIRES...)`
dei24 moduli app/middleware e non trova componenti cicliche. È un riscontro
statico di quei collegamenti, non un'analisi di tutte le chiamate, hook o del
link SDK. `tools/check_includes.py` copre soltanto i prefissi SDK configurati.

## Registro delle approvazioni future

### DEC-USB-20261216 — avvio della sola diagnostica USB

Stato: **confermato dall'utente, implementato e verificato nel perimetro**.
Conferma del 16 dicembre 2026 nella chat «Riprendi implementazione firmware»:
«ok procedi. considera quetsa versione non ha la matrice crossbar» in risposta
al piano limitato spiegato prima del codice. Non è un'approvazione generale
di modifiche a sicurezza, avvio o assenza della matrice nel prodotto completo.

Ambito HAL-08: soltanto SBB_USB_ECHO in platform/esp32s3/main_esp32s3.c.
Valori MCU sicuri → coda privata di 4 completamenti → Alert armato → inhibit → USB.
Nessun nuovo task, pin/soglia/HAL pubblica o percorso applicativo modificato.
La coda è persistente durante la diagnostica; gli errori impediscono l'eco.
Il rollback del codice è il ripristino del solo ramo diagnostico precedente;
prima del flash è conservato un backup integrale della scheda.

Alternativa scartata: ignorare HAL_INVALID_PARAM e avviare comunque USB senza
protezione pronta. La console UART non è trasferita sulla USB. La scheda
disponibile non ha crossbar: nessun fallback che ne finga la presenza è aggiunto.
Requisiti Safety e contratti HAL restano invariati; vengono rispettate le
precondizioni della HAL già esistente. Nuovi cambi fuori da questo ambito
richiedono un altro piano confermato.

Prove: 10 casi dell'entry reale normali/sanitizzati (il vecchio codice ne fallisce 9),
tre gruppi CTest per profilo, quattro build SDK e Alert IRAM/DRAM. I payload
non diagnostici restano identici salvo descrittore ELF e footer. HAL-08/1 passa
sul dispositivo fisico; tempi elettrici e altri criteri restano aperti.
Dettagli e limiti: [report hardware](../../tools/HARDWARE_USB_2026-12-16.md).

La richiesta del 16 dicembre 2026 stabilisce il processo: segnalazione e arresto
prima di implementare impatti architetturali, ripresa dopo conferma del piano.
Non contiene l'approvazione di un nuovo piano tecnico per OPEN-01..08.

Per ogni futura decisione registra: ID, ticket/requisito, stato proposta/approvata/
implementata/verificata, data e riferimento alla conferma dell'utente, piano e
alternative, D#/pagine coinvolte, compatibilità/migrazione, rischi, verifiche e
commit effettivo. Aggiorna i contratti normativi interessati solo nel perimetro
confermato, conservando questa baseline. Non è dichiarata alcuna approvazione
tecnica ulteriore rispetto al solo piano DEC-USB-20261216 registrato sopra.
