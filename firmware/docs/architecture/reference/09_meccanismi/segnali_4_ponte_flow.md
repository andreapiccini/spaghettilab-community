---
tipo: architettura
livello: 9
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, flow, firmware, meccanismi, segnali]
---

# 9.1.4 · Segnali interni · Ponte Flow

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[segnali_3_ponte_can]] · Avanti: [[segnali_5_esempi]]

Flow vede i segnali come un iscritto e, per pochi segnali suoi, come un proprietario.

## I due ruoli di Flow

| Ruolo | Cosa fa | Esempio |
|-------|---------|---------|
| Iscritto | Osserva segnali per grafici, debug, registrazione | curva della temperatura |
| Proprietario | Pubblica solo segnali dichiarati come suoi | pulsante virtuale, valore impostato a mano |

Flow non può pubblicare un segnale di cui non è proprietario (regola S1).

## Messaggi

| Messaggio | Verso | Contenuto |
|-----------|-------|-----------|
| Iscrivi | Flow → scheda | segnale, frequenza massima, banda morta |
| Disiscrivi | Flow → scheda | segnale |
| Valori | scheda → Flow | gruppo di segnali con ora e qualità |
| Scrivi | Flow → scheda | segnale di Flow, valore |
| Elenco | scheda → Flow | segnali presenti, ruolo, persi |

Formato: [[dati_2_protocollo_flow]].

## Uscita verso Flow

```mermaid
flowchart TB
    A([Smistatore: segnale con Flow iscritto]) --> B{Filtri di Flow passati?}
    B -- no --> X([Salta])
    B -- sì --> C[Aggiungi al gruppo in preparazione]
    C --> D{Gruppo pieno o tempo scaduto?}
    D -- no --> Y([Aspetta])
    D -- sì --> E[Invia il gruppo]
    E --> F{Flow collegato a questa scheda?}
    F -- sì --> G[Canale Flow diretto]
    F -- no --> H[Tunnel CAN verso la scheda collegata a Flow]
```

## Ingresso da Flow

```mermaid
flowchart TB
    A([Scrivi da Flow]) --> B{Segnale di proprietà di Flow?}
    B -- no --> E([Rifiuta con errore])
    B -- sì --> C[Pubblica sul bus interno]
    C --> D[Smistamento normale]
```

## Flow si scollega

| Cosa | Effetto |
|------|---------|
| Iscrizioni di Flow | Tolte |
| Segnali di Flow | Qualità: non raggiungibile, iscritti avvisati |
| Programma | Continua a girare |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_2_protocollo_flow]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_5_canale_flow]]
- Scheda reale e standard (cap. 10) — più avanti: [[standard_scheda]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D31 · Invio dei valori a Flow: **un gruppo ogni 50 ms o ogni 1 KB**
- D32 · Segnali osservati insieme da Flow: **64**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
