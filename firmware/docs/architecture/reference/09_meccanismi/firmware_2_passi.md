---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-14
tags: [architettura, area/sistema, firmware, meccanismi, firmware]
---

# 9.10.2 · Aggiornamento firmware · Passi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[firmware_1_slot]] · Avanti: [[firmware_3_esempi]]

L'aggiornamento dall'inizio alla conferma.

## Passi

```mermaid
flowchart TB
    A([FirmwareBegin]) --> B{Hardware giusto e dimensione entro lo slot?}
    B -- no --> R([Rifiuto])
    B -- sì --> C[Modalità aggiornamento: programma fermo, righe libere]
    C --> D[Cancella lo slot libero]
    D --> E[FirmwareChunk: scrivi, conferma]
    E --> F[FirmwareEnd]
    F --> G{Integrità e firma ok?}
    G -- no --> H[Slot libero scartato, torna alla modalità di prima] --> R
    G -- sì --> I[Segna da provare] --> J[Riavvio]
    J --> K{Avvio completo entro il tempo?}
    K -- sì --> L[Conferma]
    K -- no --> M[Ritorno al precedente]
    L & M --> N([Esito a Flow al prossimo collegamento])
```

## Altre schede via CAN

Con più schede solo il master è collegato a Flow via USB. Le altre ricevono il firmware dal master tramite CAN. La scheda destinataria **tira** il file a pezzi dal master, con i servizi standard di Cyphal ([[standard_scheda]]).

```mermaid
flowchart LR
    F["Flow"] -- "USB: immagine + scheda destinataria" --> M["Master"]
    M -- "CAN: inizia aggiornamento" --> B["Scheda B"]
    B -- "CAN: leggi pezzo all'offset" --> M
    M -- "CAN: pezzo" --> B
```

```mermaid
flowchart TB
    A([Flow: FirmwareBegin con scheda = B]) --> B{Immagine per l'hardware di B?}
    B -- no --> R([Rifiuto])
    B -- sì --> C[Master riceve l'immagine a pezzi e la tiene nel suo slot libero]
    C --> D{Integrità ok?}
    D -- no --> R
    D -- sì --> E[Master a B: inizia aggiornamento, nome file, dimensione, SHA-256]
    E --> G[B: modalità aggiornamento, programma fermo, righe libere]
    G --> H[B chiede il pezzo successivo all'offset]
    H --> I{Risposta entro il timeout?}
    I -- no --> J{Tentativi esauriti?}
    J -- no --> H
    J -- sì --> X[B: annulla, scarta lo slot libero, torna com'era]
    I -- sì --> K[B scrive il pezzo]
    K --> L{Ultimo pezzo?}
    L -- no --> H
    L -- sì --> N{SHA-256 ok?}
    N -- no --> X
    N -- sì --> O[B: da provare, riavvio, prova, conferma o ritorno]
    O --> P[B annuncia la sua versione nelle Informazioni]
    P --> Q([Master: esito a Flow])
    X --> Q
```

## Regole per più schede

| Regola | Perché |
|--------|--------|
| Una scheda alla volta | Il bus non si satura; la rete resta in piedi |
| Prima le altre schede, il master per ultimo | Il master serve per aggiornare le altre |
| La scheda destinataria tira i pezzi, il master risponde | Se il master si blocca, la destinataria se ne accorge da sola |
| Il trasferimento viaggia a priorità bassa | Sicurezza e segnali passano prima |
| Durante l'aggiornamento di B, i segnali di B sono "non raggiungibili" | Le altre schede lo sanno e continuano |
| Flow controlla le versioni di tutte le schede alla fine | Protocollo tra schede compatibile su tutta la rete |

## Se qualcosa cade a metà

| Caso | Cosa succede |
|------|--------------|
| Il bus si interrompe | B non riceve risposte, dopo i tentativi annulla e resta col firmware vecchio |
| Il master si spegne o si riavvia | Come sopra; Flow ricomincia da capo quando il master torna |
| Flow si scollega | Il master finisce la scheda in corso, non inizia la successiva |
| B si spegne durante la scrittura | Al riavvio B parte dallo slot attivo, il vecchio; il libero è scartato |
| Il nuovo firmware di B non parte | B torna da solo al precedente (stessi due slot) |
| Versioni diverse tra schede a fine giro | Flow avvisa; le schede con protocollo diverso restano in attesa, l'aggiornamento resta possibile (F7) |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_3_protocollo_can]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_16_aggiornamento_firmware]]
- Meccanismo, con regole ed esempi (cap. 9): [[canale_2_messaggi]] · [[segnali_3_ponte_can]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D60 · Aggiornamento firmware delle altre schede via CAN: **previsto in v1: Flow → master via USB → CAN → scheda destinataria, una scheda alla volta, servizi standard Cyphal**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## Realizzazione software del primo avvio (FW-02)

La selezione dello slot riguarda il prossimo reset, non cambia boot_info del
firmware corrente. Primo reset: avvio in prova; conferma solo a inizializzazione
completa, modalità valida, Flow pronto e entro 30 secondi dal reset. La conferma
non richiede PC. Un timer indipendente copre gli stalli prima dei normali
contesti; il successivo avvio non confermato ritorna allo slot precedente.
L'esito Flow usa una consegna tracciata e ritentata dopo espulsione o cambio di
sessione; un nuovo Hello non ripete un esito già consegnato. Le prove del
simulatore distinguono selezione, primo avvio, conferma e vero secondo reset.
L'avvio/rollback del bootloader ESP e il firmware deliberatamente bloccato
restano prove fisiche finali, non sono sostituiti dai test PC.


### Implementazione FW-03/04 · persistenza prima dello slot di prova

Dopo SHA ricevuto e rilettura dello slot, il componente scrive il record privato
NVS 0x0053: FWC1, slot, tre byte riservati zero, dimensione LE32, SHA-256,
CRC-32 (48 byte). Un errore di persistenza impedisce hal_boot_slot. Solo dopo
si seleziona la prova e si riavvia. La stessa regola vale per USB e ricezione CAN.
Il primo avvio usa la conferma/guardia 30 s già descritta. Il master interroga
0x5B01 e passa oltre solo dopo prova esatta dello slot avviato e confermato,
riletto a 4096 byte per giro, non dopo il solo comando iniziale. Record assente,
rotto o relativo allo slot scartato non dà prova, neppure se il prefisso della
vecchia immagine ha lo SHA richiesto. Con un errore il piano si interrompe prima
delle schede successive e del master. Dettagli wire/NVS: PROTOCOL.md del modulo.
Prova software con avvio bloccato e rollback eseguita; prova ESP/power-loss
fisica ancora rinviata alla fase finale.
