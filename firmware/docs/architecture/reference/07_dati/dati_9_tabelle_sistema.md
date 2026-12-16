---
tipo: architettura
livello: 7
area: [sistema]
aggiornato: 2026-12-12
tags: [architettura, area/sistema, dati, topic, impostazioni, log, firmware]
---

# 7.9 · Dati · Tabelle di sistema

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_8_servizi]] · Avanti: [[dati_10_campi_messaggi]]

Le tabelle fisse del firmware. Stanno in `definitions/*.yaml` e si generano (FND-02): qui la versione da leggere.

## Topic di sistema

Numeri di rete `0x0000–0x00FF` (D24), uguali su ogni scheda, dichiarati all'avvio e mai tolti. Numeri `0x0100–0xFFFF`: segnali dell'utente, assegnati da Flow.

| Numero | Nome | Tipo | Formato | Unità | Proprietario | Periodo | Carico |
|--------|------|------|---------|-------|--------------|---------|--------|
| `0x0001` | `vport_voltage` | valore | decimale | V | `power` | 100 ms | |
| `0x0002` | `vport_current` | valore | decimale | A | `power` | 100 ms | |
| `0x0003` | `safety_state` | valore | intero | — | `safety_supervisor` | 1 s | 0 normale, 1 avviso, 2 intervento |
| `0x0004` | `safety_fault` | evento | byte | — | `safety_supervisor` | — | codice u16, righe u16 (bit per riga), corrente mA i32 |
| `0x0005` | `row_changed` | evento | byte | — | `row_manager` | — | riga u8, `RowState` u8, `RowMode` u8, rete u8, errore u16 |
| `0x0006` | `protothread_error` | evento | byte | — | `interpreter` | — | protothread u8, riservato u8, codice u16, posizione u32 |
| `0x0007` | `board_mode` | valore | intero | — | `mode_manager` | 1 s | `BoardMode` |
| `0x0008` | `flow_link` | valore | intero | — | `flow_channel` | 1 s | 0 scollegato, 1 collegato |
| `0x0009` | `device_state` | evento | byte | — | `device_registry` | — | device_id u16, `DeviceState` u8, riservato u8, errore u16 |
| `0x000A` | `board_presence` | evento | byte | — | `topology_discovery` | — | nodo u8, `RemoteBoardState` u8, id unico u48 |
| `0x000B` | `cpu_load` | valore | decimale | % | `health_supervisor` | 1 s | |
| `0x000C` | `memory_used` | valore | decimale | % | `health_supervisor` | 1 s | |
| `0x000D` | `settings_changed` | evento | intero | — | `settings` | — | id della chiave |
| `0x000E` | `program_state` | valore | intero | — | `program_manager` | 1 s | `PackageState` |
| `0x000F` | `health_warning` | evento | byte | — | `health_supervisor` | — | codice u16, valore i32 |
| `0x0010–0x001F` | `row_edge_0` … `row_edge_15` | evento | intero | — | interrupt della riga | — | livello dopo il fronte |
| `0x0020` | `firmware_update_request` | evento | intero | — | `firmware_update` | — | 1 = inizia (il Gestore modalità passa ad Aggiornamento), 0 = annullato |

## Chiavi delle impostazioni

Salvate come chiavi NVS `k` + id in esadecimale (es. `k0011`). "Flow" = scrivibile con `WriteSetting`; le altre danno `SYS_KEY_NOT_ALLOWED`.

| Id | Nome | Tipo | Intervallo | Predefinito | Scrive | Chi avvisa |
|----|------|------|------------|-------------|--------|------------|
| `0x0001` | `board_name` | testo ≤ 24 B | — | `""` | Flow | — |
| `0x0002` | `boot_count` | u32 | — | 0 | sistema | — |
| `0x0003` | `crash_count` | u8 | 0–255 | 0 | sistema | — |
| `0x0004` | `next_boot_safe` | bool | — | falso | sistema, Flow (`Restart`) | — |
| `0x0010` | `vport_source` | u8 | 0 = 3,3 V, 1 = 5 V | 0 | Flow | `power` |
| `0x0011` | `user_current_limit_ma` | u16 | 50 – limite fisso | 300 (D2) | Flow | `safety_supervisor` |
| `0x0020` | `led_brightness_pct` | u8 | 1–100 | 10 (D57) | Flow | `led_manager` |
| `0x0021` | `led_current_cap_ma` | u16 | 50–960 | 200 | Flow | `led_manager` |
| `0x0022` | `led_colors` | 7 × RGB (21 B) | — | D56: libera `#202020`, VCC `#FF0000`, GND `#0000FF`, ingresso `#00FF00`, uscita `#FFFF00`, rete `#FF00FF`, guasto `#FF8000` | Flow | `led_manager` |
| `0x0030` | `log_levels` | 32 × u8 | 0 errore … 3 debug | 2 (info) | Flow | `diagnostics` |
| `0x0040` | `can_node_id` | u8 | 1–125, 0xFF = da assegnare | 0xFF | sistema, Flow | `can_bridge` |
| `0x0041` | `can_bitrate` | u32 | 500000 | 500000 (D46) | Flow | `can_bridge` (al riavvio) |
| `0x0050` | `package_active_slot` | u8 | 0, 1, 0xFF = nessuno | 0xFF | sistema | — |
| `0x0051` | `package_sha256` | 32 B | — | zeri | sistema | — |
| `0x0052` | `package_name` | testo ≤ 32 B | — | `""` | sistema | — |
| `0x0053` | `firmware_image_identity` | record NVS privato 48 B (FWC1, slot, dimensione, SHA-256, CRC) | — | assente | solo `firmware_update` | non è una setting Flow |
| `0x0060` | `cal_current_gain` | f32 | 0,9–1,1 | 1,0 | solo collaudo | `power` |
| `0x0061` | `cal_current_offset_ma` | f32 | −10 – 10 | 0 | solo collaudo | `power` |
| `0x0062` | `cal_voltage_gain` | f32 | 0,9–1,1 | 1,0 | solo collaudo | `power` |
| `0x0063` | `cal_row_adc_gain` | f32 | 0,9–1,1 | 1,0 | solo collaudo | `io_access`, `meter` |
| `0x0070` | `radio_credentials` | futuro (E12) | | | | |

