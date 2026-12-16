# Variante con o senza U77/CH446 — 16 dicembre 2026

**Follow-up successivo CPU240/USB30ms approvati:** il firmware completo supera600s/un solo Hello, ExitSafe,60s senza Flow, USB10KiB e nuovo avvio dopo ciclo fisico; lasciato inIdle senza programma e senza matrice. [Prove e limiti correnti](USB_LINK_2026-12-16.md). Le consegne diagnostiche e i blocchi descritti sotto sono checkpoint storici; non chiudono comunque carichi/criteri fisici ancora aperti.

Decisione utente DEC-MATRIX-20261216 implementata. La stessa immagine classifica
U77 a 0x21 all'avvio: NACK esplicito è una variante normale senza matrice;
timeout e guasti restano errori. Il [contratto aggiornato](../docs/architecture/OPTIONAL_MATRIX.md)
e l'[addendum ticket](../docs/backlog/MATRIX_VARIANT.md) descrivono il perimetro.
Gli snapshot originali e le attestazioni precedenti non sono stati riscritti.

## Comportamento e continuità

La HAL conserva UNKNOWN/ABSENT/PRESENT in una cache atomica. Il setter è solo
di avvio, il getter non esegue I/O. La sonda dedicata usa il worker/coda I2C
già esistenti, nessun buffer preso in prestito o handle della cache dispositivi.
Solo ESP_ERR_NOT_FOUND della sonda SDK diventa assenza. Le normali transazioni
non cambiano classificatore. Nessun fallback in corso dopo un guasto di U77.

Senza matrice vengono rifiutati NET/Y7 e riferimento analogico bufferizzato;
l'isolamento del blocco assente completa senza I2C, con correlazione e gestione
coda piena. Preflight completo dei comandi misti e ricontrollo Runtime evitano
mutazioni parziali. Gate 0x20/0x22, INA226 0x40, GPIO, ADC, PWM diretto e dispositivi
esterni conservano i propri controlli. Nessun nuovo task/coda o modifica a tempi,
capacità, ISA, partizioni, persistenza, pin o eFuse.

Info aggiunge known/matrix/reference ai tag 11/12/13; protocol_version rimane 1.
Il client Python filtra per scheda/sessione e fallisce chiuso con Info legacy o
UNKNOWN. Il vecchio frontend CBOR in software/flow non è stato migrato: questa
consegna fornisce il contratto per la nuova GUI/Planner, senza attestare una GUI
nuova implementata. Non disabilitare DAC esterni o PWM con il flag della matrice.

## Prova sulla scheda e stato attuale

Banco: sola USB nativa, scheda priva di U77/CH446, nessun carico/strumento esterno.
Backup integrale originale locale conservato e non pubblicato. NVS e slot
programma risultavano cancellati nel backup originale; nessun programma utente
avviato deliberatamente. Flash normale senza erase-all né scritture eFuse.

La scrittura del profilo board è stata verificata dal caricatore. Un Info reale
ha restituito optional_hardware_known=true, matrix_available=false e
buffered_reference_available=false. Status ha restituito Safe (4), programma
fermo e nessun protothread in esecuzione. Vedere [risposta](evidence/2026-12-16-matrix/physical-info.json).
Questo prova il riconoscimento della variante, non l'avvio completo stabile.

Sono stati osservati SYS_OUT_OF_MEMORY (0x0D03), SYS_REPEATED_CRASHES (0x0D05)
e SYS_WATCHDOG (0x0D04); il log watchdog indica parte 0 (Safety). I primi
handshake e successive letture sono scaduti durante i riavvii. Le cause di
questi problemi non sono ancora determinate: non attribuirli automaticamente
alla memoria fisica o all'assenza di U77. Non sono stati ridotti controlli o
allargati watchdog. [Osservazione successiva](evidence/2026-12-16-matrix/physical-followup.json).

Il recupero automatico seriale e JTAG iniziale non è riuscito. L'utente ha
scollegato/ricollegato USB, poi il ripristino usb_echo è riuscito con verifica
in flash. **La scheda ora contiene usb_echo**, SHA256
87f1a7b033f39f76474bf739f918743fd57d9fed98bbcd24b2d5f76b6de8710e.
L'eco finale di 10240 byte passa in 0.040087 s, limite dello scambio invariato
5 s: [risultato](evidence/2026-12-16-matrix/restored-echo-ready.json).
Due tentativi immediati precedenti sono conservati: timeout con linee di controllo
inattive e mismatch perché erano ancora in arrivo messaggi di avvio SDK. La
ripetizione finale usa il client originale, dopo 2 s per completare l'avvio e
prima dell'inizio della misura. Non è un'estensione del limite del trasferimento.

Nessun nuovo criterio fisico originale viene chiuso: HAL-08/1 era già superato;
restano 51 righe fisiche originali. Matrice presente, generatore, alimentazione,
ADC/RF, tempi elettrici e OTA/rollback restano da collaudare.

