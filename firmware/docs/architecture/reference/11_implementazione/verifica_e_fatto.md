---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, test]
---

# 11.8 · Implementazione · Verifica e definizione di fatto

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[contesti_esecuzione]] · Avanti: [[backlog_modello]]

```mermaid
flowchart LR
    U["1 · Test del modulo<br/>al PC"] --> I["2 · Test di integrazione<br/>al PC, più moduli"] --> G["3 · Gemello<br/>programma reale al PC"] --> S["4 · Sulla scheda<br/>banco di prova"] --> M["5 · Più schede<br/>CAN"]
```

| Livello | Dove | Cosa si controlla |
|---------|------|-------------------|
| 1 · Modulo | PC, con `platform/sim` | ogni funzione di [[interfacce_blocchi]], tutti gli errori di [[catalogo_errori]], le transizioni di [[macchine_a_stati]] |
| 2 · Integrazione | PC | le sequenze di [[moc_sequenze]] |
| 3 · Gemello | PC o browser | lo stesso pacchetto gira come sulla scheda |
| 4 · Scheda | banco | tempi, misure, sicurezza con carichi veri |
| 5 · Più schede | banco con 2+ schede | [[esempio_temperatura_led]], scheda che sparisce |

## Come si testa ogni blocco

| Blocco | Al PC | Sulla scheda |
|--------|-------|--------------|
| Gestore righe | stati e cambio sicuro con HAL simulata; combinazioni vietate | ogni riga in VCC, GND, Hi-Z con multimetro; mai P e N accesi insieme |
| Gestore LED | colori calcolati per stato | colori e luminosità a occhio, corrente dei LED |
| Supervisore sicurezza | misure simulate oltre soglia, picchi brevi ignorati | corto vero su una riga: distacco entro il tempo atteso |
| Alimentazione | calibrazione e conversioni | confronto con multimetro e carico noto |
| Misuratore / generatore | valori simulati, cattura con trigger | frequenze e tensioni note, oscilloscopio |
| Accesso I/O | transazioni simulate, timeout, righe non dichiarate | sensore I2C reale, protocollo a impulsi reale |
| Registro dispositivi | locale, remoto, ritentativi | sensore scollegato a caldo |
| Bus interno | publish, filtri, code piene | carico con molti topic |
| Interprete | ogni istruzione, ogni trap, programmi di prova | stesso programma, stessi risultati del PC |
| Scheduler | risvegli, cessione dopo N, timeout | protothread in ciclo infinito non blocca gli altri |
| Gestore programmi | pacchetti validi e rotti, ritorno allo slot precedente, Elimina | caricamento da Flow, togliere USB a metà, Elimina porta in Idle |
| Driver (bytecode) | driver di prova sul gemello, codici errore dichiarati | sensore reale con il suo driver |
| Controllo debug | breakpoint con condizione e conteggio, passo, watchpoint | debug da Flow su un programma reale |
| Codifica messaggi | ogni messaggio codificato e decodificato, pacchetti rotti | stessi messaggi scambiati con Flow |
| Gestore modalità | ogni passaggio della macchina a stati | accensione senza programma (arcobaleno), 3 crash (rosso pulsante) |
| Canale Flow | messaggi validi, rotti, a pezzi | sessione completa con Flow |
| Ponte CAN e topologia | due schede simulate | due schede reali, una che si spegne |
| Impostazioni | chiavi ammesse e no, ripristino | spegni e riaccendi: valori restano |
| Aggiornamento firmware | immagini valide e rotte, trasferimento via CAN interrotto | firmware che non parte: torna al precedente; aggiornamento di una seconda scheda via CAN |
| Supervisore salute e diagnostica | parte bloccata simulata | blocco vero: riavvio pulito, scatola nera letta |

## Fatto quando (vale per ogni task)

| # | Criterio |
|---|----------|
| 1 | Fa quello che dice la sua pagina `interno_*` e rispetta [[interfacce_blocchi]] |
| 2 | Test del modulo al PC verdi, compresi tutti i suoi errori |
| 3 | Rispetta le regole di [[struttura_progetto]] |
| 4 | Errori e log usano [[catalogo_errori]] |
| 5 | Se tocca l'hardware: verificato sulla scheda con il metodo della tabella sopra |
| 6 | Ogni valore del registro delle decisioni è una costante con nome che cita il suo numero (es. D15) |
| 7 | Pagine del vault aggiornate se il comportamento è cambiato |


## Audit ora comune CAN — avanzamento 15/12/2026

Implementato nel firmware il solo nucleo di calcolo `clock_core`, ancora non
collegato al ponte: abbina il timestamp della trasmissione precedente alla
ricezione locale precedente, gestisce scelta/scadenza del master e riavvolgimenti
dei contatori, conserva l’epoca nei cambi di proprietario e richiede una
conferma effettiva di trasmissione per annunciare un timestamp. La creazione
di una nuova epoca è esplicita e rifiutata se ne esiste già una o si è osservato
un master. Non modifica l’orologio monotono dei timeout.

Verificati14 casi al PC, anche con controllo degli errori aritmetici, più un
gruppo di regressione CAN4/4. La prova di400 messaggi usa due istanze del
calcolo con avvii diversi, ritardo fra accodamento e trasmissione, propagazione
e più riavvolgimenti: non è una prova del driver o del collegamento fra schede.
Compilazioni ESP32 board/bench/demo riuscite. Nessuna prova sulla scheda.

