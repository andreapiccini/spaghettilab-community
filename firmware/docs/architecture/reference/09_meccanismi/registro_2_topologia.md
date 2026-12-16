---
tipo: architettura
livello: 9
area: [dispositivi, comunicazione]
aggiornato: 2026-12-14
tags: [architettura, area/dispositivi, area/comunicazione, firmware, meccanismi, registro, topologia]
---

# 9.3.2 · Registro dispositivi · Topologia

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[registro_1_modello]] · Avanti: [[registro_3_richieste]]

La topologia è la descrizione della rete che Flow manda alle schede: chi c'è, cosa ha, chi ascolta cosa.

## Cosa contiene

| Parte | Campi |
|-------|-------|
| Versione | numero che cambia a ogni modifica |
| Schede attese | id unico, nome dato dall'utente |
| Dispositivi | id logico, classe, scheda, collegamento, driver |
| Segnali condivisi | numero di rete, proprietario, schede iscritte |

Tutte le schede ricevono la stessa topologia; ognuna prende la sua parte.

## Applicazione

```mermaid
flowchart TB
    A([Topologia da Flow]) --> B{Valida e compatibile?}
    B -- no --> E([Errore a Flow])
    B -- sì --> C[Salva]
    C --> D[Costruisci il registro: voci locali e remote]
    D --> F[Dai il ruolo ai segnali: locale, pubblicato, ricevuto]
    F --> G[Avvia i driver locali]
    G --> H[[Confronto con la rete reale]]
    H --> I([TopologyDiff a Flow])
```

## Confronto con la rete reale

```mermaid
flowchart TB
    A([Topologia applicata o schede cambiate]) --> B[Per ogni scheda attesa]
    B --> C{Presente?}
    C -- no --> M[Mancante: i suoi dispositivi non raggiungibili]
    C -- sì --> V{Stessa versione di topologia?}
    V -- no --> X[Diversa: avviso a Flow]
    V -- sì --> OK[Ok]
    M & X & OK --> N[Schede presenti ma non attese: in più]
```

Ogni scheda annuncia nella presenza la versione di topologia che ha (D42): così si vede subito se una scheda ha una topologia vecchia.

## Spostare un sensore

Se l'utente sposta un sensore su un'altra scheda, cambia solo la topologia. Il programma non cambia.

| Prima | Dopo |
|-------|------|
| sensore su A, programma su B, segnale ricevuto su B | sensore su B, segnale locale su B, A non lo pubblica più |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_2_protocollo_flow]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_12_scoperta_topologia]] · [[interno_8_registro_dispositivi]]
- Meccanismo, con regole ed esempi (cap. 9): [[segnali_3_ponte_can]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D40 · Topologia: **messaggio a parte, non nel pacchetto**
- D41 · Topologia al riavvio: **salvata, sopravvive al riavvio**
- D42 · Versione di topologia nella presenza: **sì**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Applicazione implementata · TOP-02 (14/12/2026)

Comm valida il piano e prepara il banco inattivo. Runtime ferma il programma,
annulla operazioni e debug legati al vecchio programma e attende la conferma
fisica di isolamento delle righe. Ricostruisce registro, istanze driver e topic
senza avviare codice; Comm scrive il commit persistente, poi Runtime può
ripartire. In caso di errore si ripristina il piano precedente; un isolamento
non confermato o un arresto per salute non riattiva le uscite. Programmi già
fermi o in pausa mantengono tale condizione.

La topologia salvata precede anche i valori di prova incorporati nel firmware:
una fixture è solo il predefinito quando non esiste un piano salvato. I topic
non ancora dichiarati vengono collegati dopo il caricamento del pacchetto.
Un produttore remoto non identificato lascia il segnale ricevuto ma non
raggiungibile; l'autorità CAN arriva soltanto dopo conferma dell'UID. Indici,
generazioni ed epoche impediscono a vecchie risposte di collegare un nuovo
programma o a un vecchio produttore di sovrascrivere un segnale divenuto locale.

I riferimenti costanti a dispositivi dimostrabili nel bytecode sono controllati
contro il registro prima di accettare il pacchetto e contro il nuovo piano
prima di sostituirlo sotto il programma corrente (DEV_UNKNOWN). Per ID
calcolati restano obbligatori i controlli Runtime; non si presume una prova
statica del valore attraverso ingressi o percorsi non determinabili.
La classe del capitolo driver locale deve coincidere con quella dichiarata.

Le liste vengono ordinate per UID, ID dispositivo e numero di segnale.
Ritrasmettere il piano identico con la stessa versione non ferma codice né
riscrive flash; cambiare contenuto senza cambiare versione è rifiutato.
Un UID perso conserva il suo indice finché è referenziato. Una sostituzione
esplicita della topologia può ritirare soltanto identità perse e non più
referenziate, dopo invalidazione dei vecchi collegamenti; non si assegnano
preventivamente indici autorevoli a UID non confermati.

Verificati al PC: stesso piano su A/B, ruoli pubblicato/ricevuto, riavvio,
spostamento del sensore senza ricaricare codice, annullamento su errore,
pressione USB, topologia massima e contesti concorrenti. Flash e prove con
schede reali sono rinviati al collaudo finale richiesto da Andrea.


## TOP-03 · Confronto operativo (14/12/2026)

La classificazione usa il piano impegnato e gli UID confermati da GetInfo,
non il numero di nodo proposto. PRESENT e SILENT confermati sono presenti;
LOST, UNKNOWN e UID non confermati non soddisfano una scheda attesa. Le schede
presenti note non attese sono in più. La compatibilità richiede ISA major,
firmware major e versione completa di topologia uguali. Heartbeat (D42)
contiene solo gli 8 bit bassi: il servizio Cyphal vendor 202 TopologySummary
prova i 32 bit completi. Le versioni 1 e 257 sono distinte. Una risposta senza
piano valido o non disponibile rimane incompatibile; versions_verified indica
se tutte le schede attese hanno una prova di versione, anche se incompatibili.

Il servizio risponde da metadati in RAM, senza leggere VM o Flash dal contesto
CAN. Challenge e UID confermato respingono risposte vecchie; riavvio, perdita,
sostituzione dell'identità e cambio del byte di versione invalidano la prova.
Due richieste simultanee al massimo, timeout 500 ms e aggiornamento ogni 1 s
lasciano spazio a discovery e comandi. Il controllo periodico avviene anche
quando il byte Heartbeat non cambia. È un confronto di versioni, non un hash
crittografico del contenuto; ogni modifica al piano richiede una nuova versione.

Comm confronta e notifica TopologyDiff quando cambia la classificazione, dopo
apply e a nuova sessione; i soli heartbeat invariati non generano notifiche
ripetute. Le pagine congelate preservano tutti i 32 UID attesi e 32 aggiuntivi.
CAN concede l'origine dei segnali solo dopo conferma di identità e versioni.
Mancanti/incompatibili rendono i dispositivi remoti UNREACHABLE tramite mailbox:
Comm/CAN non modificano la VM; Runtime applica lo stato e pubblica gli eventi.
La lettura del registro espone subito l'irraggiungibilità anche in Recovery.
Al ritorno della presenza si passa solo a STARTING, mai automaticamente READY.
