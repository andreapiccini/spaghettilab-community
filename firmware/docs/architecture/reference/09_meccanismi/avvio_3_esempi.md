---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, avvio, esempio]
---

# 9.9.3 · Avvio e modalità · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[avvio_2_sequenza]] · Avanti: [[firmware_1_slot]]

## 1 · Accensione senza PC

```mermaid
sequenceDiagram
    participant MOD as Gestore modalità
    participant S as Sicurezza
    participant L as Caricatore
    participant P as Programma
    MOD->>S: avvia
    MOD->>MOD: controllo hardware ok, impostazioni
    MOD->>L: programma attivo valido?
    L-->>MOD: sì
    MOD->>P: avvia
    Note over MOD: modalità normale
```

## 2 · Programma che fa ripartire la scheda di continuo

```mermaid
sequenceDiagram
    participant MOD as Gestore modalità
    participant F as Flow
    Note over MOD: riavvio per watchdog (3° di fila)
    MOD->>MOD: crash oltre il limite
    MOD->>MOD: modalità sicura, programma non avviato
    F->>MOD: Ciao
    MOD-->>F: Info: modalità sicura, causa
    F->>MOD: conferma
    MOD->>MOD: attesa (programma caricato ma fermo)
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_7_sistema]]

