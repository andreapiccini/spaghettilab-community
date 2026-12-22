# Servizi inattivi A+B — non selezionati

B aggiunge adA un hint atomico4B conservativo del registrycompletamentevuoto.
Nuove richieste,risposte,Build nonvuoto e completamenti pubblicano lavoro prima
del wakeoriginale. Nessuna scadenza/capacità ridotta;con dispositivi configurati
il giro resta completo. Lo0 viene pubblicato solo sotto il lock con tutte le
code/token/inbox/outbox vuote. Nessun servizio spostato sul Core0.

SDKconfig identicae10,soli flagA+B aggiunti;48Bstatici,+704Btesto,0IRAM,
frame+32B massimo auditati controe892d47. Il primo audit presumeva simbolo locale
`b`;l’hint registry è correttamente globaleinterno`B` allineato4B: corretta solo
l’aspettativa sul tipo simbolo,non la collocazione/dimensione/frame.19gruppi
ASan/UBSan,6nativi,5OFF superati. Il negativo privato che omette la pubblicazione
del lavoro fallisce il caso inbox remoto con registryvuoto e replay (exit24).
Mai firmware. Non definire hosttest una misura fisica CAN.

OTA/SDKconfermati boot351. Stessoasset sostenuto60s:31449attese,mediaaggiuntiva
197,133µs,min75,max1243,1oltre+1000,zeroanticipi/giàscadute. Il massimo a4,31s
è mantenuto nella raccolta,non eliminato comewarmup. Anche privilegiando la
media,questo è peggiore di173,2196µs del riferimentoe10; **non selezionato**.
Il maggior numero di giri non dimostra meno latenza o piùCPUlibera.

Watch fisico:due cicli Add→pause→Remove→resume→riuso con nuova generazione
riusciti. Primo script chiedeva ReadVariables dopoResume:corretto rifiuto
PRG_STATE_NOT_ALLOWED0x0906,con cleanup e handshake/boot351 integri;log non
cancellato. Scriptcorretto usa notifiche per escludere nuove pause e poi Pause
esplicita prima dello snapshot:2/2cicli,nessuna ripausa,Stop/Delete eINFO ripristinati.
Questo controllo è aggiuntivo;non promuove la latenza negativa.

Programma rimosso,16righe isolate,archivio22/boot311 ecrashcounter invariati.
Successivo confronto Q8 riparte da e10conA/B OFF,non somma guadagni teorici.
Nessun criteriooriginale/main/tag/release/CI chiuso. ArtefattiSDK locali conhash;
nessunrawRAM/flash/NVS. Logtestuali normalizzati conhash originali e pubblicati.
