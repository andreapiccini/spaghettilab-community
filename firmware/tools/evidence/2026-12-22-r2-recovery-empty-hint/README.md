# Recovery-empty hint — scartato

Piano registrato prima del codice. Immagine53e66d/ELF0d0b15,SDKboot346,
Safety epoch hint release/acquire + marker privato Runtime, nessun bypass di
READY/GPIO/lock nel lavoro vero. Unico flag nuovo controe10;8Bstatici,+92Btesto,
0IRAM,configSDKidentica. Safety frame preesistenti invariati,getter32B.
15gruppi ASan/UBSan,2nativi,2OFF passati;mutante host privato senza pubblicazione
fallisce4recuperi inclusi busy-prima-del-recupero e secondoepoch. Mai firmware.

Screening60s:singolo1000 mediana203,p99446,max515µs extra,compute35102,04iter/s
(~+2,5% controe10). Concorrenti1ms1000 mediana189,max743;10ms200 mediana207,5,
max531;100ms50 mediana225,5,max557. Zero anticipi/oltre+1ms in questi2250campioni.
Non chiamare il throughput percentuale di CPU libera. Mediane non uniformemente
migliori; singolo peggiore del riferimento188/184µs.

Prova aggiuntiva sostenuta60s identicoasset e10:26732attese,media179,311µs,
max1426µs,1oltre+1000µs,zeroanticipi/giàscadute. Il massimo arriva a5802µs
dall'inizio della raccolta,non eliminarlo come warmup:era dentro il periodo
misurato e l'asset non aveva warmup escluso. Nessuna causalità universale del
picco attribuita al hint. **Criterio fallito: variante scartata**,defaultOFF.

Boot346 e archivio22/boot311/hash invariati,crashcounter conservato,Stop/Delete
regolari,INFO/16righe isolate. Ripristino ordinario esattoe10SDKconfermato,
boot347 e10s salutari. NessunVM07/32/nuova sonda su variante esclusa; nessuna
qualifica elettrica con scheda vuota. Nessunmain/tag/nuovaCI/criterio chiuso.
Sorgenti e prove qui; artefattiSDK locali,nessunrawRAM/flash/NVS o segreto.
