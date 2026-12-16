---
tipo: architettura
livello: 8
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, can, firmware, interno]
---

# 8.4 · Interno · Ponte CAN

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_3_bus_interno]] · Avanti: [[interno_5_canale_flow]]

Collega il bus interno alle altre schede.

**Usa:** tabella topic con canale CAN, identità ([[dati_3_protocollo_can]], [[dati_5_strutture_interne]]).

**Approfondimento:** [[segnali_3_ponte_can]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Ponte CAN|Ponte CAN]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Uscita

```mermaid
flowchart TB
    A([Topic pubblicato dal bus interno]) --> B[Prendi il canale CAN del topic]
    B --> C[Codifica come Valore o Evento]
    C --> D[Scegli la priorità]
    D --> E{Coda di uscita piena?}
    E -- sì --> F{Priorità alta?}
    F -- sì --> G[Togli il meno importante] --> H
    F -- no --> L[Persi +1, nota nel log]
    E -- no --> H[Metti in coda di uscita]
    H --> I[HAL CAN: invia quando il bus è libero]
```

## Ingresso

```mermaid
flowchart TB
    A([Frame da HAL CAN]) --> B{Che tipo?}
    B -- "Valore o Evento" --> C{Canale associato a un topic ricevuto?}
    C -- no --> X([Ignora])
    C -- sì --> D[Decodifica] --> E[Publish sul bus interno, ruolo ricevuto]
    B -- Presenza --> F[[Scoperta e topologia]]
    B -- Tunnel --> G[Ricomponi il messaggio Flow] --> H[Canale Flow]
    B -- Comando --> I[Blocco destinatario]
    B -- "Assegnazione nodo" --> J[Aggiorna il numero di nodo]
    B -- File --> K[Gestore programmi]
```

## Presenza

```mermaid
flowchart TB
    A([Ogni secondo]) --> B[Invia presenza: stato e modalità]
    B --> C[Per ogni scheda nota]
    C --> D{Presenza ricevuta di recente?<br/><small>entro 3 s</small>}
    D -- sì --> OK[Presente]
    D -- no --> E[Sparita: topic vecchi, dispositivi non raggiungibili]
    E --> F[Avvisa Scoperta e topologia]
```

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]]
- Interno: [[interno_5_canale_flow]] · [[interno_12_scoperta_topologia]]
- Dati: [[dati_2_protocollo_flow]] · [[dati_3_protocollo_can]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_3_protocollo_can]]


## Tunnel Flow: identità, contesto e sessione (CAN-04)

Il gateway risolve il UID a 64 bit attraverso la presenza confermata da GetInfo,
senza dipendere dalla topologia attesa. UID sconosciuto: COM_UNKNOWN_BOARD.
Perdita, riavvio, cambio nodo o sostituzione del UID invalidano le operazioni;
il nuovo occupante di un nodo non eredita richieste né risposte del precedente.

Il callback CAN trattiene al massimo 600 byte e metadati; solo Comm decodifica
il Frame completo e chiama i gestori Flow. Il gateway inoltra i byte originali,
senza eseguire il comando locale. La destinazione risponde attraverso il canale
CHANNEL_CAN_TUNNEL. Un solo controllore, USB o nodo CAN, possiede la sessione.
Un altro controllore riceve BUSY. Prima di aprire una sessione remota il gateway
scambia una richiesta Tunnel vuota e attende la risposta vuota di reset.

ReadRows e le altre letture brevi usano la normale risposta RPC. Per operazioni
potenzialmente differite la risposta Tunnel vuota conferma soltanto la ricezione;
il Result finale arriva come richiesta Tunnel inversa ed è confermato dopo la
memorizzazione nella cache del gateway. Notifiche e Samples usano richieste
inverse, con conferma dopo la consegna USB completa. I pacchetti restano trattenuti
in caso di congestione. È possibile ricevere duplicati identici dopo una conferma
persa: il PC li deve riconoscere senza duplicare i dati dell'acquisizione.