## Diagnosi successiva con debug USB

Dopo il riavvio a freddo l'accesso JTAG integrato è riuscito. L'immagine board
identica è stata caricata nuovamente e osservata, senza patch di produzione.
Il primo errore intercettato è SYS_OUT_OF_MEMORY: `entry.start` riceve errore
da `contexts_start` durante la creazione dei contesti e invoca
`health_supervisor_force_restart(PART_SYSTEM)`. Quindi non è corretto trattare
il watchdog come unica causa iniziale. [Traccia](evidence/2026-12-16-matrix/startup-failure-trace.txt)
e [limiti della diagnosi](evidence/2026-12-16-matrix/startup-diagnosis.json).

Non è ancora provato quale specifica allocazione/limite causi il fallimento.
Breakpoint ripetuti alterano i tempi e una chiamata di introspezione heap dal
debugger ha generato un'eccezione del solo esperimento: nessuna misura heap
valida ottenuta e nessuna nuova attestazione di corruzione del firmware.
Non trasferire stack in PSRAM, ridurre dimensioni o cambiare l'ordine dei task
per tentativi. Serve prima un bilancio delle allocazioni; se la soluzione
impatta risorse/contesti/avvio, presentare il piano e attendere conferma.

Al termine il server di debug è stato chiuso e usb_echo è stato nuovamente
ripristinato/verificato via JTAG. Conferma conclusiva: 10240 byte identici in
0.040260 s, limite 5 s; [eco finale](evidence/2026-12-16-matrix/final-restored-echo.json).
Questa è l'ultima immagine effettivamente lasciata sulla scheda.

## Misura heap successiva senza patch

Lettura diretta dei metadati dell'allocatore, senza chiamate dal debugger:
19671 byte interni liberi complessivi, massimo blocco contiguo 11860 byte;
Runtime richiede 16384 byte e non risulta creato, mentre gli altri quattro
contesti sì. PSRAM libera 105412 byte, occupazione 94.974%. Le riserve su heap
distinti non formano un singolo stack. [Dati e metodo](evidence/2026-12-16-matrix/heap-metadata.json).
Questa misura valida sostituisce soltanto i precedenti tentativi falliti di
introspezione, non li cancella e non è una prova temporale MCU.

Una [proposta separata](../docs/architecture/PROPOSED_RMT_MEMORY.md), ancora
approvata esplicitamente dall’utente dopo la spiegazione, descrive come recuperare
16 KiB usando memoria alternativa TX/RX nella stessa riga. Implementazione e
verifiche sono in corso. La precedente ipotesi di pool RX da circa 24 KiB resta
una diversa alternativa non approvata.
Nessuna modifica di risorse è stata implementata.

Dopo quest'ultima lettura, usb_echo è stato ancora ripristinato/verificato e il
debugger chiuso. L'ultima conferma fisica è [delivery-echo.json](evidence/2026-12-16-matrix/delivery-echo.json):
10240 byte identici in 0.040202 s, limite 5 s. Questo è lo stato finale del banco.

## Verifiche software e SDK

Sette gruppi mirati, variante concorrente normale e sanitizzata: superati.
Copertura: presente/assente/UNKNOWN, componenti obbligatori, IO/timeout/NACK
SDK, coda piena/correlazione, nessuna traccia matrice assente, generatore vs PWM,
Info codec C/Python, client legacy e cache obsoleta, batch misti senza mutazione.
Il primo caso nativo ha rilevato ROW_FORBIDDEN invece di HAL_NOT_SUPPORTED:
corretto il preflight nel percorso manual_rows esistente, mantenendo l'asserzione.

La prima suite completa ha passato 147/148: radio_can_application controllava
le notifiche subito dopo variazioni più rapide della sottoscrizione a 10 Hz.
Il test ora mantiene ogni ingresso e legge/attende la notifica effettiva nella
finestra già usata dalla fixture; invariati criteri, autenticazione e tempi del
firmware. La prima correzione senza lettura del socket ha fallito ed è conservata
nei log locali. I casi TCP, BLE e console passano dopo la correzione completa.

Suite complete del core: **148/148 SIM e 148/148 ASan/UBSan**. Concorrenti:
**38/38 normali nella ripetizione completa e 38/38 sanitizzati**. La prima
esecuzione normale aveva passato 36/38: due fixture CAN hanno osservato una
misura scaduta (3019/3035 us) prima dello stimolo previsto. Nessuna modifica
al firmware, ai fattori temporali o alle asserzioni fra le due esecuzioni;
nessun debugger attivo nella ripetizione. Non attribuire a questa ripetizione
una certificazione dei tempi MCU o una diagnosi definitiva del jitter host.
I [log](evidence/2026-12-16-matrix/all-final-twin.txt) iniziali restano conservati.

