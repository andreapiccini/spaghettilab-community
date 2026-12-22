# Operand cache — non qualificato, USB da recuperare

**Aggiornamento:** ripresa fisica e variante scartata, riferimentoe10 ripristinato
con SDKboot345; vedere [nuove prove](resumed-board/README.md). Lo stato USB
non verificato descritto sotto è lo storico del checkpoint precedente.

Piano DEC-R2-OPERAND-CACHE registrato prima del codice. Copia privata256B di
operand_bytes canonici inDRAM,compresi invalidi,riempita ad ogniLoad prima dei
contesti. Loopnormale/debug condivisi;ISA,verifier,D10,controlli e timer invariati.
DefaultOFF,unico flag aggiunto controe10; entrambi esperimentiIRQ precedentiOFF.
SDKbin ef5ea4702b06c399eba0249d7656ffd66d6f6f19168379670331f1d02af5ef52,
ELF334129f2afdd51515781ec907de85013b0db2b4bdc933c74910789bfcbd899c9.
+256Bstatici,+24Btesto,0IRAM/frame aggiuntivi,SDKconfig identica. Simbolo interno
DRAM3fcbe21c/256B; oggetto effettivo disassemblato. ELFFlash decoder emette parole
raw: non usarle come prova di correttezza,vedere object/relocations. Nessun input
SDK dipende dal fixture watchpoints modificato successivamente.

Host14gruppi ASan/UBSan passati,nativi2,defaultInterpreter/Scheduler2 ewatchpoints1.
Nuovo caso esaurisce tutte le istruzioni invalide/con operandi troncati in un
capitolo1byte suLoad ripetuti. Il primo giro aggiuntivo3/4 falliva watchpoints
anche con cacheOFF:il banco non eseguiva CONTEXT_SERVICE e il watchdog fermava
correttamente la scheda simulata durante3s. La cattura era già pulita; falliva
la nuova registrazione dopoHello. Fix SOLOdriver del test,esecuzione del vero
worker,nessun heartbeat finto né protezione indebolita. Fallimenti conservati.

OTA da boot341 trasferita77,94s,End ricevuto; nuovoHello timeout e SDKboot non
confermato. Non è prova di aggiornamento fallito/riuscito o immagine attiva.
Recupero readonly sessione71fallito; debug selettivo autorizzato fallisce con
LIBUSB_ERROR_IO prima di aprire il seriale target,nessun halt/reset/memoryread.
Una nuova apertura nativa autorizzata sessione73:Hello ancora timeout,portachiusa.
Primo tentativo locale debugger negato nel bindTCL,poi eseguito autorizzato; non
confondere il primo diniego locale con il secondo erroreUSB effettivo.

**Nessuna misura fisica del candidato**,nessuna adozione o precisione nuova.
Immagine attuale non verificata:ultimo riferimento confermatoe10/boot341 prima
OTA; candidatonuovo o rollback da identificare dopo recupero. Nessun altroflash,
resetalla cieca,Start o periferica estranea. Porta rilasciata. Al rientro utente:
scollegare/ricollegareUSB,UID/status/boot/archivio/hashreadonly; poi screening60s
solo dopoidentità/conferma oppure ripristinoesattoe10autorizzato. SDKcache riconfigurata al profiloe10,senza build/flash: il binario nella cache
resta quello precedente,non usarlo senza ricostruzione e nuovo audit.

Nessunmain/tag/release/nuovaCI o criteriooriginale chiuso. ArtefattiSDK locali,
sourceoverlaycontrodd8edb1,logtestuali conhash; nessunrawRAM/flash/NVS o segreto.