**La sincronizzazione completa resta aperta:** mancano timestamp nell’interrupt,
conferme TX dal driver, pubblicazione/ricezione7168, collegamento ai valori/eventi
e politica che conservi l’epoca della rete quando il gateway si riavvia. Va
gestita anche la scadenza dei messaggi accodati durante il recupero bus-off.
Il codice legacy continua a ricostruire il tempo dei segnali intorno all’avvio
locale e non risolve ancora il caso di avvii diversi. Vedere `CLOCK.md` nella
repo per confini e prossimi passi. Contatore invariato:102/106; gli altri audit
e tutte le verifiche fisiche finali rimangono richiesti.


### Aggiornamento successivo: riscontro TX e timestamp RX del driver CAN

Il driver legacy è stato sostituito: il nuovo backend ESP32 usa le notifiche
dell’SDK per registrare ricezione e completamento della trasmissione dentro
l’interrupt. Una conferma di accodamento non viene usata come timestamp TX.
I dati vengono copiati in17 descrittori interni: conservati16 posti in attesa
più un messaggio affidato all’hardware. La coda dell’SDK resta vuota oltre al
singolo messaggio attivo e il recupero bus-off segue il procedimento standard.
I messaggi in attesa mantengono la scadenza originale e vengono scartati se
scaduti. I risultati tracciati occupano spazio limitato fino alla lettura.

Dieci casi eseguono il sorgente effettivo del backend con un confine SDK
controllato; altri cinque verificano l’API simulata. Passano al PC anche con
controllo degli errori aritmetici, insieme alle regressioni CAN e a quattro
prove fra processi separati: applicazione CAN, aggiornamento firmware e i due
percorsi attraverso TCP autenticato. Le tre configurazioni ESP32 compilano.
L’analisi dell’ELF misura72byte per descrittore,1224byte interni in totale.
Questo non misura heap libero, concorrenza degli interrupt o precisione fisica.

Resta da collegare il nucleo dell’orologio a questo driver e ai messaggi7168,
tradurre i timestamp dei valori/eventi e conservare l’epoca della rete quando
il gateway si riavvia. Resta inoltre da garantire la scadenza di un messaggio
già affidato all’hardware: IO_TIMEOUT tardivo non prova che non sia passato
sul bus. La cancellazione sicura o il rifiuto end-to-end di comandi scaduti
rimane un audit aperto. Nessuna prova sulla scheda;102/106 invariato.
Dettagli e limiti in `middleware/can_bridge/CAN_DRIVER.md` nella repo.

Verifica finale dello stesso avanzamento: intera suite software cooperativa
104/104 passata in127,21secondi; gruppo finale dei15 nuovi casi passato anche
con controllo degli errori aritmetici. Non certifica i problemi ancora aperti
con esecuzione nativa concorrente/ASan, tutti i carichi massimi o la scheda.


### Annullamento delle richieste CAN pendenti sul controller — 15/12/2026

Aggiunto l’annullamento di una richiesta già affidata al controller ma ancora
pendente, quando il task CAN ne osserva la scadenza. Il buffer resta riservato
fino alla conferma del driver o alla fine del recupero bus-off. L’annullamento
viene chiesto una sola volta e non viene trasformato in successo quando il
controller segnala completamento positivo. Nessun reset del nodo o modifica
del recupero standard. Capacità16 in attesa più uno attivo e memoria interna
dei descrittori1224byte invariate.

Passano quattro nuovi casi del sorgente effettivo con confine SDK controllato
(14 casi driver in totale), il gruppo orologio/HAL/driver al PC e con controllo
degli errori aritmetici, e le tre compilazioni ESP32. Il precedente104/104
completo riguarda il checkpoint immediatamente precedente; questa modifica
successiva interessa solo il backend ESP32 e i suoi test SDK.

Il manuale ESP32-S3 §31.5.3.2 e il codice HAL dell’SDK sono le fonti della
sequenza di annullamento/completamento; riferimenti in CAN_DRIVER.md nella repo.
Non viene promessa la cancellazione di un frame già sul bus. Restano da
verificare il limite end-to-end D36 e i tempi reali di task/cache/interrupt,
oltre alla sincronizzazione7168, conservazione dell’epoca e altri audit aperti.
Nessun test sulla scheda; contatore102/106 invariato.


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


## Limiti timestamp ricevuti e registratore · 15/12/2026

Il ponte CAN rifiuta origini oltre100ms nel futuro rispetto alla ricezione
ORIGINALE; una coda elaborata tardi non le rende valide. Entro100ms, limite
dell’incertezza dell’istantanea RPC, mantiene l’origine ma degrada GOOD a STALE,
anche per gli Eventi. Non riscrive l’ora del campione. Quattro nuovi casi hanno
riprodotto e corretto il difetto, compresi limiti100000/100001us e wrap16bit.
La compatibilità del dominio di ogni mittente, inclusa l’alias65536ms, resta
un audit separato: questo limite non la dimostra.

