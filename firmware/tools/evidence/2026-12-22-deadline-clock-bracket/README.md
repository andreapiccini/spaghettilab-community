# Conversioneclock: verificata; latenzaVM ancora da consolidare

Candidato78e4ebdb2b9acd5108207ee03802c1508ce926afa5e692674f82040ca3ae5718,
ELFb24abd,SDKboot328. Stessa B solaUSB/no matrice/no carichi,240MHz,R2/Q16/
first-resume/reentry/post-wake/finalizer1ON,indice e vecchie politicheOFF.
Osservatori compilati,gatingOFF nei60s,stessi asset e controlliUSBTrue/True.

Clockµs campionato prima del contatorehardware,guardia1tick1MHz,deadline passata
mentre si campiona/programma resa pending;SDKerrori reali,cancel,idempotenza e
protezione invariati. Nessun programma/IRQ/core/capacità modificato. Unit sul vero
backend con SDKfinto:6casi passati; vecchio algoritmo fallisce3casi,compreso target
fisico1995perdeadline2000. È correttezza,non prova di prestazioneMCU.

| Ritardo aggiuntivo µs | First-resume primo | Clock-bracket |
|---|---:|---:|
| Singolo1ms mediana/p99/max |242/541/726|286/596/680|
| Concorrente1ms mediana/p99/max |284/628/883|289/688/817|
| Concorrente10ms mediana/p99/max |215,5/638/710|247,5/649/698|
| Concorrente100ms mediana/p99/max |236/592/592|217/572/572|
| Oltre+1ms nei2250campioni |0|0|
| Compute iterazioni/s |27712,75|27602,81|

Picchi inferiori in questo screening,ma mediane in parte peggiori: non chiamarlo
miglioramento generale di latenza o soluzione definitiva. Il controlloa1ebab ha
anche una ripetizione con un singolo +1093µs,riportata nelle sue prove.
Nessun anticipo/drop/reset;cleanup/INFO/16righe isolate e archivio22 invariati.
VM07originale600/600entro±1ms,max890µs. Capacità32,10s:32/32avanzano,min6898.

Diagnostica singola18s separata/gateON:wait832,IRQ+15µs rispetto alla deadline,
non anticipato in QUEL witness;722finoReady e108finoingressoVM,
830totali all’ingressoVM. Il precedente witnessa1ebab mostravaIRQ−5µs.
Non attribuire ogni ritardo al clock: la nuova cattura contiene unpublish317µs
annidato in altroVM417µs. Lock generale656µs appartiene a un altro wait.

10gruppi ASanUBSanON+3OFF,SDKON/oggettoHALOFF e audit:0RAM/IRAM/frame aggiuntivi,
+64Btesto rispettoa1ebab,configSDKidentica. SondaIdle94,6ms,core ripresi,identità
appdescriptorcorretta;heapR2 task+code+timer5928B e prefissi>=512B/worker>=2048B
sulla NUOVA immagine. Freeheap riportato èstartup,non margine live sottoI/O.

Qualifica seguente: stessa politica senza osservatori temporanei,nuovo binario e
prove MCU proprie;non sottrarre presunti costi dalle misure già raccolte. Nessuna
adozione default/main/tag,nuovaCI o criteriooriginale chiuso.
`source.patch` è unified0contro4597617: applicare solo in checkoutseparato diquel
commit con `git apply --unidiff-zero` e verificare glihash delmanifest. Lo stubhost
esp_attr mancante aggiunto dopo freezeMCU è documentato separatamente.
