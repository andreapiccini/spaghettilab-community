---
aggiornato: 2026-12-23
stato: requisito_raccolto_implementazione_futura
---

# FLOW-PROF — profili di risorse del progetto

**F77, richiesta Andrea23dicembre2026.** Alla creazione di un progetto poter scegliere senza radio, solo Wi-Fi, solo Bluetooth oppure Wi-Fi e Bluetooth, per destinare memoria al programma utente e ad altre funzioni, per esempio display. Funzione futura da implementare in Flow **e** firmware; questa registrazione non approva un nuovo contratto né una riduzione dei limiti esistenti. Non blocca il consolidamento corrente della v1; milestone da concordare.

## Perimetro e riscontro

Non confondere questo profilo di **risorse** con F76/classi periferica HID/USB, profilo di catalogo o ruolo host/peripheral. Il profilo descrive le funzioni abilitate e il loro budget; non inventa hardware, capacità SDK, collegamenti o permessi. Raccordo con [[profilo_capacita_disponibilita]], [[compilazione_risorse_diagnostica]], [[riconnessione_programma_progetto]], [[profili_periferica_accesso_flow]] e [[FLOW-TIME-01_qualita_temporale_timer]].

Sul firmware checkpointc430967 esistono RadioControl con start Wi-Fi/BLE, stop e stato; inizializzazione differita, deinit SDK e alcune risorse conservate fino al reboot. Non esiste un profilo risorse versionato di progetto con budget negoziato/applied. Spegnere la radio non garantisce di recuperare tutta la memoria. I profili/valutazioni descritti nell'architettura Flow non sono già implementati nel nuovo Flow. Verifica statica23dicembre, nessun test hardware nuovo.

## FLOW-PROF-01 — selezione e persistenza nel progetto

**Contratto:** scelta iniziale dei quattro profili; modificabile dalle impostazioni. Salvare identificativo/versione del profilo desiderato e requisiti espliciti del progetto, inclusi quelli derivati dai blocchi/driver. In progetto distribuito, specificare quali Backbone richiedono quali radio: il profilo della scheda di accesso non si propaga automaticamente al cluster.

**Accettazione:** salvataggio/riapertura/esportazione preservano la scelta; aggiungere un blocco Wi-Fi a progetto senza Wi-Fi produce conflitto motivato, non attiva la radio né cambia profilo automaticamente. Stesso comportamento per driver/display che richiedono memoria o periferiche. Default dei nuovi progetti da concordare; progetto legacy senza profilo conserva il comportamento precedente e rimane esplicitamente legacy, senza attribuirgli nuovi budget.

## FLOW-PROF-02 — Planner, budget e disponibilità

**Contratto:** Planner e Board Manager distinguono profilo desiderato, validato e realmente applicato, per UID e generazione. Mostrare una sintesi comprensibile: radio disponibili, risorse utilizzabili e incompatibilità pertinenti. Dettagli esperti separano RAM interna, DMA e PSRAM; totale libero, blocco contiguo e picco transitorio non sono intercambiabili. Non sommare pool sovrapposti o usare una percentuale globale come capacità utente garantita.

La memoria risparmiata deve diventare riutilizzabile secondo il budget effettivamente offerto dal firmware: VM, buffer/display e driver hanno requisiti diversi. PSRAM libera non sostituisce automaticamente DMA interna e non aumenta automaticamente il limite VM. Nessuna promessa di KiB fissi finché ogni profilo non è misurato e qualificato.

**Accettazione:** progetto offline valutato contro profilo dichiarato; su scheda incompatibile esito esplicito, non falsa disponibilità. Un progetto che supera il budget viene diagnosticato prima del deploy, poi rivalidato dal firmware. Avvio/connessione radio, verifica programma, display e acquisizioni concorrenti inclusi nei picchi, non soltanto idle. Numeri di banco distinti da limiti garantiti; UX degli avvisi temporali raccordata a FLOW-TIME-01.

## FLOW-PROF-03 — applicazione, cambio e riconnessione

**Contratto:** richiesta di applicazione esplicita, subordinata al controllo del cluster e ai permessi; risposta correlata con esito, identità/versione e generazione applicata. Il firmware decide se basta una transizione o serve Stop/riavvio; Flow lo presenta **prima** dell'operazione e attende il consenso necessario. Nessun aggiornamento firmware, reset, Stop/Start VM o perdita di trasporto automatici causati dalla semplice scelta nel nuovo progetto o dalla riconnessione.

Cambio che disabilita il trasporto in uso richiede percorso di gestione/recupero valido e piano confermato; integrazione con F76 prima di selezionare un meccanismo. Nessun effetto su chiavi/associazioni per il solo cambio di budget. Sessioni vecchie e letture parziali non diventano stato applicato. Alla riconnessione confrontare profilo effettivo, generazione, programma e configurazione e riattivare solo osservazioni compatibili. Se non supportato/unknown, diagnostica esplicita e gestione legacy, senza simulare la funzionalità.

**Accettazione:** matrice4profili; cambio con VM ferma/in esecuzione, dispositivo/display attivo, acquisizione in corso, radio di gestione in uso; memoria insufficiente, perdita collegamento, riavvio a metà transizione e risposta obsoleta. Nessuna configurazione parzialmente applicata attestata come valida. Reconnessione invariata o profilo cambiato rilevata senza deploy/Start impliciti; profili diversi nei membri del cluster e firmware legacy verificati.

## Decisioni condivise prima dell'implementazione

- Profilo runtime unico, applicazione al reboot, varianti firmware precompilate o combinazione: confrontare benefici reali, picchi, frammentazione e recupero; nessuna scelta già approvata. Preferire una soluzione gestibile senza riflash implicito.
- Quali riserve sono elastiche, quali capacità restano minime garantite, come esporre budget VM/driver/display senza trasferire di nascosto memoria da funzioni abilitate; formule e margini da misurare.
- Contratto versionato, identificativi, default/legacy, persistenza, transazione/rollback, riavvio necessario e granularità per scheda/cluster.
- Regole per cambio mentre una funzione o il canale di gestione usa le risorse; coordinamento con F76 e recupero sempre documentato.

La scelta di un profilo è una rinuncia **esplicita e reversibile** alle radio escluse per quel progetto, non rimozione generale delle funzioni del prodotto. Le funzioni abilitate conservano requisiti e protezioni. Non variare arbitrariamente capacità, rate, precisione, stack, timeout o sicurezza per far entrare un profilo. Approfondimento architetturale e piano da approvare prima del codice.

## Raccordo firmware

Ticket gemelli FW-PROF-01..04 in `firmware/docs/backlog/RESOURCE_PROFILES.md`. Una copia di questa nota è conservata nel repository firmware in `docs/architecture/flow/PROJECT_RESOURCE_PROFILES_2026-12-23.md` con provenienza/hash. Non è stato modificato il codice Flow o il firmware, né caricato un nuovo binario.
