# DEC-PRECISION-FLASH-MINI-OPCODE

MINI fisica60s:34456campioni,11,869µs medi,2527max;zeroanticipi,54oltre100,32oltre1ms. Sonda34456eventi,4IRQnoncorrispondenti dichiarati. Picco massimo coincide esattamente confixture:IRQ−68µs dalla scadenza,IRQ→ready2590µs,ready→valore5µs,fase4Scheduler/VM. Non attribuisce da sola il ritardo a un particolare lock o letturaFlash.

Prima di cambiare la funzione, estendere soltanto la sonda MINI(defaultOFF) con marcatori immediatamente prima dei tre gruppi di esecuzione: locale,controllo,servizio. Codificare fase bassa4,tipo nei bit24..31 e opcode/service nei bit8..23; non cambiare PC,stack,deadline o tempo originale. Riusa la struttura ehelper esistenti,zero nuova RAMstatica. Marker registra il tratto in corso all’IRQ,non dimostra la causa di ogni microsecondo dopoIRQ. Stessa prova60s e3scritture,protezioni/radioREADY/preparazione slot invariate. Stesso cap8192B includendo tutti27simboli/letterali/padding;seoltrecap noncaricare. LetturaJTAGlimitata dopoStop/Delete,ritornoB normaleOTA obbligatorio perwatchdog. Non promuovere diagnostica o cambiare soglie. Delega timing esplicita rinnovata dall’utente; piano registrato prima del codice.

## Revisione prima del caricamento

La variante a tre marcatori richiede8317B e NON è stata caricata: budget respinto. Per rispettare8192B provare un solo marcatore dell’opcode validato prima dello switch, tipo4 nei bit24..31 e opcode nei bit8..15. Non distingue ancoraIDservizio; non inventare attribuzioni ulteriori. RAM invariata, stessa prova e ritorno normale.

Il singolo marcatore con chiamata esterna richiede8221B: respinto primaOTA. Revisione inline: stesso nome helper ma store volatile auna sola parola diagnosticaCore1,senza chiamata e spilldei registri. Campo indipendente+4B(84B totali conpadding); IRQ ne fotografa il valore. Nessun aggiornamento dello statoVM oaltra logica; nessunvariazione a flagOFF. Il helperinline non ha sezione separata: contare tutti26simboli restanti e l’intero interpreter_run_fragment contenente lo store. Non sottrarre sezioni attive dal budget.

## Esito inline

8177/8192B(IRAMsezioni+letterali+padding),80B deltaDRAMnelle sezioni finali(allineamento incluso).34082attese/10,426706µs medi/1833max/59oltre100/25oltre1ms,zeroanticipi/crash;9IRQnoncorrispondenti conservati. Marker0x04001104=STORE_L,IRQ−65µs,IRQ→ready1893µs,ready→valore5µs. Conteggio/massimo coincidenti confixture; nessun’attribuzione del campione a un particolare lock o singolo accesso. Programma/slot/digestattivi preservati,8casipreparazionePASS. JTAGsolo dopoStop/Delete/radioOFF,core ripresi e normaleBOTAconfermata al comando18prima di proseguire. Variante diagnostica nonpromossa. I due tentativi oltreRAMnoncaricati restano agli atti.