La quarantena del transfer-id per servizio 200 è 3001 ms, anche dopo cancellazione;
vale anche all'avvio o al cambio del nodo locale. L'attesa di ammissione è limitata
a 4 s; una volta ammessa, la singola RPC ha 1 s separato. Non è il tempo massimo
di esecuzione del comando. Otto operazioni differite occupano record compatti,
liberando i buffer da 600 byte per ricevere i risultati. Le sessioni e la presenza
restano sorvegliate; il Ping interno non usa un request_id del PC né la sua cache.

Le protezioni dai duplicati sono limitate alla sessione e all'orizzonte Cyphal;
non costituiscono autenticazione CAN né persistenza contro replay dopo riavvio.


## Integrazione orologio CAN · 15/12/2026

Il firmware collega il soggetto standard7168 all’autorità Flow fisica USB/WIFI/
BLE; un tunnel CAN non diventa autorità. Il periodo nominale è900ms, con100ms
di margine rispetto al massimo standard di1s. I7byte contengono l’istante del
PRECEDENTE invio completato con successo, non l’accodamento. L’ingresso usa
l’istante originale ricevuto dalla HAL. Gli orologi locali non vengono cambiati.

Nuovo servizio203 spaghetti.ClockWitness.1.0, priorità3: richiesta8B challenge
u64; risposta24B challengeu64, unique_idu64, common_microsecondu56, bit mapped
e authority e6bit riservati zero. Una sola interrogazione con nonce, sorgente,
transfer-id e scadenza propria100ms verificati; UID confrontato alla gestione
quando noto. Non è autenticazione crittografica CAN. Guardia avvio3s e censimento
32s; nodi osservati senza risposta restano vincolanti anche dopo perdita della
presenza. Le risposte esplicite senza epoca consentono la creazione iniziale
solo senza autorità di nodo inferiore. Un testimone mappato permette l’eredità
della fase, con incertezza della risposta fino a100ms, senza promessa di precisione.
Il servizio standard510 restituisce MONOTONIC_SINCE_BOOT, varianza sconosciuta
(INFINITY) e TAI ignoto: non restituisce l’ora corrente.

Valori/Eventi usano millisecondi comuni a16bit. Nessuna riscrittura dell’origine:
i campioni senza mappa attendono nella coda32 esistente. La scadenza di invio è
limitata prima dell’ambiguità32768ms con margine110ms (100ms risposta più D34
10ms), comunque entro1s. L’ingresso espande rispetto alla ricezione originale
e rifiuta pacchetti ricevuti prima dell’associazione attuale della sorgente.
Una mappa in holdover resta utilizzabile ma degrada GOOD a STALE. Le regole
applicative di età/UNREACHABLE restano attive.

**Caso ancora aperto:** due segmenti inizializzati indipendentemente, o mai
osservati prima della separazione, possono creare epoche incompatibili. Non
esiste ancora identificatore globale dell’epoca o blocco della fusione. Il
censimento dei nodi osservati non dimostra l’assenza di una rete isolata attiva.
Non è quindi provato l’invariante generale di conservazione dell’ora finché
esiste un nodo vivo. Il ricongiungimento resta un audit obbligatorio.

Passano106/106 prove software cooperative (143,03s),9/9 gruppi con controllo
aritmetico (15,21s),17 casi di collegamento orologio e un modello effettivo a
tre processi firmware con riavvii, avvii diversi, perdita e recupero sincronismo.
Il modello non certifica arbitraggio/ACK o interrupt reali. Passano le tre
compilazioni ESP32. Il caso memoria combinato raggiunge2088834/2097152B:8318
liberi,126 oltre la riserva8192 invariata; non prova tutte le diversità di grafi
insieme ai carichi. Stato orologio184B PSRAM;256 sessioni TX da4B. Nessuna
riduzione delle192 sottoscrizioni applicative o dei buffer. Audit rimanenti e
prove fisiche rinviate alla fine; contatore ticket102/106 invariato. D36 resta
100ms end-to-end e non è certificato da questi risultati.


