---
tipo: architettura
livello: 5
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, esecuzione, firmware, flussi]
---

# 5.5 · Flussi · Esecuzione

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_4_dispositivi]] · Avanti: [[flussi_6_comunicazione]]

## Ricevere e verificare il programma

```mermaid
flowchart TB
    A([Programma da Flow]) --> B[Scrivi nello slot nuovo]
    B --> C{Integro?}
    C -- no --> E([Rifiuta e avvisa Flow])
    C -- sì --> D{Compatibile con questo firmware?}
    D -- no --> E
    D -- sì --> F([Pronto per lo scambio])
```

## Scambio di slot

```mermaid
flowchart TB
    A([Programma nuovo pronto]) --> B[Ferma il programma attivo<br/>a fine giro]
    B --> C[Avvia lo slot nuovo]
    C --> D{Parte senza errori?<br/><small>prova 5 s</small>}
    D -- sì --> E[Diventa l'attivo e si salva] --> OK([Fatto])
    D -- no --> F[Torna allo slot precedente] --> G([Avvisa Flow])
```

## Avvio automatico

```mermaid
flowchart TB
    A([Accensione]) --> B{Programma salvato valido?}
    B -- no --> C([Attesa di Flow])
    B -- sì --> D{Modalità normale?}
    D -- no --> C
    D -- sì --> E([Avvia l'ultimo programma])
```

## Ciclo dei protothread

```mermaid
flowchart TB
    A([Inizio giro]) --> B[Prendi il prossimo protothread]
    B --> C{Pronto? Tempo scaduto o evento arrivato}
    C -- no --> F
    C -- sì --> D[Esegui fino a N istruzioni<br/>o a un'attesa]
    D --> F{Altri protothread nel giro?}
    F -- sì --> B
    F -- no --> A
```

## Cessione del turno

```mermaid
flowchart TB
    A([Esegui istruzione]) --> B{Istruzione di attesa?}
    B -- sì --> C[Salva il punto e dormi] --> Z([Prossimo protothread])
    B -- no --> D[Conta +1]
    D --> E{Arrivato a N?<br/><small>N = 1000</small>}
    E -- sì --> F[Salva il punto, riprende al giro dopo] --> Z
    E -- no --> A
```

## Isolamento

```mermaid
flowchart TB
    A([Accesso del protothread]) --> B{Dentro le sue risorse?}
    B -- sì --> OK([Continua])
    B -- no --> C[Ferma solo questo protothread]
    C --> D[Errore a Flow con il punto]
    D --> E([Gli altri continuano])
```

## Controllo da Flow

```mermaid
flowchart TB
    A([Comando]) --> B{Quale?}
    B -- avvia --> C[Avvia i protothread]
    B -- ferma --> D[Ferma tutto e porta in stato sicuro]
    B -- pausa --> F[Sospendi a fine istruzione]
    B -- passo --> G[Esegui un'istruzione e sospendi]
    B -- breakpoint --> H[Imposta il punto di arresto]
    C & D & F & G & H --> R([Stato a Flow])
```

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]] (→ cap. 6)
- Interno: [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_7_caricatore]] (→ cap. 8) · [[interno_17_controllo_debug]] (→ cap. 8)
- Dati: [[dati_1_bytecode]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
