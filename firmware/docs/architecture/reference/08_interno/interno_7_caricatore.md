---
tipo: architettura
livello: 8
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, caricatore, firmware, interno]
---

# 8.7 · Interno · Caricatore del programma

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_6_supervisore_sicurezza]] · Avanti: [[interno_8_registro_dispositivi]]

Riceve il pacchetto, lo verifica, gestisce i due slot.

**Usa:** formato del pacchetto, slot, impostazioni ([[dati_1_bytecode]], [[dati_4_salvataggio]]).

**Approfondimento:** [[caricatore_1_ricezione]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Gestore programmi|Gestore programmi]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Ricezione

```mermaid
flowchart TB
    A([LoadBegin]) --> B{Dimensione entro il limite?<br/>versioni compatibili?}
    B -- no --> R([Rifiuto con motivo])
    B -- sì --> C[Cancella lo slot nuovo]
    C --> D([Pronto per i pezzi])
    E([LoadChunk]) --> F[Scrivi nello slot nuovo all'indice]
    G([LoadEnd]) --> H{Integrità totale ok?}
    H -- no --> R
    H -- sì --> V[[Verifica]]
```

## Verifica

```mermaid
flowchart TB
    A([Pacchetto nello slot nuovo]) --> B{Intestazione valida?<br/>magic, isa, api_level}
    B -- no --> E([Errore con posizione])
    B -- sì --> C{Risorse dichiarate esistono<br/>e sono permesse?}
    C -- no --> E
    C -- sì --> D[Per ogni capitolo]
    D --> F{Ogni codice esiste?<br/>ogni salto resta nel capitolo?}
    F -- no --> E
    F -- sì --> G{Tipi e profondità di pila corretti?}
    G -- no --> E
    G -- sì --> H{Limiti rispettati?<br/>protothread, globali, buffer, topic}
    H -- no --> E
    H -- sì --> OK([Valido: pronto per lo scambio])
```

## Eliminazione

```mermaid
flowchart TB
    A([Elimina]) --> B[Scheduler: ferma] --> C[Righe libere]
    C --> D[Togli segnali utente e registro]
    D --> E[Cancella i due slot]
    E --> F([Gestore modalità: Idle])
```

## Scambio e ritorno

```mermaid
flowchart TB
    A([Pacchetto valido]) --> B[Scheduler: ferma a fine giro]
    B --> C[Gestore righe: righe in stato sicuro]
    C --> D[Carica lo slot nuovo: topic, registro, protothread]
    D --> E[Applica righe dichiarate]
    E --> F[Avvia]
    F --> G{Nessun errore nel tempo di prova?<br/><small>5 s</small>}
    G -- sì --> H[Impostazioni: slot nuovo = attivo]
    H --> OK([Esito ok a Flow])
    G -- no --> I[Ferma e righe in stato sicuro]
    I --> J[Ricarica lo slot precedente e avvia]
    J --> K([Esito errore a Flow])
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D16 · Tempo di prova di un nuovo programma: **5 s**
- D18 · Verifica dei tipi: **sia in Flow sia sulla scheda**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]]
- Interno: [[interno_1_vm]] · [[interno_2_scheduler]] · [[interno_17_controllo_debug]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_1_bytecode]]
- [[dati_4_salvataggio]]
