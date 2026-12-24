> **Esito ora I2C6:** [rapporto finale](INTERNAL_I2C_HOUR_2026-12-24.md): NON SUPERATA / INCOMPLETA, nessuna adozione della priorità6, 456.4s/92catture. GuardiaTrue,rollbacknecessarioTrue; owner105chiuso. Questo esito prevale sullo statoIN CORSO sotto.

# I2C interno priorità6 — confronto fisico e ora in corso

Andrea approva esplicitamente4→6 sul soloI2Cinterno, soglie invarianti, confronto breve prima dell'ora. [Piano e approvazione](../docs/architecture/PROPOSED_INTERNAL_I2C_PRIORITY_2026-12-24.md). **Beneficio breve parziale verificato; qualifica di un'ora IN CORSO, nessunPASS anticipato.**

Immagine **f3c74dbe35fd883987a5c939ddca338164bfef59b45bbb784d6b8bba656029ee**,1438112B,boot449,SDKconfermata. Solo opzioneSBB_EXPERIMENT_INTERNAL_I2C_PRIORITY=ON aggiunta rispetto568cf. DefaultOFF nel sorgente, solo workerBUS_I2C_INTERNAL/core0 da4 a6. Altri bus4,altri task/core invariati. Nessun nuovo task/coda o aumento stacktask; **0Bstatici/0IRAM aggiuntivi rispetto568cf**, mantenuti16Bdi diagnosticaPower rispetto4b09. SDKconfig invariato. AuditISRRMT/cache e22funzioniR2PASS. Mai allargati3ms coppia,150ms freschezza,100msperiodo,20msretry, duefailure,10msrefresh, watchdog o limiti.

## Confronti e controlli brevi

| Prova fisica | Risultato |
|---|---|
| Riferimento568cf/priorità4 |67catture/33,492s,tripSafety; metadati finali14failure/13retry, ultimo3373us con1failure precedente |
| Candidata/priorità6, stesso carico intenso |**119catture/60,829s**, tutte complete, nessunSafety_trip,Stop/Delete e16righe isolate |
| Metadati candidata dopoStop |**11failure/11retry**, ultimo3094us con0failure precedenti,lettura precedente112220us; Power tornaOK |
| Timer1ms,calcolo concorrente,radioOFF |**33246attese**, extra medio47,394us,max387us,min7us; zeroanticipi/oltre+1ms,computeprogredisce |
| TCP/Wi-Fi conBluetoothREADY |**3×15000campioniADC**,90000B,60,044s,51risposteStatus,autenticato/cleanupPASS |
| GATT/Bluetooth conWi-FiREADY |**3×15000campioniADC**,90000B,60,090s,46risposteStatus,autenticato/cleanupPASS |

I contatoriPower sono cumulativi dall'avvio, non tassi esatti della sola finestra. La priorità6 **non elimina tutti i timeout3ms**; lo screening mostra nessun secondoerrore consecutivo/trip nel minuto intenso, rispetto al riferimento fallito. Non proclamare causa completamente risolta o worstcase. Il timer precedente4b09 era48,843usmedio/max516us in una finestra: qui47,394/max387, nessun peggioramento osservato in questi controlli, non un guadagno universale garantito. Safety e radio non disabilitate; questo non misuraWCETdi ogni giroSafety1ms o margine stack globale. Nessuna nuovaCPU per core.

I primi tentativiGATT si chiudono in setup prima dell'autenticazione. Conservati comefalliti; dopo richiestautente di riprovare, il tentativoBLEconfermato autentica e completa i dati senza altre modifiche firmware. Non attribuire automaticamente i tentativi precedenti alla priorità6 o cancellarli dalla cronologia. PannelloMac ispezionato, nessuna impostazione di rete/sicurezza modificata, ripristinata la vistaWi-Fi precedente; nessuno screenshot/dato personaleMac incluso nelle evidenze.

## Consolidamento dei test e prosecuzione

Aggiornata soltanto l'iniezione dei testPower: conPAIR_JOB la durata fisica va ritardata viaSIMbus_latency prima delsubmit; ritardare la sola consegna non deve invalidare dati fisicamente tempestivi. Leassertion3ms/150ms e il comportamento firmware sono invariati. **18testPAIR+retry,17legacy+retry e12defaultPASS**. I vecchi4fallimenti conbaseline e diagnostica sono preservati nella [diagnosi precedente](POWER_FAULT_DIAGNOSIS_2026-12-24.md). Questi testhost non qualificano le prestazioniI2C reali.

Superati i controlli brevi, avviata l'ora originaria: dueVM10/20ms,Wi-Fi+BLE_READY, alternanzaADC1000/digitale15000 ogni5s,USBunicoFlow,nessun debugger nella finestra. Un sottoscrittorePower1Hz aggiunto per delimitare temporalmente le pubblicazioniPower, non misurare da esse la freschezza fisica. L'esito finale sarà separato; nessun esito anticipato, nessunmain/tag/release. Se fallisce, preservare dati e ripristinare priorità4, senza cambiare soglie o passare autonomamente a24.

[Evidenze screening](evidence/2026-12-24-internal-i2c-priority/manifest.json). Rootlocale work/v1-internal-i2c-priority-2026-12-24, owner105; non aprire un secondo clientUSB. STOP_REQUESTED interrompe ordinatamente la campagna; NO_PUBLISH impedisce la pubblicazione automatica prima delle mutazioniGit. Binari completi,credenziali e dump privati restano locali.
