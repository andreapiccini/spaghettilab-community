# Ripresa: picchi timer durante scritture flash

Questo file sostituisce le vecchie intestazioni «banco live» della cronologia25dicembre. Non aggiunge obiettivi alla checklist di qualifica: resta aperto soltanto il miglioramento del picco timer richiesto dall’utente in questa campagna.

## Stato fermo e risultato da preservare

- Ramo `firmware/cpu-diagnostic-counters`; checkpoint normale pubblicato `4f426c8`.
- Riferimento fisico3ca: SHA256 `3ca9da3f22ae06add0bd70b03ef549adcdee900d827223a5e582032a80843af0`.72769attese,7,660061µs medi extra,96max,zerooltre100/anticipi, due finestre60s. Non è una garanzia per ogni carico.
- Nessuna nuova variante flash adottata. V1candidate e timer-precision-candidate non incorporano automaticamente i nuovi tentativi: tutte le nuove flag sonoOFF.
- Report e numeri: [TIMER_FLASH_FOLLOWUP_2026-12-25.md](TIMER_FLASH_FOLLOWUP_2026-12-25.md); evidenze filtrate in `tools/evidence/2026-12-25-flash-precision`.

## Prima operazione necessaria

La USB della sola SpaghettiLAB va scollegata e ricollegata fisicamente. L’ultimo ritornoOTA versoB è stato trasferito ma non confermato. **Immagine attualmente avviata non verificata.** Non descrivere il ripristino come riuscito.

Owner148(`work/runtime-usb-preflight-session148-2026-12-25`) è chiuso dopo il comando41; owner149 è chiuso dopo il primo Hello fallito. Non hanno comandi successivi e non devono essere riavviati riutilizzando i vecchi state/commandfile. Nessun clientUSB attivo lasciato dalla sessione.

Creare un nuovo owner150, con file di stato nuovo e nessun comando automatico. Selezionare esclusivamente nativeVID303a/PID1001, serial `1C:29:04:C2:15:24`, UID `30962499065124`. Non toccare l’adattatore/camera su cui lavoraClaude. Un solo proprietario mantiene porta, keepalive e drain fra le prove.

Prima di inviare qualsiasi aggiornamento: Hello, stato,16righe, boot/crash/archivio e livelli originaliINFO. Se non risponde o le condizioni non sono quelle del banco vuoto, fermare le azioni dipendenti. Non ripetere caricamenti alla cieca e non effettuare resetUSBglobali.

Con risposte stabili e righeFREE, ripristinare prima l’esatto3ca protetto conOTAappordinaria e confermaSDK: il normale SDK deve essere nuovamente attestato dopo l’ultimo usoJTAG/ritornoincompleto. SeSafe o un’altra condizione impedisce l’operazione, seguire il percorso documentato della causa; non saltare controlli o azzerare archivi. Non Start automatico del programma alla riconnessione.

## Prova pronta dopo il recupero

Candidato fast-tail: `364416114e5460ea5672157caa789279ef2d90cae78be750fa61dcf1a4a37147`,1442128B, build/audit completati, **non caricato e non qualificato**. Rivedere [piano](../docs/architecture/PROPOSED_PRECISION_VM_CODE_FAST_TAIL_2026-12-25.md). L’utente ha delegato le modifiche necessarie sul timing; il piano resta limitato a preservare funzioni/capacità/soglie/protezioni e a una variante per volta.

Percorsi locali sul Mac, relativi alla radice del progettoChatGPT:

- pronto: `work/timer-precision-flash-vm-code-fast-tail-ready-2026-12-25`;
- riferimento e ripristino3ca: `work/timer-deadline-lead64-2026-12-25` e `work/timer-precision-flash-rollback-2026-12-25/install/screen_persistent.py`;
- UBSan6suite: `work/timer-precision-fast-tail-ubsan-2026-12-25`;
- ritornoB obbligatorio dopo il futuro witnessJTAG: `work/timer-precision-flash-vm-code-fast-tail-return-2026-12-25/install/screen_persistent.py`.

I comandi devono essere nuovi `command-N.json` dell’owner nuovo, dopo verifica positiva; i vecchi file non sono una coda da riprodurre. Sequenza: installazione candidata conconfermaSDK, `program-session/screen_persistent.py`(8casi), `screen/screen_persistent.py`(60s normale), `flash-stress/screen_persistent.py`(60s/3upload), `witness/screen_persistent.py` dopoStop/Delete/radioOFF. Il witness deve attestare266B eoffset+bytes≤4096. Accodare il ritorno normale protetto PRIMA di eseguire il witness; JTAG disabilitaWDTSDK e richiedeOTA+conferma prima di altre misure o fine. Il ritornoB ripristina le protezioni, non lo promuove a riferimento; alla fine mantenere3ca se non vi è un beneficio qualificato.

## Ricostruzione su un altro PC

Usare SDKESP-IDFv5.5.4 e gli strumenti fissati dal repository; cache nuova. La preset `timer-precision-candidate` riproduce il profilo normale3ca, non le nuove prove flash. Per il confronto flashB applicare soltanto le opzioni sperimentali descritte in `tools/evidence/2026-12-25-flash-precision/sdk-flash-options.json`: AUTO_SUSPEND eAUTO_CHECK_SUSPEND_STATUS, preservando il selettoreIRAM del progetto e tutte le protezioni originali. Non forzare supporto chip o diminuire tSUS50µs.

Per fast-tail aggiungere soltanto `SBB_EXPERIMENT_VM_CODE_FAST_TAIL=ON`. Tutti gli altri tentativi nuovi, le sonde e `SBB_TEST_VM_CODE_FAST_TAIL` restanoOFF sulla scheda. Quest’ultima opzione è soltanto per regressioninativeSIM; abilita il ramo e i due nuovi casi di capacità, non misura tempi hardware. Manifest pubblico `fast-tail-ready.json`: verificare SDKdelta/macros/sezioni/sourcehash e rifare audit su ogni ricompilazione, senza attribuire la qualifica del vecchioBIN a uno nuovo.

Asset invariato:390Bpackage,266Bbytecode, SHA256 `d1f620393d46a5298b9dc9dd066fe906204c2648f22553a91d8904f32731bbd0`. Non togliere i primi5s, gli anticipi o i casi already-due dai conteggi. RadioREADY non significa traffico dati simultaneo. Prima minuto fisico; solo se il beneficio è reale consolidare memoria/debug/ADC/digital pertinenti. Nessuna nuova campagna di un’ora o ampliamento di obiettivi in questa fase.

## Decisione da prendere dai dati

Obiettivo: ridurre gli extra oltre100µs, idealmente avvicinare i picchi a10µs e abbassare la media senza peggiorare le funzioni. La media normale sotto10µs è già conservata nel riferimento. I picchi flash sono aperti. Se fast-tail non migliora, conservare dati e ripristinare; non adottare perché «sembra più veloce». Eventuali combinazioni di collocazioni devono avere un nuovo piano e rispettare8192B di codice/letterali/padding: non alzare il tetto.
