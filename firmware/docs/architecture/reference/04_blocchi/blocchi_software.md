---
tipo: architettura
livello: 4
area: []
aggiornato: 2026-12-11
tags: [architettura, blocchi, firmware]
---

# 4.1 · Blocchi software

[[00_indice|Indice]] · [[moc_blocchi|Cap. 4 · Blocchi software]] · Indietro: [[moc_blocchi]] · Avanti: [[esempio_temperatura_led]]

Ogni funzionalità della pagina 3 diventa uno o più blocchi software, ognuno in uno strato della pagina 1.

```mermaid
flowchart TB
    subgraph APP["Application"]
        direction LR
        GP["Gestore programmi"]
        INT["Interprete"]
        SCH["Scheduler protothread"]
        DBG["Controllo debug"]
        MOD["Gestore modalità"]
    end

    subgraph MW["Middleware"]
        direction LR
        IO["Accesso I/O"]
        RIG["Gestore righe"]
        LED["Gestore LED"]
        SUP["Supervisore sicurezza"]
        PWR["Misura alimentazione"]
        BUD["Budget alimentazione"]
        MIS["Misuratore"]
        GEN["Generatore"]
        REG["Registro dispositivi"]
        BUS["Bus pub/sub interno"]
        CF["Canale Flow"]
        MSG["Codifica messaggi"]
        CAN["Ponte CAN"]
        TOP["Scoperta e topologia"]
        IMP["Impostazioni"]
        UPD["Aggiornamento firmware"]
        HLT["Supervisore salute"]
        DIA["Diagnostica"]
    end

    subgraph HAL["HAL"]
        direction LR
        H1["Pin · bus · impulsi · tempo"]
        H2["Analogico · PWM · cattura"]
        H3["USB · CAN · Wi-Fi e BLE (futuro)"]
        H4["Memoria · avvio · watchdog · interrupt"]
    end

    subgraph BSP["BSP / Platform"]
        direction LR
        B1["Mappa righe e pin"]
        B2["Limiti hardware"]
        B3["Avvio e slot firmware"]
    end

    APP --> MW --> HAL --> BSP

    style APP fill:#eef3ff,stroke:#9fb3f0
    style MW fill:#d9e7d4,stroke:#8db07a
    style HAL fill:#fbe6cf,stroke:#d9a441
    style BSP fill:#e3d6e8,stroke:#9b7fae
```

## 1 · Righe

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Gestore righe | Middleware | Modo di ogni riga, cambio sicuro, combinazioni vietate, stato. | HAL pin/bus, Bus interno |
| Gestore LED | Middleware | Colore e lampeggio per riga. | HAL pin/bus |
| Mappa righe e pin | BSP | Dove si trova fisicamente ogni riga. | — |

## 2 · Sicurezza e alimentazione

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Misura alimentazione | Middleware | Legge V e I di continuo. | HAL analogico/bus |
| Supervisore sicurezza | Middleware | Soglie, filtro picchi, distacco, ripartenza su comando. Gira indipendente dal programma. | Misura alimentazione, Gestore righe, Bus interno |
| Budget alimentazione | Middleware | Divide la potenza tra schede. | Ponte CAN, Supervisore |
| Limiti hardware | BSP | Il limite fisso della scheda. | — |

## 3 · Misura e generazione

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Misuratore | Middleware | Letture digitali e analogiche, cattura di campioni. | HAL analogico/cattura, Gestore righe |
| Generatore | Middleware | Riferimento e onda quadra. | HAL PWM/analogico, Gestore righe |

## 4 · Dispositivi

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Driver (bytecode) | Application | Il codice di ogni sensore, mandato da Flow. | Interprete |
| Accesso I/O | Middleware | Istruzioni pin, bus, impulsi, tempo; solo su righe configurate. | Gestore righe, HAL |
| Registro dispositivi | Middleware | Dove sta ogni dispositivo, stato, inserimento a caldo, scoperta moduli. | Bus interno, Ponte CAN |
| Bus pub/sub interno | Middleware | Eventi e valori con timestamp; una coda per iscritto. | Tutti |

