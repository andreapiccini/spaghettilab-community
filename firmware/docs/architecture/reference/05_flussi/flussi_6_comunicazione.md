---
tipo: architettura
livello: 5
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, comunicazione, firmware, flussi]
---

# 5.6 · Flussi · Comunicazione

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_5_esecuzione]] · Avanti: [[flussi_7_sistema]]

## Messaggio da Flow

```mermaid
flowchart TB
    A([Byte da USB]) --> B[Ricomponi il messaggio]
    B --> C{Valido?}
    C -- no --> E([Scarta e chiedi di ripetere])
    C -- sì --> D{Tipo?}
    D -- programma --> P[Gestore programmi]
    D -- driver --> Q[Registro dispositivi]
    D -- topologia --> T[Scoperta e topologia]
    D -- impostazioni --> I[Impostazioni]
    D -- firmware --> U[Aggiornamento firmware]
    D -- comando --> K[Blocco destinatario]
    P & Q & T & I & U & K --> R([Risposta a Flow])
```

## Messaggio verso Flow

```mermaid
flowchart TB
    A([Dato, evento, log o stato]) --> B{Flow collegato?}
    B -- no --> C([Resta nel log])
    B -- sì --> D[Codifica nel formato unico]
    D --> E{Coda piena?}
    E -- sì --> F[Scarta i meno importanti]
    E -- no --> G
    F --> G([Invia via USB])
```

## Ponte CAN

```mermaid
flowchart TB
    subgraph USCITA["Verso altre schede"]
        A([Publish locale]) --> B{Topic con iscritti remoti?}
        B -- no --> Z([Fine])
        B -- sì --> C[Codifica] --> D([Invia su CAN])
    end
    subgraph ENTRATA["Da altre schede"]
        E([Messaggio da CAN]) --> F{Topic che ci interessa?}
        F -- no --> Y([Ignora])
        F -- sì --> G[Decodifica] --> H([Ripubblica sul bus interno])
    end
```

## Scoperta delle schede

```mermaid
flowchart TB
    A([Accensione o ogni periodo]) --> B[Annuncia identificativo e capacità]
    B --> C[Ascolta gli annunci degli altri]
    C --> D{Scheda nuova o sparita?}
    D -- no --> A
    D -- sì --> E[Aggiorna l'elenco]
    E --> F([Segnala a Flow])
```

## Verifica della topologia

```mermaid
flowchart TB
    A([Topologia da Flow o rete cambiata]) --> B[Confronta rete reale e topologia]
    B --> C{Uguali?}
    C -- sì --> OK([Tutto regolare])
    C -- no --> D[Elenca le differenze<br/>es. scheda mancante]
    D --> E[Segna i dispositivi coinvolti come non raggiungibili]
    E --> F([Segnala a Flow])
```

## Wi-Fi e Bluetooth (futuro)
Previsti, fuori dalla v1 (D55, D76). Quando arriveranno, si aggiungono come canali: il flusso di ricezione e invio qui sopra resta lo stesso, cambia solo il trasporto sotto.

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]] (→ cap. 6)
- Interno: [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- Dati: [[dati_2_protocollo_flow]] (→ cap. 7) · [[dati_3_protocollo_can]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
