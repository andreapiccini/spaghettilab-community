# Prima separazione dei servizi su Core 1: non selezionata

Il 22 dicembre 2026 è stata provata sulla scheda B, sola USB, una **separazione
parziale**: VM/Runtime a priorità 2 e Registry nel worker esistente a priorità 1,
entrambi su Core 1. Gli altri servizi restano Runtime. La VM lascia avanzare
il worker con un'attesa notificabile: il timer può interromperla subito.
Il latch HANDOFF evita un ciclo di notifiche vuote quando non c'è programma.
Nessun task, stack o coda nuovo; +16 B statici complessivi sul riferimento,
nessun incremento IRAM; configurazione SDK identica. Timer hardware attivo.

| Versione | Campioni | Ritardo aggiuntivo medio | Massimo aggiuntivo | Oltre +1 ms |
|---|---:|---:|---:|---:|
| Riferimento e10, due prove da 60 s | 53150 | 173.220 µs | 942 µs | 0 |
| Registry preemptibile su Core 1, 60 s | 29028 | 199.002 µs | 1277 µs | 1 |

Nessun anticipo o attesa già scaduta. **Media peggiore di 25.782 µs
(+14.88%)**: variante non selezionata, anche secondo il criterio
utente che privilegia la media. Il singolo picco non viene nascosto né usato
come unico criterio. Attesa totale media circa 1,199 ms, contro 1,173 ms.

Il programma di calcolo progredisce: contatore 1918030.
I contatori sono letti dopo la finestra/guardia host e la pausa: non sono misure
sincronizzate di throughput né CPU libera per core. Tutte le funzioni restano
abilitate; questa prova non qualifica i driver o la catena stack sotto carico.

Load/Start, esecuzione, Pause del calcolo, Stop/Delete, 16 righe isolate,
livelli INFO, boot/archive e contatore crash sono verificati nei receipt.
La conferma SDK dell'OTA è osservata. Nessun raw dump caricato nelle evidenze.
Immagine: `2519eb8a28bb2ec52ca93d7882b1d9b35fb1c80245f0938cdc754ef54cd9ecc7`; sorgenti identificati dai hash del manifest,
non dal solo HEAD non pulito. La prima build prima del latch non è stata caricata.

Questo esito **non dimostra che separare tutti i servizi sia inutile**: Registry
è solo il primo gruppo. IO/Meter/Generator condividono stato senza lock con i
syscall; Debug/ProgramManager accedono alla VM. La loro migrazione richiede
contratti distinti. I 17 µs della diagnosi precedente erano una media parziale,
non un limite minimo. Rimane da ridurre il percorso tra poll IRQ e dispatch,
e da verificare il costo di publish prima di attribuirgli il ritardo.

Ripristino completato: esatto e10, conferma SDK osservata, boot 362 e
controllo di salute da 10 s superato; Idle, 16 righe isolate, INFO e archivio invariato.
Esito del ripristino in `restore/`; nessuna promozione, main o tag v1.0.