Ripristino di fabbrica: si cancellano tutte le chiavi tranne `0x0060–0x006F`. "Solo collaudo" = scritta solo dal programma di collaudo al banco, mai da `WriteSetting`.

## Sorgenti del log

| Valore | Sorgente | Valore | Sorgente |
|--------|----------|--------|----------|
| 0 | sistema / avvio | 12 | `can_bridge` |
| 1 | HAL | 13 | `topology_discovery` |
| 2 | `row_manager` | 14 | `settings` |
| 3 | `led_manager` | 15 | `firmware_update` |
| 4 | `safety_supervisor` | 16 | `health_supervisor` |
| 5 | `power` | 17 | `diagnostics` |
| 6 | `meter` | 18 | `program_manager` |
| 7 | `generator` | 19 | `interpreter` |
| 8 | `io_access` | 20 | `scheduler` |
| 9 | `device_registry` | 21 | `debug_control` |
| 10 | `internal_bus` | 22 | `mode_manager` |
| 11 | `flow_channel` | `0x80 + n` | protothread n |

Le stesse sorgenti identificano il **proprietario** di un topic e l'iscritto di sistema; `0x20` = Flow, `0x21` = altra scheda (CAN).

## Messaggi del log

| `message_id` | Uso | Argomenti |
|--------------|-----|-----------|
| `0x0001–0x0FFF` | un errore del catalogo: l'id è il codice | dipende dal codice (es. riga, valore) |
| `0x8000–0xEFFF` | messaggi dei programmi (testo in Flow) | i due valori del servizio `log2` |
| `0xF001` | avvio | causa, `boot_count` |
| `0xF002` | modalità cambiata | da, a |
| `0xF003` | programma avviato | slot, — |
| `0xF004` | giro troppo lungo (D12) | protothread più lento, µs |
| `0xF005` | record persi nell'anello | quanti, — |
| `0xF006` | Flow collegato | — |
| `0xF007` | Flow scollegato | — |
| `0xF008` | intervento di Sicurezza | codice, mA |

## Unità

`unit` (u16) nei topic: 0 nessuna, 1 V, 2 A, 3 W, 4 s, 5 Hz, 6 °C, 7 hPa, 8 %RH, 9 mm, 10 lx, 11 %, 12 m/s², 13 Ω. Si aggiungono solo in coda (D64).

## Tempi massimi dei segni di vita

| Parte | Segno di vita | Tempo massimo |
|-------|---------------|---------------|
| contesto `safety` | ogni ciclo | 50 ms |
| contesto `runtime` | ogni giro | 500 ms |
| contesto `comm` | ogni passaggio | 2 s |
| contesto `can` | ogni passaggio | 2 s |
| contesto `system` | nutre il watchdog | watchdog 1 s (D13) |

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D89 · Tabelle di sistema: **topic, chiavi, sorgenti, messaggi, unità e tempi come nelle tabelle; predefiniti VPORT 3,3 V, tetto LED 200 mA**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


FW-04: 0x0053 è un record privato HAL/NVS, non registrato nelle impostazioni
Flow (i 48 byte non ampliano le setting da 32 byte). Si scrive dopo SHA/rilettura
e prima della selezione di prova; serve alla prova remota 0x5B01 dello slot
effettivamente avviato e confermato. La chiave 0x0070 resta riservata alla radio.
Record assente/corrotto o cancellato dal reset di fabbrica non consente prova
remota e non impedisce la normale conferma del boot.


## Guadagno ADC di riga effettivamente applicato · 15/12/2026

0x0063 contiene un f32 reale0,9..1,1 (default1), non900..1100: quelli sono
i limiti dei metadati in milli-unità. Prima il parametro era salvato ma non
usato dalle letture di riga. Ora una funzione condivisa legge una copia
coerente dalla cache e applica il guadagno una sola volta dopo i mV della HAL.
Lo usano letture I/O, medie/cache/pubblicazioni del misuratore, lettura e
controllo del carico del generatore, verifica alimentazione/massa delle righe
e trigger/campioni delle catture analogiche. Il comando di uscita GEN resta
invariato, come i campioni digitali. Nessun accesso NVS durante le misure.

Ogni cattura conserva il guadagno iniziale per tutti i campioni e il trigger:
una modifica di collaudo durante l'acquisizione vale solo dalla successiva.
I limiti precedenti dei consumatori restano; nessun ritaglio di valori fuori
intervallo o riduzione di buffer. La verifica di alimentazione conserva le
sue tolleranze e le prove3,3V; non certifica la portata fisica dell'ADC.
Il ripristino di fabbrica conserva ancora0x0060..0x006F, incluso questo valore.
