---
tipo: architettura
livello: 8
area: [dispositivi]
aggiornato: 2026-12-14
tags: [architettura, area/dispositivi, dispositivi, firmware, interno]
---

# 8.8 · Interno · Registro dispositivi

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_7_caricatore]] · Avanti: [[interno_9_gestore_righe]]

Sa dove sta ogni dispositivo e sceglie la strada: driver locale o altra scheda.

**Usa:** voce del registro, topologia, tabella topic ([[dati_5_strutture_interne]]).

**Approfondimento:** [[registro_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Registro dispositivi|Registro dispositivi]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Costruzione del registro

```mermaid
flowchart TB
    A([Pacchetto caricato o topologia nuova]) --> B[Svuota il registro]
    B --> C[Per ogni dispositivo della topologia]
    C --> D{Sta su questa scheda?}
    D -- sì --> E[Voce locale: driver, collegamento, topic pubblicati]
    E --> F[Avvia il protothread del driver]
    D -- no --> G[Voce remota: id scheda, topic ricevuti]
    G --> H[Imposta i topic come ricevuti nel bus interno]
    F & H --> I{Altri?}
    I -- sì --> C
    I -- no --> OK([Registro pronto])
```

## Richiesta di un valore

```mermaid
flowchart TB
    A([Richiesta: id logico]) --> B{Id nel registro?}
    B -- no --> E([Errore: sconosciuto])
    B -- sì --> C{Stato}
    C -- "non raggiungibile o errore" --> E2([Errore con stato])
    C -- pronto --> D{Locale o remoto?}
    D -- locale --> F[Leggi il topic pubblicato dal driver]
    D -- remoto --> G[Leggi il topic ricevuto via CAN]
    F & G --> H([Valore con ora e qualità])
```

## Stato e ritentativi

```mermaid
flowchart TB
    A([Driver segnala errore o topic vecchio]) --> B[Tentativi +1]
    B --> C{Tentativi oltre il limite?<br/><small>3</small>}
    C -- no --> D[Chiedi al driver di riprovare] --> Z([Attendi])
    C -- sì --> E{Remoto e scheda sparita?}
    E -- sì --> F[Stato: non raggiungibile]
    E -- no --> G[Stato: errore]
    F & G --> H[Evento sul bus interno]
    I([Valore buono]) --> J[Tentativi = 0, stato: pronto]
```

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Flussi: [[flussi_4_dispositivi]]
- Sequenze: [[sequenze_4_dispositivi]]
- Interno: [[interno_3_bus_interno]] · [[interno_11_accesso_io]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_5_strutture_interne]]


## DEV-04 · Percorso remoto e salute (14/12/2026)

Il programma usa lo stesso servizio device_command e gli stessi id logici per
locale e remoto. Il proxy non deve avere un DriverDef né una tabella comandi
per il driver remoto. La scheda proprietaria valida il proprio comando e lo
consegna alla FIFO del driver. CAN riceve e conserva metadati, mentre Runtime
ammette comandi, modifica code/stati e completa le operazioni; nessuna VM è
modificata da un callback CAN. Entry collega il risolutore di identità senza
creare una dipendenza circolare registro/topologia.

Una lettura continua a usare il topic ricevuto, con valore, ora e qualità già
accettati dal ponte CAN. I topic dei dispositivi remoti sono sorvegliati come
quelli locali, senza istanziare il driver sul proxy: il proprietario deve essere
CAN e la pubblicazione deve provenire da una condivisione RECEIVED risolta.
I valori vecchi seguono la cadenza D28/D35 e possono produrre RETRYING/ERROR;
il proxy non accoda una reinizializzazione a un driver locale inesistente.
La perdita della scheda ha precedenza e produce UNREACHABLE. Una nuova presenza
riparte da STARTING, fino a un valore buono effettivamente nuovo. Per dispositivi
senza topic, un comando concluso con successo entro la scadenza prova l'esecuzione
del driver e può produrre READY, sia locale sia remoto.

La mailbox conserva anche una perdita seguita da ritorno prima di un giro
Runtime: il vecchio READY non sopravvive. Gli ordinali di commit del bus separano
i campioni precedenti da quelli successivi al ritorno, indipendentemente da
ritardi nell'esecuzione degli osservatori. Pause/Stop/Start, timeout, sostituzione
della topologia e nuovo nodo invalidano le operazioni precedenti; una risposta
tardiva non completa una nuova richiesta. Capacità, ritentativi e guardia di
risincronizzazione sono descritti in dati_10_campi_messaggi.