Il registratore usa l’osservatore SYSTEM_ACTION già previsto dal bus, con cursore
di pubblicazione64bit e generazione programma32bit completi. Prima poteva
scartare nuovi campioni dopo2^31 pubblicazioni globali o accettare una generazione
con gli stessi16bit finali prima della pulizia Runtime. Il limite iniziale resta
fisso: notifiche nuove fuori ordine vengono conservate. Record12B, Event24B,
anello512KiB e protocollo invariati. Stato statico di controllo192B sia prima
sia dopo: l’allineamento assorbe il cursore più largo.

Passano108/108 prove complete (149,09s),13/13 gruppi UBSan (28,64s), la prova
concorrente recorder_threads (0,34s) e tre compilazioni ESP32. Casi orologio:
17core e24collegamento; registratore13. I salti enormi dei contatori/generazioni
sono provati sul callback effettivo con un adattatore solo test: non simulano
miliardi di pubblicazioni reali. Passa inoltre lo stop automatico per durata
attraverso il wrap dell’ora32bit; il cursore di scaricamento32bit necessita
ancora prove esplicite dei propri limiti. Nessuna certificazione dell’intera
suite concorrente o di tempi fisici. Picco modello2088842/2097152B,8310 liberi,
riserva8192 invariata. Contatore102/106; altri audit e prove sulla scheda aperti.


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


## Diversità del verificatore con CAN e radio attive · 15/12/2026

Il grafo completo da65535 byte con301 stati di tipo è ora verificato anche
insieme a192 ricevitori CAN effettivi, tutte le cronologie e WiFi/BLE associati.
La nuova prova riproduceva un esaurimento di memoria. Ora il verificatore libera
le due mappe strutturali prima del controllo dei tipi quando non ci sono CALL;
le conserva per le procedure. Le CALL vengono riconosciute sulle istruzioni
validate, mai sugli operandi. Riuniti inoltre due callback CAN mutuamente
esclusivi per tipo, conservando il monitor generico indipendente.

Restano le prove isolate ai tre budget, i due ordini dei301 stati, il rifiuto
dell'unione incompatibile e il rilascio degli allocati dopo errore. Tutti192
i ricevitori consegnano nuovi valori dopo la pressione; entrambe le radio
restano in ascolto. Persistente modello2028351B, picco301stati2082545B,
picco strutturale2083042/2097152B: almeno14110B liberi, riserva8192 invariata.
CanSubscription target64B invece di72B, altre dimensioni di controllo invariate.
Non è misura dell'heap SDK o certificazione di ogni programma possibile.

Passano108/108 gruppi SIM (140,78s),5/5 gruppi UBSan mirati (1,51s) e tre
compilazioni ESP32 (0x15d5c0/0x64d80/0x15c190). Nessuna nuova certificazione
concorrente completa. Contatore102/106 invariato; restano gli altri audit
e tutte le prove fisiche alla fine. Nessun flash, eFuse, commit o push.


## Recupero dei conflitti CAN simultanei · 15/12/2026

Riprodotti due firmware sullo stesso numero dopo10s, con presenze simultanee
identiche. La prima correzione basata sul solo CRC falliva ancora con UID64
diversi aventi CRC32 completo uguale. La versione finale deriva una sequenza
di attese da tutto il UID e varia anche le presenze periodiche: prima1..100ms,
poi901..1000ms programmati. Tre prove GetInfo distanziate501..600ms, durata
TX500ms; nessuna modifica dell'indirizzo senza confronto UID. Ricontrollo del
numero temporaneo dopo l'attesa; rifiuto delle risposte prima del primo
tentativo o fuori finestra. Salvataggio solo in Comm e D36=100ms invariati.

Passano cinque scenari con firmware separati: due/tre schede simultanee, prima
richiesta persa, CRC completi uguali, prime presenze coincidenti. Nei casi provati
indirizzi distinti entro3s; dopo10s ogni client USB legge l'elenco completo e
il numero salvato. Il riavvio completo conserva gli indirizzi. Le prove unitarie
controllano intervalli variabili limitati, tre tentativi senza risposta, nessun
salvataggio arbitrario e occupazione del numero temporaneo durante l'attesa.

SIM109/109 (141,83s), UBSan6/6 mirati (4,56s), CAN concorrente1/1 (16,76s) e
tre build ESP32 (0x15d750/0x64d80/0x15c320) passano. Aggiunti8B di controllo
interno, nessuna allocazione PSRAM, task o riduzione di buffer. Picco modello
2083042/2097152B, riserva8192B invariata. Il modello a slot1ms non prova ACK,
ritrasmissioni d'errore, bus-off, tempi fisici o tutte le combinazioni UID.
Restano le prove di accensione simultanea fisica alla fine e gli altri audit.
Stato102/106; nessun flash, eFuse, commit o push.


## Arresto del generatore limitato nel tempo · 15/12/2026

Lo spegnimento che restava HAL_BUSY/errore poteva attendere senza limite mentre
Runtime continuava a inviare heartbeat sani. Ora500ms dal primo arresto non
confermato avviano il supervisore con HAL_TIMEOUT/PART_RUNTIME. Stop/cancellazioni
ripetuti non spostano il termine. Se il riavvio richiesto ritorna, resta un
blocco locale: nessun nuovo avvio o rilascio dell'uscita non confermata. Un
recupero a499999us conclude invece normalmente. Errori ADC/HAL_BUSY chiedono
subito zero, non attendono500ms lasciando il riferimento senza controllo.

