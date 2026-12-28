# DEC-LOADER-SAFETY-READBACK — contratto richiesto il 28 dicembre 2026

Piano registrato prima del codice. Autorizzazione: richiesta esplicita dell'utente
per query, identificatore revocabile, controlli Begin/Chunk/End, fixture e banco.
Base1653b724 (FLOW-REC-01), ramo firmware/loader-safety-readback. Non comprende
chiavi/eFuse/bootloader né modifiche delle soglie, del timer o del programma attivo.
Seriale owner159 chiusa ordinatamente, lsof vuota; nessuna prova fisica accreditata.

## Stato accertato e contratto

LoaderComm cancella slot inattivo per settori4096, scrive chunk512 sincroni,
End verifica ed attesta in RAM (non scrive flash). Oggi manca un permessoSafety
associato al tentativo. Il guardmode esistente è successivo alla dedup e gli
ACK indice errato precedono il loader: una sola query non risolve il problema.

Nuova query dopoHello, read-only: UID/boot16/nonce, decisione UNKNOWN/ALLOW/DENY,
motivo enumerato, IDpermesso, controllertrasporto/nodo/epoch, riferimentoconfig
applicata, staging/tentativo/prefisso, IDammesso e decisione del tentativo.
Snapshot coerente di Comm + Safetylock; nessun rinnovo/riarmo/scrittura dovuto
alla query. Il permessoSafety non autorizza Start o controllo del cluster.

IDopaco28byte = boot16 + generazioneSafety64 + epochFlow32 (little-endian).
Non è un segreto o un token autenticante: ogni operazione ricontrolla anche
controller corrente e policy. Generazione monotona, failclosed se esaurita,
incrementata da scrittori per revoca/riarmo, cambi authority/link, mode e
configurazione. Nessuna generazione viene creata o rinnovata dalla query.
Configurazione in transizione, Safety non pronta, lettura potenza sconosciuta/
scaduta, latch/alert, trip, shutdown o interlock determinano diniego/UNKNOWN
con motivo. WARNING non è automaticamenteTRIPPED; niente nuove soglie.
Letture sane successive estendono la freschezza senza cambiareIDcontinuamente;
un intervallo di campioni oltre la freschezza invalida la vecchia generazione.

## Confine flash e revoca in volo

HAL espone operazioni fenced generiche (callback prima/dopo), senza dipendere
verso Safety/app. Solo loader usa obbligatoriamente ilfence: ogni settoreBegin
ed ogni Chunk validano IDammesso, epoch/sessione e policy PRIMA della singola
chiamataSDK. Le altre operazioni storage mantengono i loro contratti esistenti.
Non tenere Safetylock/managerlock duranteSDK o attese flash. Una prenotazione
valida al confine è l'inizio dell'operazione in volo: dopo revoca può terminare
quella SOLA chiamataSDK già ammessa (settore4096 o chunk<=512), non il resto
Begin. Le operazioni non iniziate sono negate. La revoca non è abort hardware.

Se la scrittura in volo riesce, SHA/prefisso avanzano anche se il risultato
all'host è diniego per revoca: ilreadback riporta gli ultimi byte contigui
confermati, non una deduzione dai byte spediti o dall'ultimoACK. Su erroreSDK
ilprefisso non avanza, senza promettere assenza di scritture fisiche parziali.
Tentativo interrotto rimane associato al vecchioID e non riparte dopo riarmo.
Serve un nuovoBegin esplicito, non una query o un retry automatico.
End non inventa scritture: verifica ilfence all'ingresso e prima della
pubblicazioneREADY; revoca duranteverifica impedisce READY/risultatoOK.
Immagine attiva, slot precedente, VM e autorizzazioneStart restano separati.

## Protocollo e compatibilità

Protocol_version1 resta; Info.loader_safety_version1 esplicita capability;
program_identity_version resta1. Nuovi body ReadLoaderSafety/LoaderSafetyStatus
68/69. Info.loader_safety_test_control17 annuncia SOLO controllo banco compilato.
Begin aggiunge IDopzionale; Chunk aggiunge tentativo64opzionale; End tentativo
ed IDopzionali. ACK/Result espongono tentativo, IDammesso e prefisso confermato.
Nessun campo rinumerato o capacitàSBBP/chunk ridotta. Provare Ccodec con chunk
valido512/index255, UID/requestID/attempt massimi, radiosecurity32 eCOBS/CRC:
600bytepacket e558byteunsignedraw rimangono limiti vincolanti.

