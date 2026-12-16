---
tipo: architettura
livello: 7
area: [esecuzione, dispositivi]
aggiornato: 2026-12-12
tags: [architettura, area/esecuzione, dati, bytecode, servizi, firmware]
---

# 7.8 · Dati · Servizi SYSCALL

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_7_codifica_bytecode]] · Avanti: [[dati_9_tabelle_sistema]]

Il contratto di ogni `SYSCALL id` dell'`api_level` 1. Lo stesso elenco sta in `definitions/services.yaml` e genera la tabella dell'interprete.

## Convenzioni

| Regola | Dettaglio |
|--------|-----------|
| Argomenti | si mettono sulla pila nell'ordine scritto; l'ultimo è in cima |
| Risultati | l'interprete li mette sulla pila nell'ordine scritto; l'ultimo è in cima |
| `status` | intero: 0 = ok, altrimenti un codice di [[catalogo_errori]] (→ cap. 11); c'è solo nei servizi che possono fallire per cause esterne |
| Errori di programma | risorsa non dichiarata (`IO_NOT_DECLARED`), riga nel modo sbagliato (`IO_ROW_MODE`), argomento fuori intervallo: **trap**, niente `status` |
| Attesa | "sì" = il protothread aspetta; i risultati arrivano sulla pila al risveglio |
| `timeout_ms` | 0 = valore predefinito di D15 |
| Tipi | `i` intero, `f` decimale, `buf` riferimento a buffer, `row` riga 0–15, `topic` numero di rete |

## Tabella

| id | Nome | Argomenti | Risultati | Attesa | Risorsa controllata | Ticket |
|----|------|-----------|-----------|--------|---------------------|--------|
| `0x0000` | `time_now` | — | i µs (32 bit bassi) | no | — | VM-05 |
| `0x0001` | `wait_us` | i µs | — | sì | — | VM-05 |
| `0x0002` | `wait_ms` | i ms | — | sì | — | VM-05 |
| `0x0003` | `wait_until` | i µs | — | sì | — | VM-05 |
| `0x0100` | `pin_write` | row, i livello | — | no | riga in `OUTPUT` | IO-02 |
| `0x0101` | `pin_read` | row | i livello | no | riga in `INPUT` o `OUTPUT` | IO-02 |
| `0x0102` | `pin_voltage` | row | f volt | no | riga in `INPUT` | IO-02 |
| `0x0200` | `bus_transfer` | i bus, i indirizzo, buf tx, i tx_len, buf rx, i rx_len, i timeout_ms | i status | sì | bus + indirizzo | IO-03 |
| `0x0300` | `pulse_send` | row, buf elementi, i quanti | i status | sì | periferica impulsi sulla riga | IO-04 |
| `0x0301` | `pulse_receive` | row, buf elementi, i massimo, i timeout_ms, i silenzio_us | i quanti, i status | sì | periferica impulsi sulla riga | IO-04 |
| `0x0400` | `publish` | topic, valore (i o f) | — | no | topic con proprietario questo capitolo | VM-05 |
| `0x0401` | `publish_bytes` | topic, buf, i len (≤ 8) | — | no | come sopra | VM-05 |
| `0x0402` | `read` | topic | valore, i qualità | no | topic dichiarato | VM-05 |
| `0x0403` | `wait_topic` | topic, i timeout_ms | valore, i status | sì | iscrizione dichiarata | VM-05, SCH-02 |
| `0x0404` | `set_filter` | topic, f banda morta, i frequenza max Hz, f soglia (NaN = nessuna) | — | no | iscrizione dichiarata | VM-05 |
| `0x0500` | `configure_row` | row, i `RowMode` | i status | sì (assestamento) | riga dichiarata con quel modo | ROW-02 |
| `0x0501` | `row_state` | row | i `RowState` | no | riga dichiarata | ROW-02 |
| `0x0502` | `recover` | — | i status | no | — | SAF-04 |
| `0x0600` | `measure_level` | row | i livello, i status | sì | riga in `INPUT`, risorsa di misura | MEAS-01 |
| `0x0601` | `measure_voltage` | row | f volt, i status | sì | come sopra | MEAS-01 |
| `0x0602` | `start_continuous` | row, i tipo (0 livello, 1 tensione), i intervallo_ms, topic | i status | no | come sopra + topic proprio | MEAS-02 |
| `0x0603` | `stop_measure` | row | — | no | — | MEAS-02 |
| `0x0604` | `measure_frequency` | row, i finestra_ms | f Hz, i status | sì | riga in `INPUT`, cattura fronti | MEAS-02 |
| `0x0605` | `set_reference` | row, f volt | f volt reali, i status | sì | riga in `NET`, generatore | GEN-01 |
| `0x0606` | `square_wave` | row, f Hz, i duty % | f Hz reali, i status | no | riga in `OUTPUT`, PWM | GEN-02 |
| `0x0607` | `generator_stop` | row | — | no | — | GEN-01 |
| `0x0700` | `buf_get16` | buf, i indice, i big-endian (0/1) | i valore | no | — | VM-05 |
| `0x0701` | `buf_set16` | buf, i indice, i valore, i big-endian | — | no | — | VM-05 |
| `0x0702` | `buf_crc8` | buf, i inizio, i len, i polinomio | i crc | no | — | VM-05 |
| `0x0703` | `buf_copy` | buf dst, i dst_idx, buf src, i src_idx, i len | — | no | — | VM-05 |
| `0x0704` | `buf_fill` | buf, i valore | — | no | — | VM-05 |
| `0x0800` | `log1` | i livello, i message_id, valore | — | no | — | LOG-03 |
| `0x0801` | `log2` | i livello, i message_id, valore, valore | — | no | — | LOG-03 |
| `0x0900` | `device_command` | i device_id, i comando, i argomento | i risultato, i status | sì (max 100 ms remoto, D36) | dispositivo in topologia | DEV-02, DEV-04 |
| `0x0901` | `next_command` | i timeout_ms | i comando, i argomento, i token, i status | sì | solo capitoli driver | DEV-02 |
| `0x0902` | `command_reply` | i token, i risultato, i status | — | no | solo capitoli driver | DEV-02 |
| `0x0903` | `binding` | i campo (0 bus, 1 indirizzo, 2–4 righe, 5 device_id) | i valore (0xFF = nessuno) | no | solo capitoli driver | DEV-01 |
| `0x0904` | `report_error` | i codice (0x80xx–0xFFxx) | — | no | solo capitoli driver | DEV-03 |

`0x09xx` **Dispositivi** è una famiglia nuova rispetto a [[dati_1_bytecode]] (la tabella delle famiglie va letta con questa riga in più). `RowMode` e `RowState`: [[dati_5_strutture_interne#Stato della riga]]. Bus: `0` I2C utente (Qwiic), `1` SPI di espansione, `2` UART (indirizzo ignorato); per SPI l'indirizzo è il numero di chip select (0 = IO33). L'I2C interno non è accessibile ai programmi.

## Elementi degli impulsi

Un elemento è un intero da 32 bit nel buffer (4 byte, little-endian): bit 31 = livello, bit 0–30 = durata in unità da 100 ns (max ~214 s). Al massimo 256 elementi per sequenza.

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D88 · Servizi di `api_level` 1: **come nella tabella; famiglia `0x09xx` Dispositivi aggiunta; errori di programma = trap, errori esterni = `status`**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