Dopo le suite complete sono state rafforzate soltanto due guardie del client
Python: cambio destinazione e Hello limitato al gateway. Il client finale e le
integrazioni TCP/CAN e BLE/CAN sono stati rieseguiti: **3/3 normali, 3/3
sanitizzati**. Nessuna modifica al codice MCU dopo le suite del core.
[Esiti completi](evidence/2026-12-16-matrix/all-final-results.json) e
[verifiche conclusive](evidence/2026-12-16-matrix/completion-results.json).
Tutti i 905 sorgenti/configurazioni/generatori/test controllati coincidono fra
checkout di pubblicazione e ambiente di verifica. I log pubblici sono copie
con percorsi locali normalizzati; gli originali restano nel banco locale.

Quattro profili ESP-IDF 5.5.4 compilati; checksum e hash interno validati e
Alert/sampler IRAM/DRAM verificati per board/demo. Immagini e dimensioni in
[current-images.json](evidence/2026-12-16-matrix/current-images.json). Il board fisico
provato misura 1438496 byte, SHA256
f07dad850780fa4e86e8e8b863d3458821eaa8ea15c15760671c57260ed3f103.
Solo bench cambia hash dopo la correzione POSIX; board/demo/usb_echo restano
identici alla prima build della variante. Il trasferimento simulato della vera
immagine board supera tre casi nel runner normale e sanitizzato; non prova OTA
o avvio fisico. I descrittori SDK indicano il checkout di verifica 69c257b-dirty; Flow version
è 0.0.0. Non sono binari ricostruiti dal futuro commit di pubblicazione.
Provenienza sorgenti e revisione separata:
[source-review.json](evidence/2026-12-16-matrix/source-review.json).

## CI e problemi da riprendere

La CI precedente c842ee1, run
[49780347587](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49780347587),
è fallita su Linux: dichiarazione POSIX strtok_r mancante nel banco e funzioni
matematiche non risolte nel runner SIM. Correzioni locali: feature macro POSIX
prima degli header; libm collegata al backend host Linux. Nessuna riscrittura
runtime o nuova dipendenza Application/Middleware. La nuova CI deve confermare
il risultato sul commit pubblicato; non dichiarare accettati i due criteri CI
originali (fra cui binari scaricabili, volutamente non caricati dal workflow).

Ripresa: preservare backup/log e verificare versione installata (diagnostica).
Diagnosticare l'avvio completo, raccogliendo la causa del watchdog Safety e la
provenienza del primo errore; UART0 disponibile solo dopo conferma del cablaggio.
Non cancellare NVS/calibrazione per eliminare i contatori o i sintomi. Prima di
qualsiasi variazione architetturale, presentare un piano e attendere conferma
esplicita secondo AGENTS.md. Il solo riconoscimento opzionale è già approvato.

## Follow-up CI del commit 8245eff

La build Linux ha rilevato un ulteriore warning GCC nel modello BLE:
if e return sulla stessa riga risultavano ambigui a -Werror=misleading-indentation.
Corrette parentesi e impaginazione in test/radio_ble/test_radio_ble.c, senza
cambiare il flusso. Test radio_ble normale e sanitizzato ripetuti.
L'inventario dei 905 file e le suite complete sopra restano il checkpoint
8245eff: il solo file di test successivamente formattato ha una verifica separata
in [ci-ble-format-followup.json](evidence/2026-12-16-matrix/ci-ble-format-followup.json).
La nuova CI va verificata sul commit di follow-up; nessun esito verde dedotto.

## Fixture di topologia e tag della repository

La CI 17c0c25 compila, ma trova tre asserzioni fallite in due gruppi di
topologia. La build community usa il tag v1.0.0, mentre alcune fixture
assumevano major 0. Riprodotto lo stesso errore su macOS con il tag 1.0.0.
Corretti soltanto i peer simulati: quelli compatibili usano il major locale
e quelli incompatibili un major distinto; non cambiano controlli di produzione,
versionamento, aspettative o scadenze. Anche due fixture native analoghe sono
state riprodotte e corrette prima della pubblicazione. Versioni 0 e 1 passano
nei gruppi interessati normali/sanitizzati e concorrenti.
[Revisione e limiti](evidence/2026-12-16-ci-topology/review.json).
Le prove complete precedenti mantengono il proprio checkpoint; non vengono
aggiornati automaticamente i loro hash. La CI completa del fix è da verificare.

## Checkpoint successivo: memoria RMT approvata

La variante per-riga da16KiB è implementata e verificata: [report corrente](RMT_MEMORY_2026-12-16.md). Runtime ora viene creato, Info conferma la variante assente dopo aver drenato il testo iniziale USB. Il firmware completo resta soggetto a watchdog System; non è accettato come stabile. Ripristinata usb_echo e verificata eco10KiB/0.15934s. Non attribuire i vecchi hash immagine alle nuove build. Nessun pool condiviso da24KiB o altro cambio di risorse approvato.
