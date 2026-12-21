# R2 — continuazione prioritaria provata, non adottata

21 dicembre2026. DEC-R2-DEADLINE-CONTINUATION approvato «si!» dopo il piano0cdb921,
implementato in8e58cf1/defaultOFF. Prove reali completate suB30962499065124,solaUSB,
nessun peer/carico/matrice,240MHz,worker core0/4KiB,esecutore core1. **Entrambi i
quantum falliscono il requisito combinato:nessuna adozione.**

## Contratto implementato

SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION richiedeR2. Riusa urgent_mask/urgent_time
e logical_open del solo Runtime:scadenza conservata nella continuazione dello
stesso turno logico;Wait/Yield/Halt/errore,debugstop oD10=1000 la rilasciano.
Pause/Stop/configurazione/fault/cambio programma ritirano i tag. Resume conserva
PC/budget. EDF/cursori pari,una visita per contesto per gruppo e un frammento
ordinario tra gruppi. scheduler_round evita il turno busy pieno mentre restano
continuazioni urgenti. Fuori da queste il turno ordinario conservaD10.
Nessun nuovo task,core,priorità,clock,ISA,Flow,slot,buffer o protezione cambiati.

## Confronti fisici,sonde nuove compilateOFF

Stessi pacchetti noti,30s singolo+30s concorrente per versione; VM07originale
600eventi/60s con fase indipendente dal programma in pausa,±1000µs invariati.
Il controllo periodico è stato completato anche dopo il fallimento relativo
per verificare la specifica regressione di publish alla nona istruzione.

| Variante | Singolo1ms:oltre+1ms / maxextra | Concorrente1/10/100ms:oltre+1ms | Periodico100ms:oltre±1ms / maxerrore |
|---|---|---|---|
| R2Q16prima,442603 |0/1000 /637µs|1/1000,0/200,0/50|0/600 /684µs |
| R2Q8prima,dbe921 |0/1000 /475µs|0/1000,0/200,0/50|432/600 /2479µs |
| Q8continuazione,13e328 |0/1000 /977µs|5/1000,8/200,0/50|30/600 /1299µs |
| Q16continuazione,bb22b1 |1/1000 /1644µs|4/1000,4/200,0/50|0/600 /698µs |

Nessun anticipo o campione perso/fuori ordine. Max concorrenti Q8:1212/1166/899µs;
Q16:1253/1248/824µs. Mediane singole259/298,5µs contro196/206,5µs precedenti.
La precedenza conservata riduce il problema periodico diQ8 ma peggiora lo
screening relativo;Q16preserva il periodico senza risolvere le altre attese.
Non attribuire ogni nuovo outlier alla publish misurata nella cattura precedente.

Calcolo:Q8nuovo30112,888iter/s contro30942,294prima (circa−2,68%);
Q16nuovo30671,090contro30713,913(circa−0,14%). Singoli screening,non differenze
statisticamente qualificate né percentualiCPU per-core. Nessuna perdita accettata
tacitamente. [Q8relativo](screen.json),[Q8periodico](vm07/result.json),
[Q16prove complete](../2026-12-21-r2-continuation-q16/README.md).

## Software,risorse e limiti di qualifica

4gruppi ASan/UBSan per8e16:Scheduler,Interpreter,debug_control,entry;2gruppiOFF
Scheduler/Interpreter passati. Nuovi test coprono continuazione/progresso busy,
Wait/D10 ePause/Resume/Stop. Il primo testPause falliva per l'helper che eseguiva
anche un round ordinario suResume; corretto il test usando il checkpoint,prima
e dopo conservati. Queste prove sono correttezza,non precisione simulata MCU.
Log del primo fallimento normalizzato soltanto per spazi finali.

SDKON8/16 econtinuazioneOFF8,guardieIRAM/profilo/immagine passate. SDK protetto
invariato;Performance−O2 solo progetto. Incremento della modifica contro ciascun
R2genitore:**0Bstatici,0Bframeesistenti,0BIRAM,+28Btesto**. TotaleR2contro25d53:
1336Bstatici/13776Btesto(inclusi1280IRAM),entro tetti approvati.

