# DEC-ROW-PHASE — indagine e prova mirata autorizzate

Andrea richiede localizzare il ritardo Rows sulla candidata951c8b36 (baseae4faf9),
poi una sola correzione fisica60s senza peggiorare media,CPU o funzioni. Target
medio/picchi<10µs. Riferimento36935attese/8,161365µs/max80/compute36335,97/s.
Riutilizzare sonda nativa già verificata,aggiungendo SOLTANTO marcatori Flash nel
RowManager:settingVport,coda locale,fault,recheck,lock,vport,scan,unlock,publish,
recovery. Nessun cambio funzionale prima dei dati. Memoria≤4096B,IRAM≤8192 con
callback completa e nessun simbolo spostato dalla posizione originale.

60sdiagnostici fd32c056,radioREADY,noADC/traffico dati; reportfrozen dopoDelete,
USBdebug mirato≤512B/chunk ehalt≤50ms,poi ritorno obbligatorio protetto951c8b36
conSDKconfermato prima di qualsiasi altra prova. Intervalli wall includonoIRQ/
stall/probe,non CPUesclusiva né durata esclusiva di unmutex. Conservare casi
incoerenti e tutte statistiche. Nuovo massimo non attribuito retroattivamente
alprecedente80senza traccia. Piano correzione specifica solo dopo localizzazione.

Sorgenti sonde archiviati come patchsu ae4faf9 e rimossi prima delcandidato.
Nessun servizio saltato,soglia allargata,bootloader/QE/eFuse/chiave/main/tag.
Checkpoints+rollback951c pronti. Dopo beneficio,solo controlli fisici pertinenti
alle righe coinvolte; non riaprire checklist20/20 o dichiarare qualifica generale.
