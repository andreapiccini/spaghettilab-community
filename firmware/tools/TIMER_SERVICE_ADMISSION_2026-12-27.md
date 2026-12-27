# Passi lunghi vicino alla scadenza — confronto fisico27dicembre

Richiesta: rimandare il servizio facendo calcolo utile,poi eseguirlo sempre nello stesso punto; media,picchi eCPU senza perdita delle funzioni. **Due prototipi provati;nessuna adozione nel firmware normale.**

Stessa schedaUID1c2904c21524,nativaUSB,nessuna periferica,due radio pronte senza traffico radio,programma con attese da 1 ms eprogramma concorrente di calcolo e pubblicazione;pacchettofd32c056 invariato. Ogni finestra60sMCU,guardhost62s distinto. CPU_LOAD (0x000B) sottoscritto a 1 Hz dopoStart,campioni fra 3 e 59 secondi,53 per versione;occupazione media dei due core,non carico percore. Nessun osservatore nuovo nel firmware.

| Variante60s | Attese | Media extraµs | Maxµs | Oltre10 | Oltre40 | Oltre80 | Oltre100 | Compute iter/s | CPU media% |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Riferimento63a |35683|8,269904|112|2963|246|6|1|35017,065|91,434|
| A1,frammenti16 |33179|8,019380|107|2554|132|5|1|33760,860|91,057|
| A2,frammenti64 |33149|8,080515|95|2672|139|6|0|34138,505|91,057|

Zero anticipi, crash o ritardi aggiuntivi oltre 1 ms,pulizia e archivio invariati nelle tre finestre. Nessuna soglia, frequenza di clock o capacità cambiata. Quota oltre 40 µs:0,6894%→0,3978%/0,4193%; A2 circa39%meno. Quota oltre 10 µs:8,3037%→7,6976%/8,0606%,ancora lontana dall’obiettivo. I rari casi oltre 80 µs sono5/6contro6,non dimostrano un beneficio sui picchi più rari; il massimo di 95 µs di in un minuto non è una garanzia e non prova l’eliminazione dei picchi.

A2 conserva97,49% del calcolo,contro96,41%A1: il quantum maggiore recupera parte del costo,ma rimane circa2,51%meno lavoro utile del riferimento. LaCPU cambia di circa0,38punti,con sorgente quantizzata all’intero:non dimostra maggiore efficienza. Valutare insieme CPU e avanzamento,non la sola percentuale occupata. Il91% è sotto il carico intenso descritto,non consumo a riposo.

## Che cosa cambia

Una solaIRQ/anticipo di 64 µs e stessa VM/ledgerD10 = 1000. Prima di registry,debug,I/O,meter,generatore,righe,ProgramManager:solo con margine65..192µs,READYpresente,nessun comando/debug/hold/stop e nessuna attesa nonTIME/retry,eseguire frammenti ordinari preemptibili per istruzione. Una volta pertarget/epoch,due per giro. Se compare I/O/topic/publication uscire senza checkpoint aggiunto. Al termine checkpoint originale e poi il medesimo servizio; prefisso,completamenti,heartbeat,shutdown e servizi non sono saltati.

A1quantum16,A2solo64,conStatic_assert sul valore effettivo entroD10. Guardie/snapshot restano fra frammenti; rischio maggiore intervallo dei comandi inA2 da qualificare prima dell’adozione. Nuovo stato24B con32 B di incremento statico DRAM, incluso l’allineamento; IRAM selezionata: 7931/8192 B (20Boltre63a),IRAMimmaginedelta0. Catena stack aggiunta: 96 B conservativi,allocazioni invariate; nessuna nuova allocazione heap, task, coda, priorità o modifica del protocollo o cambiamento del boot.

Il codiceOFF risulta identico ai cinqueC/header originali modulo spazi. BuildSDK/protezioni/config,checkcacheISR eIRAMesatto PASS; controllo stile548C/header/frammenti e69Python PASS. Nessuna suite nativa completa ripetuta prima di un beneficio definitivo. I test I/O/topic/Stopinterleaved/8PT/ADC/cattura specifici non sono attestati da questo screening.

## Decisione e ripresa

La prova migliora i ritardi intermedi e conserva la media,ma non dimostra l’eliminazione della coda estrema e rallenta il calcolo. Per non introdurre questo costo e una politica non ancora qualificata,nessuna variante diventa definitiva: sorgenti normali ripristinati e43bd6e,prototipi congelati in due patch indipendenti applicabili a quel checkpoint. Dati/config/fonti/hash in [evidenze](evidence/2026-12-27-service-admission/). Non perdere o sostituire i precedenti progressi della media.

Ripristino hardware: owner154comandi13OTA63a96de5 e14guard10s;riportare solo l’esito verificato a completamento. NessunJTAG o bootloader/QE modificato. Una prima baseline con osservazioneCPU predisposta prima dell’Hello/Load non ha ricevuto campioni: conservata localmente,non usata per il confrontoCPU né interpolata; ripetuta dopo aver spostato la sottoscrizione dopoStart.

Prossima indagine utile: distinguere il costo introdotto dagli accessi/guardie del nuovo percorso dalla coda estrema già correlata a stalli/interrupt; non aumentare ancora ciecamente il quantum e non allargareD10 o soglie. Il target tutti i picchi sotto 10 µs resta aperto. Nessun main/tag/release o qualifica di tutte le funzioni.

**Ripristino finale verificato:** immagine `63a96de5…`, conferma SDK e controllo di 10 s superati; boot 698, crash 0, Standby, programma vuoto, 16 righe libere, radio spente e livelli INFO originali. Archivio invariato. Owner154 esclusivo inattivo dopo il comando14, prossimo15. Nessun JTAG nella campagna. Sorgente normale invariato; due patch sperimentali conservate separatamente e non adottate.
