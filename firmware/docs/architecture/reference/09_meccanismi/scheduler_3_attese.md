---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, scheduler]
---

# 9.2.3 · Scheduler · Attese e risvegli

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[scheduler_2_giro]] · Avanti: [[scheduler_4_esempi]]

Un protothread non blocca mai: quando deve aspettare esce dal turno e dice cosa aspetta.

## Tipi di attesa

| Attesa | Come si esprime | Risveglio | Timeout |
|--------|-----------------|-----------|---------|
| Ora assoluta | "svegliami alle T" | ora ≥ T | no |
| Intervallo | "svegliami tra D" → T = ora + D | ora ≥ T | no |
| Segnale | "aspetta il topic X" | coda non vuota o valore cambiato | facoltativo |
| Operazione | il servizio avvia e mette in attesa | fine operazione | sì, sempre |

Per le cose periodiche si usa l'ora assoluta (T = T precedente + periodo): così il ritardo di un giro non si accumula.

## Attesa di un'operazione

```mermaid
flowchart TB
    A([Protothread: SYSCALL transazione bus]) --> B[Servizio: chiedi alla HAL di avviarla]
    B --> C[Protothread in attesa: operazione + timeout]
    C --> D([Esce dal turno])
    E([HAL: operazione finita]) --> F[Evento interno di fine]
    F --> G[Risveglio: pronto con esito]
    H([Timeout scaduto]) --> I[Servizio annulla l'operazione]
    I --> J[Pronto con esito timeout]
```

## Risveglio

```mermaid
flowchart TB
    A([Per ogni protothread in attesa]) --> B{Cosa aspetta}
    B -- ora --> C{Ora raggiunta?}
    B -- segnale --> D{Coda non vuota o cambiato?}
    B -- operazione --> E{Finita?}
    C -- sì --> P[Pronto]
    D -- sì --> P
    E -- sì --> P
    C -- no --> N[Resta in attesa]
    D -- no --> T{Timeout?}
    E -- no --> T
    T -- sì --> PT[Pronto con esito timeout]
    T -- no --> N
```

## Esiti al risveglio

| Esito | Il programma trova |
|-------|--------------------|
| Ok | il dato o il risultato |
| Timeout | codice di timeout, nessun dato |
| Annullata | il programma viene fermato mentre aspetta |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_1_bytecode]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_2_scheduler]] · [[interno_11_accesso_io]]
- Meccanismo, con regole ed esempi (cap. 9): [[segnali_2_consegna]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D14 · Operazioni in corso insieme per protothread: **una**
- D15 · Timeout predefiniti delle operazioni: **bus 100 ms, impulsi 1 s, misura quanto dichiarato**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
