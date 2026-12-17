# Attribuzione CPU —17 dicembre2026

Il requisito comune sotto5% resta aperto. Il collaudo funzionale senza debugger del completo1439744B/SHA343f6ff3 rileva68–74% sui301 campioni; programma fermo, righe isolate, scheda solo USB e senza matrice. Non sono stati abbassati o ricalibrati i valori per far rientrare il requisito.

Dopo il ripristino OTA sono state raccolte tre istantanee RTOS separate, senza chiamare funzioni del firmware o scrivere i suoi dati. Simboli e layout sono ricavati dal nuovo ELF;16 task ritrovati, contatori32bit con ESP_TIMER come base temporale. Nel codice `hal_cpu_load` la quota idle comprende i due core e il denominatore è due volte il tempo: questa lettura non trova un semplice errore di unità o un solo core dimenticato.

[Contatori e limiti della raccolta](evidence/2026-12-17-fw-readback-mmap/cpu-attribution.json). Le due finestre diagnostiche sono circa2.125s; pause dell’osservatore66.8–78.9ms, più eventuale costo degli stub. Sono attribuzioni orientative: pause/stub possono essere addebitati ai task correnti. Non sono misure di WCET o prove di latenza del firmware senza debugger.

| Gruppo | Quota indicativa dei due core nelle finestre |
|---|---:|
| Runtime |22.1–24.8%|
| worker I²C0 |17.3–20.2%|
| Safety |14.9%|
| due task chiamati `can`, aggregati |7.3–10.0%|
| Comm |3.4%|
| esp_timer |2.2%|
| System |0.8–0.9%|
| LED |0.4–0.5%|

La sola etichetta `can` non distingue il contesto applicativo dal worker backend. Il carico osservato non è concentrato nel rendering LED. Le attese di Runtime e i giri dei servizi vanno analizzati nelle rispettive responsabilità, senza saltare completamenti, scadenze, monitoraggi o heartbeat per ottenere un numero inferiore.

Nessuna variazione al codice, ai contesti o ai limiti è stata applicata per questa indagine. Se una soluzione modifica architettura, ownership, risorse, priorità o intervalli, occorre un piano concreto approvato prima dell’implementazione. Una correzione locale deve comunque preservare tutti i casi esistenti ed essere verificata sul nuovo completo. Il normale avvio SDK e il controllo finale senza debugger seguono questa raccolta nella campagna OTA.
