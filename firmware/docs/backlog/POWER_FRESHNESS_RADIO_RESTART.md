# FW-RAD-FRESH-01 — intervento Power durante riavvii delle radio

Stato: **APERTO, causa temporale misurata; correzione sperimentale in qualifica**.

Aggiornamento: [piano e revisioni](../architecture/EXPERIMENT_WIFI_SYSTEM_PRECEDENCE_2026-12-24.md). WiFiSDK23 ostacola timer22/Safety5/I2C4: misurati68978us di derivazione e campione157457us al fault. WiFi4 eWiFi2 superano ciascuno3+10cicliADC senzaSafety; TCP/GATT/timer/risorse e consolidamento ancora da completare. Nessuna soglia cambiata. Nuovo caso distinto [digitale lungo con due radio](DIGITAL_CAPTURE_DUAL_RADIO.md) aperto; non chiudere questo ticket o V1 dai soli cicli brevi. Il testo sotto conserva il rilievo iniziale e le ipotesi allora non misurate.
Ticket collegati: PWR-01, SAF-03/04, radio, campagne T09/T22/T23.
Evidenze: [campagna USB/rete](../../tools/USB_NETWORK_QUALIFICATION_2026-12-24.md)
e `tools/evidence/2026-12-24-usb-network-qualification/`.

## Fatti osservati

Immagine d2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93,
ELF6b34636dc8144e2d95336e25bc0c1fefcd1764d328ecf3ba8a32cf72914f58ae,
boot459. Una sola scheda, solaUSB e rete domestica, nessun carico esterno.
Nessun debugger o caricamento firmware durante i cicli.

Due cicli completi Wi-Fi+BLE avviati/arrestati sono passati: per ciclo tre catture
ADC da1000campioni con entrambe le radioREADY, poi una cattura dopo lo stop.
Nel terzo ciclo entrambe le radio sono arrivateREADY; prima di completare il
blocco di catture è intervenuta Safety. Il comando Capture ha risposto
`MEAS_ROW_NOT_READY`0x0401. La riga2 era FREE ma LOCKED, erroreROW_LOCKED0x0104.
Questo rifiuto è un effetto della protezione, non la causa originaria.

Prima di qualunque recupero/reset sono stati salvati i metadati:

- un interventoSafety a3959574735µs: `PWR_READING_FAILED`0x0301, righe0x0004;
- contatoriPower failure/fast_retry entrambi0 e nessuna scadenza della lease urgente;
- nessun crash, firmware ancora identico; radio spente e programma rimosso;
- successivamente letturePower nuovamente valide: il problema non era un guasto
  I2C permanente. Nessuna sovracorrente viene dedotta dal campo corrente del record.

La storia è stata conservata prima dei reset. Il recupero ordinario SAF-04,
eseguito tramite il servizio `recover`, è passato senza riavvio e senza cambiare
protezioni. Dopo le prove indipendenti di persistenza, finaleboot461/crash0,
Idle, programma assente, tutte16righe isolate senza errori, radioOFF.

## Interpretazione e cosa manca

Il caso differisce dal vecchio timeout della coppia I2C: questa volta i relativi
contatori sono0. `power_last_reading()` rifiuta anche un campione più vecchio
di150ms. Una pausa nell'aggiornamento durante inizializzazione/arresto radio è
quindi l'ipotesi principale. **L'età esatta al momento dell'intervento e la fase
SDK responsabile non sono state misurate**: non attribuire già il problema a
Wi-Fi, BLE, NVS, interrupt disabilitati o a uno specifico task.

La precedente ora combinata e l'ora recorder restano passate per i rispettivi
carichi; non qualificano riavvii ripetuti delle radio con un ingresso attivo.
La nuova anomalia impedisce di dichiarare completa la qualificaV1.

## Prossimo esperimento proposto, non implementato

1. Conservare il riferimento d241 e aggiungere soltanto diagnostica di banco
   circoscritta: timestamp/età della lettura al fault, ritardo fra due cicliPower,
   fase e durata degli start/stop radio. Usare prima gli strumenti già presenti;
   eventuali nuovi contatori devono avere piano di memoria/contesti e flagOFF.
2. Ripetere tre cicli brevi con la stessa catturaADC e acquisire i dati alla
   prima anomalia, senza reset che cancellino i contatori. Separare tempo I2C
   effettivo, attesaCPU e intervallo prima dell'avvio della misura.
3. Decidere dalla misura una correzione mirata. Se coinvolge task/priorità,
   scheduling, ownership o nuovi contratti, presentare un piano concreto e
   attendere l'approvazione prevista daAGENTS.md prima di implementarlo.
4. Dopo un beneficio misurato: dieci cicli consecutivi e le regressioni pertinenti;
   una qualifica lunga soltanto se giustificata dall'intervento o da nuove anomalie.

Invarianti: periodo nominale100ms, freschezza150ms, cap coppia3000µs e tutte le
altre soglie/protezioni restano invariati. Non falsificare timestamp o misure,
ignorare l'intervento, sopprimere funzioni o riavviare per occultare il problema.
Conservare errori e history; nessuna promozione tramite un solo ciclo positivo.

## Criteri di accettazione

- Causa temporale dimostrata con dati sul dispositivo e fix collegato alla causa.
- Nessun interventoSafety nei cicli qualificati; freschezza e cap I2C rispettati
  nelle misure osservate, senza nuove garanzieWCET dedotte dal solo test.
- Wi-Fi eBLE disponibili, catture integre prima/durante/dopo i riavvii,
  stop/riavvio e rilascio risorse verificati; nessun requisito ridotto.
- CPU/RAM e cleanup controllati sul candidato; tutti16ingressi isolati alla fine,
  nessun incremento crash o alterazione di credenziali/calibrazione/impostazioni.
- Profilo finale, manifest e copertura aggiornati; il ticket resta aperto finché
  questi criteri non sono dimostrati. Nessun tagV1 da questa diagnosi.
