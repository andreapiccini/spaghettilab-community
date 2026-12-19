# DEC-CORE0-TUNNEL-COPY-20261219 — piano della sessione autonoma

DelegaCPU/RAM tuttora valida, confermata esplicitamente dall’utente. CAN-04/CTX-01. Applicare dopo selezione/ripristino SETTINGS-SCAN, una variante alla volta. Fonti: interno_4_ponte_can, CAN-04, headercan_private/Flow e tunnel.c, testcan_tunnel.

## Dato osservabile e proposta

can_tunnel_comm_round copia ciascuno degli8Slot prima di verificarneFREE. Nel codice macchina XtensaGCC14/SDKconfig corrente la copia664B avviene davvero conmemcpy prima dihal_unlock e del teststate. Non è solo un’ipotesi ricavata dalC; disassemblylocale core0-settings/observed-tunnel-disassembly.txt, frame1488B. A slot tutti liberi:5312B copiati per giroComm, senza lavoro utile. Questo è volume teorico dal codice, non costoCPU fisico già attribuito.

Solo tunnel.c, nel ciclo principaleSlots: dopohal_lock già presente, verificare tunnel->slots[i].state; seFREE, rilasciare econtinue. Altrimenti copiareSlot e rilasciare come prima. Nessuna scansione/membership aggiuntiva, nessun contatore/cache persistente. Elimina soltanto la copia di slot che il vecchio snapshot avrebbe già classificatoFREE. Non modificare la precedente manutenzioneowner/epoch/node/notification/async né la successiva gestionepeer/control/keepalive/RPC. Nessuna funzione del tunnel viene spenta perassenza dipeer.

## Coerenza, rischi, risorse

La verifica e la vecchia copia sono sotto lo stesso mutex, stesso punto di osservazione. Un riempimento dopo rilascio sarebbe stato visto al giro successivo anche dalla vecchia copiaFREE; a lavoro presente il percorso resta identico, senza callback sotto lock. Rischi: uscire dall’intera funzione invece del solo slot, saltare handshake o usare un puntatore dopo rilascio. Il nuovo ramo èuncontinue sul ciclo8slot, non unreturn; nessun puntatore persiste. Nessun formato/protocollo/sicurezza/capacità/timeout/SDK/WDT/task/core/allocazione cambia. ZeroRAMstatica nuova; frame massimo+32B, stack allocati invariati. DMA non è vantaggioso per copiare buffer inutilizzati: evitare la copia riduce lavoro e traffico senza aggiungere bufferDMA, IRQ o code.

## Selezione

Build/auditimmagine/ISR/config e statica prima diOTA. StessaB/USB sola240MHz/EMPTY/nopeer/CPUobserverON/CANOFF, riferimento più recente mantenuto e60s fisici con riscaldamento dichiarato. FiltroCore0 oltre1punto, Core1 non peggiora oltre1punto, RAM non cresce e nessuna nuova anomalia. Mancato beneficio: ripristinare il riferimento già disponibile, conservare dati e revert del solo tunnel.c. Dopo beneficio: can_tunnel eflow_channel normali/sanitizzati, compresi slotpieni/riuso, sessione/epoch/owner, timeout, risposte tardive, backpressure, ACKnotifiche e richieste dopo giri vuoti; can_threads/flow_threads pertinenti ai lockBridge e alla consegnaFlow. Nessuna nuova prova simulata usata per attestare risparmioCPU. Rete fisica e latenza a carico pieno restano da qualificare con seconda scheda; nessuna chiusura di ticket, readbackSDK/consolidamento e diagnosticaOFF separati.

Il lungo can_tunnel_threads (timeout400s, cattura4s su orologiohost/16) resta al consolidamento dopo uno screening favorevole; la fase rapida non lo sostituisce con una pretesa qualifica concorrente del tunnel o rete fisica.
