---
tipo: architettura
livello: 2
area: []
aggiornato: 2026-12-11
tags: [architettura, firmware, funzioni]
---

# 2.1 · Funzioni della scheda

[[00_indice|Indice]] · [[moc_funzioni|Cap. 2 · Funzioni della scheda]] · Indietro: [[moc_funzioni]] · Avanti: [[moc_funzionalita]]

```mermaid
flowchart TB
    FLOW["Flow"]
    ALTRE["Altre schede"]
    RETE["Rete"]

    COM["6 · Comunicazione"]

    subgraph CENTRO[" "]
        direction LR
        ESE["5 · Esecuzione"]
        DIS["4 · Dispositivi"]
        SIS["7 · Sistema"]
    end

    subgraph BASSO[" "]
        direction LR
        RIG["1 · Righe"]
        SIC["2 · Sicurezza e alimentazione"]
        MIS["3 · Misura e generazione"]
    end

    BB["Breadboard e componenti dell'utente"]

    FLOW & ALTRE & RETE --> COM
    COM --> CENTRO
    CENTRO --> BASSO
    BASSO --> BB

    style COM fill:#eef3ff,stroke:#9fb3f0
    style CENTRO fill:#d9e7d4,stroke:#8db07a
    style BASSO fill:#fbe6cf,stroke:#d9a441
    style BB fill:#e8e8e8,stroke:#444444
```

| Blocco | Cosa fa |
|--------|---------|
| 1 · Righe | Collega ogni riga a VCC, GND, ingresso o la lascia libera (Hi-Z); riconosce il componente e accende i LED. |
| 2 · Sicurezza e alimentazione | Misura tensioni e correnti, controlla le soglie, stacca in caso di corto e divide l'alimentazione condivisa. |
| 3 · Misura e generazione | Legge segnali analogici e digitali; genera riferimenti e onde quadre per il debug. |
| 4 · Dispositivi | Gestisce sensori, attuatori e moduli (magnetici, Qwiic) e scopre quelli collegati. |
| 5 · Esecuzione | Riceve il programma da Flow e lo esegue nell'interprete a ciclo continuo. |
| 6 · Comunicazione | Parla con Flow via USB-C, con le altre schede via CAN (trasparente all'utente) e con la rete via Wi-Fi (es. MQTT). |
| 7 · Sistema | Impostazioni, aggiornamento firmware via USB con avvio sicuro, supervisione e watchdog. |
