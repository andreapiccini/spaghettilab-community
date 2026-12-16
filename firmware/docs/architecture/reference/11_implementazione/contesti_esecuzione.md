---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, contesti, fiducia]
---

# 11.7 · Implementazione · Contesti di esecuzione

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[scelte_implementazione]] · Avanti: [[verifica_e_fatto]]

Un **contesto** è un filo di esecuzione del firmware (sulla scheda: un task creato con `hal_context_create`). Ogni blocco gira in **un solo contesto**: le sue funzioni si chiamano solo da lì, salvo quelle segnate "da ogni contesto". I protothread non sono contesti: girano tutti dentro `runtime`.

```mermaid
flowchart LR
    subgraph GU["Gruppo utente"]
        RT["runtime<br/>loop continuo"]
    end
    subgraph GS["Gruppo sistema"]
        SAF["safety<br/>1 ms"]
        COM["comm<br/>USB"]
        CAN["can<br/>CAN"]
        SYS["system<br/>10 ms"]
    end
    ISR(["Interrupt"]) -- anello --> RT
    ISR -- "Alert: EN basso" --> SAF
    COM -- "coda comandi" --> RT
    RT -- "coda I2C interno" --> SAF
    RT & SAF & COM & CAN & SYS -- "publish" --> BUS[("internal_bus")]
```

## I contesti

| Contesto | Gruppo | Priorità | Quando gira | Blocchi che ci vivono |
|----------|------|----------|-------------|------------------------|
| interrupt | — | hardware | a ogni evento | solo parti immediate: anello degli interrupt (HAL-12), Alert IO36 → `VPORT_EN` basso |
| `safety` | sistema | 5 (la più alta) | ogni 1 ms, dal timer | `power` (misura V/I), `safety_supervisor`, **proprietario del bus I2C interno** (INA226, espansori, matrice) |
| `runtime` | utente | 1 (la più bassa) | loop continuo; dorme fino al prossimo risveglio | smistatore degli interrupt, `scheduler`, `interpreter`, `io_access`, `device_registry`, `row_manager`, `meter`, `generator`, `debug_control`, esecuzione dei comandi di `program_manager` |
| `comm` | sistema | 3 | a byte arrivati dalla USB, almeno ogni 10 ms | `flow_channel`, `message_codec`, `settings`, ricezione e verifica di `program_manager`, `firmware_update`, `mode_manager` |
| `can` | sistema | 3 | a frame arrivato, almeno ogni 1 ms | `can_bridge`, `topology_discovery`, budget di `power` (quote) |
| `system` | sistema | 2 | ogni 10 ms | `led_manager` (50 Hz), `health_supervisor` (100 ms, nutre il watchdog), `diagnostics` (invio log, scatola nera), controllo qualità del bus interno (100 ms) |

Ogni contesto è una funzione di giro (`round_<contesto>` in `app/entry/contexts.c`, CTX-01): la piattaforma la chiama di continuo; il giro aspetta una voce sulla coda del contesto (o il timer) e poi chiama i `<modulo>_round` dei blocchi della tabella. Pila di ogni contesto: 8 KB (`runtime` 16 KB). Al PC (`platform/sim`) i contesti sono thread, oppure il test li chiama a mano uno dopo l'altro.

**Gruppi di fiducia.** Il gruppo **sistema** contiene tutto ciò che protegge la scheda e parla con l'esterno; il gruppo **utente** contiene solo `runtime`, cioè i programmi e i loro driver. Un errore o un carico eccessivo nel gruppo utente non deve mai ritardare il gruppo sistema: per questo `safety` ha la priorità più alta e ogni scrittura sull'hardware delle righe passa da `safety` (C4).

## Come si mettono i contesti sul micro

L'architettura dice solo **gruppo e priorità**. Come i gruppi diventano core lo decide la piattaforma (`platform/<micro>/`), dentro `hal_context_create`.