Passano17 casi unitari del generatore e la prova integrata con tutti cinque i
contesti attivi: vero generatore/PWM, guasto HAL simulato sul solo pin scelto,
nessun riavvio a499ms e poi capsula HAL_TIMEOUT/PART_RUNTIME, inibizione, pin
in ingresso, isolamento non dichiarato verificato e nuovi avvii rifiutati.
Il mock unitario del supervisore non viene usato come prova d'inibizione.

Suite109/109 (153,16s), UBSan6/6 mirati (2,80s), watchdog concorrente1/1
(3,54s) e tre build ESP32 (0x15d7f0/0x64d80/0x15c3e0) passano. Memoria statica
target invariata, nessun task/buffer/allocazione PSRAM aggiunti. Picco modello
2083042/2097152B e riserva8192B invariati. Il limite viene osservato al giro
Runtime; tempi fisici di spegnimento e riavvio restano da provare alla fine.
Stato102/106 invariato; restano gli altri audit. Nessun flash, eFuse, commit o push.


## Guadagno ADC di riga effettivamente applicato · 15/12/2026

0x0063 contiene un f32 reale0,9..1,1 (default1), non900..1100: quelli sono
i limiti dei metadati in milli-unità. Prima il parametro era salvato ma non
usato dalle letture di riga. Ora una funzione condivisa legge una copia
coerente dalla cache e applica il guadagno una sola volta dopo i mV della HAL.
Lo usano letture I/O, medie/cache/pubblicazioni del misuratore, lettura e
controllo del carico del generatore, verifica alimentazione/massa delle righe
e trigger/campioni delle catture analogiche. Il comando di uscita GEN resta
invariato, come i campioni digitali. Nessun accesso NVS durante le misure.

Ogni cattura conserva il guadagno iniziale per tutti i campioni e il trigger:
una modifica di collaudo durante l'acquisizione vale solo dalla successiva.
I limiti precedenti dei consumatori restano; nessun ritaglio di valori fuori
intervallo o riduzione di buffer. La verifica di alimentazione conserva le
sue tolleranze e le prove3,3V; non certifica la portata fisica dell'ADC.
Il ripristino di fabbrica conserva ancora0x0060..0x006F, incluso questo valore.

Passano110/110 gruppi SIM (140,62s), UBSan8/8 mirati (2,88s), cattura concorrente
1/1 (0,61s) e tre compilazioni ESP32 (0x15ddc0/0x64d80/0x15c9b0). Le prove
usano vere impostazioni, VM/Bus e catture USB: inclusi trigger calibrato,
modifica del guadagno a metà cattura e uso del nuovo valore nella successiva.
Aggiunti8B statici per la copia della cattura; nessuna allocazione PSRAM/task.
Picco modello2083042/2097152B, riserva8192B invariata.

Ripristino dei pin ADC ancora aperto: il codice SDK disabilita ingresso
digitale/pull nella configurazione analogica, mentre la HAL mantiene la
configurazione in cache senza ripristino. Nessuna prova fisica di accuratezza,
portata, DMA/ADC2 o velocità massima è dichiarata. Stato102/106; restano gli
altri audit e le prove sulla scheda alla fine. Nessun flash, eFuse, commit o push.


## Ripristino GPIO dopo ADC e uso esclusivo dei pin · 15/12/2026

La configurazione ADC del driver SDK disabilita ingresso digitale e pull.
La HAL ora configura il canale a ogni lettura e ripristina l'ultima richiesta
di ingresso prima di consegnare il valore, anche dopo errori/ADC2 occupato.
Non ripristina una vecchia uscita: ADC rifiuta pin pilotati o già posseduti
da PWM, impulsi, cattura fronti o campionamento digitale.

Una parola atomica per riga coordina proprietà, configurazione e guasti. Una
richiesta di ingresso durante la misura invalida stabilmente quell'acquisizione,
anche tornando allo stesso modo iniziale. I/O digitale e avvio ADC non hanno
una finestra tra controllo e uso. La richiesta di ingresso registra il modo
più recente e tenta subito il cambio direzione senza attendere un proprietario
bloccato nel driver; se non può confermare la configurazione ritorna occupato.
Un errore di ripristino blocca nuovi usi finché una configurazione di ingresso
riesce. Nessuno spegnimento o ripristino non confermato diventa un successo.

ADC continuo conserva il pin fino alla conferma di stop e distruzione del
driver. Anche PWM/cattura/impulsi mantengono il pin durante pulizie fallite;
gli avvii non ammessi annullano le prenotazioni parziali. I worker di cattura
e stream conservano l'errore di ripristino nella notifica finale. Nessuna
riduzione di righe, buffer o frequenze e nessun nuovo task/allocazione PSRAM.

Ventuno prove eseguono il vero codice GPIO/ADC/sampler/PWM/MCPWM ESP contro
un confine SDK simulato: letture ripetute e pull, errori, cambio modo ABA,
interruzione durante ripristino, DMA stop/deinit non confermati, avvii PWM
parziali, pulizia MCPWM e notifiche dei worker. Non sono prove di interrupt
reali, SMP o tempi fisici; i percorsi registri RMT/LCD_CAM sono compilati sul
target, non eseguiti da questa simulazione SDK.

