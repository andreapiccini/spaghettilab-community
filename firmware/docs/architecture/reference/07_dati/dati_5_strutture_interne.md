---
tipo: architettura
livello: 7
area: [righe, sicurezza, misura, dispositivi, esecuzione, comunicazione, sistema]
aggiornato: 2026-12-14
tags: [architettura, area/comunicazione, area/dispositivi, area/esecuzione, area/misura, area/righe, area/sicurezza, area/sistema, dati, firmware, strutture]
---

# 7.5 · Dati · Strutture interne

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_4_salvataggio]] · Avanti: [[dati_6_classi_dispositivo]]

Tutte le strutture sono statiche: dimensione fissa, allocate all'avvio, niente memoria dinamica. Tipi: `u8/u16/u32/u64` senza segno, `i32` con segno, `f32` decimale. Ogni tabella dice anche **in che contesto vive** ([[contesti_esecuzione]] (→ cap. 11)).

```mermaid
flowchart LR
    REG["DeviceEntry"] --> TOP["Topic"]
    TOP --> SUB["Subscription"] --> Q["Subscriber + coda di Event"]
    Q --> PT["ProtothreadContext"]
    PT --> IMP["PulseSequence"]
    IRQ["IrqEvent (anello)"] --> TOP
    TOP --> LOG["LogRecord"]
```

## Enum comuni