| Micro | Gruppo sistema | Gruppo utente | Note |
|-------|----------------|---------------|------|
| ESP32-S3 (due core, scelta attuale) | core 0 | core 1 | come deciso l'08/12: "core divisi per fiducia"; il core 1 è solo per i programmi |
| micro con un core | stesso core | stesso core | contano solo le priorità: tutto il gruppo sistema interrompe `runtime`, che ha la priorità più bassa; il watchdog si nutre da `system`, quindi un programma che non cede non blocca la scheda |
| al PC (`platform/sim`) | thread | thread | oppure il test chiama i contesti a mano |

## Come si parlano

| Dal contesto | Al contesto | Come | Esempio |
|--------------|-------------|------|---------|
| ognuno | ognuno | `internal_bus_publish` / `read`: **da ogni contesto**, protetti da un lucchetto breve (`hal_lock`) | `power` pubblica la tensione |
| `comm` | `runtime` | coda `runtime_commands` (16 posti), eseguita **a fine turno**; la risposta a Flow la manda `runtime` con `flow_channel_send` (da ogni contesto) | `Start`, `Stop`, `SetRows`, `Breakpoint`, scambio di programma |
| `runtime` | `safety` | coda `i2c_internal_requests` (16 posti) con avviso di fine nella coda del richiedente | `row_manager` scrive i gate |
| interrupt | `runtime` | anello degli interrupt + avviso (HAL-12) | fronte su una riga |
| interrupt | `safety` | Alert IO36: l'interrupt porta `VPORT_EN` basso (stacca tutta l'uscita) e avvisa `safety` | corto |
| `can` | `runtime` | coda `runtime_commands` | comando remoto a un driver |
| ognuno | `system` | `diagnostics_log` (da ogni contesto, anello con lucchetto) | log |

## Regole

| # | Regola |
|---|--------|
| C1 | Un blocco gira in un solo contesto; le funzioni "da ogni contesto" sono solo: `internal_bus_publish`/`read`, `diagnostics_log`, `flow_channel_send`, `health_supervisor_heartbeat`, `settings_read` |
| C2 | Un contesto può fermarsi ad aspettare (coda, timer); un protothread mai (D66) |
| C3 | Il lucchetto si tiene per pochi µs e mai durante un'attesa o una chiamata alla HAL |
| C4 | Solo `safety` usa il bus I2C interno; gli altri gli chiedono il lavoro in coda |
| C5 | Ogni contesto manda un segno di vita a `health_supervisor` almeno una volta per periodo ([[dati_9_tabelle_sistema#Tempi massimi dei segni di vita]]) |

## Bilancio del ciclo di 1 ms (`safety`)

| Passo | Tempo |
|-------|-------|
| Lettura INA226 (corrente + tensione, 2 registri a 400 kHz) | ~250 µs |
| Valutazione soglie | < 20 µs |
| Richieste I2C degli altri (al massimo una per ciclo) | ~200 µs |
| Margine | ~500 µs |

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D83 · Contesti: **sei contesti in due gruppi di fiducia (sistema, utente) con le priorità della tabella; i core li sceglie la piattaforma: su ESP32-S3 sistema = core 0, utente = core 1 (scelta dell'08/12); su un micro a un core contano solo le priorità**
- D84 · Bus I2C interno: **di proprietà di `safety`; gli altri chiedono in coda**
- D85 · Comandi verso i protothread: **coda `runtime_commands` eseguita a fine turno**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


### Verifica della coda SetRows (15 dicembre 2026)

Implementato il percorso Comm → coda Runtime esistente → row_manager. Comm copia solo32byte di righe/modi; Runtime ricontrolla modalità, proprietà e sessione prima dell'ammissione. Il risultato segue il readback, non l'inserimento in coda. Nessun Frame aggiuntivo, allocazione heap o nuovo contesto. I test simulati coprono16 righe, proprietario estraneo, takeover USB/CAN, annullamento di comandi in coda, errore con Hi-Z, update/reset e deduplicazione, cattura attiva e isolamento prima del riavvio del programma. Compilazioni ESP32 board/bench/demo superate. Rimangono integrazione Flow wireless, BLE, altri audit e test fisici; checkpoint complessivo102/106 invariato.