Passano111/111 gruppi completi (153,74s), UBSan9/9 mirati (3,54s), cattura
concorrente1/1 (0,65s) e tre build ESP32 (0x15e660/0x65650/0x15d280). Metadati
GPIO64B, incremento statico netto56B eliminando la vecchia cache8B; altre
dimensioni di controllo invariate. Picco PSRAM modello2083042/2097152B e
riserva8192B invariati. Tempi/livelli/pull fisici, DMA/ADC2/WiFi, massima
frequenza e recupero dei driver guasti richiedono ancora la sessione finale
sulla scheda. I cicli preesistenti di pulizia passiva occupata non vengono
dichiarati limitati nel tempo. Stato102/106; gli altri audit restano aperti.
Nessun flash, eFuse, commit o push.


### 15 dicembre: scadenza della conferma temporale e dati CAN

La prova tra tre firmware reali simulati ha riprodotto un ultimo valore ancora
indicato valido dopo la scadenza della conferma temporale. Corretto: al primo
giro CAN successivo il valore diventa non raggiungibile, i vecchi riferimenti
vengono invalidati e il LED dell'applicazione si spegne. Una conferma nuova
prevale sulla manutenzione ritardata. Nessuna allocazione persistente aggiunta:
CanSource16B e ReceiverState9728B invariati nel firmware ESP32 compilato.

Tre scenari verificano perdita delle sole conferme temporali, perdita del verso
di ritorno e isolamento nei due versi; il terzo dispositivo resta testimone
dell'orologio. Le prove passano e l'applicazione riparte al ripristino del
collegamento. Nel verso di ritorno manca anche la conferma completa della
topologia: il comportamento verificato è la disattivazione prudente. Due nuovi
casi unitari verificano valore memorizzato/riferimenti e recupero prima della
manutenzione. Restano aperte le combinazioni Value/Event con autorità separate,
gli altri audit e le prove fisiche alla fine. Contatore102/106 invariato.


### 15 dicembre: domini indipendenti con valori ed eventi reali

Due nuove prove con tre firmware avviano due autorità USB separate e domini
comuni distanti oltre100ms. Caricamento, topologia, sensore, VM e programmi sono
reali. Una fase intermedia lascia passare dati e conferme di identità/topologia,
ma blocca soltanto la riconciliazione degli orologi: valori ed eventi arrivano
sul CAN e restano inutilizzabili. Un programma distinto sul destinatario
registra gli eventi effettivamente ricevuti, oltre al programma del LED.

Dopo la riconciliazione viene conservata l'epoca comune maggiore; i nuovi valori
validi richiedono orologi compatibili e il destinatario sincronizzato. I tre
orologi tornano concordi e freschi; un nuovo cambiamento del sensore raggiunge
sia LED sia consumatore degli eventi senza riavvio. Passano entrambi i nuovi
scenari anche con UBSan (30,94s). Nessuna modifica al comportamento o alla
memoria della produzione; modificati programmi di prova, osservazione e
registrazione. Eventi bytes con trasferimenti parziali, altre combinazioni di
riavvio, audit radio/concorrenza e prove fisiche restano aperti. Stato102/106.

Regressione finale completa:116/116 gruppi software passati in187,44s. I due
nuovi scenari passano anche con UBSan; nel caso misto153 valori e153 eventi
arrivano durante il disallineamento senza diventare utilizzabili. Dopo il
recupero59 nuovi valori validi sono controllati con orologi compatibili e freschi.
Le compilazioni ESP32 e l'audit memoria del checkpoint precedente restano
validi per la produzione, che qui non è stata modificata. Nessun test fisico.


### 15 dicembre: eventi, interruzioni CAN e riavvio della sorgente

Le tre prove di perdita delle sole conferme temporali, del verso di ritorno e
dei due versi ora eseguono anche un vero consumatore di eventi insieme al LED.
Dopo la perdita il consumatore non avanza, nemmeno con un nuovo valore sulla
sorgente; al ripristino riprendono entrambi con un nuovo dato. Una quarta prova
riavvia il firmware sorgente isolato dagli altri due: il programma salvato
riparte automaticamente, l'orologio dei superstiti viene conservato e valori
ed eventi recuperano dopo il ricongiungimento.

Cinque casi sui veri frammenti CAN verificano eventi bytes a due frame: controllo
positivo, scadenza della conferma temporale, revoca per dominio instabile,
dominio diverso con alias65,536s e primo RX vecchio elaborato dopo una conferma
nuova. I frammenti vecchi non consegnano eventi né aggiornano la cache; un
trasferimento nuovo sì. Gruppo unitario40casi, senza setter di stato produzione.

Regressioni mirate7/7 SIM (74,78s) e7/7 UBSan (68,77s); riavvio aggiunto1/1 SIM
(13,20s), quindi riavvio+gruppo40casi2/2 UBSan (11,79s). Nessuna nuova esecuzione
completa120gruppi dichiarata; la precedente116/116 resta evidenza per produzione
invariata. La matrice software finita copre i contratti elencati di orologi/dati;
restano audit radio/concorrenza e prove fisiche. Nessuna modifica produzione,
memoria o binari ESP32; stato102/106. Nessun flash, eFuse, commit o push.


