# Ripresa fisica e scarto operand-cache

Sessione74:UID atteso,boot343,Idle e16righe isolate. Identità ELF334129 letta
solo dal campo pubblico appdesc,nessundumpRAM; reset normale343→344,10s saluti.
Hash letto prima del reset; osservazione dell'hash suboot343 dopo riavvio esterno
è evidenza di persistenza,NON il bootnotice SDK mancato nell'upload originale.
Sonda+reset166,7ms complessivi,lettura limitata a32byte e guard150ms sulle letture;
core ripresi tramite reset. La chiusura OpenOCD è stata richiesta due volte:
cleanup_error debugclosed riferisce la seconda shutdown dopo server già chiuso,
non un core rimasto fermo. Nessun debugger durante il timing.

Primo segmento30s/1000attese1ms:mediana202,p99449,max543µsextra,zeroanticipi/oltre1ms;
compute33500,23iter/s,controe10 34223,85/34231,54 (~−2,1%),mediana188/184.
**Nessun beneficio osservato**; non selezionata. Secondo segmento concorrente:
SerialException Errno6,nessuna distribuzione completata. Non attribuire tempi
buoni/cattivi o resetMCU al segmento incompleto. Sessione75 riaperta conUIDatteso,
boot344invariato,solo computePT3ancoraeseguiva. Archivio22/boot311/hash invariati.
Questo distingue perdita della connessioneUSB da un rebootMCU,non identifica
ancora la causa fisica/host. Nessuna riacquisizione con vecchie associazioni.

Cleanup esplicito solo del nostro multi.sbp:Stoprecorder/Stop/Delete,INFO;
Idle/16righeisolate confermati,nessun dato diagnostico cancellato. Ripristino
ordinario esatto e10,SDKbootnotice osservato,boot345 e10s salute passati.
La variante operandcache rimane defaultOFF,scartata per assenza di beneficio;
non è collaudata integralmente,nessuna attribuzione causale della perditaUSB.
