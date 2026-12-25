# Banco USB temporaneo: tempo, timer e watchdog

Piano prima della preparazione, delega autonoma corrente. T01/T03/FND-07/HAL-03.
Usare il firmwarebench già presente, consoleUSB prevista da sdkconfig.bench,
soltanto comandi `time`, `timer 10`, `reason`, `wdt_starve`. Nessuna modifica
alla logica, aGPIO/righe, KV, retained, partizioni, credenziali o soglie.
`bench_can_init` avvia il solo ricevitore, nessun invio CAN richiesto.

Prima: firmware normale definitivo confermatoSDK, programma assente,16righe
isolate,radioOFF, archivio preservato, USBpersistente. OTAordinaria albench
come trial non confermato: **non** chiamare hal_boot_guard_finish o confermaSDK.
Guardia30s giàpresente invariata; ilbench non conferma per costruzione.
Eseguire entro30s: differenza clock1s, conteggio tick1ms/10s, motivo reset,
poi starvation intenzionale delwatchdog1s nelcomando giàesistente. Salvare
output e tempi; niente attestazione precisione elettrica dal conteggioSDK.

Il watchdog o la guardia dovranno resettare eSDKrollback ripristinare il
firmware normale precedente. Verificare hash immagineSDK, boot incrementato,
log/resetreason e archivio di guasto, VMferma/16isolate/radioOFF. Il guasto
intenzionale può incrementare il contatorecrash: non azzerarlo né cancellare
archivi per far risultare il test sano. Se mancaUSB, non reiterare flash/reset
ciechi; conservare blocco e ultimo firmware valido. Nessun recupero automatico
via ROM/eFuse/erase. Se non compaiono "bench ready" o risposta attesa, nessun
altro comando, attendere il rollback30s. Ripristino via normaleOTA solo dopo
identificazione e stato sicuro. Il test non qualifica guasti alimentazione.

Dopo il banco, dieci reset normali delsolo targetnative, ogni volta verificando
prima hashELF eguardSDKdisarmata. Verificare incremento boot diuno, stessobinary,
nessunnuovocrash, righe isolate/radioOFF e archivio invariato. Reset viaJTAG
sono riavvii normali di banco, NONcoldboot/power-loss.

Il watchdog intenzionale conta come guasto reale. Verificare successivamente
il recupero previsto: almeno60s inNormal con programmaUSB innocuo10/20ms
(soloingresso,nessunenergizzatore), contatore ridotto automaticamente dalla
politica esistente e archivio preservato. Nessuna scrittura manuale delcontatore,
nessun ExitSafe o cancellazione di archivi per rendere verde il test.

## Revisione banco console — dopo il primo tentativo fisico

Prima prova c1d599 caricata, ma nessun «bench ready» osservato. Dopo attesa
invariata35s il collegamento USB non rispondeva; una sola reinizializzazione
della porta USB dell'esatto target (seriale+bus/indirizzo/percorso concordi)
ha ripristinato il debugger. Identificata l'esatta immagine normale R19 e
reset SDK3/guardia0: rollback avvenuto; il watchdog intenzionale NON eseguito.
Nuovo proprietarioUSB120 leggeboot495/crash0/Standby16isolate/radioOFF.
Il primo tentativo resta fallito, non è un PASS WDT.

Correzione locale diagnostica, piano prima del codice: impostare stdout e
stdin delsolo bench_main a modalità non bufferizzata prima di qualsiasi
messaggio/inizializzazione. Non cambia comandi/protocollo, task, stack,
protezioni, guardia30s o firmware normale (bench escluso da quel binario).
Il buffering è un'ipotesi da provare, non una causa dimostrata. Ricompilare
il solo banco con SDK/protezioni invariati e riprovare una volta; inviare
anche il solo «hello» di lettura se il primo banner non compare. Nessun
JTAG durante il banco prima del reset WDT previsto. Se la console manca
ancora: attendere guardia, ripristino mirato deltarget, banco non qualificato;
nessuna confermaSDK delbanco o alterazione dei metadati per forzarlo.

La console non bufferizzata ha mostrato «bench ready» e superato help/hello/
comando sconosciuto. Il negativoNUL ha restituito correttamente `ERR0x0F05`
(HAL_INVALID_PARAM in definitions/errors.yaml), ma lo script aspettava per
errore0x0F01: tentativo fermato, watchdog non ancora eseguito. Guardia30s e
rollback automatici, normaleboot496/crash0/Standby ripresi senza nuovo resetUSB.
Conservare il tentativo; correggere solo il valore atteso nello script e
ripetere sullo stesso identico banco7fe440, nessuna nuova modifica firmware.
