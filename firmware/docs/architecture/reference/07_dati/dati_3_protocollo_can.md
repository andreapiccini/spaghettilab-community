---
tipo: architettura
livello: 7
area: [comunicazione]
aggiornato: 2026-12-12
tags: [architettura, area/comunicazione, can, dati, firmware, protocollo]
---

# 7.3 · Dati · Protocollo tra schede (CAN)

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_2_protocollo_flow]] · Avanti: [[dati_4_salvataggio]]

Protocollo publish/subscribe su CAN: Cyphal (standard scelto: [[standard_scheda]] (→ cap. 10)).

```mermaid
flowchart LR
    BA["Bus interno scheda A"] -- "solo topic con iscritti remoti" --> CAN(("CAN"))
    CAN -- "ripubblicati in locale" --> BB["Bus interno scheda B"]
    M["Scheda collegata a Flow"] --- CAN
```

Tipi Cyphal, id e byte di ogni messaggio: [[dati_10_campi_messaggi#CAN]].

## Identità

| Identificativo | Cos'è |
|----------------|-------|
| ID unico | di fabbrica, non cambia mai |
| Numero di nodo | assegnato automaticamente sul bus a partire dall'ID unico, poi salvato |
| Nome | scelto in Flow |

## Bus

| Voce | Valore |
|------|--------|
| Frame | CAN classico, 8 byte |
| Velocità | 500 kbit/s (D46, rivedibile dopo il banco di prova) |
| Schede | fino a 32 |
| Scheda collegata a Flow | fa da ponte verso Flow e assegna i numeri di nodo; senza di lei le schede continuano a scambiarsi i topic |
| Tempo | orologio comune sincronizzato dalla scheda collegata a Flow |

## Messaggi

| Tipo | Contenuto | Uso |
|------|-----------|-----|
| `Value` | valore 32 bit, qualità, ora | topic di tipo valore |
| `Event` | carico fino a 8 byte (2 frame oltre 4 B), ora | topic di tipo evento |
| `Tunnel` | un messaggio del protocollo Flow | Flow parla con una scheda remota |
| Presenza | stato e modalità, ogni secondo | chi c'è sul bus |
| Informazioni | versioni, capacità | elenco schede |
| Assegnazione nodo | richiesta e risposta | numeri di nodo automatici |
| Configurazione | quale canale usa ogni topic | arriva con la topologia di Flow (`Topology` nel tunnel) |
| Comando a un dispositivo | id dispositivo, comando, argomento → risultato | un programma comanda un dispositivo di un'altra scheda |
| Quota di corrente | corrente riservata, totale disponibile | budget tra schede (D7) |
| File | lettura a pezzi all'offset (servizio standard Cyphal) | una scheda scarica il suo pacchetto o il nuovo firmware dal master |
| Comando | avvia, ferma, riavvia, modalità sicura, inizia aggiornamento firmware (servizio standard Cyphal) | |
| Diagnostica | log di livello errore | verso la scheda collegata a Flow |

## Priorità

| Priorità | Cosa ci viaggia |
|----------|-----------------|
| 1 (massima) | "ferma tutto", guasti |
| 2 | eventi |
| 3 | valori veloci |
| 4 | valori normali, presenza |
| 5 | tunnel, debug |
| 6 | log |
| 7 | pacchetti e file |

## Regole
- Aggiornamento firmware via CAN: il master dice "inizia aggiornamento", la scheda destinataria tira il file a pezzi dal master ([[firmware_2_passi#Altre schede via CAN]] (→ cap. 9)).
- Su CAN esce solo un topic che ha iscritti su altre schede, secondo la topologia di Flow.
- Ogni topic condiviso ha un canale assegnato da Flow; su A è *pubblicato*, su B *ricevuto*.
- Se una scheda sparisce (niente presenza), i suoi topic diventano "vecchi" e i dispositivi "non raggiungibili".

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D46 · Velocità del CAN: **500 kbit/s**
- D35 · Ritentativi e scheda sparita: **3 tentativi; scheda sparita dopo 3 s senza presenza**
- D33 · Più lettori dello stesso sensore remoto: **pubblicazione**
- D60 · Aggiornamento firmware delle altre schede via CAN: **previsto in v1: Flow → master via USB → CAN → scheda destinataria, una scheda alla volta, servizi standard Cyphal**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]]
- Interno: [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- Dati: [[dati_2_protocollo_flow]] · [[dati_5_strutture_interne]]


## Conferma temporale per mittente CAN · 15/12/2026

Nuovo soggetto2000 spaghetti.ClockDomain.1.0: ora comuneu56, bit stable e7bit
riservati zero (8B), priorità1, nominale1Hz, scadenza d’invio100ms. Non è il
timestamp preciso di TimeSync e non conferisce autorità. Ogni nodo già mappato
può annunciare; Valori/Eventi e ClockWitness203 conservano il formato.

Il ricevente accetta dati solo dopo conferma dell’ora completa entro100ms dal
proprio tempo comune alla RX originale. La conferma dura meno di3s, non viene
rinnovata da heartbeat o dall’elaborazione tardiva. Uno snapshot instabile o
incompatibile la revoca. Un riferimento64bit impedisce alla rappresentazione
compatta in millisecondi di diventare valida di nuovo dopo65536ms. La nuova
conferma rinnova la durata della sorgente e invalida scope Bus e code Canard
precedenti prima del commit; callback vecchi non revocano una durata più recente.

I dati in uscita attendono3,2s all’avvio e dopo cambi significativi di fase o
indirizzo CAN; una prova di conflitto sospende l’invio. Il margine supera la
conferma3s più la precedente ammissione100ms e l’obiettivo D34 di10ms. L’ancora
di fase considera anche correzioni piccole cumulative. Le origini dei campioni
in attesa e gli orologi locali non vengono riscritti. Prove fisiche di questi
limiti restano necessarie. CAN non autenticato; tutti i partecipanti dati devono
usare il nuovo annuncio, i mittenti precedenti restano non confermati.

Passano108/108 prove complete (139,82s),14 gruppi UBSan (27,70s),17 casi core
e33 collegamento. Il caso che accettava come fresco un campione di1s nella
rete a66,536s ora viene rifiutato, con prove anche su scadenza/rinnovo, RX vecchia,
wrap, revoca, callback in ritardo, fase cumulativa e cambio nodo tramite UID reale.
La prova CAN concorrente usa i cinque contesti effettivi: warmup3,4s,10s con
gli stessi limiti di traffico precedenti, poi perdita e recupero; passa16,65s.
Non certifica l’intera suite concorrente o la matrice di dati con partizioni
asimmetriche. Tre build ESP32 riuscite:0x15d540/0x64d80/0x15c110.

Stato target: core72B, clock176B, sorgente16B, ricevitore9728B. Metadati privati
compattati senza ridurre ID, contatori o capacità. Picco modello2088954/2097152B,
8198 liberi, appena6B oltre la riserva8192 invariata; non è misura dell’heap SDK.
14 sottoscrizioni iniziali più5 risposte pigre lasciano192 soggetti applicativi.
Restano audit precedenti, diversità massima dei grafi e prove fisiche alla fine.
Contatore102/106 invariato.