| Tipo | Valori |
|------|--------|
| `TopicKind` | `VALUE` 0 · `EVENT` 1 |
| `TopicFormat` | `INT` 0 · `REAL` 1 · `BYTES` 2 (≤ 8 B, D29) |
| `TopicRole` | `LOCAL` 0 · `PUBLISHED` 1 (esce su CAN) · `RECEIVED` 2 (arriva da CAN) |
| `Quality` | `GOOD` 0 · `STALE` 1 · `UNREACHABLE` 2 |
| `SubscriberKind` | `PROTOTHREAD` 0 · `DRIVER` 1 · `SYSTEM_ACTION` 2 · `FLOW` 3 · `CAN` 4 |
| `RowMode` | `FREE` 0 (Hi-Z) · `POWER` 1 (VCC) · `GROUND` 2 · `INPUT` 3 · `OUTPUT` 4 · `NET` 5 (in rete tramite matrice) |
| `RowState`, `ProtothreadState`, `DeviceState`, `BoardMode`, `PackageState`, `RemoteBoardState`, `FirmwareUpdateState` | [[macchine_a_stati]] (→ cap. 11), numerati nell'ordine in cui sono scritti lì, da 0 |
| `WaitReason` | `NONE` 0 · `TIME` 1 · `TOPIC` 2 · `OPERATION` 3 · `COMMAND` 4 |
| `OwnerId` (u8) | sorgenti di [[dati_9_tabelle_sistema#Sorgenti del log]]: 0–31 blocchi, `0x20` Flow, `0x21` CAN, `0x80 + n` protothread n |

Gate delle righe per modo: `POWER` = VCC, `GROUND` = GND, tutti gli altri = Hi-Z (gate spenti; `OUTPUT` pilota il micro tramite 330 Ω, `NET` passa dalla matrice).

## Topic del bus interno
Tipo nel codice: `Topic`. Tabella di **256 voci da 32 B (8 KB)**; l'indice nella tabella (u8) è il **numero locale**. Contesto: tutti, con lucchetto.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| numero di rete | `network` | u16 | D23; `0x0000–0x00FF` di sistema ([[dati_9_tabelle_sistema#Topic di sistema]]) |
| tipo | `kind` | `TopicKind` | valore o evento |
| formato | `format` | `TopicFormat` | |
| unità | `unit` | u16 | [[dati_9_tabelle_sistema#Unità]] |
| proprietario | `owner` | `OwnerId` | l'unico che può pubblicare (S1) |
| ruolo | `role` | `TopicRole` | |
| ambito / scrivibile | `flags` | u8 | bit0 condiviso in rete, bit1 scrivibile da Flow, bit2 in uso |
| qualità | `quality` | `Quality` | |
| canale CAN | `can_channel` | u16 | 0xFFFF se non condiviso |
| periodo atteso | `period_ms` | u16 | 0 = mai vecchio |
| lunghezza | `value_len` | u8 | 4 per `INT`/`REAL`, 1–8 per `BYTES` |
| valore | `value` | u8[8] | ultimo valore (little-endian) |
| ora | `timestamp_us` | u64 | ora del valore (dell'interrupt, se viene da lì) |

Ricerca per numero di rete: un indice ordinato `network → numero locale` (256 coppie), ricerca binaria; si ricostruisce a ogni `declare` e al caricamento del pacchetto.

## Iscrizione
Tipo nel codice: `Subscription`. Tabella di **256 voci**: una per coppia (topic, iscritto). Contesto: tutti, con lucchetto.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| topic | `topic` | u8 | numero locale |
| iscritto | `subscriber` | u8 | indice in `Subscriber` |
| cambiato | `changed` | u8 | 1 dopo un `publish`, si azzera con `changed()` |
| filtri | `deadband` · `min_interval_us` · `threshold` · `has_threshold` | f32 · u32 · f32 · u8 | banda morta rispetto all'**ultimo valore consegnato**; frequenza massima = intervallo minimo; soglia = consegna solo quando il valore attraversa la soglia in un verso o nell'altro |
| ultimo consegnato | `last_value` · `last_us` | u8[8] · u64 | per i filtri |

Frequenza massima: i valori dentro l'intervallo si **scartano** (non si ritardano); gli eventi non si filtrano mai per banda morta.

## Iscritto e coda
Tipo nel codice: `Subscriber`. Tabella di **48 voci** (32 protothread + 16 di sistema, Flow, CAN). Una coda **per iscritto**, condivisa da tutti i suoi topic.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| chi | `owner` | `OwnerId` | |
| tipo | `kind` | `SubscriberKind` | |
| coda | `queue` | `Event[8]` + testa u8 + quanti u8 | D26 |
| persi | `dropped` | u16 | |
| azione | `action` | funzione `(topic u8, const Event*)` | solo `SYSTEM_ACTION`: si esegue subito, nel contesto di chi pubblica, ≤ 100 µs (D22) |

### Voce della coda
Tipo nel codice: `Event`, 24 B: `topic` u8 (numero locale) · `len` u8 · riservato u16 · `data` u8[8] · `timestamp_us` u64 · riservato u32.

## Anello degli interrupt
Tipo nel codice: `IrqEvent`, 16 B, anello di 64 voci (D26) scritto dalla parte immediata, letto dallo smistatore in `runtime`; contatore `irq_lost` u32.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| topic | `network` | u16 | di solito `row_edge_N` (`0x0010 + riga`) |
| riservato | — | u16 | |
| valore | `value` | u32 | livello dopo il fronte |
| ora | `timestamp_us` | u64 | letta per prima nell'interrupt |

Scrittura senza lucchetto: un solo scrittore (la parte immediata degli interrupt) e un solo lettore; indici `head` e `tail` u8 atomici.

## Contesto del protothread
Tipo nel codice: `ProtothreadContext`. **~280 B**, 32 al massimo (programmi + istanze dei driver). Contesto: `runtime`.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| capitolo | `chapter` | u16 | indice nella sezione Capitoli |
| dispositivo | `device` | u16 | per i driver; 0xFFFF per i programmi |
| stato | `state` | `ProtothreadState` | 6 valori |
| posizione | `pc` | u32 | offset nella sezione Codice |
| pila | `stack` · `sp` | u32[32] · u8 | |
| locali | `locals` | u32[16] | |
| pila di ritorno | `return_stack` · `rsp` | u32[8] · u8 | D86 |
| attesa | `wait_reason` | `WaitReason` | |
| risveglio | `wake_us` | u64 | ora di risveglio o scadenza del timeout |
| topic atteso | `wait_topic` | u8 | |
| operazione | `operation_id` | u16 | una sola alla volta (D14) |
| esito | `result_count` · `result` | u8 · u32[4] | risultati da mettere sulla pila al risveglio |
| errore | `error_code` · `error_pc` | u16 · u32 | dopo una trap |
| contatore | `instr_count` | u16 | istruzioni nel turno |
| debug | `debug_flags` | u8 | bit0 in pausa, bit1 un passo |
| tempo | `turn_us_max` | u32 | turno più lungo |

## Voce del registro dispositivi
Tipo nel codice: `DeviceEntry`. 32 voci. Contesto: `runtime`.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| id logico | `device_id` | u16 | dato dalla topologia |
| id classe | `class_id` | u16 | non interpretato (D62) |
| scheda | `board` | u64 | id unico; 0 = questa |
| nodo | `node` | u8 | numero di nodo CAN se remoto |
| driver | `driver_chapter` | u16 | |
| istanza | `instance` | u8 | protothread del driver, 0xFF se remoto |
| collegamento | `binding` | `bus` u8 · `address` u16 · `rows` u8[3] | 0xFF = non usato |
| topic | `first_topic` · `topic_count` | u8 · u8 | topic che pubblica (numeri locali consecutivi) |
| stato | `state` | `DeviceState` | |
| tentativi | `retries` | u8 | D35 |
| ultimo errore | `last_error` | u16 | |
| comandi | `commands` | `Command[4]` | coda dei comandi (D38) |

### Coda dei comandi del driver
Tipo nel codice: `Command`, 12 B: `command` u16 · `token` u16 (chi aspetta la risposta: protothread o richiesta CAN) · `argument` i32 · `deadline_ms` u32.

## Sequenza di impulsi
Tipo nel codice: `PulseSequence`. Una per riga al massimo. Contesto: `runtime`.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| riga | `row` | u8 | |
| direzione | `direction` | u8 | 0 invia, 1 ricevi |
| elementi | `items` | u32* nel buffer del programma | [[dati_8_servizi#Elementi degli impulsi]] |
| lunghezza | `length` · `max` | u16 · u16 | max 256 |
| fine ricezione | `timeout_ms` · `idle_us` | u32 · u16 | silenzio che chiude la ricezione, predefinito 100 µs |
| fine | `operation_id` | u16 | il protothread si risveglia con questa operazione |

## Tabella delle risorse
Tipo nel codice: `ResourceTable`, costruita al caricamento dalla sezione Risorse del pacchetto: righe dichiarate (16 × `RowMode` permessi per capitolo, bit), bus (`BusId` + indirizzo), iscrizioni, periferiche impulsi. Per ogni risorsa condivisa: `holder` (protothread che la sta usando, 0xFF = libera) e coda d'attesa di 8 protothread.

## Record di log
Tipo nel codice: `LogRecord`, **16 B**. Anello da 64 KB (D58) in `system`.

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| ora | `time_ms` | u32 | ms dall'avvio |
| messaggio | `message_id` | u16 | [[dati_9_tabelle_sistema#Messaggi del log]] |
| sorgente | `source` | u8 | [[dati_9_tabelle_sistema#Sorgenti del log]] |
| livello e avvio | `level_boot` | u8 | bit 0–1 livello (0 errore, 1 avviso, 2 info, 3 debug), bit 2–7 `boot_count` modulo 64 |
| argomenti | `arg0` · `arg1` | i32 · i32 | |

## Stato della riga
Tipo nel codice: `RowStatus`, 16 voci. Contesto: `runtime` (letto da `safety` e `system`).

| Campo | Nel codice | Tipo | Contenuto |
|-------|------------|------|-----------|
| modo | `mode` | `RowMode` | 6 valori |
| modo chiesto | `requested` | `RowMode` | durante il cambio |
| stato | `state` | `RowState` | libera, in cambio, collegata, bloccata, guasto |
| rete | `net` | u8 | 0 = nessuna, 1 = rete del generatore (Y7); in v1 non ce ne sono altre |
| chi la usa | `owner` | `OwnerId` | |
| ultimo errore | `last_error` | u16 | |

## Registro interventi
Tipo nel codice: `Intervention`, 16 B, anello di 16 in `safety`: `timestamp_us` u64 · `code` u16 · `rows` u16 (bit per riga) · `current_ma` i32.

## Breakpoint e watchpoint
Contesto: `runtime`.

| Tipo | Voci | Campi |
|------|------|-------|
| `Breakpoint` | 16 | `id` u8 · `protothread` u8 · `pc` u32 · `condition` u8[64] + `condition_len` u8 · `count_target` u16 · `count` u16 · `log_only` u8 |
| `Watchpoint` | 8 | `id` u8 · `topic` u8 · `compare` u8 · `value` f32 · `action` u8 · `capture` (parametri di `Capture`) |

## Scheda remota
Tipo nel codice: `RemoteBoard`, 32 voci in `can`: `unique_id` u64 · `node` u8 · `state` `RemoteBoardState` · `last_seen_us` u64 · `firmware` char[16] · `isa_major` u8 · `isa_minor` u8 · `api_level` u16 · `topology_version` u8 · `quota_ma` u16.

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D26 · Anello degli interrupt e code degli iscritti: **anello 64, code 8**
- D53 · Slot del firmware e buffer di cattura: **due slot uguali; cattura 512 KB**

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D92 · Strutture interne: **come nelle tabelle; una coda per iscritto, una iscrizione per coppia topic-iscritto; `RowMode` a 6 valori**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Usata da
[[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_3_bus_interno]] (→ cap. 8) · [[interno_6_supervisore_sicurezza]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_9_gestore_righe]] (→ cap. 8) · [[interno_10_misura_generazione]] (→ cap. 8) · [[interno_14_salute_diagnostica]] (→ cap. 8)


## DEV-04 · Identità e stato del registro (14/12/2026)

DeviceEntry.node è una copia leggibile del nodo remoto, aggiornata da Runtime
(ogni 100 ms o quando non ancora risolta); vale 255 quando non raggiungibile.
Non è mai autorità di instradamento: ogni comando risolve di nuovo UID, nodo e
durata dell'identità contro la topologia impegnata, GetInfo e la prova della
versione completa. Un cambio di nodo non cambia l'id logico del dispositivo.

I dettagli privati sono limitati: 8 trasferimenti uscenti, 8 ammissioni entranti,
FIFO locale di 4 comandi per dispositivo e 64 esiti conservati per i duplicati.
Le attese della VM conservano risultato e status fino al consumo del relativo
HalCompletion; un token di driver ritirato dopo un timeout non può completare
una nuova operazione. Epoch del registro, durata del peer e token del permesso
di risposta impediscono il riuso di risposte di una precedente esecuzione.

Per la salute dei dispositivi si usano gli ordinali esatti delle pubblicazioni
del bus, a 64 bit, non l'ordine in cui arrivano le notifiche. Le relative tabelle
sono in PSRAM, aggiornate dagli osservatori e lette da Runtime. Un valore
pubblicato prima del ritorno di una scheda non può renderla pronta solo perché
la notifica arriva dopo; una pubblicazione nuova successiva al ritorno è invece
conservata anche se il registro non ha ancora consumato la mailbox.
