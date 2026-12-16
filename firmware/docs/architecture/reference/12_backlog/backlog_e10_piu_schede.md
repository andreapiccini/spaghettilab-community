---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-14
tags: [backlog, firmware, implementazione, epic/e10]
---

# 12.11 · Backlog · E10 Più schede (CAN)

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e9_debug]] · Avanti: [[backlog_e11_aggiornamento_firmware]]

> **Milestone:** temperatura sulla scheda A accende un LED sulla scheda B.

**Prima di questo epic:** [[backlog_e6_io_dispositivi|E6 Accesso I/O e dispositivi]] · [[backlog_e8_sistema|E8 Sistema]]. Ticket: 10 · punti: 29.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 89 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · Avviare Cyphal con identità e presenza | story | alta | 5 | HAL-09 · SET-01 |
| 90 | [[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN\|CAN-02]] · Pubblicare i segnali su CAN | story | alta | 3 | CAN-01 · BUS-02 |
| 91 | [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]] · Ricevere i segnali da altre schede | story | alta | 3 | CAN-02 · BUS-05 |
| 92 | [[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede\|TOP-01]] · Tenere l'elenco delle schede | story | alta | 2 | CAN-01 |
| 93 | [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] · Applicare e salvare la topologia | story | alta | 3 | TOP-01 · DEV-01 · SET-01 |
| 94 | [[backlog_e10_piu_schede#TOP-03 · Confrontare topologia e rete reale\|TOP-03]] · Confrontare topologia e rete reale | story | media | 2 | TOP-02 |
| 95 | [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] · Usare dispositivi su altre schede | story | alta | 3 | TOP-02 · CAN-03 · DEV-02 |
| 96 | [[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda\|CAN-04]] · Inoltrare i messaggi di Flow a un'altra scheda | story | media | 3 | CAN-01 · COM-04 |
| 97 | [[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede\|PWR-02]] · Dividere la corrente tra più schede | story | media | 3 | CAN-01 · SAF-03 |
| 98 | [[backlog_e10_piu_schede#CAN-05 · Provare l'esempio temperatura su A, LED su B\|CAN-05]] · Provare l'esempio temperatura su A, LED su B | task | alta | 2 | DEV-04 · DRV-01 |

## Dipendenze

```mermaid
flowchart LR
    CAN_01["CAN-01"]
    CAN_02["CAN-02"]
    CAN_03["CAN-03"]
    TOP_01["TOP-01"]
    TOP_02["TOP-02"]
    TOP_03["TOP-03"]
    DEV_04["DEV-04"]
    CAN_04["CAN-04"]
    PWR_02["PWR-02"]
    CAN_05["CAN-05"]
    HAL_09 --> CAN_01
    SET_01 --> CAN_01
    CAN_01 --> CAN_02
    BUS_02 --> CAN_02
    CAN_02 --> CAN_03
    BUS_05 --> CAN_03
    CAN_01 --> TOP_01
    TOP_01 --> TOP_02
    DEV_01 --> TOP_02
    SET_01 --> TOP_02
    TOP_02 --> TOP_03
    TOP_02 --> DEV_04
    CAN_03 --> DEV_04
    DEV_02 --> DEV_04
    CAN_01 --> CAN_04
    COM_04 --> CAN_04
    CAN_01 --> PWR_02
    SAF_03 --> PWR_02
    DEV_04 --> CAN_05
    DRV_01 --> CAN_05
    BUS_02["BUS-02"]:::fuori
    BUS_05["BUS-05"]:::fuori
    COM_04["COM-04"]:::fuori
    DEV_01["DEV-01"]:::fuori
    DEV_02["DEV-02"]:::fuori
    DRV_01["DRV-01"]:::fuori
    HAL_09["HAL-09"]:::fuori
    SAF_03["SAF-03"]:::fuori
    SET_01["SET-01"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## CAN-01 · Avviare Cyphal con identità e presenza

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 5 | [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] | [[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN\|CAN-02]] · [[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede\|TOP-01]] · [[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda\|CAN-04]] · [[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede\|PWR-02]] · [[backlog_e11_aggiornamento_firmware#FW-04 · Aggiornarsi via CAN dalla scheda destinataria\|FW-04]] |

**Obiettivo.** Ogni scheda ha un numero di nodo (assegnato in automatico e salvato), manda la presenza ogni secondo e riconosce le altre.

**Da leggere prima.** [[dati_3_protocollo_can#Identità]] · [[dati_3_protocollo_can#Bus]] · [[dati_3_protocollo_can#Regole]] · [[interno_4_ponte_can#Presenza]] · [[standard_scheda]] · [[dati_10_campi_messaggi#CAN]] · [[scelte_implementazione#Micro e librerie]]

**Dove.** `middleware/can_bridge`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/libcanard/` · `lib/o1heap/` | i sorgenti delle due librerie (versioni di [[dati_10_campi_messaggi#CAN]]) come moduli `lib`, con `sbb_module()` |
| `lib/public_regulated_data_types/` | sottomodulo git con i tipi DSDL standard (`uavcan.*`) |
| `definitions/dsdl/spaghetti/` | i tipi nostri in DSDL: `Value.1.0.dsdl`, `Event.1.0.dsdl`, `PowerQuota.1.0.dsdl` (messaggi), `200.Tunnel.1.0.dsdl`, `201.DeviceCommand.1.0.dsdl` (servizi), con i campi di [[dati_10_campi_messaggi#CAN]] |
| `tools/gen/gen_definitions.py` | in più lancia `nnvg` (pacchetto Python `nunavut`) con `--target-language c --generate-support always` sui tipi `uavcan` usati e su `spaghetti`, uscita in `lib/generated/dsdl/` (funzioni `..._serialize_` e `..._deserialize_` già pronte) |
| `middleware/can_bridge/include/can_bridge.h` | `typedef void (*CanHandler)(uint8_t source_node, const uint8_t *payload, uint16_t len, uint8_t transfer_id);` · `ErrorCode can_bridge_init(HalQueue *can_queue);` · `ErrorCode can_bridge_on_frame(const CanFrame *frame);` · `ErrorCode can_bridge_round(void);` · `ErrorCode can_bridge_publish(uint16_t subject, uint8_t priority, const uint8_t *payload, uint16_t len);` · `ErrorCode can_bridge_subscribe(uint16_t subject, uint16_t extent, CanHandler handler);` · `ErrorCode can_bridge_request(uint8_t node, uint16_t service, uint8_t priority, const uint8_t *payload, uint16_t len, uint32_t timeout_ms, CanHandler on_reply);` · `ErrorCode can_bridge_serve(uint16_t service, uint16_t extent, CanHandler on_request);` · `ErrorCode can_bridge_respond(uint8_t node, uint16_t service, uint8_t transfer_id, const uint8_t *payload, uint16_t len);` · `ErrorCode can_bridge_node_id(uint8_t *node);` |
| `middleware/can_bridge/can_bridge.c` | istanza di libcanard con memoria o1heap da 16 KB (`hal_big_alloc` all'init); `can_bridge_on_frame` dà il frame a libcanard e chiama il gestore iscritto quando un trasferimento è completo; `can_bridge_round` svuota la coda di trasmissione con `hal_can_send` (coda della HAL piena → riprova al giro dopo), invia la presenza ogni 1 s, scade le richieste senza risposta. Numero di nodo: chiave `0x0040`; `0xFF` → la regola di [[dati_10_campi_messaggi#CAN]] (CRC-32 dell'id unico) o pnp; conflitto → successivo libero, `CAN_NODE_CONFLICT` nel log. Servizio `GetInfo` (430) risposto qui |
| `app/entry/contexts.c` | `round_can`: `hal_queue_receive(queue_can, &frame, 1000)`, se arrivato `can_bridge_on_frame`; poi `can_bridge_round()` |
| `middleware/can_bridge/CMakeLists.txt` | `REQUIRES common generated libcanard o1heap comm platform_services system internal_bus diagnostics settings checksum` |
| `test/can_bridge/test_can_bridge.c` | due istanze non si possono avere nello stesso processo: il test fa da "altra scheda" mandando frame costruiti a mano con `sim_can_inject` e leggendo con `sim_can_take` |

**Strutture.**
- Messaggi CAN: [[dati_3_protocollo_can#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| presenza | — | messaggio ogni 1 s con stato, modalità, versione topologia | `CAN_*` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Avvio"]) --> B{"Numero di nodo salvato?"}
    B -- no --> C["Assegnazione automatica"] --> D["Salva"]
    B -- sì --> E
    D --> E["Presenza ogni 1 s"]
```

**Passi suggeriti.**
1. Librerie, sottomodulo DSDL, tipi `spaghetti` e generazione con `nnvg`.
2. Istanza di libcanard con o1heap; ricezione e trasmissione collegate a `round_can`.
3. Numero di nodo (salvato, calcolato, conflitto).
4. Presenza ogni secondo e risposta a `GetInfo`.
5. Banco con due schede.

**Valori.** D46 (500 kbit/s) · D42 (versione di topologia nella presenza).

**Non fare.** Topic ([[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN|CAN-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| due schede nuove | accensione | numeri di nodo diversi, salvati |
| due schede | 10 s | ognuna vede l'altra |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## CAN-02 · Pubblicare i segnali su CAN

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 3 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] | [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]] |

**Obiettivo.** I segnali con iscritti su altre schede escono su CAN come `Value` o `Event`, con priorità e limite di frequenza.

**Da leggere prima.** [[interno_4_ponte_can#Uscita]] · [[segnali_3_ponte_can#Corrispondenza segnale ↔ canale CAN]] · [[segnali_3_ponte_can#Uscita]] · [[dati_3_protocollo_can#Priorità]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/can_bridge`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/internal_bus/include/internal_bus.h` | `ErrorCode internal_bus_set_sharing(uint16_t network, TopicRole role, uint16_t can_channel);` · `typedef void (*RemoteHook)(uint8_t local, const Topic *topic);` · `ErrorCode internal_bus_set_remote_hook(RemoteHook hook);` (chiamato da `publish` solo per i topic `PUBLISHED`) |
| `middleware/can_bridge/can_bridge.c` | il gancio: limite di 100 Hz per topic (ora dell'ultimo invio), poi `Value` (7 B: valore, qualità, ora ms) o `Event` (topic evento o `BYTES`) serializzato con le funzioni generate, `can_bridge_publish(1000 + can_channel, priorità, …)` con priorità 2 per `Event`, 3 se `period_ms` ≤ 100, altrimenti 4. Coda di trasmissione piena → `CAN_QUEUE_FULL` nel log |
| `test/can_bridge/test_can_bridge.c` | topic senza ruolo → nessun frame; topic a 1 kHz per 1 s simulato → 100 trasferimenti |

**Strutture.**
- Campi `role`, `can_channel` di `Topic`: [[dati_5_strutture_interne#Topic del bus interno]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `forward_topic` | topic | — | `CAN_QUEUE_FULL` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Topic con ruolo pubblicato"]) --> B["Canale CAN = numero di rete"] --> C["Codifica Value o Event"] --> D{"Coda piena?"}
    D -- sì --> E{"Priorità alta?"}
    E -- sì --> F["Togli il meno importante"] --> G
    E -- no --> L["Persi +1"]
    D -- no --> G["In coda"] --> H(["HAL CAN"])
```

**Passi suggeriti.**
1. `internal_bus_set_sharing` e gancio dei topic pubblicati.
2. Limite di 100 Hz.
3. Serializzazione e priorità.

**Valori.** D25 (canale assegnato da Flow) · D30 (100 Hz) · D34 (10 ms per la priorità alta).

**Non fare.** Ingresso ([[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede|CAN-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| topic senza iscritti remoti | publish | niente su CAN |
| topic a 1 kHz | 1 s | 100 frame |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## CAN-03 · Ricevere i segnali da altre schede

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 3 | [[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN\|CAN-02]] · [[backlog_e2_bus_interno#BUS-05 · Calcolare la qualità dei valori\|BUS-05]] | [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] |

**Obiettivo.** I `Value` e `Event` di canali ricevuti diventano publish sul bus interno con ruolo ricevuto; se la scheda sparisce la qualità diventa non raggiungibile.

**Da leggere prima.** [[interno_4_ponte_can#Ingresso]] · [[segnali_3_ponte_can#Ingresso]] · [[segnali_3_ponte_can#Niente eco, niente giri]] · [[segnali_3_ponte_can#Scheda sparita]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/can_bridge`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/can_bridge/can_bridge.c` | tabella canale → numero di rete (riempita da `internal_bus_set_sharing` con ruolo `RECEIVED`, tramite una funzione `can_bridge_listen(can_channel, network)` che fa `can_bridge_subscribe(1000 + canale, …)`); all'arrivo: deserializza, `internal_bus_publish` con proprietario `OWNER_CAN` (il ruolo `RECEIVED` evita che torni su CAN). Presenza di ogni nodo con l'ora; un nodo senza presenza da 3 s → `internal_bus_set_source_lost(indice della scheda)` |
| `middleware/can_bridge/include/can_bridge.h` | `ErrorCode can_bridge_listen(uint16_t can_channel, uint16_t network);` · `ErrorCode can_bridge_forget_all(void);` |
| `test/can_bridge/test_can_bridge.c` | `Value` iniettato → `internal_bus_read` dà il valore; 3 s senza presenza → `UNREACHABLE` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| ingresso | frame | publish, ruolo ricevuto | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Frame"]) --> B{"Tipo"}
    B -- "Value o Event" --> C{"Canale ricevuto qui?"}
    C -- no --> X(["Ignora"])
    C -- sì --> D["Decodifica"] --> E(["publish, ruolo ricevuto, niente eco"])
    B -- Presenza --> F(["TOP-01"])
    B -- Tunnel --> G(["CAN-04"])
```

**Passi suggeriti.**
1. Tabella canale → topic e iscrizioni.
2. Publish dei valori ricevuti senza eco.
3. Scheda sparita.

**Valori.** D35 (sparita dopo 3 s).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| scheda A pubblica temperatura | B iscritta | B legge il valore |
| A spenta | 3 s | qualità non raggiungibile su B |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## TOP-01 · Tenere l'elenco delle schede

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 2 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] | [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] |

**Obiettivo.** La scheda tiene l'elenco delle schede presenti con versioni e stato; segnala schede nuove e sparite.

**Da leggere prima.** [[interno_12_scoperta_topologia#Elenco delle schede]] · [[interno_4_ponte_can#Presenza]]

**Dove.** `middleware/topology_discovery`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/common/include/sbb_types.h` | `RemoteBoardState` con i valori di [[macchine_a_stati]] |
| `middleware/topology_discovery/include/topology_discovery.h` | `RemoteBoard` come in [[dati_5_strutture_interne#Scheda remota]] · `ErrorCode topology_discovery_init(void);` · `ErrorCode topology_discovery_round(void);` · `ErrorCode topology_discovery_list(const RemoteBoard **boards, uint8_t *count);` |
| `middleware/topology_discovery/topology_discovery.c` | `RemoteBoard boards[32]`; iscritto alla presenza (7509) con `can_bridge_subscribe`: nodo nuovo → voce + `can_bridge_request` di `GetInfo` per le versioni; ogni presenza aggiorna `last_seen_us`; in `round` (1 s) un nodo fermo da 3 s → stato sparito, evento `0x000A`. Gestore `Boards` → `BoardList` (con `flow_channel_register`) |
| `app/entry/contexts.c` | `topology_discovery_round()` in `round_can` |
| `middleware/topology_discovery/CMakeLists.txt` | `REQUIRES common generated can_bridge internal_bus flow_channel device_registry storage settings` |
| `test/topology_discovery/test_topology_discovery.c` | presenze iniettate con `sim_can_inject` |

**Strutture.**
- `RemoteBoardState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `list_boards` | — | elenco | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Presenza"]) --> B{"Scheda nota?"}
    B -- no --> C["Aggiungi"] --> D["Evento scheda nuova"]
    B -- sì --> E["Aggiorna ultimo contatto"]
    F(["Silenzio oltre 3 s"]) --> G["Sparita"] --> H["Evento"]
```

**Passi suggeriti.**
1. Elenco e iscrizione alla presenza.
2. `GetInfo` per ogni nodo nuovo.
3. Scheda sparita e `BoardList`.

**Valori.** D35.

**Non fare.** Confronto con la topologia ([[backlog_e10_piu_schede#TOP-03 · Confrontare topologia e rete reale|TOP-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 schede | `Boards` | `BoardList` con 3 righe |
| una spenta | 3 s | evento scheda sparita |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## TOP-02 · Applicare e salvare la topologia

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 3 | [[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede\|TOP-01]] · [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] | [[backlog_e10_piu_schede#TOP-03 · Confrontare topologia e rete reale\|TOP-03]] · [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] |

**Obiettivo.** Flow manda la topologia; la scheda la salva, assegna i ruoli ai topic condivisi e ricostruisce il registro.

**Da leggere prima.** [[registro_2_topologia#Cosa contiene]] · [[registro_2_topologia#Applicazione]] · [[interno_12_scoperta_topologia#Assegnazione dei canali]] · [[dati_10_campi_messaggi#Messaggi]] (`Topology` 21) · [[scelte_implementazione#Memoria persistente (flash 4 MB)]]

**Dove.** `middleware/topology_discovery`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/topology_discovery/include/topology_discovery.h` | `ErrorCode topology_discovery_apply(const sbb_Topology *topology);` · `ErrorCode topology_discovery_load_saved(void);` |
| `middleware/topology_discovery/topology_discovery.c` | gestore `Topology`: codifica il messaggio così com'è e lo salva nella partizione `topology` (`hal_storage_erase` + `hal_storage_write`: lunghezza u32 + byte); poi `apply`: `can_bridge_forget_all`; per ogni `shared`: se `owner_board` = questa → `internal_bus_set_sharing(network, PUBLISHED, can_channel)`; se questa è tra i `subscribers` → `RECEIVED` + `can_bridge_listen`; poi `device_registry_build` con i `devices` tradotti in `DeviceDescription`. All'avvio `topology_discovery_load_saved` rilegge e riapplica. L'ordine topologia → impostazioni → pacchetto lo rispetta Flow; la scheda rifiuta un pacchetto che usa un dispositivo assente dalla topologia (`DEV_UNKNOWN`) |
| `test/topology_discovery/test_topology_discovery.c` | topologia di prova con temperatura su A e LED su B (il test fa una volta da A e una da B cambiando `hal_unique_id` simulato) |

**Strutture.**
- Messaggio `Topology`: [[dati_2_protocollo_flow#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `apply_topology` | topologia | differenze | `CAN_TOPOLOGY_MISMATCH` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Topology"]) --> B["Salva"] --> C["Per ogni topic condiviso"] --> D{"Lo produco?"}
    D -- sì --> E["Ruolo pubblicato"]
    D -- no --> F{"Ho iscritti?"}
    F -- sì --> G["Ruolo ricevuto"]
    E & G --> H(["Registro: build"])
```

**Passi suggeriti.**
1. Salvataggio e rilettura della topologia.
2. Ruoli e canali dei topic condivisi.
3. Ricostruzione del registro.
4. Test con riavvio simulato.

**Valori.** D40 · D41 · D43.

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| topologia con temperatura su A e LED su B | applicazione | A: pubblicato; B: ricevuto |
| riavvio | accensione | topologia ancora presente |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

### Stato software TOP-02 · 14/12/2026

Implementazione e verifiche software completate nel firmware: messaggio 21,
trasferimento completo 63 e CLI, salvataggio a due banchi, barriera Runtime,
ripristino al riavvio, ruoli dopo dichiarazione topic e identità confermata.
La codifica persistente compatta sostituisce la proposta lunghezza più protobuf;
vedi [[dati_4_salvataggio]]. Riferimenti costanti a dispositivi mancanti:
rifiuto prima del caricamento e della modifica del piano; ID calcolati
controllati a Runtime. Test modulo, integrazione, gemello concorrente e tre
compilazioni ESP32 verdi. Collaudo fisico non eseguito: rinviato alla fine per
istruzione di Andrea.

## TOP-03 · Confrontare topologia e rete reale

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | media | 2 | [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] | — |

**Obiettivo.** La scheda confronta le schede attese con quelle presenti e manda a Flow le differenze: mancanti, incompatibili, in più.

**Da leggere prima.** [[interno_12_scoperta_topologia#Confronto con la topologia]] · [[registro_2_topologia#Confronto con la rete reale]] · [[segnali_3_ponte_can#Topologia diversa dalla rete reale]] · [[registro_4_esempi]]

**Dove.** `middleware/topology_discovery`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/topology_discovery/topology_discovery.c` | dopo `apply` e a ogni cambio dell'elenco: per ogni scheda della topologia → presente e compatibile (stessa `isa_major` e stessa versione maggiore del firmware, letta da `GetInfo`) / presente e incompatibile / mancante; schede presenti non in topologia = in più. Messaggio `TopologyDiff` a Flow (notifica, `request_id` 0); dispositivi delle schede mancanti → `device_registry` stato `UNREACHABLE` |
| `middleware/device_registry/include/device_registry.h` | `ErrorCode device_registry_set_board_reachable(uint64_t board, uint8_t reachable);` |
| `test/topology_discovery/test_topology_discovery.c` | test di accettazione |

**Strutture.**
- Messaggio `TopologyDiff`: [[dati_2_protocollo_flow#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| confronto | topologia, elenco | `TopologyDiff` | `CAN_TOPOLOGY_MISMATCH` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Topologia o elenco cambiato"]) --> B["Per ogni scheda attesa"] --> C{"Presente?"}
    C -- no --> D["Mancante"]
    C -- sì --> E{"Versioni ok?"}
    E -- no --> F["Incompatibile"]
    D & F --> G["Schede in più"] --> H["Registro: aggiorna stati"] --> I(["TopologyDiff"])
```

**Passi suggeriti.**
1. Confronto e `TopologyDiff`.
2. Dispositivi delle schede mancanti.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| scheda B attesa e assente | avvio | `TopologyDiff`: B mancante; dispositivi di B non raggiungibili |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


**Stato software, 14/12/2026:** implementato e verificato al PC (checkpoint
94/106). Confronto UID, major ISA/firmware, prova dei 32 bit di versione,
notifiche complete e lettura esplicita, ritentativi sotto congestione USB,
riconnessione, mailbox Runtime e stato dei remoti al ritorno. Test unitari,
interop C/Python, simulazione concorrente dei cinque contesti e compilazioni
ESP32 nelle tre configurazioni verificati. Flash e prove fisiche con due
schede restano rinviati alla fine su istruzione dell'utente; criterio hardware
non dichiarato soddisfatto.

---

## DEV-04 · Usare dispositivi su altre schede

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | alta | 3 | [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] · [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]] · [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] | [[backlog_e10_piu_schede#CAN-05 · Provare l'esempio temperatura su A, LED su B\|CAN-05]] |

**Obiettivo.** Il programma legge e comanda un dispositivo senza sapere su quale scheda sta; il registro sceglie locale o CAN.

**Da leggere prima.** [[interno_8_registro_dispositivi#Richiesta di un valore]] · [[registro_3_richieste#Lettura]] · [[registro_3_richieste#Comando]] · [[registro_4_esempi]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/device_registry`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/device_registry/device_registry.c` | `device_registry_command` su una voce remota → `can_bridge_request(nodo, 201, priorità 2, DeviceCommand serializzato, 100 ms, on_reply)`; `on_reply` → `HalCompletion` per chi aspetta con risultato e status; timeout o nodo sparito → `DEV_UNREACHABLE`. Lato scheda che ha il dispositivo: `can_bridge_serve(201, …)` → comando nella coda del driver con `token` = (nodo, transfer_id) e risposta con `can_bridge_respond` quando il driver chiama `command_reply` |
| `middleware/device_registry/CMakeLists.txt` | `REQUIRES` aggiunge `can_bridge` |
| `test/device_registry/test_device_registry.c` | richiesta e risposta costruite a mano con `sim_can_inject` |

**Strutture.**
- `DeviceEntry` con `board`: [[dati_5_strutture_interne#Voce del registro dispositivi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `command` (remoto) | id logico, comando, argomenti | esito | `DEV_UNREACHABLE`, `CAN_*` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Richiesta"]) --> B{"Locale o remoto?"}
    B -- locale --> C["Topic del driver o coda locale"]
    B -- remoto --> D["Topic ricevuto o comando via CAN"] --> E{"Risposta entro 100 ms?"}
    E -- no --> F(["DEV_UNREACHABLE dopo i tentativi"])
    E -- sì --> G(["Esito"])
```

**Passi suggeriti.**
1. Comando remoto con richiesta Cyphal e timeout.
2. Servizio 201 sulla scheda che ha il dispositivo.
3. Banco con due schede e un LED.

**Valori.** D33 · D35 · D36 (100 ms).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| LED su B, programma su A | `command` on | LED di B acceso |
| B spenta | `command` | `DEV_UNREACHABLE` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


**Stato software, 14/12/2026:** implementato e verificato al PC (checkpoint
95/106). Servizio CAN 201 in entrambe le direzioni, chiamante senza driver
locale, coda Runtime del proprietario, esiti conservati, D35/D36, duplicati e
riuso dei transfer-id, deadline e confini Stop/Start. La lettura remota e lo
stato READY/UNREACHABLE seguono pubblicazioni nuove e identità confermate.
Test con codec indipendente, VM e cinque contesti reali al PC, 2 MiB PSRAM e
tre configurazioni ESP32 verificati. Flash e prova fisica del LED su due schede
restano esplicitamente rinviati alla fine su istruzione dell'utente; criterio
hardware non dichiarato soddisfatto. Prossimo: CAN-04 (#96).

---

## CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | media | 3 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] | [[backlog_e11_aggiornamento_firmware#FW-03 · Aggiornare un'altra scheda dal master\|FW-03]] |

**Obiettivo.** Un messaggio di Flow con il campo scheda viaggia via CAN (tunnel) fino alla scheda giusta, e la risposta torna indietro.

**Da leggere prima.** [[canale_3_esempi]] · [[interno_4_ponte_can#Ingresso]] · [[dati_3_protocollo_can#Messaggi]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/can_bridge` + `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/include/flow_channel.h` | `typedef ErrorCode (*TunnelSend)(uint64_t board, const uint8_t *frame_bytes, uint16_t len);` · `ErrorCode flow_channel_set_tunnel(TunnelSend send);` · `ErrorCode flow_channel_on_tunnel(uint8_t from_node, const uint8_t *frame_bytes, uint16_t len);` |
| `middleware/flow_channel/flow_channel.c` | messaggio con `target_board` ≠ 0 e ≠ questa scheda → `tunnel_send` (non si smista qui); scheda sconosciuta → `COM_UNKNOWN_BOARD`. Un messaggio arrivato dal tunnel si smista come quelli della USB con canale `CHANNEL_CAN_TUNNEL`, e le risposte tornano nel tunnel |
| `middleware/can_bridge/can_bridge.c` | all'init `flow_channel_set_tunnel(tunnel_send)` (così `flow_channel` non dipende da `can_bridge`); `tunnel_send` = `can_bridge_request(nodo della scheda, 200, priorità 5, …, 1000 ms)`; `can_bridge_serve(200)` → `flow_channel_on_tunnel`; la risposta torna come risposta Cyphal e il master la rimanda a Flow sulla USB |
| `middleware/can_bridge/CMakeLists.txt` | `REQUIRES` aggiunge `flow_channel`; il nodo di una scheda lo sa `can_bridge` stesso (tabella id unico → nodo, dalle presenze e da `GetInfo`), quindi non serve `topology_discovery` |
| `test/can_bridge/test_can_bridge.c` | `ReadRows` con `target_board` di un'altra scheda → richiesta Cyphal 200 in uscita |

**Strutture.**
- `Tunnel`: [[dati_3_protocollo_can#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `send_tunnel` | scheda, messaggio | — | `CAN_BOARD_LOST` |

**Algoritmo**

```mermaid
flowchart LR
    F["Flow"] --> M["Master USB"] -- Tunnel --> B["Scheda B"] --> R["Risposta"] -- Tunnel --> M --> F
```

**Passi suggeriti.**
1. Gancio del tunnel in `flow_channel`.
2. Invio e servizio 200 in `can_bridge`.
3. Ritorno della risposta a Flow; banco con due schede.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `ReadRows` con scheda = B | invio dal master | risposta di B a Flow |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


**Stato software — CAN-04 #96, 14/12/2026.** Implementato nel firmware: routing
UID/GetInfo senza dipendenza dalla topologia, servizio 200 e ritorno Flow,
ReadRows reale a 16 righe, controllo della sessione e invalidazione su perdita o
sostituzione dell'identità. Callbacks CAN limitati alla copia; esecuzione in Comm.
Risultati differiti distinti dalle conferme di ricezione; notifiche e Samples
con UID di origine e conferma dopo la consegna USB. Il client PC supporta
--board, ritrasmissioni con stesso id e verifica dei duplicati delle acquisizioni.
Attesa di ammissione 4 s separata dalla RPC di 1 s e quarantena dei transfer-id
3001 ms; prove di avvio, giro completo dei 32 id e otto operazioni differite.

Test deterministici e UBSan (60 ciascuno), cinque contesti nativi nei due ruoli
con acquisizione simulata di 4 s/4000 campioni e build ESP32 board/bench/demo
verificati. Le prove native lunghe usano esplicitamente quattro microsecondi
host per microsecondo firmware: orologio, attese e timer mantengono le stesse
unità del firmware. Verificati anche timeout delle code, timer e reset della
scala. QoS macOS riduce l'attesa in background ma non garantisce tempo reale;
una misura >3 ms nel tempo firmware continua a causare isolamento prudente,
senza modifiche ai limiti di sicurezza né errori ignorati. Restano episodi
intermittenti di PWR_READING_FAILED nel test nativo: il solo ritardo del timer
host non è dimostrato come causa (un caso ha massimo sonno del motore <1 ms).
La pianificazione dei contesti/transazioni resta nel riesame completo e nel
collaudo finale; un'esecuzione verde non prova affidabilità temporale fisica. Memoria massima verificata in
2 MiB PSRAM con 14 KiB aggiuntivi per risorse dinamiche dei comandi e del tunnel.
Flash e prove elettriche su due schede restano rinviati alla fine su istruzione
dell'utente; criterio hardware non dichiarato soddisfatto. Prossimo: PWR-02 #97.

---

## PWR-02 · Dividere la corrente tra più schede

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E10 Più schede (CAN) | media | 3 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] | — |

**Obiettivo.** Prima di chiedere più corrente una scheda controlla le quote annunciate dalle altre; la scheda collegata a Flow conosce il totale.

**Da leggere prima.** [[interno_13_alimentazione#Budget tra schede]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/power`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/power/include/power.h` | `ErrorCode power_request_quota(uint16_t ma);` · `ErrorCode power_release_quota(uint16_t ma);` · `ErrorCode power_can_round(void);` (nel contesto `can`) |
| `middleware/power/power_quota.c` | quota propria; iscritto a `PowerQuota` (1990): quote delle altre schede per nodo e totale disponibile (lo manda solo la scheda collegata a Flow; finché non arriva, 1500 mA). `request`: somma delle quote + richiesta > totale → `PWR_QUOTA_DENIED`; altrimenti quota aumentata e annuncio subito. Annuncio anche ogni 1 s in `power_can_round` |
| `middleware/safety_supervisor/safety_supervisor.c` | `allow_change` verso POWER: `power_request_quota` della corrente nominale della riga (300 mA, D2) |
| `app/entry/contexts.c` | `power_can_round()` in `round_can` |
| `middleware/power/CMakeLists.txt` | `REQUIRES` aggiunge `can_bridge` |
| `test/power/test_quota.c` | quote di altre schede iniettate |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `request_quota` · `release_quota` | corrente | concessa / negata | `PWR_QUOTA_DENIED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Serve corrente"]) --> B["Somma le quote delle altre"] --> C{"Basta?"}
    C -- sì --> D["Riserva e annuncia via CAN"] --> E(["Nuovo limite di quota"])
    C -- no --> F(["PWR_QUOTA_DENIED"])
```

**Passi suggeriti.**
1. Quote e iscrizione a `PowerQuota`.
2. Richiesta e rilascio, annuncio.
3. Collegamento in `allow_change`.

**Valori.** D7.

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| disponibile 1 A, B usa 0,8 A | A chiede 0,5 A | `PWR_QUOTA_DENIED` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


**Stato software — PWR-02 #97, 14/12/2026.** Implementati quota propria,
31 quote remote, soggetto 1990 a 4 byte, annuncio a ogni cambio e ogni secondo,
richiesta/rilascio e limite iniziale 1500 mA. Solo il controllore USB locale
annuncia un totale; fra annunciatori confermati prevale il UID più basso.
Timestamp HAL iniziale e identità GetInfo impediscono l'uso di annunci anteriori
alla conferma o appartenenti al precedente occupante di un nodo. Annuncio scaduto
con identità ancora presente: nuove richieste negate; identità persa/sostituita:
vecchia riserva rimossa. Non è allocazione atomica distribuita né autenticazione.

Il controllo di permesso è puro; la riserva idempotente di 300 mA viene impegnata
al dispatch effettivo VCC e liberata solo da una lettura HiZ riuscita. Questo
mantiene le verifiche ripetute e la coda senza doppi addebiti, e non libera
corrente su un semplice ACK di scrittura. CAN pubblica fuori da Runtime/Safety;
una coda piena conserva l'annuncio da ritentare. Inventario e Flow Boards espongono
quota_ma; PWR_QUOTA_DENIED compare anche nel log a frequenza limitata.

Provata l'accettazione 1000 mA totali, 800 mA remoti, richiesta di 500 mA negata,
anche con codifica CAN indipendente e stack reale. Prove includono UID sostituito,
annunci scaduti, 31 peer, valori a 16/64 bit, HiZ fisico simulato, inventario,
ritrasmissione per coda piena e otto thread con 8000 richieste/rilasci concorrenti.
Suite SIM/UBSan da 62 gruppi, contesti nativi e build ESP32 board/bench/demo
verificati. Programmi massimi verificati in 2 MiB PSRAM con 14 KiB per risorse
dinamiche e riserva del verificatore invariata. L'intermittenza temporale nativa
del monitor documentata in CAN-04 resta nel riesame completo; non è garanzia
fisica di temporizzazione. Flash, carico e prove su più schede restano rinviati
alla fine su istruzione dell'utente; criterio hardware non dichiarato soddisfatto.
Prossimo: CAN-05 #98.

---

## CAN-05 · Provare l'esempio temperatura su A, LED su B

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E10 Più schede (CAN) | alta | 2 | [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] · [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] | — |

**Obiettivo.** La milestone di E10: la temperatura letta sulla scheda A accende un LED sulla scheda B; spegnendo A, B lo segnala.

**Da leggere prima.** [[esempio_temperatura_led]] · [[segnali_5_esempi]] · [[verifica_e_fatto]]

**Dove.** `test/` (banco con 2 schede)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `test/programs/demo_temp_a.sbs` · `demo_led_b.sbs` | programma di A: driver TMP102 ([[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]]) e pubblicazione condivisa; programma di B: driver LED (comando `on`/`off`) e protothread che legge la temperatura con `wait_topic` e comanda il LED sopra la soglia |
| `test/programs/demo_topology.json` | topologia delle due schede; `tools/flow_cli.py topology <file>` la manda |
| `tools/flow_cli.py` | comandi `topology`, `load --board <id>` (tunnel) |

**Strutture.** Nessuna struttura nuova.

**Funzioni.** Nessuna funzione nuova.

**Algoritmo**

```mermaid
flowchart LR
    A["A: driver temperatura"] -- CAN --> B["B: programma"] --> L["LED"]
```

**Passi suggeriti.**
1. I due programmi e la topologia.
2. Caricamento su A e su B (B passando dal tunnel).
3. Prova con la mano sul sensore e prova con A spenta.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| temperatura oltre la soglia | — | LED di B acceso entro 50 ms |
| A spenta | 3 s | B: valore non raggiungibile, LED spento o di errore |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


**Stato software — CAN-05 #98, 14/12/2026.** Aggiunti demo_temp_a.sbs,
demo_led_b.sbs e demo_topology.json. Il driver TMP102 comune riceve il periodo
da una costante del pacchetto: DRV-01 conserva 250 ms, il demo usa 25 ms per
osservare tempestivamente un registro aggiornato. Conversione continua 8 Hz e
riscaldamento iniziale restano distinti. B attende il topic logico, controlla
qualità e soglia stretta di 28 °C e usa veri comandi on/off del driver LED,
con GPIO OUTPUT e gate VPORT HiZ. Valore non buono: off.

La prova al PC contiene due processi con due firmware completi, 2 MiB PSRAM
ciascuno e tutti e cinque i contesti simulati. Topologie e pacchetti ordinari
arrivano da Client USB/COBS/CRC, il pacchetto B passa dal tunnel attraverso A.
GetInfo, Heartbeat, TopologySummary e frame CAN sono prodotti dai firmware;
nessun gestore temperatura/LED è sostituito da risposte positive simulate.
Il bus usa slot di prova conservativi da 400 µs per frame. Provati valori
negativi, sopra e pari alla soglia e più fasi del periodo. Nel modello, registro
aggiornato → LED al massimo 26,7 ms e pubblicazione → LED 0,6 ms. A interrotta:
qualità non raggiungibile entro il lease e LED spento da un driver B ancora
READY, senza scambiare un isolamento Safety per successo dell'applicazione.

Il CLI supporta topology come alias, --board prima/dopo il comando e load --start
per caricare e attivare nella stessa sessione. Le letture topology-status non
aprono una nuova sessione che invaliderebbe la transazione osservata. Verificati
anche nuovi Hello fra invocazioni PC e lettura della transazione attiva.
Suite SIM e UBSan da 64 gruppi e build ESP32 board/bench/demo verificati.

Il modello allinea gli orologi iniziali e non certifica conversione, inerzia
termica o temporizzazioni MCU. Sincronizzazione 7168 e avvii non simultanei
restano nel riesame completo; il criterio fisico dei 50 ms da un cambiamento
termico non è dichiarato dimostrato. Flash e banco reale con due schede restano
rinviati alla fine su istruzione dell'utente; criterio hardware non dichiarato
soddisfatto. Prossimo: FW-01 #99.
