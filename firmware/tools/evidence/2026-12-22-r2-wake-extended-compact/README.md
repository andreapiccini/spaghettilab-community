#22funzioniIRAM con recorder compatto —22dicembre2026

Candidato principale per la **media**, non adottato v1 e non garanzia temporale.
Una schedaUSBsola, nessuna matrice/peer/carico,240MHz, SDKconfig identica al
riferimento. BIN7036b6e5e871f591c806382b5cebebe115ccc8f6726b8fb366895db799c7b328;
ELF9aedb985808637c66b3aa10e0f0d8bdf2e02fc62d28ddee293c5451539c4b63e.
Sorgenti e placement nel manifest.22simboli già approvati,7424BIRAM R2totali
contro8KiB di prova;3584B in più del cluster17. Nessun nuovo stack, core,
priorità, protocollo, capacità o protezione. Compatto conserva43690record12B.
Flag sperimentali defaultOFF; il timer hardware non è attivo nella builddefault.

## Finestre temporali complete, compreso avvio

|Finestra60s|Campioni|Mediaextraµs|Min|Max|Anticipi|Oltre+1000µs|
|---|---:|---:|---:|---:|---:|---:|
|Compatto17|28733|122,719277|37|935|0|0|
|Compatto22 prima|34954|68,620787|13|21059|0|1|
|Compatto22 replica|35025|67,713804|16|550|0|0|

22aggregate:69979campioni,media68,166836µs aggiuntivi, tempo medio totale
circa1,068167ms.0anticipi,1oltre+1ms.12245oltre100µs: la media sotto100 NON
significa tutte le attese entro100. Non sono misure diGPIO/CPUlibera o p99.
La prima finestra FALLISCE il criterio storico max+1ms; non nascondere il dato.

## Diagnosi separata dopo trial

Stesso ELF, stesso programma di calcolo e statistiche60s, attesa iniziale6s
nel PTmisurato.35058campioni,mediaextra67,046038µs,min16,max380,0anticipi/
oltre+1000,5821oltre100. Questo è un **altroasset diagnostico**, non sostituisce
le finestre complete né chiude il criterio fallito. Nel primo test il massimo
si colloca a5,024854s, compatibile con trial5s→3scrittureNVS/possibileGC. Il
percorso è verificato da codice, la causa di quelpicco non ancora correlata
fisicamente. Una replica pulita non dimostra l'assenza del difetto.

## Funzioni e memoria

Due acquisizioni analogiche1000campioni/10kS/s passate, dati trasferiti e riuso;
non precisione elettrica. DopoADCordinaria4211B,RTC7788B separata. Dopo normale
reset/fineprove8859B ordinari;non confrontare i due come memoria recuperata:
il workerADC permane solo prima del reset.
PSRAM179136B liberi/2097132,91,458048% occupata, minimo storico178616B →
picco91,482844% sul solo carico provato. Topicmemory_used coerente. Non prova
programma massimo/radio/tutti iworker o loro combinazioni. Ulteriore margine
interno necessario: futuro poolRMT eFIFO sono proposte, non implementate.

SDK confermato alboot372; sonde19ms circa, core ripresi, resetnormali373/374,
INFO/Idle/16righe isolate, crashcounter0, archivio23/364 invariati.
Prove concorrenti1/10/100ms, VM07 e32contesti in corso dopo questo checkpoint;
consultare ricevute successive, non presumere superate. Nessunmain/tag/nuovaCI.
