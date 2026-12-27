> Esito: screening completato,non adottato; [confronto,limiti e ripristino](../../tools/TIMER_SERVICE_ADMISSION_2026-12-27.md). Codice conservato come patch,non attivo nel sorgente normale.

# DEC-RUNTIME-SERVICE-ADMISSION — piano A1 prima del codice

Approvazione esplicita Andrea: «evita di iniziare passaggi lunghi vicino alla scadenza,senza saltare servizi ... un minuto ... picchi,media eCPU». Delega architetturale temporale già documentata; nessuna nuova conferma necessaria nel perimetro. Riferimento e43bd6e/63a96de5. Ticket SB-20/FW-TIM-100US,SCH-01..04,D10=1000,D11/D12/D85; contratti Runtime esclusivo e completamenti/epoch invariati.

## Cambiamento limitato

Prima di registry,debug,I/O,meter,generator,righe,ProgramManager:se mancano65..192µs alla scadenzaTIME armata,eseguire lavoro READY con r2_run ordinario (quantum esistente16,preempt1); al termine checkpoint originale e poi il medesimo servizio,nella medesima posizione. Non saltare o riordinare i servizi,non anticipare VM prima della vera scadenza,nessuna VM inISR. Lead64/GPTimer/IRQ1/clock e soglie invariate. Nessuna attesa attiva aggiunta. Senza lavoroREADY il percorso resta originale.

Massimo una ammissione per target/epoch e due per giro; fermarsi a pending o margine≤64µs,comandi,debug,hold/stop/pausa,epoch cambiata,errore ordinario. Mai ritardare heartbeat,refresh,receive,routeCompletion,poll completamenti,dispatchIRQ o shutdown. Il prefisso resta fuori:non promette eliminazione di ogni picco.

Versione conservativa iniziale:prima di ammettere e fra frammenti,escludere tutti i contesti in attesa diversa daWAIT_TIME,non solo quelli con timeout vicino,oltre retry/debug. Se un frammento introduce una nuova attesaI/O/topic/publication,uscire subito senza checkpoint aggiuntivo; il servizio e i confini originali proseguono. Nuove syscall lente restano un rischio dello screening,come nel normale giro:non promuovere prima dei test concorrenti. Nessuna callback rientrante versoEntry. Errori ordinari di r2_run non diventano errori fatali nuovi.

## Confini e risorse

Entry inserisce solo confini e reset contatore per giro. Scheduler possiede target/epoch,cursor e ledgerD10 esistenti. Interpreter espone un getter read-only Runtime per attività debug; nessuno stato VM duplicato. Nessuna dipendenza ciclica o nuova coda/task/heap. Stato aggiuntivo atteso24B,cap32B statici; catena stack aggiunta≤128B,allocazioni invariate; IRAM selezionata≤8192B. Helper inFlash,nel refreshIRAM solo memorizzazione del target. Flag sperimentaleOFF nelle preset. Formati/ISA/API esistenti/persistenza/boot immutati.

## Verifica e ritorno

Nuovo riferimento63a60s e A1 stesso pacchetto fd32c056,due radioREADY. Sottoscrizione standardCPU_LOAD1Hz in entrambi:occupazione aggregata dei due core,non dato percore. Nessun osservatore firmware nuovo. Rendimento compute letto al termine sulla MCU,media/max/quote>10/20/40/60,zero anticipi/crash/extra>1ms. Screening favorevole solo con media conservata,picchi/quote migliorate e compute≥95%; targetoltre10≤1,5% resta obiettivo osservativo,non soglia di sicurezza.

BuildSDK/config immutata,budget esatto/cache/identità primaOTA. Prima solo screening rapido; se utile,seconda finestra e regressioni I/O/topic/Stop/debug/8PT/ADC/cattura pertinenti primaadozione. Non chiamare qualifica completa un minuto. Se non utile:archiviare patch e ripristinare63a96de5SDKconfermato,guard10s. NessunJTAG,bootloader/QE/eFuse,chiavi o main/tag.