### 15 dicembre: Client BLE verso applicazione e OTA su CAN

Sei nuove prove con tre firmware indipendenti eseguono il Client Bluetooth di
produzione e BleTransport fino al gateway/CAN: controllo radio e PAIR tramite
vera USB, poi scollegamento; prove reciproche, chiavi nuove per sessione e MAC
prima dei gestori e dei callback. L'applicazione verifica topologia/caricamento/
avvio, notifiche firmate, LED remoto, Stop con MAC errato rifiutato, controllo
positivo Stop/isolare riga/Start e perdita sorgente. OTA verifica due remote e
gateway per ultimo, prova SHA dopo avvio, risposta finale firmata, poi casi di
CAN interrotto, corruzione, avvio bloccato/rollback e vera disconnessione del peer
BLE: il piano non prosegue sulle schede successive.

Il modello sostituisce soltanto Bleak/GATT del sistema operativo e la HAL fisica
simulata, non dispatcher, inventario, prove o risultati. Scritture con risposta
e notifiche244byte trasportano i veri byte; i cinque contesti e la rete CAN
avanzano in passi100us, con accesso serializzato ai processi dal thread PC.
Non è una prova di concorrenza nativa MCU, SMP/negoziazione sicurezza o RF reale.
Tutti i processi mantengono limite raw2MiB e avvii/riavvii distinti.

Passano applicazione1/1 e OTA5/5 nel SIM; tutti6/6 passano con UBSan (126,51s).
Dettagli in test/radio_stream/RADIO_CAN.md. Modificati solo fixture/test/documenti;
codice di produzione, memoria e binari ESP32 invariati. Restano audit nativi/
ASan e prove fisiche finali di heap/CPU/ADC2/RF/stack/IRQ/cache/ACK/rollback.
Contatore102/106 invariato; nessun flash, eFuse, commit o push.

Regressione finale completa126/126 passata in394,82s, inclusi i percorsi USB,
TCP e BLE. La produzione è verificata identica al checkpoint precedente;
restano valide le compilazioni ESP32 e l'audit memoria già conservati, senza
nuove misure fisiche dichiarate. Prossimi audit nativi/ASan, poi prove fisiche.


### 15 dicembre: ASan funzionante e correzione degli impulsi non allineati

Riprodotto su un programma minimo un blocco del vecchio runtime ASan prima del
main; lo stack effettivo mostra la ricorsione dell'allocatore nell'inizializzazione.
Il compilatore CLT21 già installato, con il suo SDK26,5 esplicito, esegue il
controllo sano e segnala correttamente un overflow introdotto apposta. Nessuna
installazione o modifica agli strumenti predefiniti. Ricetta e fonte upstream
in tools/SANITIZERS.md della repo.

Il nuovo controllo ha trovato un difetto reale nel percorso impulsi: buffer VM
non allineati erano passati come puntatori a parole. Ora il confine accetta byte;
la HAL continua a usare lo stesso staging allineato e le stesse capacità. Prove
di invio/ricezione a offset1/2/3 verificano guardie, snapshot e scrittura soltanto
al completamento. Il programma VM concorrente originario rimane invariato.

Corretti anche i test: spazio per CRC nella ricomposizione CAN602byte, salute
reinizializzata dopo riavvio parziale, confine quota senza doppioni, impostazioni
ADC nel misuratore, vere prove temporali del peer remoto. I test Client mantengono
sequenza e snapshot applicativi e ammettono soltanto i normali ping al gateway
durante il codec C più lento con ASan. Nessun controllo di firmware disabilitato.

Suite ASan/UBSan completa126/126 passata in553,60s; regressione ordinaria5/5
(5,33s). Tre compilazioni ESP32 riuscite:15e770/65650/15d360. PulseJob32byte,
16canali512byte prima/dopo, altre dimensioni di controllo invariate. Nessun
buffer, capacità, formato, limite temporale o riserva ridotti.

Aggiunta prova nativa della scomparsa INA226 con riga alimentata e VPORT acceso:
richiede PWR_READING_FAILED, inibizione e taglio VPORT, quindi reset senza
attendere prima la pulizia Runtime. I vecchi episodi intermittenti senza traccia
non sono automaticamente spiegati da una nuova prova riuscita. Restano le
verifiche fisiche finali di memoria/CPU/RF/ADC2/stack/cache/IRQ/ACK/rollback.
Contatore102/106 invariato; nessun flash, eFuse, commit o push.

Verifica finale:26/26 gruppi concorrenti ordinari (97,66s) e26/26 con ASan/UBSan
(98,77s), compresa la nuova perdita I2C. Tutti i join osservati sono completati.
Questi sono i casi concorrenti registrati, non una certificazione di ogni race
o una spiegazione retrospettiva di tutti gli episodi storici. Restano i gate
fisici finali; nessun controllo è stato disabilitato.


### Verifica CAN, cattura e guasti I2C — 15 dicembre 2026

