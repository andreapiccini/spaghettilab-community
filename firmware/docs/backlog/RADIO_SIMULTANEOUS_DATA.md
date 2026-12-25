## Esito MEAS-RAD-DMA del 25 dicembre

La variante selezionata usa il prestito disgiunto dell'arena esistente, copie a blocchi e PSRAM 80 MHz; non richiede un nuovo pool interno. Catture immediate/limiti/trigger e ora combinata sul R19 superati, senza ridurre buffer o frequenze. Preservare il limite di ammissione e il rifiuto esplicito quando arena + DMA non entrano; non promettere la finestra massima in ogni combinazione radio. Segnale elettrico noto ancora da provare. Le associazioni Wi-Fi già armate hanno anche un errore di rete conservato: non è una qualifica 20/20. [Stato, numeri e criteri aperti](../../tools/RESUME_2026-12-25.md).

Questo esito riguarda la coesistenza dei driver con **un controllore Flow**, richiesta dall'utente. Non implementa due sessioni simultanee, non modifica autenticazione/autorità e non chiude RAD-CONC-01.

> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.

> **MEAS-RAD-DMA aggiornato24dicembre:** [prestitoarena e collaudo](../../tools/DIGITAL_PSRAM_2026-12-24.md) risolve il caso digitale15000campioni con entrambe radioREADY;1MHz verificato nello screening. Massimafinestra con due radio, segnale noto e negativi restano aperti. CollegamentoFlowunico confermato dall’utente. Il vecchio budget32256B interni sotto riguarda il percorso originale, non la variante in prestito.

# RAD-CONC-01 — dati Wi-Fi e Bluetooth contemporanei

> Aggiornamento24dicembre: Andrea accetta **un solo collegamento Flow**. Il trafficoFlow simultaneo resta un'eventuale estensione futura e non è l'obiettivo della sessione corrente. Priorità alla cattura digitale con due driver radio accesi; [indagine e piano workspacePSRAM](../architecture/PROPOSED_DIGITAL_CAPTURE_PSRAM_WORKSPACE_2026-12-24.md), da approvare. Nessun firmware modificato.


Stato: **esigenza registrata il 24 dicembre 2026, architettura da concordare, non implementato**. Raccordo RAD-02/03/04,COM-05,D76 e profiliFW-PROF. Estensione separata dai 106 ticket/256 criteri originari; non altera retroattivamente il requisito di controllo unico.

## Già supportato e limite attuale

Entrambe le radio READY; datiTCP+ADC e datiGATT+ADC con altra radio accesa verificati separatamente sul682e. `middleware/flow_channel/radio_flow.c::available_owner` ammette solo il canale proprietario, `packet` e il percorsoCONNECTED chiudono l'altro. Una seconda sessioneFlow di controllo non è una prova simultanea ammessa dall'architettura attuale. I byte non autorizzati non devono essere accettati come carico fittizio per attestare la funzione.

## Contratto da decidere prima del codice

Definire l'uso richiesto: stesso controllore logico su due trasporti; un controllore con osservatore secondario in sola lettura; oppure canali dati dell'applicazione utente distinti dal controlloFlow. Le tre opzioni hanno contratti diversi: non sostituire automaticamente l'una all'altra. Chiarire acquisizioni condivise, instradamento/riferimenti delle risposte, sottoscrizioni per collegamento, autorità e priorità USB/cluster, disconnessione/rientro e compatibilità di protocollo/versioni.

Conservare autenticazione e sessioni per trasporto, isolamento delle risposte, autorità unica per le mutazioni salvo nuovo piano esplicito, regole cluster/permessi e comportamento dei client esistenti. Niente disattivazione temporanea di `available_owner`, watchdog, limiti o firme per far passare il test. Memoria/code/contesti e proprietà devono avere budget dichiarati; gli 8 owner persistenti attuali sono tutti occupati. Le informazioni pubbliche di negoziazione devono distinguere supporto simultaneo e semplice coesistenza dei driver.

## Accettazione dopo approvazione del piano

- Due percorsi dati realmente attivi sul medesimo dispositivo, correlazione corretta e nessuna contaminazione di sessioni/duplicati/risposte; flussi e ruolo del controllore concordati esplicitamente.
- Rifiuto deterministico delle operazioni fuori ruolo; priorità e rientroUSB, disconnessione di una radio e controllo dell'altra senza reset/deploy/Start automatici o perdita delle risorse.
- Screening fisico 60 s con traffico su entrambi e tre acquisizioni ADC, misure RAM interna/DMA e PSRAM più minimo/blocco massimo quando disponibili; nessuna soglia/stack/capacità ridotta per promuoverlo. Poi stress e regressioni pertinenti.
- Compatibilità client/protocollo e nuovi contratti documentati, approvazione architetturale prima di implementare. Nessuna promessa di budget universale dai singoli minimi osservati.

## MEAS-RAD-DMA — cattura digitale con due radio

Punto risorse separato ancora aperto: ring digitale 8×4032 B = 32256 B interni DMA più overhead, contro circa 16 KiB ordinari residui con due radio. Recupero cache 4992 B già provato ma insufficiente. Analizzare collocazioni e durata delle allocazioni, possibilità di condivisione senza sovrapposizioni e reale supporto periferica/SDK prima di proporre altro PSRAM; non presumere che il DMA accetti tutti i buffer esterni. Nessun taglio di buffer/frequenze o perdita di prestazioni adottato senza discutere l'impatto. Raccordare ai profili risorse e rispettare capacità del digitale, cleanup transazionale, watchdog e sicurezza. Accettazione: vero carico digitale/radio su scheda, dati completi/nessun overrun, margini, errore d'ammissione pulito quando il caso non entra. Piano e approvazione necessari, nessun cambiamento firmware in questa campagna.

[Rapporto e numeri](../../tools/BLE_ADC_COEXISTENCE_2026-12-24.md).
