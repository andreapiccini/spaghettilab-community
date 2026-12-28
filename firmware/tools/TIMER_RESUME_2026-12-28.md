# Ripresa Wi-Fi e timer — checkpoint del28 dicembre2026

> Aggiornamento successivo: [diagnosi completa R53–R59](TIMER_FOCUSED_RESIDUALS_2026-12-28.md). Priorità picchi<10µs, poi media idealmente<5µs. R59 normale scartato; ripristino R50 e nuovo controllo42717campioni/media6,995201/max52µs (avvio incluso). R60 diagnostica identità task in corso: leggere il JSON, non presumere R50 ancora installato. Leggere il JSON corrente per boot/ultimo comando: command1..90 consumati, non riprodurli. Archivio crash29/boot808 da errore della sonda R55 conservato. Nessuna variante diagnostica promossa. I numeri storici sotto restano tali.


Wi-Fi risolto sulla rete2,4GHz `Starlink-WiFi-24ghz`: combinazione SSID/credenziale autorizzata. SDK/HAL inizializzano correttamente, nessuna allocazione fallita. Non serve cambiare firmware, autenticazione, eFuse o priorità Wi-Fi. Credenziali conservate soltanto nei file privati locali, non in Git. Il tentativo con priorità SDK23 non risolveva; ripristinata la priorità3 del riferimento.

## Esiti fisici confrontabili

Stesso pacchetto `phase_score.sbp` SHA256 fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d, stessa scheda,240 MHz, radio Wi-Fi/BLE READY; VM attese1ms con lavoro concorrente continuo. Finestra MCU60 s, avvio/prova iniziale inclusi. Nessun filtro sui picchi. Queste non sono prove di traffico radio+ADC o scrittura Flash.

| Variante | Campioni | Extra medioµs | Extra maxµs | Oltre10µs | Lavoro utile/giri al secondo | CPU aggregata% |
|---|---:|---:|---:|---:|---:|---:|
| R13 controlloA2 |41631|7,000456|40|366|42559,52|88,6604|
| R49 solo timer-daemonCore 0 |41628|6,991856|27|324|42565,49|88,6481|
| R50 aggiunge prefisso cattura |42855|6,984506|23|320|44040,79|88,0370|
| R51 aggiunge prefisso recorder |43427|6,991687|34|388|44882,86|87,9434|
| R52 aggiunge confine manutenzione |43021|6,996490|25|358|44304,43|87,9434|
| Ritorno esattoR50, conferma |42832|6,984474|17|295|43990,37|88,1698|

CPU = media dei due core, topicCPU_LOAD1Hz nelle finestre3..59s, sotto questo specifico lavoro concorrente continuo. NON è la CPU inattiva, né l'occupazione di ciascun core. Tutte le finestre sopra hanno controlli di integrità e pulizia conclusi, nessuna esecuzione anticipata/riavvio/crash rilevato. Non costituiscono qualifica di tutte le funzioni.

R50 totale: **85687misure, media6.984490µs, massimo osservato23µs, 615oltre10µs (0.718%)**. I timer1ms hanno quindi mediamente circa1,006984ms, non7µs totali. Le due finestre confermano il beneficio sul lavoro utile/costoCPU, non un limite garantito23µs. **Il target rigoroso sotto10µs medi E di picco resta APERTO.** Non sommare aritmeticamente i miglioramenti delle varianti.

## Cause accertate e limiti