Aggiunti otto casi concorrenti: sensore assente o lento durante catture
analogiche/digitali, reset immediato dopo il fault, oppure attesa del risultato
CAN di errore prima del reset. Un ritardo controllato del solo contesto Safety
rende obsoleta la lettura di corrente pur con sensore ancora raggiungibile:
il firmware inibisce la riga, disabilita VPORT e risponde MEAS_ROW_NOT_READY.
Tutti i contesti terminano regolarmente. Nessuna scadenza firmware allentata.

Suite complete:34/34 normali (199,75s),34/34 con ASan+UBSan (201,31s).
La sequenza riproduce il sintomo dei vecchi log; non dimostra retroattivamente
la causa di ogni episodio né la temporizzazione fisica ESP32. Il codice di
produzione resta quello delle tre build già verificate. Stato102/106 invariato;
flash e prove sulla scheda restano alla fine.


### Riconciliazione finita dei106 ticket —15 dicembre2026

Inventario delle specifiche originali e dei criteri di accettazione, con hash e
riferimenti al vault: firmware tools/acceptance_audit.json. Le voci non ancora
rivalidate sono esplicite; un riferimento al codice non certifica il requisito.
Lo stato102/106 indica il percorso di implementazione, non102 ticket fisicamente
collaudati. Restano validi tutti i criteri comuni sopra.

Prima correzione: i controlli automatici concorrenti selezionavano solo23 dei34
casi attuali, escludendo otto prove guasto/cattura e tre gruppi di avvio, accesso
remoto e chiusura I2C. La configurazione ora compila il gemello completo ed esegue
tutti i casi registrati *_threads, con errore se la selezione è vuota. Compilazione
e selezione locale34 verificate; nessuna esecuzione remota GitHub o pubblicazione
è dichiarata. I precedenti34/34 normali e ASan/UB coprono gli stessi eseguibili.

Rivisti i percorsi RAD-01..04 e aggiornate quattro pagine radio della repository
che indicavano ancora come assenti integrazione Flow e backend già implementati.
Misure ESP, provisioning protetto e interoperabilità radio fisica restano aperti.
Dettagli e limiti: tools/ACCEPTANCE_AUDIT.md. Nessun flash, eFuse, commit o push.


### Avvio simulatore e risorse del banco HAL —15 dicembre2026

Corretto l’eseguibile PC reale: inizializza il modello prima dell’avvio, verifica
i contesti previsti dalla modalità e li chiude prima dell’uscita. Il modello senza
espansori resta correttamente in Recupero con Safety/Comm/System. Prima stampava
un errore HAL_IO ma restituiva successo. Aggiunta prova dell’entry effettiva.

Corretti due comandi del banco: stream libera il buffer solo dopo completamento
o rifiuto dell’avvio e riusa la coda; onewire_reset non legge più un completamento
non inizializzato dopo un errore, né una lunghezza oltre64. Sei casi sul sorgente
reale, con solo il confine HAL modellato, coprono errori e ripetizione.
7/7 gruppi SIM e7/7 ASan/UB mirati; nuova entry concorrente1/1 normale e1/1
ASan/UB. Tre compilazioni ESP32 superate:15e770/656a0/15d360. Nessuna prova fisica.

Inventario aggiornato con riscontri mirati su fondamenta/HAL, non chiusura totale
dei ticket. Restano da correggere o verificare timer ripetuto del banco, procedura
USB echo senza patch temporanee e gli altri criteri originali. Stato102/106;
flash e misure sulla scheda sempre alla fine.


### Timer riusabile e diagnostica USB ripetibile —15 dicembre2026

Il timer del banco riusa una sola coda e un solo timer, scarta i tick vecchi e
valida la durata. Il backend ESP libera il nuovo handle se l’avvio fallisce.
Una prova sul sorgente reale ha riprodotto il timeout UINT32_MAX convertito in
un solo tick: ora il calcolo usa64bit e arrotonda correttamente verso l’alto.

Nuova variante esplicita usb_echo: uscite inibite, console UART, nessun Flow o
radio. Il client verifica10KiB esatti senza patch manuali del codice. Buffer256B,
16eventi, scritture parziali mantenute, stop su errori/disconnessione, nessuna
riconnessione automatica. Ricevitore USB atomico e pulizia del driver dopo errore
nella creazione del task. I profili con console USB primaria o secondaria sono
rifiutati prima della compilazione; il profilo UART passa.

Cinque gruppi mirati ordinari e cinque ASan/UB superati:21casi distinti fra timer,
backend ESP reale con SDK modellato, eco e client. Quattro immagini compilate:
board15e7b0,bench65760,demo15d3b0,usb_echo36cc0. La diagnostica è esclusa dalle
immagini ordinarie; istruzioni firmware tools/USB_ECHO.md. CI aggiornata per
compilarla, senza dichiarare una nuova esecuzione remota. Nessuna prova fisica,
flash, programmazione eFuse o conferma di un’immagine trial eseguita.
Stato102/106 invariato; restano i criteri originali e i collaudi fisici finali.


### Ricevitore CAN e invii confermati del banco —15 dicembre2026

Il banco avvia il ricevitore in background prima di bench ready, con stato ed
errori pubblicati atomicamente. Il conteggio è sincronizzato fra i task; un errore
nella creazione del task non viene più ignorato né impedisce il ritentativo della
sola allocazione, riusando la coda. Un guasto del ricevitore resta esplicito.

