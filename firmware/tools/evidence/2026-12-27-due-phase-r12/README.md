# R12 — localizzazione Flash, clock VM originale

Sonda temporanea rimossa, nessuna ottimizzazione adottata da questo minuto.
Firmware `6dae9cd33139a9fb9e73e9132c3c390a87c45b3166bbcbb467ddfd148a757117`,
fixture invariata `fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`.
Radio Wi-Fi/BLE READY; non è traffico radio simultaneo né acquisizione ADC.
60 secondi, senza filtrare i primi cinque della prova iniziale del programma.

37.955 campioni; media extra7,039837µs, massimo57µs,472oltre10.
Zero anticipi/crash; sonda seen=lastCounter=37955, missed=0. I dati della VM
provengono dal clock originale; nessun hook IRQ/kernel e nessun debugger.
IRAM8155/8192B; 30corpi critici identici aR9; temporanei3560B; frame aggiunti
diretti144B (non è una prova dello stack massimo complessivo).

Nei due massimi57/51 si vede la coda publish e poi contabilità406→407 di
16,31/16,00µs prima del checkpoint408. I marcatori includono cache/interrupt:
non sono un profilo esclusivo di CPU e costano essi stessi. Altri massimi
sono nei normali frammenti, meter e ProgramManager: nessuna causa unica.

Ricostruzione CCOUNT stimata a240MHz, quantizzazione1µs più bracket riportato.
Sui massimi nessun flag e bracket0,80..0,91µs. Nel totale3544bracket>2µs,
666salti offset>2µs, range offset -730..1205cicli: non attribuire eventi al
singolo microsecondo da questi dati. `phase-summary.json` e il report completo
conservano anche i limiti, non soltanto i record più convenienti.

Fasi: 501→504 validazione/dispatch/ritorno del publish VM; 601ingresso bus,
602commit,603sottoscrizioni,604quality,605prima unlock,606dopo unlock,
607callback,608forward,609notifiche finali; 405prima frammento ordinario,
406dopo,407dopo contabilità,408dopo comandi; 7meter,10ProgramManager,
13prima checkpoint Runtime. PeerPC è raccolto DOPO il campione, non nell'IRQ.

Patch ripetibile e sorgenteHAL sono diagnostica storica, non file da compilare
nel firmware normale. RipristinoR95f91 confermatoSDK/guard79,boot746/crash0,
Standby,vuoto,16FREE,radioOFF,INFO. Prossimo confrontoR13 sposta soltanto layout
della contabilità e separa completamento prova iniziale, senza saltare servizi.
