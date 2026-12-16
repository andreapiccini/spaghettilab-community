---
tipo: architettura
livello: 6
area: [sicurezza]
aggiornato: 2026-12-11
tags: [architettura, area/sicurezza, firmware, sequenze, sicurezza]
---

# 6.2 · Sequenze · Sicurezza e alimentazione

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_1_righe]] · Avanti: [[sequenze_3_misura]]

## Misura continua
Gira da sola, senza il programma utente.

```mermaid
sequenceDiagram
    participant PWR as Misura alimentazione
    participant HAL as HAL analogico/bus
    participant SUP as Supervisore sicurezza
    participant BUS as Bus interno
    loop ogni 1 ms
        PWR->>HAL: leggi V e I
        HAL-->>PWR: valori
        PWR->>SUP: nuova misura
        PWR->>BUS: pubblica V e I
    end
```

## Corto circuito
Scenario trasversale: allarme hardware, distacco immediato, avviso.

```mermaid
sequenceDiagram
    participant HAL as HAL interrupt
    participant SUP as Supervisore sicurezza
    participant GR as Gestore righe
    participant LED as Gestore LED
    participant BUS as Bus interno
    participant DIA as Diagnostica
    participant F as Flow
    HAL->>SUP: allarme corrente
    SUP->>SUP: oltre filtro tempo?
    SUP->>GR: stacca righe coinvolte
    GR->>HAL: righe in Hi-Z
    GR-->>SUP: staccate
    SUP->>LED: errore
    SUP->>DIA: registro interventi
    SUP->>BUS: evento distacco
    BUS-->>F: evento
    Note over SUP: attende comando di ripartenza
```

## Avviso su soglia utente
Superato il limite utente al livello avviso: nessun distacco.

```mermaid
sequenceDiagram
    participant PWR as Misura alimentazione
    participant SUP as Supervisore sicurezza
    participant BUS as Bus interno
    participant F as Flow
    PWR->>SUP: misura
    SUP->>SUP: oltre limite utente, livello avviso
    SUP->>BUS: evento avviso
    BUS-->>F: avviso
```

## Ripartenza
Solo con comando esplicito e causa sparita.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant SUP as Supervisore sicurezza
    participant PWR as Misura alimentazione
    participant GR as Gestore righe
    F->>CF: ripartenza
    CF->>SUP: ripartenza
    SUP->>PWR: misura attuale
    PWR-->>SUP: valori
    alt causa sparita
        SUP->>GR: ripristina modi con cambio sicuro
        GR-->>SUP: fatto
        SUP-->>F: ripartita
    else causa presente
        SUP-->>F: rifiutata
    end
```

## Impostare il limite utente
Il limite arriva da Flow e non può superare quello fisso.

```mermaid
sequenceDiagram
    participant F as Flow
    participant IMP as Impostazioni
    participant SUP as Supervisore sicurezza
    participant BSP as BSP limiti hardware
    F->>IMP: nuovo limite utente
    IMP->>SUP: verifica
    SUP->>BSP: limite fisso
    BSP-->>SUP: valore
    SUP-->>IMP: valido o no
    IMP-->>F: esito
```

## Alimentazione condivisa
La quota si chiede alle altre schede.

```mermaid
sequenceDiagram
    participant BUD as Budget alimentazione
    participant CAN as Ponte CAN
    participant A as Altra scheda
    participant SUP as Supervisore sicurezza
    BUD->>CAN: chiedi budget libero
    CAN->>A: richiesta
    A-->>CAN: budget libero
    CAN-->>BUD: budget libero
    alt basta
        BUD->>CAN: annuncia quota
        BUD->>SUP: nuova quota
    else non basta
        BUD->>SUP: richiesta negata
    end
```

## Collegamenti
### Area 2 · Sicurezza e alimentazione
- Funzionalità: [[funzionalita_blocchi#2 · Sicurezza e alimentazione]]
- Componenti: [[blocchi_software#2 · Sicurezza e alimentazione]]
- Flussi: [[flussi_2_sicurezza]]
- Interno: [[interno_6_supervisore_sicurezza]] (→ cap. 8) · [[interno_13_alimentazione]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
