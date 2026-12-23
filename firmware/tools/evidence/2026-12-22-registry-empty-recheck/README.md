# Registry vuoto, una sola leva —22dicembre2026

Nuovo confronto isolatoB, AOFF, su base22IRAM+bitmap+record10B. Non confondere
con vecchioA+B peggiore sue10: quei fallimenti restano storici. FlagdefaultOFF.
Nessun nuovo sorgente funzionale; hint atomico esistente4B conservativo:
count>0 mantiene giri/retry/timeout/salute originali; vuoto senza richieste può
saltare la scansione; publisher sotto mutex alza1 prima delwakeoriginale.
Nessuna nuova cadenza. Nessun dispositivo e nessun peerCAN nel bancoUSB.

## CPU e costi per fase, lead16

BIN9eb70121b2c4cab850aecc60b75173a675fa37ba5609d453713de92eebeb0d56,
SDKboot380. Stesso osservatoreCPU/12fasi e pacchetto assoluto1kHz della diagnosi
f7ea. Core0/1=64,86622/79,49203%, contro62,12977/95,25521%. Core1−15,76319
punti;Core0+2,73645 non attribuito data la variabilità precedente. Copertura
CPU57,138022s, fasi58,219936s, noissues/lost. Registry253,25→17,40µs/giro;
giri1012,495→1048,936 (+3,60%). Progresso61402, cleanup/boot/archiveconservati.
Questi tempi per fase sono elapsed inclusiIRQ/lock/checkpoint, non CPU pura.
Beneficio limitato al registro vuoto: condispositivi non si saltano i controlli.

## Timer senza observer, lead16

BIN6175d9659fc992840c0e93cfc2d8f4f48de25f799b7fc3f8399be2d92ff13dda,
SDKboot381. Stesso asset integrale sostenuto60s, con calcolo concorrente:
42785attese, mediaextra63,065958µs, min7/max1417µs,0anticipi,2oltre+1ms,
6627oltre100µs. **Peggiore della media52,78 di16senzaB e38,98 di32senzaB**;
criterio storico fallito, candidato NONadottato per il solo beneficioCPU.
Non eliminare i picchi né convertirli in tolleranze accettate.

## Regressioni mirate dopo il beneficio

Tre gruppi ASan/UBSan dei veri Registry/commands/remote, Bsolo AOFF,
configurazione/compilazione completate,3/3passati in1,34s. Non sono misure
fisiche o proveCAN reale. Includono ingressi remoti/replay su registryvuoto
nei percorsi testati; qualifica condispositivi reali ancora aperta.

## Passo successivo separato

StessoB senzaobserver, unica variabile lead16→32, BIN9795fd6b preparato;
misura60s ancora daeseguire al momento di questo checkpoint. Non trasferire
79,492%CPU delprofilo16B alla32B senza misura. Se nonmigliora ilcompromesso,
ripristino esatto410a senzaobserver. Nessuna promozione/main/tag/CI.

## Esito32B — non selezionato

BIN9795fd6bdb39991ce329f51b1ba25a09ef0b9c4e6681dd60db01acf7c19a8c53,
SDKboot382.42947attese60s,mediaextra47,644655µs,max1402µs,5oltre+1ms,
0anticipi,3789oltre100µs. Maxa6,768395s dall'inizio; nonattribuito aNVS.
Peggiore della media38,975513µs del32senzaB ecriteriooriginalefallito.
Cleanupcompleto, nessunerrorereset/archivio. Nonsi adotta per ilsoloCPU16B.
Avviato ripristinoesatto410a senzaobserver, da confermare nelcheckpoint finale.
B rimaneOFF di default; provavariabile proposta separata, non eseguita.

## Ripristino confermato

EsattoBIN410a originale, SDKboot383, upload69,31s. Guardiareadonly10,015s:
Idle,16righe isolate,INFO, crashcounter0 earchivio23/364 invariati. Nessun nuovo
profiloCPU o timing nella guardia. Allegati receipt installazione curato eJSON.
CacheSDKmutable rimane9795B32scartato: non usare perupload futuro senza
riconfigurazione/build/proof. Nessunmain/tag/push.
