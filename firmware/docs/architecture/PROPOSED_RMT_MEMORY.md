# Proposta DEC-MEM-RMT-20261216 — recupero RAM interna

**Stato: proposta concreta, NON APPROVATA e NON IMPLEMENTATA.** La decisione
sulla matrice opzionale non autorizza questa modifica separata. Occorre la
conferma dell'utente prima di cambiare il codice.

## Problema misurato e requisito

Il firmware riconosce correttamente la scheda senza matrice, ma l'avvio completo
fallisce creando Runtime. Nell'immagine board invariata, una sola fermata al
primo errore e sole letture dei metadati SDK mostrano:

| Risorsa | Osservazione |
|---|---:|
| Stack Runtime richiesto | 16384 byte |
| Maggiore blocco libero interno/8 bit | 11860 byte |
| Totale libero interno/8 bit, su heap distinti | 19671 byte |
| Di cui heap RTC, blocco massimo | 7780 byte |
| PSRAM libera | 105412 byte su pool 2097132 |

Safety, Comm, CAN e System risultano creati, Runtime assente. I byte di heap
distinti non possono essere concatenati per formare uno stack. PSRAM occupata
al 94.974%: trasferirvi semplicemente 9504 byte di frame Flow supererebbe il
95% D59. Non è una soluzione accettata né va alzata la soglia per nasconderlo.
[Misura completa](../../tools/evidence/2026-12-16-matrix/heap-metadata.json).

Ticket coinvolti: HAL-03, HAL-06/IO-04, CTX-01, HLT-01/02; invarianti D13,
D59, D82/D83, durata buffer asincroni e ISR. Vedere reference/11_implementazione/
contesti_esecuzione.md, interfacce_blocchi.md e reference/12_backlog/
backlog_e1_hal_bsp.md, backlog_e6_io_dispositivi.md e backlog_e8_sistema.md.

## Intervento proposto

In platform/esp32s3/hal_pulse_esp32s3.c mantenere i 16 descrittori per riga,
i buffer TX da 256 elementi e la macchina a stati esistente. Oggi ogni
PulseJob riserva anche 512 word RX (2048 byte): 32768 byte su 16 righe.
ESP32-S3 dispone di un gruppo con quattro canali RMT RX; il dato è nelle macro
SOC_RMT_GROUPS/SOC_RMT_RX_CANDIDATES_PER_GROUP del suo SDK.

Sostituire **soltanto** quelle copie RX con un pool statico di quattro buffer
interni da 512 word, dimensionato dalle capacità SDK: 8192 byte anziché 32768.
Risparmio previsto 24576 byte meno pochi byte di metadati; da misurare sul binario.
Nessun buffer IRQ/DMA in PSRAM, nessuna allocazione lenta nelle callback.

Assegnazione nel worker esistente prima di avviare un canale RX; mantenere
prenotazione e staging finché il driver non conferma stop e cancellazione e
finché la conversione verso il buffer chiamante non è terminata. Se la cleanup
è BUSY, conservare buffer/handle/barriera. Timeout/cancel, completamento
correlato e coda piena seguono gli stessi percorsi. Nessun riuso anticipato.

Preservare l'ammissione dei descrittori e gli esiti terminali sui canali non
disponibili: non trasformare implicitamente errori in attese più lunghe, non
scartare richieste e non diminuire i 256 elementi o i 512 simboli per cattura.
Dimostrare il limite hardware di quattro RX nel modello SDK; se emergono
semantiche diverse, fermarsi e aggiornare il piano prima di procedere.

## Confini e alternative

Solo storage e proprietà dei buffer RX nel backend Platform, nessuna riscrittura
dei servizi. Restano invariati API HAL/Flow, ISA, cinque contesti, core/priorità,
stack 8192/16384, limiti D#, pin, partizioni, NVS e programma. Nessuna eFuse.
SIM mantiene il proprio modello pubblico; il modello del confine SDK deve
coprire il nuovo pool, inclusi saturazione e cleanup incompleta.

Escluse: ridurre stack/capacità; aumentare watchdog o D59; spostare dati ISR in
PSRAM; disabilitare servizi; cambiare l'ordine dei contesti per tentativi.
Solo riservare prima Runtime non dimostra sufficienza complessiva della memoria.
Questa proposta non autorizza ulteriori spostamenti di altri moduli o riduzioni.

## Verifiche e ripristino

1. Test del vero backend con SDK modellato: quattro RX attivi, richieste su
   altre righe, TX indipendente, dati distinti, timeout/cancel, callback tardive,
   coda piena, errore di creazione/stop/delete e nessun riuso prima del rilascio.
2. Test pulse/encoder/I/O/Safety e backend SIM, suite complete normali e
   sanitizzate e concorrenti; invariati fattori temporali e asserzioni.
3. Quattro build SDK; confronto RAM statica/heap, capienze e IRAM, immagini.
4. Avvio sulla stessa scheda, Info senza matrice, stato righe, margini heap/
   stack e assenza di riavvii. Usare l'uscita Safe esistente solo dopo aver
   verificato la stabilità; niente cancellazione indiscriminata dei contatori.
5. Se l'avvio o i margini restano insufficienti, registrare il fatto e fermare
   ogni ulteriore cambiamento architetturale in attesa di un nuovo piano.

Rollback: revert della modifica isolata al backend e ai test; nessuna migrazione
di dati/protocolli. Backup flash originale e diagnostica usb_echo verificata
restano disponibili. Non dichiarare chiusi criteri elettrici, RMT fisici o tutte
le 51 righe di banco sulla sola base di una riduzione della RAM statica.
