# Sonda contesto syscallR2 — prove del21dicembre2026

Piano esplicitamente approvato («approvo, ma prima dimmi…», poi «ok prosegui»).
FlagSBB_DIAG_R2_SYSCALL_CONTEXT_TRACE defaultOFF,richiedeR2+deadline_trace.
Solo diagnostica: nessun cambiamento di scheduling,capacità,frequenze,clock,
stack/buffer,heartbeat/watchdog,protocolloFlow o ISA. Nessuna variante promossa.

## Contratto implementato

Runtime pubblica ingresso/uscita attorno aSYSCALL,prima di ogni uscita di errore,
attesa o debug. La fotografia usa soli IDcontesto,PCvirtuale e IDservizio;nessun
dato utente o contenutoRAM. Sequenza pari/dispari e payload atomiciSC impediscono
letture miste anche sul backendpthread; nessun tentativo illimitato. L’IRQ lancia
una sola lettura delimitata dalla sequenza prima e dopo il timestamp. Record
separato versione1,correlato aIRQ/deadline del peggior campionePT0 esistente.

Flags1=fotografia coerente dello stessoIRQ,bit2=all’interno di una syscall;
flags1senza2=fuori syscall in quell’istante,non «nessuna syscall nel ritardo».
Flags0=nessuna attribuzione. Metadato((pt+1)<<16)|service;zero significafuori.
Il contatore invalid_irq_samples è cumulativo dalboot. Sul backendpthread,
UINT32_MAX marca anche pubblicazioniIRQ concorrenti/ambigue: nessuna ulteriore
attribuzione in quelboot. Nessun lock,allocazione o log nel callbackESP.
Il record esistente è advisory sull’allarme: stessaIRQ temporale non prova
che quell’IRQ fosse stato armato per la specifica attesaPT0.

## Risorse e verifiche

ON:1dd355fd4adc19c7c986c2d1d4b86908631c013d33981c60d073a10adc5450f8,
1430176B; OFF:8fdc4e205394bd30f3658193d75a41d6947490ebb7a862d358fd8628c037df36,
1429216B. ConOFF i simboli/hooks della sonda sono assenti dall’ELF. Entrambe le
buildSDK e audit dei compilatori riusciti; configurazioneSDKprotetta invariata.
+64B statici,+948Btesto rispetto442603e2. IRAM: istruzioni+260B,allineamento-4B,
**occupazione allocata+256B**; la riservaDRAMalias aumenta di256B. Non presentare
64Bcomeintero costo fisico: statici+IRAMalias consumano320B interni aggiuntivi.
FrameInterprete+16B,callback+32B nei limiti. I soli calleesIRQ sono IRAM
esp_timer_get_time e hal_runtime_deadline_signal; nessun helperatomico/libreria,
lock o allocatore. Tutti i tettiR2 complessivi rispettati.

Primo tentativoSDK fermato da assert conservativa ATOMIC_INT_LOCK_FREE==2:
Xtensa dichiara1 per l’APIatomica completa. La sonda usa solo load/store32bit
allineati sull’ESP,ora verificati daELF; nessuna RMWaggiunta nell’ISR. I controlli
SDK sono invariati; non rimuovere questa verifica nelle future estensioni.

4gruppi ASan/UBSan (6casi specifici sonda più Interpreter/Scheduler/DebugControl),
2pthread ASan/UBSan (pubblicazioni concorrenti100000cicli e runtime_services)
e2gruppiOFF pertinenti passati. Sono correttezza host,non prestazioni hardware.
Frame e budget derivano dagli oggettiSDK; i tempi seguenti dalla scheda.

## Banco e risultati fisici

SchedaB30962499065124,solaUSB,nessun peer/carico/matrice,240MHz. ImmagineON
caricata e confermataSDK boot272. Due catture18s,stesso pacchetto di quattro
contesti con attese1/10/100ms+calcolo. SondeON: non confrontare queste latenze
come miglioramento/peggioramento della produzioneOFF. Nessun anticipo.

| Campione peggiorePT0 | Scadenza→Ready | Ready→VM | Scadenza→VM | All’interno syscallIRQ? | TimerPT0 marcato armato? |
|---|---:|---:|---:|---|---|
|cattura1|265µs|887µs|1152µs|no|no|
|cattura2|174µs|989µs|1163µs|no|no|

1000riprese valide ciascuna,zero incomplete/cancellate e zero pubblicazioniIRQ
incoerenti. IRQ rispettivamente156/52µs prima della scadenzaPT0: può appartenere
a un’altra attesa. Il timer fisico programma la prima scadenza fra i contesti:
assenza del marcatorearmatoPT0 non dimostra perdita del timer o di eventi. FasiIRQ4(Scheduler)/11(finegiro/validazioneidle); ripresa
fase13(checkpointScheduler). Non sono prove di puntualità dei timerPT0.

La sonda funziona come contratto,ma **non identifica la causa del ritardo**:
non vede tutto il lavoro fraReady eVM,né consente di escludere una syscall
successiva all’IRQ. Nessuna modifica funzionale giustificata da questi soli dati.
Lockmassimo205/574µs riguarda altre scadenze: non prova la causa del peggiore.
Worker3188B liberi di stack,Runtime13256B; task4456+code1224+timer248B osservati.
Snapshot startup14403B interni liberi,blocco massimo7680B; non minimo sotto carico.

Stop/Delete,ritornoIdle/righeisolate/livelliINFO completati dopo ogni cattura.
Letture solo aggregate dopo il fermo,nessun dump RAM o chiamata firmware.

## Esito e passo successivo

Esito diagnostico **inconclusivo sulla causa**,non criterio temporale chiuso.
[Proposta finestra completa](../../../docs/architecture/PROPOSED_R2_CRITICAL_WINDOW_TRACE_2026-12-21.md)
da approvare prima del codice: fasi,turni e syscall sovrapposti alla stessa
finestra scadenza/Ready/VM,senza sommare intervalli annidati.

Riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91
ricaricato e confermatoSDK boot273.60s stabili,31campioni,mediaCPUaggregata29,9677%
(non suddivisione percore). Nessun nuovo riavvio/archivio,INFO e16righe isolate.
Programma di banco10s,Stop/Delete,SetRowsFREE e rifiuto della cattura invalida
verificati. VMvuota/Idle,sessione43 completata,USBchiusa. Risultati strutturati
in `final-reference/`. Nessuna variante promossa o criterio originale chiuso.


## Consultare le letture da un altroPC

Il decoderportabile `tools/decode_deadline_syscall_trace.py` legge soltantoJSON
aggregati,senza accedere alla scheda. Esempio dalla cartellafirmware:

```sh
python3 tools/decode_deadline_syscall_trace.py tools/evidence/2026-12-21-r2-syscall-context/aggregate-readout-1.json
```

Rifiuta versioni/flags non supportati,IRQ/deadline non corrispondenti e metadati
obsoleti in un record «fuori syscall». Per una syscall positiva accetta anche
`--pc-map` e `--source` del pacchetto esatto; verificare separatamente il suoSHA256.
Le copie dei controller sono evidenze di banco,nonCLI standalone: ricevono il
client/porta dalla sessione esclusiva. I percorsiSDK nei manifest identificano
l’ambiente della prova,non vanno riutilizzati alla cieca su un altrocomputer.