can_send attende l’esito reale del frame tramite la HAL tracciata, non la sola
ammissione. Limiti diagnostici:200ms per frame,5s per comando. In caso di timeout
con richiesta ancora posseduta dalla HAL, il token non viene riutilizzato fino
al ritiro dell’esito. Nessuna modifica alle scadenze/capacità del protocollo.

Otto casi sul sorgente reale con confine HAL/RTOS modellato passano:2/2gruppi
ordinari e2/2ASan/UB. Controllati conteggio stampato1000, payload/esito di1000
invii, errori di avvio, code piene, timeout cumulativo, proprietà del token e
stati invalidi. Quattro immagini compilate:15e7b0/65a80/15d3b0/36cc0.
Istruzioni firmware tools/BENCH_CAN.md. Non è una prova del cavo, dell’ACK reale
o del parser console: quei criteri fisici restano alla fine. Stato102/106;
nessun flash, eFuse, commit o push.


### Bus del banco: errori e durata dei buffer —15 dicembre2026

I2C e bus_return_time ora restituiscono gli errori effettivi. La HAL trattiene
sia TX sia RX fino al completamento e non offre annullamento: due descrittori
statici preservano i buffer dopo il timeout diagnostico di1s. Il comando successivo
ritira gli esiti correlati o restituisce occupato; non sovrascrive una richiesta
ancora pendente. Lunghezze/argomenti invalidi sono rifiutati, senza troncamenti.
La sonda temporale invia due letture, mostra separatamente costo iniziale e
ritorno della richiesta accodata, quindi ritira entrambi gli esiti.

Otto casi su sorgente reale con HAL modellata passano normalmente e con ASan/UB.
Passa anche l’integrazione con la HAL concorrente effettiva del simulatore:
registro modello22/60, NACK, due richieste e scrittura RX reale ritardata oltre
il timeout prima del riuso. Non è un sensore o un tempo fisico misurato.
Quattro compilazioni ESP32 superate:15e7b0/65cf0/15d3b0/36cc0. Criterio<50us
sempre da misurare sulla scheda. Dettagli firmware tools/BENCH_BUS.md.

Resta il difetto distinto nell’inizializzazione del backend dei bus se fallisce
la creazione del task. Pin UART di espansione non documentati: richiesta la mappa
o lo schema effettivo, senza cambiare arbitrariamente GPIO43/44 condivisi con SPI.
Stato102/106 invariato; nessun flash o test fisico eseguito.


### Backend dei bus: avvio sicuro e risultati UART —15 dicembre2026

Riprodotto sul sorgente ESP originale: dopo un errore nella creazione del task,
la coda restava pubblicata e nuove richieste venivano accettate senza worker.
Ora la prenotazione iniziale è atomica, il task riceve un contesto privato stabile
e la coda viene pubblicata solo dopo l’avvio riuscito. L’allocazione fallita libera
la prenotazione; il task non creato libera prima la coda privata. Un secondo
chiamante non può creare un duplicato, anche se aveva osservato NULL prima.

UART libera solo il driver appena installato se fallisce la configurazione.
Scritture corte/errori non sono successi e non ripetono prefissi incerti; lunghezze
di ricezione sono effettive, zero sui fallimenti precedenti, parziali su timeout.
Pin e frequenze invariati; lo schema UART effettivo resta da confermare.

Sette casi sul sorgente reale con SDK modellato passano normalmente e con ASan/UB.
Coperti avvio/ritentativo, rientro e preemption immediata, quattro slot, notifiche
bloccate, I2C, SPI/DMA e UART con errori. Quattro immagini compilate:
15e860/65da0/15d460/36cc0. ELF target: descrittore28B invariato,36B interni aggiunti
per contesti e prenotazioni. Nessuna riduzione di code o buffer. Non è una misura
di heap/stack runtime o tempi fisici. Firmware tools/BUS_HAL.md riporta i limiti.
Stato102/106 invariato; nessun flash, eFuse o test fisico eseguito.


### Capacità I2C e cache limitata —15 dicembre2026

Riprodotti due limiti artificiali: backend ESP fermo a16indirizzi distinti e
simulatore fermo a8dispositivi per bus. Il registro ne prevede32. Ora la cache
ESP riusa handle non impegnati mantenendone al massimo16per bus; una rimozione
fallita conserva l’handle, un’allocazione fallita lascia lo slot vuoto riusabile.
Il simulatore rappresenta128modelli esterni per il dominio I2C a7bit, con limiti
parametrici allineati al target; non è memoria o capacità aggiuntiva del MCU.

Provati32indirizzi due volte, riapertura, errori di sostituzione, scansioni NACK,
isolamento delle cache interna/utente e picco16handle. Test SIM sui128indirizzi;
integrazione concorrente effettiva del banco su32modelli, anche con ASan/UB.
Suite complete138/138 ordinarie (423.96s) e138/138 ASan/UB (568.69s).
Quattro immagini compilate:15e890/65dc0/15d490/36cc0. Tabella target256B invariata,
cursori2B; nessuna inferenza su heap/stack o tempi elettrici. Dettagli firmware
tools/I2C_CACHE.md. Stato102/106, pin UART ancora da confermare e test fisici
sempre alla fine. Nessun flash, eFuse, commit o push.