## 5 · Esecuzione

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Gestore programmi | Application | Riceve, verifica, slot attivo/nuovo, avvio automatico, eliminazione. | Canale Flow, Impostazioni |
| Interprete | Application | Esegue le istruzioni, con isolamento. | Accesso I/O, Bus interno |
| Scheduler protothread | Application | Ciclo continuo, risvegli, cessione ogni N istruzioni. | Interprete, Bus interno |
| Controllo debug | Application | Avvia, ferma, pausa, passo-passo, breakpoint. | Interprete, Canale Flow |

## 6 · Comunicazione

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Canale Flow | Middleware | Collegamento con Flow su un canale di comunicazione: oggi USB, più avanti anche Wi-Fi e Bluetooth, con gli stessi messaggi. | HAL USB / radio, Codifica messaggi |
| Canale radio Wi-Fi / BLE | Middleware | Futuro: un canale come gli altri; stessi messaggi, stesso ponte verso il bus interno, stesse iscrizioni. | HAL radio, Codifica messaggi |
| Codifica messaggi | Middleware | Formato unico per tutti i canali. | Canale Flow, Ponte CAN |
| Ponte CAN | Middleware | Bus interno ↔ altre schede, solo topic con iscritti remoti. | HAL CAN, Bus interno |
| Scoperta e topologia | Middleware | Trova le schede, confronta con la topologia di Flow. | Ponte CAN, Registro dispositivi |

## 7 · Sistema

| Blocco | Strato | Cosa fa | Parla con |
|--------|--------|---------|-----------|
| Gestore modalità | Application | Avvio e scelta normale / idle / attesa / sicura / recupero; LED della modalità. | Supervisore salute, Impostazioni |
| Impostazioni | Middleware | Salva e ricarica, solo su comando da Flow. | HAL memoria |
| Aggiornamento firmware | Middleware | Riceve e verifica l'immagine, ritorno alla precedente. | Canale Flow, HAL memoria |
| Supervisore salute | Middleware | Watchdog per ogni parte, memoria e carico, riavvio pulito. | HAL watchdog, tutti |
| Diagnostica | Middleware | Log, scatola nera, informazioni scheda. | Bus interno, HAL memoria |

## Collegamenti
### Per area
- 1 · Righe: [[flussi_1_righe|flussi]] (→ cap. 5) · [[sequenze_1_righe|sequenze]] (→ cap. 6) · [[interno_9_gestore_righe]] (→ cap. 8)
- 2 · Sicurezza e alimentazione: [[flussi_2_sicurezza|flussi]] (→ cap. 5) · [[sequenze_2_sicurezza|sequenze]] (→ cap. 6) · [[interno_6_supervisore_sicurezza]] (→ cap. 8) · [[interno_13_alimentazione]] (→ cap. 8)
- 3 · Misura e generazione: [[flussi_3_misura|flussi]] (→ cap. 5) · [[sequenze_3_misura|sequenze]] (→ cap. 6) · [[interno_10_misura_generazione]] (→ cap. 8)
- 4 · Dispositivi: [[flussi_4_dispositivi|flussi]] (→ cap. 5) · [[sequenze_4_dispositivi|sequenze]] (→ cap. 6) · [[interno_3_bus_interno]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_11_accesso_io]] (→ cap. 8)
- 5 · Esecuzione: [[flussi_5_esecuzione|flussi]] (→ cap. 5) · [[sequenze_5_esecuzione|sequenze]] (→ cap. 6) · [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_7_caricatore]] (→ cap. 8) · [[interno_17_controllo_debug]] (→ cap. 8)
- 6 · Comunicazione: [[flussi_6_comunicazione|flussi]] (→ cap. 5) · [[sequenze_6_comunicazione|sequenze]] (→ cap. 6) · [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- 7 · Sistema: [[flussi_7_sistema|flussi]] (→ cap. 5) · [[sequenze_7_sistema|sequenze]] (→ cap. 6) · [[interno_14_salute_diagnostica]] (→ cap. 8) · [[interno_15_avvio_impostazioni]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8)

### Vedi anche
- Esempio guidato: [[esempio_temperatura_led]]
- Classi di dispositivo (contratti dei driver): [[dati_6_classi_dispositivo]] (→ cap. 7)
- Funzioni offerte da ogni blocco: [[interfacce_blocchi]] (→ cap. 11)
