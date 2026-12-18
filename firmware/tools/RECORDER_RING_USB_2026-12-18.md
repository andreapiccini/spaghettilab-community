# Recorder:buffer circolare,cursori e riuso provati sulla scheda

Baseline343/0.0.0,CPU240MHz,solaUSB/senzaU77. Nessuna risorsa elettrica dichiarata,
nessun flash o modifica firmware/SDK. Il programma di banco pubblica50000interi
su rete257,nominalmente ogni10ms,con attesa iniziale30s per armare il recorder.
È durata reale523,945s fra ripresa e termine osservato,non tempo simulato.
Il topic conserva il minimo ammesso1ms; è il programma ad attendere10ms.
La pausa iniziale riguarda soltanto la VM attraverso la sua API:nessun halt dei core.

## Esiti funzionali superati

- Buffer da524288B:conservati43690record da12B,524280B utili,valori consecutivi
  6311..50000,indici6310..49999,timestamp ordinati modulo32bit e rete257.
  I6310record più vecchi sono sovrascritti come previsto,non perdite nascoste.
- Traccia completa scaricata in33,910s,hash verificato; cursore49997 restituisce
  esattamente i tre valori49998..50000,cursore50000 una traccia vuota.
- Cursore futuro50001 rifiutato conSYS_INVALID_VALUE/0x0d02. Cursore vecchio1
  limitato ai dati conservati e contenuto identico alla prima lettura completa.
- Riuso con reti interne1/2 per1s:20record,ordinale ripartito da0 e nessun dato
  della vecchia selezione257. Nessuna accuratezza elettrica dedotta da quei valori.
- Stoprecorder/Stopse necessario/Delete confermati:programmaEMPTY/Idle1,
  tutte le righe libere e archivio516 identico prima/dopo. Controller terminato0.

## Temporizzazione non conforme

Sui43690record conservati il timestamp di pubblicazione è in ritardo di302..4197µs
rispetto alla scadenza assoluta del programma;41161record superano1ms.
La formula usa il deadline locale verificato nella VM ferma prima della prima
pubblicazione e il valore del contatore. Include risveglio e percorso servizio,
non misura tempo CPU puro o WCET. I primi6310record sovrascritti non sono inclusi.
**Il successo del recorder non chiude il criterio temporale del Runtime.**

Il [precedente stress1kHz](RECORDER_RING_FAILURE_2026-12-18.md) resta fallito:
questa prova funzionale100Hz è distinta,non abbassa quel carico o il requisito
CPU<5%. Non qualifica timestamp/ordinali a rollover32bit,16segnali massimi,
interruzioni,leak o tutti i guasti. Nessun intero LOG-04 o ticket fisico chiuso.

## Evidenze e riproduzione

[Manifest e tutti gli esiti](evidence/2026-12-18-recorder-ring-functional/summary.json),
[estratti della traccia](evidence/2026-12-18-recorder-ring-functional/trace-excerpts.json),
[programma sorgente](evidence/2026-12-18-recorder-ring-functional/ring_counter.sbs),
[provenienza](evidence/2026-12-18-recorder-ring-functional/provenance.json).
Il sorgente pubblico è stato riassemblato e produce lo stesso pacchettoSHA8ea26d41.
La traccia completa locale,non gli estratti,haSHAe639a501362b2d3cc6246892dd75759e44f2a613c511b5dcdb6fca6b08389dd6.

Per ripetere usare una sola connessione seriale/Client per l'intera prova,mai
una sequenza di processiCLI che riaprano laUSB e possano resettare il micro.
Prima verificare identità,immagine/assetto,programma vuoto,righe e archivio.
Caricare e avviare il pacchetto,mettere in pausa la sola VM prima della prima
pubblicazione(verificare locali0=0 e2=50000),armare recorder[257]/durata0 e
riprendere. Attendere la fine entro800s con keepalive e Status ogni2s; poi
fermare recorder,verificare archivio e scaricare i cursori0,49997,50000,50001,1.
Dopo ciascun download attendere lo svuotamento prima del comando successivo;
verificare metadati,ordine e byte,non soltanto il numero di notificheFlow.
Riavviare recorder[1,2]/1s,scaricare e verificare reset selezione/ordinali.
In ogni percorso di errore tentare cleanup del solo programma di banco posseduto,
conservare errore e archivi e verificare lo stato prima di un nuovo tentativo.
La traccia completa ha43690record:non confondere il loro ordinale coi valori,
né lo streamFlow eventualmente coalescente col contenuto completo del recorder.
