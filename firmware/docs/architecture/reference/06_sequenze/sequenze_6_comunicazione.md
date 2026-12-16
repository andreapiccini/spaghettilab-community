---
tipo: architettura
livello: 6
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, comunicazione, firmware, sequenze]
---

# 6.6 · Sequenze · Comunicazione

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_5_esecuzione]] · Avanti: [[sequenze_7_sistema]]

## Messaggio da Flow
Ogni messaggio va al blocco giusto e torna una risposta.

```mermaid
sequenceDiagram
    participant F as Flow
    participant HAL as HAL USB
    participant CF as Canale Flow
    participant MSG as Codifica messaggi
    participant B as Blocco destinatario
    F->>HAL: byte
    HAL->>CF: byte
    CF->>MSG: decodifica
    MSG-->>CF: messaggio valido
    CF->>B: contenuto
    B-->>CF: risposta
    CF->>MSG: codifica
    CF->>HAL: byte
    HAL-->>F: risposta
```

## Invio della topologia
Flow manda la topologia; la scheda la confronta con la rete reale.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant TOP as Scoperta e topologia
    participant REG as Registro dispositivi
    F->>CF: topologia
    CF->>TOP: topologia
    TOP->>TOP: confronta con la rete reale
    TOP->>REG: dove sta ogni dispositivo
    TOP-->>F: uguale o differenze
```

## Ponte CAN in ingresso
Un topic da un'altra scheda viene ripubblicato in locale.

```mermaid
sequenceDiagram
    participant A as Altra scheda
    participant HAL as HAL CAN
    participant CAN as Ponte CAN
    participant MSG as Codifica messaggi
    participant BUS as Bus interno
    A->>HAL: frame
    HAL->>CAN: frame
    CAN->>MSG: decodifica
    MSG-->>CAN: topic + valore
    CAN->>BUS: ripubblica
```

## Scoperta delle schede
Annunci periodici, nuove schede segnalate a Flow.

```mermaid
sequenceDiagram
    participant TOP as Scoperta e topologia
    participant CAN as Ponte CAN
    participant A as Altra scheda
    participant F as Flow
    loop ogni 1 s
        TOP->>CAN: annuncio identificativo e capacità
        A-->>CAN: annuncio
        CAN-->>TOP: annuncio
    end
    TOP->>F: scheda nuova o sparita
```

## Scheda mancante
La topologia non corrisponde: dispositivi segnati non raggiungibili.

```mermaid
sequenceDiagram
    participant TOP as Scoperta e topologia
    participant REG as Registro dispositivi
    participant BUS as Bus interno
    participant F as Flow
    TOP->>TOP: scheda B assente
    TOP->>REG: dispositivi di B non raggiungibili
    REG->>BUS: eventi stato
    TOP->>F: differenza
```

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Interno: [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- Dati: [[dati_2_protocollo_flow]] (→ cap. 7) · [[dati_3_protocollo_can]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
