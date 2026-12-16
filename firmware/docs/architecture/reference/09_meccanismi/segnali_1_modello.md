---
tipo: architettura
livello: 9
area: [dispositivi, comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, area/comunicazione, firmware, meccanismi, segnali]
---

# 9.1.1 · Segnali interni · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[moc_meccanismi]] · Avanti: [[segnali_2_consegna]]

**Parte da:** [[interno_3_bus_interno]] · [[interno_4_ponte_can]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Un **segnale** è un topic del [[interno_3_bus_interno|bus interno]]. Questa pagina dice chi lo genera, come si dichiara e come vive.

## Due tipi

| Tipo | Cosa rappresenta | Cosa conta | Esempio |
|------|------------------|------------|---------|
| Valore | Uno stato che cambia nel tempo | Solo l'ultimo | temperatura, tensione di una riga |
| Evento | Un fatto accaduto in un istante | Ognuno, in ordine | fronte su un ingresso, riga in guasto |

## Chi genera un segnale

```mermaid
flowchart LR
    IRQ["Interrupt hardware"] --> BUS(("Bus interno"))
    DRV["Driver (bytecode)"] --> BUS
    PT["Programma utente"] --> BUS
    TMR["Timer"] --> BUS
    SYS["Blocchi di sistema"] --> BUS
    CAN["Ponte CAN"] --> BUS
    FLOW["Canale Flow"] --> BUS
```

| Sorgente | Esempio | Contesto | Tipo tipico |
|----------|---------|----------|-------------|
| Interrupt hardware | fronte su un pin, fine transazione, allarme corrente | immediato (interrupt) | evento |
| Driver | temperatura letta da un sensore | normale | valore |
| Programma utente | "soglia superata" | normale | evento o valore |
| Timer | scadenza periodica | normale | evento |
| Blocchi di sistema | stato riga, alimentazione, salute | normale | evento o valore |
| Ponte CAN | valore pubblicato da un'altra scheda | normale | come l'originale |
| Canale Flow | pulsante o impostazione dall'interfaccia | normale | valore o evento |

Il contesto immediato è trattato a parte in [[segnali_2_consegna#Interrupt]].

## Dichiarazione

Ogni segnale è dichiarato prima di essere usato. Quelli dell'utente arrivano nel pacchetto da Flow, quelli di sistema sono fissi nel firmware.

| Campo | Significato |
|-------|-------------|
| Numero locale | Posto nella tabella topic della scheda |
| Numero di rete | Identità uguale su tutte le schede, data da Flow, 16 bit (D23) |
| Nome | Solo in Flow, la scheda usa i numeri |
| Tipo | valore o evento |
| Formato | intero, decimale, piccolo blocco di byte |
| Unità | unità SI ([[standard_scheda]] (→ cap. 10)) |
| Proprietario | L'unico blocco o scheda che può pubblicarlo |
| Ambito | solo questa scheda, oppure rete |
| Periodo atteso | Dopo quanto senza aggiornamenti diventa "vecchio" |
| Politica coda | Per gli eventi: cosa fare se una coda è piena ([[segnali_2_consegna#Coda piena]]) |

## Regole

| # | Regola |
|---|--------|
| S1 | Un segnale ha un solo proprietario: solo lui pubblica |
| S2 | Tipo, formato e unità non cambiano dopo la dichiarazione |
| S3 | Esistono solo segnali dichiarati: nel pacchetto o di sistema |
| S4 | I segnali di sistema hanno numeri riservati e restano al cambio di programma |
| S5 | I segnali dell'utente si tolgono quando il programma si ferma o si sostituisce |

## Ciclo di vita del segnale

```mermaid
stateDiagram-v2
    [*] --> Dichiarato: caricamento pacchetto o avvio
    Dichiarato --> Attivo: primo valore pubblicato
    Attivo --> Vecchio: nessun aggiornamento entro il periodo atteso
    Vecchio --> Attivo: nuovo valore
    Attivo --> NonRaggiungibile: proprietario sparito
    Vecchio --> NonRaggiungibile: proprietario sparito
    NonRaggiungibile --> Attivo: proprietario torna e pubblica
    Dichiarato --> Rimosso: programma fermato
    Attivo --> Rimosso: programma fermato
    Vecchio --> Rimosso
    NonRaggiungibile --> Rimosso
    Rimosso --> [*]
```

## Ciclo di vita dell'iscrizione

```mermaid
stateDiagram-v2
    [*] --> Iscritto: dichiarata nel pacchetto o chiesta da Flow
    Iscritto --> InAttesa: l'iscritto aspetta
    InAttesa --> Notificato: arriva un valore o un evento
    Notificato --> Iscritto: l'iscritto legge
    Iscritto --> [*]: programma fermato o disiscrizione
```

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_5_strutture_interne]] · [[dati_1_bytecode]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_3_bus_interno]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D23 · Numero di rete del segnale: **assegnato da Flow, 16 bit**
- D24 · Numeri riservati ai segnali di sistema: **0x0000–0x00FF**
- D29 · Piccolo blocco di byte: **massimo 8 B**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
