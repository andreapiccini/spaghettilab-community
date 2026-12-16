---
tipo: architettura
livello: 9
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, can, firmware, meccanismi, segnali]
---

# 9.1.3 · Segnali interni · Ponte CAN

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[segnali_2_consegna]] · Avanti: [[segnali_4_ponte_flow]]

Come un segnale passa da una scheda all'altra senza che il programma lo sappia.

## Corrispondenza segnale ↔ canale CAN

| Dato | Da dove arriva |
|------|----------------|
| Numero di rete del segnale | Dichiarazione ([[segnali_1_modello#Dichiarazione]]) |
| Canale CAN | Assegnato da Flow nella topologia (D25), uguale su tutte le schede |
| Ruolo sulla scheda | Dalla topologia inviata da Flow |

| Ruolo | Significato | Cosa fa il ponte |
|-------|-------------|------------------|
| Locale | Proprietario e iscritti tutti qui | Niente |
| Pubblicato | Proprietario qui, almeno un iscritto altrove | Invia su CAN |
| Ricevuto | Proprietario su un'altra scheda | Riceve da CAN e ripubblica qui |

Su CAN vanno **solo** i segnali con ruolo pubblicato.

## Uscita

```mermaid
flowchart TB
    A([Smistatore: segnale con ruolo pubblicato]) --> B{Filtro di rete<br/>frequenza massima su CAN}
    B -- no --> X([Non inviare ora])
    B -- sì --> C[Codifica come Valore o Evento<br/>con ora d'origine]
    C --> D[Priorità del segnale]
    D --> E{Coda di uscita piena?}
    E -- sì --> F["Regola della coda di uscita (Ponte CAN, 8.4)"]
    E -- no --> G[In coda] --> H[HAL CAN invia]
```

## Ingresso

```mermaid
flowchart TB
    A([Frame Valore o Evento]) --> B{Canale noto con ruolo ricevuto?}
    B -- no --> X([Ignora])
    B -- sì --> C{Mittente = proprietario atteso?}
    C -- no --> E[Ignora + nota nel log]
    C -- sì --> D[Decodifica, ora d'origine sul tempo comune]
    D --> F[Pubblica sul bus interno con ruolo ricevuto]
    F --> G[Smistamento normale agli iscritti locali]
```

Un segnale ricevuto, per gli iscritti locali, è identico a uno locale.

## Niente eco, niente giri

| Regola | Effetto |
|--------|---------|
| Un solo proprietario per segnale (S1) | Nessuno ripubblica il segnale di un altro |
| Un segnale ricevuto non torna mai su CAN | Niente eco |
| Si controlla il mittente | Un frame da una scheda sbagliata non entra |
| CAN è un bus unico: tutti sentono tutto | Nessun inoltro da scheda a scheda, quindi niente giri |

## Scheda sparita

```mermaid
flowchart TB
    A([Presenza mancante oltre il tempo limite]) --> B[Per ogni segnale ricevuto da quella scheda]
    B --> C[Qualità: non raggiungibile]
    C --> D[Notifica gli iscritti]
    D --> E[Evento di sistema: scheda sparita]
    E --> F[Avvisa Flow]
    G([La scheda torna e pubblica]) --> H[Qualità: buona alla prima ricezione]
```

## Topologia diversa dalla rete reale

| Caso | Cosa succede |
|------|--------------|
| Segnale atteso ma mai arrivato | Resta "dichiarato", evento di sistema e avviso a Flow |
| Arriva un segnale non in topologia | Ignorato, contato nel log |
| Due schede pubblicano lo stesso segnale | Si accetta solo il proprietario atteso, avviso a Flow |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_3_protocollo_can]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_4_ponte_can]] · [[interno_12_scoperta_topologia]]
- Scheda reale e standard (cap. 10) — più avanti: [[standard_scheda]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D25 · Canale CAN del segnale: **assegnato da Flow nella topologia, uguale su tutte le schede** (cambiata il 12/12)
- D30 · Frequenza massima di un segnale su CAN: **100 Hz**
- D33 · Più lettori dello stesso sensore remoto: **pubblicazione**
- D34 · Ritardo massimo sul CAN: **10 ms per la priorità alta**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
