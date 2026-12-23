# Collaudi USB del22dicembre2026

36controlli specifici positivi, non36ticket interi e nonqualifica completa. Firmware7adc, solaUSB, senza carichi/periferiche/peerCAN. Nessuna modifica firmware o flash inquestoblocco.

- VM: aritmetica intera/reale, conversioni, loop/salti/call/return, globali.
- Debug: indirizzooperando econdizioneconwrite rifiutati; condizione+terzohit, passoLOAD_L esatto, peer progredisce durantepausa, rimozione/resume.
- Loader: ISA eoltre128KiBrifiutati; CRCchunk errato/ripresa/duplicato; CRCpacchetto,opcode e digesterrati rifiutati; slot/digestattivo preservati e vecchio programmaavanza; trialin errore torna alprecedente in esecuzione.
- Segnali: watchpoint genera10campioni ADCfisici congenerazionecorretta e rimozioneferma le catture; eventi svegliano VM e timeout0502attesi; valoriFlowconcordano colrecorder.
- Recorder:60sreali,3segnalinumerici,1198record (598/300/300),tuttiabbinati aFlow;0buchinei contatori tra primoeultimovalore diogni serie; arrestoautomatico, suffisso dalcursore10esatto1188record, riuso10record indipendenti. Nonstressringpieno/caricocompleto1ora.
- Protocollo: timeoutheartbeatreale4,2srilascia pausa debug senza nuovoStart; nonèdistaccocavoUSB conalimentazioneindipendente.
- Impostazioni: roundtripvalorelogesistente, lunghezza/rangeerrati rifiutati, precedenteimmutato, writerreadonly echiavesconosciuta rifiutati. Inventario locale coerente. Noncalibrazione oKVfactory/powerloss.
- Persistenza: dopo primo reset fisico normale ilprogrammasalvatoriparte senzanuovoStart e mantiene slot/digest. DopoDeleteconfermato, secondo reset normale eseguito maUSBnonrisponde: caso NONconcluso eowner81chiuso. Ultimobootletto400, successivononletto. Immagine7adc verificataprima diognuno deidue reset, nessunflash/factory/eFuse.

Fallimenti conservati: primo script siinterrompe suTypeErrorhostbytearray ecleanupStoprifiutato duranteloading; continuazioneconbytescompleta restanti6casi. Prima provarecordersuEVENTècorrettamente rifiutataSYS_INVALID_VALUE: recorderaccettaVALUEint/real; cleanupdoppiaRemoveè rifiutata0A01, successivacontinuazionecompleta pulizia. Nonsono attestazionidi difetti firmware, né proveglobalipassanti. UltimofallimentoUSB doporeset resta questione realeaperta, causanonattribuita.

Radio soloSTATUS:OFF/nonpaired,errore0F0AHAL_NOT_SUPPORTED sulprerequisito archivio protetto. NessunavvioWiFi/BLE,pairing,letturasegreti,provisioning o eFuse; radioNONqualificata.

Leggere summary.json, singolitentativi e istruzioni di ripresa. Non sovrascrivere esiti negativi e non proseguire conaltrirestart/flashalla cieca.
