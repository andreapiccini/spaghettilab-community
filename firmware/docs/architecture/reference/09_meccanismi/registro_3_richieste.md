---
tipo: architettura
livello: 9
area: [dispositivi]
aggiornato: 2026-12-14
tags: [architettura, area/dispositivi, firmware, meccanismi, registro]
---

# 9.3.3 · Registro dispositivi · Letture e comandi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[registro_2_topologia]] · Avanti: [[registro_4_esempi]]

Come una richiesta del programma arriva al dispositivo giusto, ovunque sia.

## Lettura

Una lettura legge l'ultimo valore del segnale del dispositivo. Il driver lo aggiorna da solo, alla sua frequenza.

```mermaid
flowchart TB
    A([Programma: leggi temperatura di id 12]) --> B{Id nel registro e richiesta accettata dal driver?}
    B -- no --> E([Errore: sconosciuto o non supportata])
    B -- sì --> C{Stato}
    C -- "non raggiungibile o errore" --> E2([Ultimo valore + stato])
    C -- pronto --> D[Leggi il segnale del dispositivo]
    D --> F([Valore, ora, qualità])
```

Locale o remoto non cambia nulla: il segnale è locale o ricevuto ([[segnali_3_ponte_can]]).

## Comando

Un comando (es. "imposta luminosità") deve arrivare al driver, anche su un'altra scheda.

```mermaid
flowchart TB
    A([Programma: comando a id 7]) --> B{Locale o remoto?}
    B -- locale --> C[Metti nella coda del driver]
    B -- remoto --> D[Ponte CAN: comando alla scheda del dispositivo]
    D --> E[Scheda remota: coda del driver]
    C & E --> F[Driver esegue]
    F --> G[Esito al chiamante]
    G --> H{Arrivato entro il timeout?}
    H -- no --> T([Esito timeout])
    H -- sì --> OK([Esito ok o errore])
```

## Errori

| Caso | Cosa riceve il programma |
|------|--------------------------|
| Id non esiste | errore "sconosciuto" |
| Comando non accettato dal driver | errore "non supportata" |
| Dispositivo in errore | ultimo valore, qualità vecchia, stato errore |
| Scheda sparita | ultimo valore, qualità non raggiungibile |
| Comando senza risposta | timeout |

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_4_dispositivi]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_8_registro_dispositivi]]
- Per implementare (cap. 11) — più avanti: [[catalogo_errori]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D37 · Comandi ai dispositivi: **servizio SYSCALL**
- D36 · Timeout dei comandi remoti: **100 ms**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## DEV-04 · Contratto operativo (14/12/2026)

Il chiamante non conosce il numero CAN né il driver della scheda proprietaria.
Il registro risolve l'UID dalla topologia e richiede un peer confermato e
compatibile. Un nodo extra o una vecchia incarnazione non possono essere
usati come proprietari del dispositivo. Sul ricevente un comando diretto a una
voce ancora remota è rifiutato: non esistono catene di inoltro tra registri.

D35/D36: fino a tre invii identici nello stesso limite di 100 ms. La scheda
proprietaria conserva gli esiti e non esegue nuovamente un duplicato. Timeout,
perdita o cambio dell'identità danno DEV_UNREACHABLE; risultato i32 e status
u16 del driver rimangono interi. Lo stato locale del chiamante viene cambiato
solo da Runtime tramite un completamento conservato, anche con la coda piena.
La risincronizzazione dei transfer-id richiede 2101 ms dopo avvio/cambio nodo;
la singola attesa del programma resta sempre limitata a 100 ms.

Un comando accettato prima di Pause/Stop o un frame rimasto troppo a lungo in
coda non diventa un comando nuovo al Resume/Start. I token del driver e del
permesso CAN sono opachi e legati alla generazione corretta. Un esito già
conservato prima della pausa può essere ritrasmesso senza toccare nuovamente
il driver; dopo Stop la vecchia generazione resta una tombstone, non una nuova
richiesta. Questo non annulla un'azione fisica già compiuta dal driver.

I test software comprendono chiamante senza DriverDef, driver reale nella VM,
risposta persa e duplicata, wrap dei 32 transfer-id, code/tabelle piene,
ritardi di osservazione, perdita e ritorno della scheda e letture ricevute
senza driver locale. Il banco con LED e due schede resta rinviato alla fine
su istruzione dell'utente; non è dichiarato eseguito.
