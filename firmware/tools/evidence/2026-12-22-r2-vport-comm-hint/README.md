# Vport Comm work hint — riferimento sperimentale qualificato

Esito corrente: e10acd selezionato,boot337,4500campioni entro+1ms,VM07 e32contesti passati. La preparazione sotto precede lo screening; numeri e limiti della qualifica sono in fondo.

## Preparazione prima delle prove

Piano registrato prima del codice. Immaginee10acd7f1641dcf2282c7453581cb46148552060d146aec14f9f638315683604,
ELFe3564f34dd7abc9b41c9dc2d02d5c2ad681d0aa394e5f3c31df25df6910a2dfc.
Solo nuovo flag Vport Comm hint controcc2f; tutti gli altri SBB effettivi identici.
Indice e IRAM OFF; tutti gli osservatori temporanei OFF. Un atomic_uint privato
pubblicato da row_unlock permette a Comm di evitare rm.lock nel caso vuoto;
per il caso vero restano controllo originale sotto lock e persistenza fuori lock.
Polling10ms/risvegli esistenti, transizioni elettriche, permessi/protezioni invariati.

ASan/UBSan10gruppi, native row_threads+runtime_services_threads2/2 e RowManager
OFF1/1 passati. Nessun test nuovo che riscrive l'algoritmo: regressioni esistenti
coprono sequenza Vport, commit soltanto Comm, NVSfallito con disabilitazione,
annullamento e ripristino. Mutante privato che non pubblica readiness: quattro
fallimenti attesi, mai firmware o CTest positivo. Nessuna prova fisica elettrica
né prestazioni MCU inferite dai tempi host/native.

AuditSDK: +8Bstatici con padding (atomic4B),+792Btesto,noIRAM controcc2f.
TotaleR2 +1192Bstatici,+13236Btesto,+1280BIRAM,configSDKidentica,stackbudget
passati. Hint allineato in DRAM, load/store senza nuovi helper; i due helper
atomic_exchange/fetch_or delle vecchie maschere fault erano già presenti.
Il primo check sull'intero oggetto era troppo largo: conservato, poi confrontato
con la vera sorgente controllo8b0. Nessuna modifica firmware per superare audit.
Funzioni della prova IRAM tornate in flash, controllo anche del mappingOFF.

OTA richiesta sessione71/comando23; tempi, heap e watermark nuovi pendenti.
Riferimento cc2f ripristinato dopo IRAM e controllato boot335/10s salutari prima
nuova OTA. Non dichiarare utile o adottato prima di risultati fisici integri.
Nessun main/tag/release/nuovaCI o criterio originale chiuso. Source overlay in
source/ contro8b0 con hash; nessun raw dispositivo. Log originali privati, spazi
finali rimossi per Git come documentato in log-format.json.


## Qualifica fisica e scelta del riferimento sperimentale

OTA ordinaria e SDK confermati, boot336. Due screening60s, stessiasset/USB/INFO,
secondo dopo normale reset337:4500campioni complessivi, zero anticipi o oltre+1ms,
nessun drop/reset/lifecycle errato. Tempi seguenti sono EXTRA in µs, non durata totale.

| Prova | Mediana1 | p991 | Max1 | Mediana2 | p992 | Max2 |
|---|---:|---:|---:|---:|---:|---:|
| Assoluto1ms,1000/finestra |188|448|490|184|447|594|
| Concorrente1ms,1000 |206|528|695|200|547|638|
| Concorrente10ms,200 |203|576|659|181|547|579|
| Concorrente100ms,50 |231,5|532|532|216,5|663|663|

Compute34223,85/34231,54iter/s contro32587,95/32592,93:circa+5%, non una misura
di CPU libera. Mediane del singolo migliori, concorrenti simili e picchi variabili;
non attribuire tutto alla sola durata del mutex, anche layout/cache possono incidere.
VM07originale600/600,max910µs entro±1000µs con fase indipendente;32/32contesti
verificati. Nuova sonda memoria77,1ms/core ripresi: Runtime prefisso>=512B,
worker>=2048B,altri ruoli non rimisurati. Heap iniziale R2 task4456+code1224+
timer248=5928B. Free14867/largest7680sono snapshotstartup,nonheaplive e non un
guadagno RAM del hint. Poi normale reset336→337 e10s salutari PRIMA dello screen2.
INFO e archivio22/boot311conservati,16righe isolate senza errori.

**Selezionato come nuovo riferimento sperimentale per i successivi confronti**,
non default prodotto o release. cc2f resta fallback sperimentale precedente;
25d53èil prodotto storico. Sotto100µs e garanzia universale sui picchi restano
aperti. Nessuna prova fisica del cambio Vport: polarità/pin e strumenti restano
fra i collaudi aperti. Le regressioni funzionali del percorso commit sono host/
native, distinte dalla capacità/timing sul micro. Nessun criterio originale chiuso.