- R47c associa2.390.794 letture/completamenti senza dati mancanti/race:285 chiamate SDK dirette vengono da`vTaskSwitchContext`. Due picchi36µs attraversano quel percorso; questa misura da sola non prova quale task venga scelto.
- R48c osserva direttamente i TCB prima/dopo lo scheduler: nei campioni separati19/21µs avviene Runtime → `Tmr Svc` → Runtime attraverso la scadenza. Gli intervalli dello scheduler osservati sono circa4,6–5,1µs ciascuno, non tempi esclusivi di CPU. I due massimi globali52/40µs della stessa diagnostica non coincidono con cambi completati nei200µs precedenti: causa distinta.
- R42/R45 collocavano altri ritardi prima dell'ACK, dentro il gruppo cattura/recorder/frequenza, con allarme già segnalato. Non attribuire l'intero intervallo a una sola funzione o alla cache. Le sonde alterano il costo: non mescolare le loro medie con la tabella normale.
- R49 sposta SOLO il servizio timer software FreeRTOS suCore 0, stessa priorità1/stack/coda/callback. Non elimina timer o tick. La latenza dei callback suCore 0 richiede regressione prima del consolidamento.
- R50 usa il controllo originale IDLE/nonriservato/claimatomico per evitare il corpo inattivo delle catture, con prefisso in IRAM. Le richieste acquisiscono claim prima dell'accodamento; lavoro attivo e capacità/frequenze rimangono nel corpo originale. RAM dati statica aggiunta0B, codice/literal/padding selezionati8087/8192B (+60vsR13), stack attivo+32 B, allocazioni degli stack invariate.
- R51/R52 non selezionate: migliorano alcune risorse, ma non il compromesso medio/picco diR50. Sorgenti e risultati conservati nell'evidenza.
- R48 non caricata: il gancio proposto non era presente nella configurazione SDK originale. Command49 non è una misuraR48c: FileExistsError da risultato precedente copiato; evidenza separata, nessun campione inventato/riprodotto.

## Stato esatto e ripresa

Scheda singola UID30962499065124; immagine di banco **R50** SHA256 8e424fba229b526e4d153e9888ba1777cbd89115f29f4c5ce41367df3726104d, ultima verifica avvioSDK e60 s nel ritornoR50. Programma fermato/eliminato, radio OFF,16 righe isolate, crashcounter invariato. OwnerUSB158 mantiene la porta aperta; non aprire un secondo client né riprodurre command1..61. Leggere prima lo stato reale e i ricevuti. Nessun altro dispositivo USB va coinvolto.

Sorgente attivo nella working tree: solo prefisso catturaR50 con opzioni **defaultOFF**; nessuna promozione di preset di produzione/main/tag. L'affinità del timer daemon è soltanto nella configurazione dell'artefatto sperimentale, NON modificata nei default produzione. Per ricostruireR50: applicare la patch e il frammentoLF del suo `source-overlay`, i flag/config esatti di`candidate-build.json`, SDK5.5.4. SDKdelta rispettoR13 limitato a NO_AFFINITY y→n, CPU0 n→y, maschera derivata0x7fffffff→0. Non fidarsi della cache del build condiviso, da verificare tramite manifest: ultima compilazione R59 scartata, non usare la cache condivisa come prova di R50. Le sondeR47/R48 sono disattivate/rimosse dall'albero di codice; overlay storici non sono default nuovi.

Riferimento di rollbackR13: SHA256 4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f, configurazione originale e sorgenti precedenti al prefisso. Non cancellare NVS, eFuse o archivio.

**Prossimo lavoro autorizzato:** attribuire i615 campioni residui>10µs sul R50 attuale, con sonde minime che distinguano IRQ/tick, ingresso al checkpoint, ACK e ripresa VM. Le cause misurate sul vecchio profiloR13 non bastano a spiegare tutti i residuiR50. Documentare prima layout/costo/limiti di una sonda nuova e confrontare60 s; nessuna correzione della cache/IRQ senza evidenza. Mantenere media/CPU/capacità/protezioni; nessun IRQ mascherato, soglie allargate o filtraggio avvio. Prima di promuovereR50, regressione mirata delle catture attive e dei callback/radio toccati: non riaprire altre qualifiche senza una causa. Backlogtarget10µs resta aperto. Nessuna risposta Claude oltre086 rilevata; coordinamento aggiornato in`CODEX_TO_CLAUDE.md`.

Evidenze: `tools/evidence/2026-12-28-wifi-and-timer/`; ciascun manifest lega sorgenti/SDK/immagine/finestra. RicevutiOTA originali conservati senza perdita in`result.full.json.gz`, proiezioni leggibili identificate. File privati non pubblicati. Controllo stile completo:548 C/header/frammenti,70 Python, nessuna violazione; prove funzionali qui esclusivamente sulla scheda.

Gli overlay in Git sono deduplicati: `source-overlay/BASELINE_REFERENCE.json` indica il commit base e gli hash dei file identici omessi. Ricostruzione verificata contro ogni hash del manifest, senza perdere sorgenti. Gli snapshot completi originali restano nel work locale.
