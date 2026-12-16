---
tipo: architettura
livello: 8
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, firmware, flow, interno]
---

# 8.5 · Interno · Canale Flow

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_4_ponte_can]] · Avanti: [[interno_6_supervisore_sicurezza]]

Riceve i messaggi da Flow, li smonta e li smista; manda risposte e notifiche.

**Usa:** formato messaggi ([[dati_2_protocollo_flow]]).

**Approfondimento:** [[canale_1_collegamento]] (→ cap. 9) · [[segnali_4_ponte_flow]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Canale Flow e codifica messaggi|Canale Flow e codifica messaggi]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Ricezione

```mermaid
flowchart TB
    A([Byte da HAL USB]) --> B[Accumula fino al delimitatore]
    B --> C{Pacchetto completo?}
    C -- no --> A
    C -- sì --> D{Integro?}
    D -- no --> E[Scarta, Errore a Flow]
    D -- sì --> F[Decodifica]
    F --> G{Campo scheda indicato<br/>e diverso da questa?}
    G -- sì --> H[Ponte CAN: Tunnel]
    G -- no --> I{Messaggio a pezzi?}
    I -- sì --> J[[Ricomposizione]]
    I -- no --> K[[Smistamento]]
    J --> K
```

## Ricomposizione

```mermaid
flowchart TB
    A([Pezzo con indice]) --> B{Indice atteso?}
    B -- no --> E[Chiedi di nuovo il pezzo]
    B -- sì --> C[Passa il pezzo al destinatario]
    C --> D[Conferma: Ricevuto]
    D --> F{Ultimo pezzo?}
    F -- sì --> G([Fine: controllo di integrità totale])
    F -- no --> H([Attendi il prossimo])
```

## Smistamento

```mermaid
flowchart TB
    A([Messaggio]) --> B{Gruppo}
    B -- Pacchetto --> P[Gestore programmi]
    B -- Topologia --> T[Scoperta e topologia]
    B -- Righe --> R[Gestore righe]
    B -- "Bus interno" --> U[Bus interno]
    B -- Misura --> M[Misuratore]
    B -- Debug --> D[Controllo debug]
    B -- Impostazioni --> I[Impostazioni]
    B -- Firmware --> F[Aggiornamento firmware]
    B -- Sistema --> S[Gestore modalità / Diagnostica]
    P & T & R & U & M & D & I & F & S --> Z([Risposta con lo stesso numero])
```

## Invio

```mermaid
flowchart TB
    A([Risposta o notifica]) --> B[Codifica]
    B --> C{Coda di uscita piena?}
    C -- sì --> D{È una risposta o un guasto?}
    D -- sì --> E[Togli una notifica meno importante] --> F
    D -- no --> G[Scarta, persi +1]
    C -- no --> F[Metti in coda]
    F --> H[Delimita e invia via HAL USB]
```

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]]
- Interno: [[interno_4_ponte_can]] · [[interno_12_scoperta_topologia]]
- Dati: [[dati_2_protocollo_flow]] · [[dati_3_protocollo_can]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_2_protocollo_flow]]
