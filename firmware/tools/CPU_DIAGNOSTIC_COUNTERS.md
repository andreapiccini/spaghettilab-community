# Diagnostica temporanea CPU, Safety e Power

Piano approvato: [DEC-CPU-DIAGNOSTIC-20261218](../docs/architecture/PROPOSED_CPU_DIAGNOSTIC_COUNTERS.md).
R1 verificata software e misurata sulla scheda, ma respinta dal controllo CPU: +1,279 punti contro il limite1punto. Nessuna riduzione CPU dimostrata. [Rapporto e dati](CPU_PROFILE_BOARD_2026-12-18.md). Codice opzionale con flagOFF; il ramo `firmware/cpu-diagnostic-counters` conserva il checkpoint R1. Non promuovere ON a firmware operativo.

## Compilazione e proprietà

`SBB_DIAG_CPU_PROFILE` è OFF per default. Abilitarlo soltanto in una directory di build separata con `-DSBB_DIAG_CPU_PROFILE=ON`.
La lettura HAL è indipendente da `hal_cpu_load`: un unico chiamante Health/System possiede l'ancora; il primo campione restituisce HAL_BUSY. Con OFF l'API restituisce HAL_NOT_SUPPORTED e non raccoglie contatori.
Safety e Power possiedono e pubblicano i propri contatori; non vengono letti da Comm. Nessun nuovo task, lock, heap o cambio di capacità.
SIM usa un modello uguale per entrambi i core, derivato dal carico impostato: non rappresenta una misura fisica.

## Record e interpretazione

Il formato dei log resta quello esistente, 16 byte little endian `<IHBBii`: timestamp ms, ID, sorgente, livello/boot, due argomenti firmati.
Le finestre durano almeno 2 secondi. Ogni proprietario emette intestazione e dati; le finestre possono intercalarsi. Al massimo 8 record diagnostici complessivi in un secondo.

| ID | Argomento 0 | Argomento 1 |
|---|---|---|
| F070 | sequenza × 4 + proprietario | durata us |
| F071 | timer Safety | completamenti destinati a Power |
| F072 | altri eventi Safety | timeout della coda Safety |
| F073 | coppie V/I riuscite | errori Power |
| F074 | somma durate coppie us | durata massima us |
| F075 | Idle core0 us | Idle core1 us |
| F076 | errore HAL del campionamento | dettaglio |
| F077 | errore di rappresentazione/overflow | dettaglio |

Proprietari: 0=Safety (sorgente4), 1=Power (sorgente5), 2=CPU (sorgente16). Sequenza modulo 2^28. F076/F077 sostituiscono i dati della finestra, mai valori inventati.
I giri Safety sono timer + completamenti Power + altri eventi + timeout; le valutazioni Safety escludono i timeout. I completamenti possono includere configurazione o errore: non equivalgono alle sole coppie V/I riuscite.
Il tempo Power è trascorso fra avvio della coppia e acquisizione della lettura: include attese e preemption, non è tempo CPU né WCET.
Richiede la configurazione SDK esistente `CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER=y`: verificare le unità prima di usare i delta. CPU occupata per core = 100 × (durata − Idle) / durata. Non sostituisce il requisito aggregato originale sotto5%.

## Lettura host e integrità

`python tools/cpu_profile_decode.py records.bin --output profile.json` decodifica record grezzi, senza aprire USB.
Per una raccolta Flow usare un solo client persistente e passare ogni blocco `Log.records` a `Decoder.feed`; conservare gli stessi byte. `Log.lost` è cumulativo nella sessione: conservarlo e passare a `Decoder.lost` soltanto gli incrementi, una volta per perdita. Un valore iniziale positivo è una perdita esplicita precedente alla prima consegna; non ignorarlo nel verbale. Una nuova sessione va separata dalla precedente.
Il decoder controlla sorgenti, sequenze, cambio boot, duplicati, durate e dati mancanti. Intestazione e dati devono appartenere allo stesso proprietario e arrivare entro100ms di timestamp firmware. Non interpola perdite. HAL_BUSY iniziale è un riscaldamento esplicito, non un campione CPU.
`complete=true` indica soltanto integrità dei record ricevuti con tutti i proprietari presenti: non certifica durata della campagna, assenza di errori operativi o overhead accettabile. Queste verifiche appartengono al verbale fisico.

## Prima e dopo la scheda

Conservare configurazione, sorgente, immagine e hash, controlli OFF/ON e budget statico massimo256B; SDK, stack, protezioni, capacità e tempi invariati. Eseguire i quattro profili board/bench/demo/usb_echo e le regressioni richieste dalla guida di contribuzione.
Poi backup privato, confronto baseline/diagnostica 600s più60s senzaFlow, nessun debugger che fermi i core. Registrare CPU, memoria, archivio e stato operativo. Nuovo guasto, dati incoerenti o aumento CPU medio oltre1 punto richiedono interruzione della qualifica e ripristino.
Infine ripristinare l'immagine baseline SHA256 `343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c`, verificarne hash, SDKVALID e continuità. Non promuovere ON a versione operativa permanente.


## Letture a10Hz dal19 dicembre2026

Con DEC-POWER-10HZ le soglie sono valutate solo su nuovi campioni. Gli eventi F071/F072 contano i risvegli e le chiamate a `safety_supervisor_round`, comprese manutenzione e richieste; non contano le sole valutazioni delle soglie. Il decoder espone `safety_round_calls`; il vecchio campo JSON `safety_evaluations` resta come alias compatibile di queste chiamate, non come contatore di campioni nuovi. Le esportazioni storiche restano immutate e riferite al loro sorgente. La R1 non qualificata non diventa una misura ufficiale della produzione; la distinta proposta diagnostica R2 resta non approvata. Vedere [contratti e verifiche10Hz](POWER_10HZ_VALIDATION.md).


## Procedura rapida per ottimizzazione —19 dicembre2026

L’utente richiede60s per versione, riscaldamento dichiarato separatamente. Riusare il riferimento a parità di banco/config/carico e osservatore, caricare un solo candidato, verificare finestre integre/reset/errori e confrontare entrambi i core, task e RAM. Tenere l’osservatoreON durante la sessione eOFF alla fine; non ripetere backup/readback/suite complete a ogni tentativo. Riletture finali conservano la prova delle immagini, evitando resetSDK intermedi quando possibile. Un minuto è screening: non qualifica soak, picchi peggiori, tutti i servizi o rete multi-scheda.

Core occupato =100×(tempo osservato−delta del contatoreIdle)/tempo osservato; task occupato =100×delta del suo contatoreRuntime/tempo osservato. Sono contatoriFreeRTOS della scheda, non stime da trafficoCAN o durata di un testPC. Interrupt/kernel possono influire sull’attribuzione e le finestre devono essere coerenti; task assente resta assente. [Primo esperimento e dati](CORE0_DISCOVERY_BOARD_2026-12-19.md).