Client capability-aware usa IDesplicitoBegin e tentativo nonzeroChunk/End;
legacy senza campi resta wirecompatibile ma è comunque soggetto allaSafety.
Il server lega implicitamente illegacyBegin al permesso corrente. La legacy
non prova l'appartenenza di un vecchio chunk dopo un NUOVO Begin: per quella
garanzia servono i nuovi campi. Un tentativo revocato senza nuovoBegin non si
riabilita neppure perlegacy. Denegare UNKNOWN è intenzionale, non supporto
silenzioso di condizioni prima non protette.

Policy callback applicativa nelFlow layer: controllo loader PRIMA di dedup/
ACKfastpath, e annotazione delle receipt. Diniego fresco non rigioca un vecchio
OK. Iritenti non ripetono flash e non rinnovano il permesso. Fencing di sessione
segue il retirement logico esistente, non una promessa di rilevamento elettrico
istantaneo del distaccoUSB. Reset cambia bootID e invalida tutte le vecchie prove.

## Risorse e responsabilità

Safety mantiene generazione/policy/inflight nelproprio lock; app registra
cambi di contesto senza dipendenze Safety→app. Comm possiede tentative/receipt
con managerlock; Runtime rimane unico proprietario VM. Nessun nuovo task,
coda, mutex o bufferdinamico. Obiettivo hardbudget aggiuntivo128B staticiMCU,
Frameunion/alignment invariati; handlerstack<=512 e callbackfence<=128, da
misurare suELF. HALbackendSIM eESP entrambe coperte, nessuna scorciatoia SIM
che conceda permesso ignoto. Se ilbudget non passa rivedere la struttura,
non dichiarare PASS né modificare capacità per mascherarlo.

## Banco e verifiche

Controllo banco opzionale SBB_LOADER_SAFETY_BENCH=OFF: softwareinterlock solo
loader, USBcontroller corrente, bootcorrelato, VMferma e righe isolate.
REVOKE nega; REARM esplicito rimuove soltanto questo interlock, non trip,
allarmi, shutdown, limitconfig o controlli fisici. Nessun corto/sovraccarico,
nessuna variazione di limiti o uscite. Inproduzione comando non registrato.

Testhost: queryread-only/unknown/nonceboot/correlation; revoca dopoprimoBegin,
fraChunk, riarmo immediato, vecchioIDsempre negato, nuoviBegin espliciti;
SIMiniezione durante singola operazione ammessa, prefisso con esitoSDKOK/errore;
dedup vecchiACK/Begin/End, sessione/config/mode, wrapfailclosed, concorrenzaSafety.
CodecC genera fixturePB eCOBSCRC + manifest valoriattesi, A/B eSHAesatti.

TestBackbone separati: stessi tre casi con interlockbanco, reale erase/write,
queryripetute, nessunoStart/Stopimplicito; non attestare revoca nel ciclo fisico
flash dal solo testfra comandi. Prima di aprire verificarelsof e non fermare
processiFlowdi altri. Rilasciare la seriale dopoilbanco. Firmware normale
senza controllo banco ricostruito e verificato separatamente.
Ripristino: immagineFlow1653b724 000ad34f già qualificata, OTAprotetta, nessun
main/tag/release o intervento su eFuse/chiavi/bootloader. Poi ripresa timer su
ramo separato e solo quando la seriale è libera.

## Dettagli verificati durante l'implementazione

Il parser envelope del tunnel CAN aveva un limite letterale63, precedente ai
body66/67 di FLOW-REC-01. Ora usa gli stessi limiti del codec: altrimenti anche
una query read-only nuova veniva rifiutata prima del dispatcher. Il controller
remoto è attestato dal management CAN, non dalla presenza nella configurazione
I/O applicativa (un gateway può essere valido senza essere un device del piano).
Dipendenza esplicita ProgramManager→can_bridge, senza dipendenza inversa.

Il wrapper fenced è implementato in platform/storage_fence.inc, incluso dai due
backend; la famiglia HAL storage resta dichiarativa e non introduce dipendenze
verso app/Safety. Lo strumento SIM after-next-package-write è solo un callback
one-shot del modello, armato a banco quiescente; non esiste nel binario MCU.
Serve a provare una revoca dopo una scrittura riuscita ma prima del ritorno al
loader, mantenendo reale la logica di prefisso, digest e decisione.

Le fixture native precedenti effettuavano talvolta LoadBegin prima che fosse
completata l'acquisizione iniziale. Ora eseguono i veri contesti Safety/Comm e
servono la coda delle operazioni, senza forzare valori Safety o concedere UNKNOWN.
I limiti di freschezza e le soglie originali restano identici.