Q8ON13e328f051aa00eb3f1f8f81d10d49429a6233b36d75f92c4e6ef31375990dbc,
1429248B;OFFdd9ec8030b138b92cc90bcf42762b9753d7fcba0a30255091bcef2355bf74d69,
1429216B. Manifest base0cdb921+hashsorgenti;Q16base8e58cf1. Nessuna nuova build
ricavata solo cambiando gli hash dei documenti. [Audit](continuation-resource-audit.json).

Capacità32e watermark fisici di queste due immagini **non eseguiti**: i candidati
sono già esclusi dalle prove temporali,non serve estendere la qualifica di una
variante fallita. Non trasferire i watermark delle immagini precedenti come
misura nuova. Lifecycle provato nei controller:Pause/Resume/Stop/Delete,ritorno
Idle,INFO/righeisolate;boot e archivio invariati dentro ogni finestra di misura.

## RecuperoUSB e identificazione effettiva

Primo upload13e328 seleziona trial ma Hello fallisce;riaperture47/48 eJTAGfalliscono.
Dopo cambioporta non si enumera un device,ritorno alla precedente recupera USB.
Utente osserva arcobaleno. Sessione50:UID/Idle/16righe isolate,boot285. Lettura
**del solo hash pubblico appdescriptor** viaJTAG corrisponde al candidato
ELF137cbd1f7b270d6861199103be7a885605704e60a9082d59221ca7072ea7b70f;
nessun dump/funzione firmware,halt/ripresa0,008s fuori dalle catture.

La confermaSDK del primo upload non è stata ricevuta:è **dedotta** dalla presenza
dell'esatta immagine dopo successivi riavvii/powercycle senza nuova selezioneOTA,
con CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y (un pending non confermato viene
rifiutato al boot successivo). Non dichiarare una notifica o lettura diretta
statoSDK mai osservate. [Prova di recupero](recovery-ready.json). I controller
prestazionali usano tale prova esplicita,senza alterare soglie/pacchetti/firmware.
Q16successivo ha invece fornito direttamente la notificaSDK,boot286.

Ripristino25d53:trasferimento finito,nuovo Hello timeout;sessione51 eJTAG falliti.
Ricollegamento utente recupera sessione52,boot289. Hashappdescriptor esatto
ELF48a89584c6222f30b1031b5c6adb2f7969bed93b7a7349a2e269c9d9309a41a0.
Conferma anche qui dedotta da sopravvivenza al reboot conrollbackSDK attivo,
non notifica ricevuta. **60s e funzionali10s finali passati**,archivio invariato,
Stop/Delete,INFO/16righe isolate. Sessione52 completata,portaUSBchiusa.
[Prove finali](final-reference/). ProblemaUSB separato,causa non attribuita:
[ticket](../../../docs/backlog/USB_POST_OTA_RECOVERY.md).

## Ripresa

Riferimento prodotto25d53esatto installato,nessun nuovo main/tag o criteriooriginale
chiuso,nessuna nuova CI attestata. R2/continuazione/sonde defaultOFF. CacheSDK
condivisa contiene Q16sperimentale,non flasharla come produzione.

Il solo cambio di scheduling non basta. [Proposta successiva](../../../docs/architecture/PROPOSED_R2_PUBLISH_COST_TRACE_2026-12-21.md):
misurare validazione,lock,corpo bus,callback,hookremoti e risvegli nella stessa
finestra;nuovi contratti diagnostici/192Bstatici,**da approvare prima del codice**.
Nessuna nuova ottimizzazione o migrazione servizi implementata.

## Riproduzione dei pacchetti

Sorgenti `.sbs` dei tre carichi conservati nelle rispettive cartelle. Ricompilati
con `tools/asm/asm.py` e confrontati byte per byte con entrambi gli input fisici:
[hash e comandi](program-inputs.json). Generare gli `.sbp` in una cartella scratch.
I controller sono prove di banco con `EXISTING_CLIENT` iniettato e una sola
connessione proprietaria; i percorsiSDK/Mac nei manifest sono storici e vanno
adattati. Non eseguirli alla cieca né riusare i risultati esistenti: verificare
assetto,immagine/flag,UID,Idle/righeisolate,permessi della sessione e archivio.
