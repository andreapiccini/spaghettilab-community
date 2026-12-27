# DEC-DEADLINE-IRQ-PRIORITY3 — esperimento reversibile

Perimetro SB-20 e delega temporale esplicita27dicembre,confermata dalla richiesta attuale di proseguire60s senza regressioni. Prima del codice: testare solo GPTimer Core1 priorità interrupt1→3. Ipotesi: parte della coda temporale dipende da interrupt di livello1; la correlazione tick già misurata non prova questa causa. Non modifica priorità task,periodi,lead64,ISA,D10,capacità,code,clock,watchdog o mascheramenti. Nessuna nuova risorsa statica o stack applicativo.

SDK5.5.4 locale: GPTimer ammette priorità1..3; Xtensa EXCM_LEVEL3 e APIFromISR esistenti operano entro questo livello. Le sezioni critiche continuano a mascherare anche3: non promette di eliminarle. Rischi: nesting aggiuntivo ISR e ritardo di altreIRQ; nessuna adozione senza controlli di servizi/radio/ADC/cattura pertinenti.

Modifica isolata nel config di initializeCore1,platform/esp32s3/hal_deadline_esp32s3.c. Contratti HAL,protocolli,persistenza e boot immutati. AlternativaCLAUDE086 ammissione dei servizi resta successiva. C7 non viene ripetuto:1024 supera D10=1000,senza modificare né allargare quel limite.

Verifiche: nuovo riferimento63a60s,due radioREADY e stesso pacchettoMCU-score fd32c056; candidato60s,media/max/quote>10/20/40/60,zero anticipi/crash,calcolo≥95%riferimento. ConfigSDK identica,collocazioniIRAM e budget8192,invarianti di protezione,buildprimaOTA. Se utile:seconda finestra e regressioni mirate; altrimenti ripristino63a eguard10s. Soglie invariate. Checkpoint75f5674,patch/sourceoverlay/BIN/hash/esito conservati. NessunQIO/QE/eFuse.
