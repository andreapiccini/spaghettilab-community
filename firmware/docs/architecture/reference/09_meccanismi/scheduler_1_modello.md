---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, scheduler]
---

# 9.2.1 · Scheduler · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[segnali_5_esempi]] · Avanti: [[scheduler_2_giro]]

**Parte da:** [[interno_2_scheduler]] · [[interno_1_vm]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Lo scheduler decide quale protothread esegue la VM e quando. Qui: gli stati di un protothread e cosa riporta il controllo allo scheduler.

## Stati del protothread

```mermaid
stateDiagram-v2
    [*] --> Fermo: pacchetto caricato
    Fermo --> Pronto: Avvia o segnale di avvio
    Pronto --> InEsecuzione: turno
    InEsecuzione --> Pronto: cessione
    InEsecuzione --> InAttesa: aspetta tempo, segnale o operazione
    InAttesa --> Pronto: risveglio o timeout
    InEsecuzione --> Finito: fine del codice
    InEsecuzione --> Errore: errore della VM
    InEsecuzione --> FermoDebug: breakpoint
    FermoDebug --> Pronto: Continua o Passo
    Finito --> [*]
    Errore --> [*]
```

| Stato | Significato |
|-------|-------------|
| Fermo | Caricato, non ancora avviato |
| Pronto | Può girare al prossimo turno |
| In esecuzione | La VM sta eseguendo le sue istruzioni |
| In attesa | Aspetta un'ora, un segnale o la fine di un'operazione |
| Fermo debug | Fermato da un breakpoint |
| Finito / Errore | Non gira più; l'errore va nel log e a Flow |

## Cosa riporta il controllo allo scheduler

| Causa | Chi la decide | Il protothread diventa |
|-------|---------------|------------------------|
| Cessione volontaria | il programma | pronto |
| N istruzioni eseguite nel turno | la VM | pronto |
| Attesa di un'ora | il programma | in attesa |
| Attesa di un segnale | il programma | in attesa |
| Attesa della fine di un'operazione (bus, impulsi, misura) | il servizio chiamato | in attesa |
| Fine del codice | il programma | finito |
| Errore | la VM | errore |
| Breakpoint | il controllo debug | fermo debug |

## Regole

| # | Regola |
|---|--------|
| P1 | Nessun protothread può tenere la VM più di N istruzioni |
| P2 | Nessuna attesa blocca: chi aspetta esce dal turno |
| P3 | Le ore sono assolute in µs e si confrontano per differenza, così il giro del contatore non dà errori |
| P4 | Un protothread in errore non ferma gli altri |
| P5 | Lo scheduler non conosce il contenuto dei programmi, solo gli stati |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_5_strutture_interne]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_2_scheduler]] · [[interno_1_vm]]
- Per implementare (cap. 11) — più avanti: [[macchine_a_stati]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D10 · Istruzioni per turno (N): **1000**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
