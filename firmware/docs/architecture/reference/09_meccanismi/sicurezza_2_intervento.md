---
tipo: architettura
livello: 9
area: [sicurezza, righe]
aggiornato: 2026-12-12
tags: [architettura, area/sicurezza, area/righe, firmware, meccanismi, sicurezza]
---

# 9.7.2 · Supervisore di sicurezza · Intervento e ripartenza

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[sicurezza_1_modello]] · Avanti: [[sicurezza_3_esempi]]

Due strade per accorgersi di un problema, una per rimettere a posto.

## Due strade

```mermaid
flowchart TB
    subgraph Rapida["Strada rapida: allarme hardware"]
        A1([Pin di allarme]) --> A2[Interrupt: stacca l'uscita subito]
        A2 --> A3[Segnala al Supervisore]
    end
    subgraph Ciclo["Strada del ciclo: ogni periodo"]
        B1([Misure V e I]) --> B2[Confronta con le soglie]
        B2 --> B3{Intervento?}
    end
    A3 --> C[Stato: intervento]
    B3 -- sì --> C
    C --> D[Righe interessate: staccate e bloccate]
    D --> E[LED di guasto]
    E --> F[Evento sul bus interno e Guasto a Flow]
    F --> G[Log e scatola nera]
```

| Strada | Quanto è veloce | Per cosa |
|--------|-----------------|----------|
| Rapida | tempo di un interrupt | corto sull'uscita |
| Ciclo | un periodo + filtro di tempo | sovraccarichi lenti, una riga sola |

Nell'interrupt si stacca e basta: la parte immediata porta `VPORT_EN` (IO34) basso, cioè spegne tutta l'uscita VPORT. Il resto (righe in Hi-Z e bloccate, LED, eventi, log) lo fa il Supervisore nel contesto `safety`; VPORT si riaccende alla ripartenza ([[contesti_esecuzione]] (→ cap. 11)).

## Controllo prima di un cambio di riga

```mermaid
flowchart TB
    A([Richiesta di cambio]) --> B{Uscita bloccata?}
    B -- sì --> N([Rifiuta])
    B -- no --> C{Combinazione vietata?}
    C -- sì --> N
    C -- no --> D{Corrente disponibile sufficiente?}
    D -- no --> N
    D -- sì --> E[Prima stacca, poi collega]
    E --> S([Fatto])
```

## Ripartenza

```mermaid
flowchart TB
    A([Comando di ripartenza da Flow o dal programma]) --> B{Causa sparita?<br/>misura sotto la soglia}
    B -- no --> R([Rifiuta, resta bloccata])
    B -- sì --> C{Troppe ripartenze in poco tempo?}
    C -- sì --> R
    C -- no --> D[Sblocca]
    D --> E[Righe tornano al modo richiesto dal programma]
    E --> F([Evento: ripartita])
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_2_sicurezza]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_6_supervisore_sicurezza]] · [[interno_9_gestore_righe]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D4 · Chi può chiedere la ripartenza: **programma e Flow; oltre il limite solo Flow**
- D3 · Ripartenze dopo un intervento: **al massimo 3 in 60 s, poi serve un comando da Flow**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
