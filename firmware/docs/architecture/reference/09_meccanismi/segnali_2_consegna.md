---
tipo: architettura
livello: 9
area: [dispositivi, esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, area/esecuzione, firmware, meccanismi, segnali]
---

# 9.1.2 · Segnali interni · Pubblicazione, smistamento e notifica

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[segnali_1_modello]] · Avanti: [[segnali_3_ponte_can]]

Cosa succede tra "qualcuno pubblica" e "l'iscritto se ne accorge".

## I tre passi

```mermaid
flowchart LR
    P["1 · Pubblicazione<br/><small>chi genera</small>"] --> S["2 · Smistamento<br/><small>smistatore</small>"] --> N["3 · Notifica<br/><small>ogni iscritto</small>"]
```

| Passo | Chi lo fa | Cosa fa |
|-------|-----------|---------|
| Pubblicazione | Il proprietario | Consegna topic, valore, ora |
| Smistamento | Smistatore del bus interno | Controlla, aggiorna la tabella, trova gli iscritti |
| Notifica | Smistatore | Per ogni iscritto applica i filtri e lo avvisa nel modo previsto dal suo tipo |

## Interrupt

In un interrupt si fa il minimo. Lo smistamento avviene dopo, in contesto normale.

```mermaid
flowchart TB
    A([Fatto hardware]) --> B[Prendi l'ora subito]
    B --> C{Anello degli interrupt pieno?}
    C -- sì --> D[Persi interrupt +1]
    C -- no --> E[Scrivi topic, valore, ora nell'anello]
    E --> F[Segnala: c'è lavoro per lo smistatore]
    D --> G([Esci])
    F --> G
```

| Regola | Perché |
|--------|--------|
| Nell'interrupt solo ora + scrittura nell'anello | Tempo minimo e sempre uguale |
| L'anello ha dimensione fissa, decisa all'avvio | Niente memoria allocata nell'interrupt |
| L'ora è quella del fatto, non quella dello smistamento | Le misure di tempo restano precise |

## Smistamento

```mermaid
flowchart TB
    A([Svuota prima l'anello interrupt, poi le pubblicazioni normali]) --> B{Topic dichiarato e chi pubblica è il proprietario?}
    B -- no --> E[Errore + nota nel log] --> Z
    B -- sì --> C{Tipo}
    C -- valore --> V[Salva ultimo valore, ora, qualità buona]
    C -- evento --> W[Nessun valore da salvare]
    V & W --> N[[Notifica ogni iscritto]]
    N --> R{Iscritti su altre schede o Flow?}
    R -- sì --> F[Passa a Ponte CAN o Canale Flow]
    R -- no --> Z([Fatto])
    F --> Z
```

## Tipi di iscritto

| Tipo | Cosa succede alla notifica | Esempio |
|------|----------------------------|---------|
| Risveglio protothread | Dato messo nella sua coda, il protothread passa da "in attesa" a "pronto" | aspetta il fronte di un pulsante |
| Avvio protothread | Parte un protothread con il dato come parametro | "quando arriva X fai Y" |
| Comando driver | Richiesta nella coda del driver | "leggi adesso" |
| Azione di sistema | Eseguita subito dallo smistatore; deve essere breve | il supervisore spegne una riga |
| Inoltro | Passa al Ponte CAN o al Canale Flow | iscritto su un'altra scheda |

## Valore o evento nella notifica

| | Valore | Evento |
|--|--------|--------|
| Cosa riceve l'iscritto | Indicatore "cambiato" + l'ultimo valore in tabella | Una copia nella sua coda |
| Se arrivano due pubblicazioni prima che legga | Vede solo l'ultima (è voluto) | Le trova entrambe in coda |
| Perdita possibile | No | Sì, se la coda è piena |

## Filtri per iscritto

| Filtro | Effetto |
|--------|---------|
| Banda morta | Notifica solo se il valore cambia più di X |
| Frequenza massima | Al massimo una notifica ogni T |
| Soglia | Notifica solo quando si attraversa un livello |

## Coda piena

Vale solo per gli eventi. La politica è scritta nella dichiarazione del segnale.

| Politica | Cosa succede | Quando usarla |
|----------|--------------|---------------|
| Scarta il più vecchio | Entra il nuovo, esce il primo | conta l'ultimo stato (predefinita, D27) |
| Scarta il nuovo | Il nuovo non entra | conta la sequenza dall'inizio |
| Conta | Si tiene un solo elemento con un contatore | impulsi da contare |

In tutti i casi: contatore **persi** dell'iscritto +1, nota nel log, e un evento di sistema "persi" visibile in Flow.

## Ordine, ora e qualità

| Tema | Regola |
|------|--------|
| Ordine sullo stesso segnale | Sempre in ordine di pubblicazione |
| Ordine tra segnali diversi | In ordine di smistamento; per il tempo vero si usa l'ora |
| Ora | Presa alla sorgente; per i segnali da CAN è l'ora della scheda d'origine, riportata sul tempo comune |
| Qualità | buona → vecchia (nessun aggiornamento) → non raggiungibile (proprietario sparito) |
| Cambio di qualità | È notificato agli iscritti come un aggiornamento |

## Sequenza

```mermaid
sequenceDiagram
    participant S as Sorgente
    participant B as Smistatore
    participant T as Tabella topic
    participant Q as Coda iscritto
    participant SC as Scheduler
    participant P as Protothread
    S->>B: publish(topic, valore, ora)
    B->>T: controlla proprietario, salva
    B->>Q: copia (se evento) o "cambiato" (se valore)
    B->>SC: risveglia P
    SC->>P: esegui al prossimo turno
    P->>Q: leggi
```

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_5_strutture_interne]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_3_bus_interno]] · [[interno_2_scheduler]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D26 · Anello degli interrupt e code degli iscritti: **anello 64, code 8**
- D27 · Coda piena (predefinito): **si scarta il più vecchio**
- D22 · Durata massima di un'azione di sistema: **100 µs**
- D21 · Smistatore nel giro: **sempre prima dei protothread**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
