# CPU per core: misure e criterio di valutazione

Il core 0 ospita i servizi di sistema; il core 1 ospita Runtime e i programmi utente. È previsto un carico fisso maggiore sul primo. Il task chiamato `system` è soltanto uno dei servizi del core 0: non rappresenta il suo intero consumo.

## Misure già raccolte sulla scheda

| Immagine e configurazione | Core 0 occupato / libero | Core 1 occupato / libero | Stato |
| --- | --- | --- | --- |
| Privata 0.6.0, progetto Size e SDK Debug | 97,21% / 2,79% | 42,07% / 57,93% | Diagnosi; non adottata come default |
| Privata 0.7.0, progetto e SDK Size | 95,59% / 4,41% | 39,24% / 60,76% | Non qualificata: `task not found` nel servizio watchdog all'avvio OTA sano |

Il messaggio della 0.7.0 è `esp_task_wdt_reset: task not found`: non dimostra un timeout watchdog o un riavvio; il chiamante reale resta da identificare. Il successivo riavvio normale non annulla il fallimento della prima OTA.

Le percentuali sono riferite al singolo core. Sono quattro finestre diagnostiche di circa 10 secondi, senza programma utente, in Safe4, a 240 MHz, con sola USB, senza matrice, radio attiva o peer CAN. Non sono valori per core della baseline 0.0.0/immagine343: quella ha misure aggregate distinte. Non confondere le tre immagini né i diversi assetti.

Fonti: [0.6.0, immagine e metodo](evidence/2026-12-18-core-cpu/size-project-sdk-debug.json), [0.7.0 non qualificata](evidence/2026-12-18-core-cpu/sdk-size-unqualified-diagnostic.json). Le finestre sono ottenute da contatori RTOS/Idle letti con debugger; nessuna API firmware invocata. Le pause diagnostiche della 0.6.0 sono circa 0,34–0,41% per finestra. Non attestano WCET, deadline o funzionamento sotto carico. Dopo la diagnosi sono stati eseguiti normali riavvii SDK; la scheda è stata ripristinata alla baseline343, non alla 0.7.0.

## Dove va il tempo

Sulla 0.6.0 il core 0 comprende: worker I²C circa 30,0%, Safety 26,7%, due task CAN aggregati 23,9%, Comm 9,6%, timer SDK 4,4%, task `system` 1,6%, LED 0,7%, USB 0,5%. Il core 1 è occupato soprattutto da Runtime, che continua a gestire servizi anche senza bytecode utente. Questi contatori attribuiscono tempo ai task: non misurano il costo di ogni funzione né provano un singolo ciclo anomalo.

## Quanto carico è accettabile?

Non esiste una percentuale universale da adottare come requisito. Il carico va giustificato con frequenza, costo CPU, picchi e scadenze dei servizi. Il bilancio originale del [ciclo Safety](../docs/architecture/reference/11_implementazione/contesti_esecuzione.md) prevede circa 250 µs per due letture INA226 ogni millisecondo, meno di 20 µs per le soglie, circa 200 µs per altra richiesta I²C e circa 500 µs di margine. Il tempo del bus **non equivale al tempo CPU**: durante I/O asincrono un task può attendere. I 20 µs equivalgono a meno del 2% di un core per il solo calcolo delle soglie, non per tutta Safety.

Il 97,21% osservato lascia mediamente circa 28 µs liberi per millisecondo sul core 0, senza carichi aggiuntivi. È poco margine; non può essere accettato soltanto perché si tratta del core di sistema. Non dimostra da solo una scadenza mancata: questa richiede misure temporali sotto carico. Analogamente, circa 42% sul core 1 senza programma è costo del firmware di base da ridurre, non lavoro utile del programma utente.

La CPU di Status è la **media dei due core**: per esempio 100% sul core 0 e 0% sul core 1 danno 50% aggregato. Il criterio originale CTX-01/2 resta aggregato sotto il 5%; con core 1 vuoto richiederebbe core 0 sotto il 10%. Non sostituirlo con una nuova soglia implicita. Un diverso bilancio accettabile deve essere motivato da misure e confermato dall'utente, secondo le regole architetturali.

## Come proseguire

Registrare per ciascun confronto immagine/hash, configurazione, modalità, programma, frequenza, servizi e sottoscrizioni. Separare:

1. CPU aggregata senza debugger per 600 secondi più 60 secondi senza Flow;
2. diagnosi per core/task, con layout e simboli dell'ELF esatto;
3. deadline reali, Safety/freschezza, memoria/stack e carico massimo.

Non dedurre le percentuali per core dalla sola media. Non ridurre frequenze, protezioni, capacità o servizi per far scendere il numero. La nuova ottimizzazione delle copie degli slot remoti vuoti è in un ramo di prova separato; nessun beneficio fisico è ancora attestato e il piano distinto a maschere rimane in attesa di conferma. Vedere il [piano di collaudo operativo](COLLAUDO_FUNZIONI.md). Nessun ticket o criterio fisico viene chiuso da questa nota.


## Confronto successivo della candidata0.8.0

La variante locale delle copie vuote non ha dimostrato beneficio:73,4950% sulla baseline contro74,0399% sulla candidata, stessoIdle1/programma vuoto/600s+60s. Non adottata. Diagnosi separata sulla0.8.0:core0circa99,03%,core1circa45,36%; non sono nuovi valori percore della baseline. Snapshot interno23531B liberi, inclusoRTC7788B; PSRAM105412B. Blocco massimo e qualificazione di tutti i carichi restano aperti. [Risultati completi, limiti e stato del ripristino](CPU_EMPTY_SLOT_COPY_2026-12-18.md). I dati delle0.6.0/0.7.0 rimangono storici e distinti.