## Correzione riavvio gateway isolato · 15/12/2026

Riprodotto prima della correzione: dopo il riavvio isolato del gateway, al
ricongiungimento i superstiti passavano da un’ora attesa19,3441s a12,044s,
perdendo7,3001s. Ora una coppia7168 non sostituisce una fase già acquisita con
una più vecchia di oltre100ms (incertezza massima dell’istantanea RPC). Il
gateway continua il censimento anche dopo l’inizializzazione locale e può
avanzare verso un testimone validato con tempo comune maggiore. Un testimone
uguale o più vecchio non arretra l’orologio. La scelta è numerica, non prova
dell’ordine assoluto di nascita di reti indipendenti. Nessun campo wire cambia.

Un salto in avanti significativo annulla le correlazioni TX precedenti, elimina
frame già codificati nella coda Canard e applica una barriera locale1,1s, oltre
la durata massima software di invio1s. Origini locali dei campioni in attesa
immutate; un pacchetto con RX precedente alla barriera non viene reinterpretato
nella fase nuova. Le scadenze HAL rimangono in vigore; non è garanzia di latenza
fisica. Stato192B PSRAM, nessun task o timer nuovo. Picco modello2088842/2097152B,
8310 liberi e118 oltre la riserva8192 invariata.

Passano il caso effettivo a tre processi del riavvio isolato, quello di due
autorità USB inizializzate separatamente (avvii distanti150ms), le prove sulle
code e i limiti aritmetici:17 casi core e20 collegamento. Suite completa108/108
(136.21s), gruppi UBSan11/11 (30.06s), tre build ESP32 riuscite. Primo giro
completo con8 fallimenti di apertura TCP locale per accesso negato; riesecuzione
completa con accesso locale riuscita. Il modello non certifica ACK/arbitraggio
o precisione degli interrupt reali.

**Audit ancora aperti:** compatibilità del dominio temporale di ciascun mittente
prima/durante la fusione e limite dei timestamp RX nel futuro. I16bit possono
far coincidere domini distanti65536ms. La barriera del solo cambio di fase locale
non dimostra la validità dei dati di tutti i mittenti. Restano anche gli audit
precedenti e le prove fisiche alla fine. Contatore102/106 invariato.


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


## Conflitto simultaneo degli indirizzi CAN · 15/12/2026

La regola del numero automatico (1+CRC32 UID modulo120) e la chiave0x0040
restano invariate. Presenze identiche e simultanee potevano lasciare due schede
sullo stesso numero senza attivare il confronto GetInfo. Ora il primo annuncio
attende1..100ms; gli annunci successivi variano l'intervallo programmato fra
901 e1000ms. La variazione continua anche se la prima presenza è coincisa.
Non aumenta oltre1s l'intervallo programmato in assenza di congestione o prove
di conflitto; questi possono comunque ritardare la consegna fisica.

Le prove GetInfo partono dopo1..100ms e riprovano dopo501..600ms, al massimo
tre tentativi accodati. La durata del frame richiesto resta500ms. Coda piena:
nuova attesa1..100ms senza consumare un tentativo accodato. L'indirizzo
temporaneo viene ricontrollato prima dell'invio. Risposte prima del primo
tentativo, fuori dalla finestra o con transfer-ID diverso non cambiano il nodo.
Confronto UID, salvataggio solo in Comm, sparizione dopo3s e quarantena dati
restano. D36 dei comandi resta100ms, distinto dalle prove d'identità.

Le attese usano Xorshift64* inizializzato con tutto il UID64, non solo il CRC:
identità diverse possono avere lo stesso CRC completo. È un meccanismo di
contesa, non autenticazione o entropia crittografica; non accende le radio.
Aggiunge8B di controllo interno, senza task o allocazioni PSRAM.
