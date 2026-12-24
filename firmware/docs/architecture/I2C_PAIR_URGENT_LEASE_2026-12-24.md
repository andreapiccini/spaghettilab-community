# Prova locale: precedenza limitata della coppiaPower

Richiesta Andrea: risolvere autonomamente la causa misurata, nessuna soglia allargata; prima prove brevi. Piano prima del codice. Non adottato, defaultOFF, nessuna release.

## Dati e causa osservata

5fd5db58 completa117catture/60,135s ma registra9failure/9retry cumulativi. Ultima coppia5041us SDKOK:prima chiamata4033us con3253us fuoriCPU, massimo intervallo2407us iniziato dal taskSDKwifi23;seconda970us con652us fuoriCPU iniziato dal sampler4. Il primo task scelto non attribuisce tutto il buco a quel solo task. Entrambe le attese finali ripartono sotto sampler4,742/537us. Aumentare a6 non supera wifi23 e ha già fallito; nessuna promozione dei tentativi precedenti. Il WiFi usa giàPS_NONE.

## Esperimento

SBB_EXPERIMENT_I2C_PAIR_URGENTdefaultOFF. Il worker interno conserva base4,core0 e4096Bstack. **Solo** per il jobcoppia mantiene temporaneamente24 (configMAX_PRIORITIES-1), poi ripristina in ogni ramo prima di consegnare l’evento. Gli altri trasferimenti/probe e bus restano identici. Durante l’attesa evento il worker si blocca normalmente: non si mascheraIRQ, non si fa busywait nuovo e non si cambia la selezione del kernel. Nessun task/IRQ/coda/buffer nuovo, massimo32Bstatici propri e64Bstack aggiuntivi.

Rischio esplicito:24 precede anche Safety5 e wifi23 mentre il worker esegue. Il percorso sano deve essere breve (da misurare), circa20attese/s. Il driverSDK sincrono contiene cicliNACK/busbusy e clearbus con chiamate ripetute xTaskGetTickCount, fino50ms; non è accettabile conservarvi24. Un wrapperprivato di quel getter chiama sempre l’originale, e solo sul taskproprietario,fuoriISR e dopo un lease1000us, ripristina la priorità iniziale **prima** di continuare il recuperoSDK. L’owner atomico viene cancellato prima del cambio per evitare ricorsione. Il lease non è una garanziaWCET generale e non è un timerIRQ: serve ai cicli di recuperoSDK verificati nel sorgente5.5.4. Il ramo whilebusy senza getter è soltanto asincrono, non usato. NessunSDKsource viene modificato; il normale driver mantiene50ms, NACK, resetFSM e controlli. La configurazione e gli errori senza boost restano invariati.

Preservare misurazione integrale primaSDKprima→dopoSDKseconda,cap3000us,150ms,10Hz,20msretry,duefailure,refresh10ms,watchdog,auth,buffer e clock. Non trasformare una coppia lenta in valida e non falsare timestamp. I metadati temporanei restano per il confronto e verranno tolti dal profilo finale.

## Verifica e scelta

Prima compilazione/auditIRAM e60s fisici con entrambeREADY,VM10/20,cattureADC/digitali uguali. Salvare contatori e callback/timing, completamentoVM/catture,boot/crash/safety. Se timeout restano o regressioni: ripristino normale568cf, nessuna ora cieca. Dopo beneficio netto: prova mirata del deboost/errore, Safety e timer, due finestrebrevi, trasporti; poi consolidare il profilo senza diagnostica, solo allora qualificaora. Guasto bus fisicamente bloccato resta da qualificare con banco appropriato: non dichiararlo provato da sola letturaSDK. Rischi e limiti devono accompagnare qualunque risultato.

## Beneficio iniziale e verifica mirata del guard

feb0a39f completa la prima finestra senza errori:703coppie osservate dall’avvio,0fault/0retry, radioREADY e catture; alla fine owner0 eworkerbase4 verificati. Non è qualificaora. Proseguire con timer e profilo senza i tre wrapper osservazionali né normale-yield (priorità24 già risveglia subito iltask).

Solo per il banco: SBB_DIAG_I2C_URGENT_SELFTESTdefaultOFF richiedeURGENT. Prima di consumare il primo job, il worker interno prova una sola volta un ciclo di1500us che chiama lo stesso getter dei recuperiSDK, senza busIO o misure finte. Dopo1000us il guard deve restituirebase4,owner0,una expiry; registra un esito32bit e pulisce il contatore prima dell’uso reale. Non simula un INA226 fisicamente guasto e non qualifica un cortoSDA: verifica sul silicio il deboost del codice di guard, mantendoIRQs/kernel/Safety attivi. Budget aggiuntivo4Bsolo selftest, nessun buffer o task. Se fallisce, il boost resta disabilitato e ilprofilo non può superare la qualifica. Questa attesaattiva1,5ms è limitata al selftest di banco all’avvio, non al normale lavoro né ai benchmark. Nessuna aggiunta analoga al profilo produzione.
