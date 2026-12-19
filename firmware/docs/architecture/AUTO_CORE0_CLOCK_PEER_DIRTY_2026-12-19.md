# DEC-CORE0-CLOCK-PEER-DIRTY-20261219 — proposta R2 nella delega attiva

DelegaCPU/RAM nuovamente confermata dall’utente fino a interruzione esplicita. CAN-01/CTX-01; continua dopo RX mantenuto, source481261f/OFF3c601cb1 attualmente sullaB. Sostituisce per questo esperimento la precedente propostaClockPeerEvents, che anticipava known: **nessun aggiornamento anticipato di known**. La sonda qualificata segnala98,34µs elapsed medi nel clock con RXottimizzato, inclusivi di attese/IRQ; non prova quale parte sia la scansione125peer. Si verifica il guadagno prima di trattenere il cambiamento.

## Invariante e codice minimo

`known` aggiungebit soltanto, tranne bitlocale al cambio node; il trascorrere del tempo può rendere un peer scaduto, ma non crea un nuovo timestamp vivo. Una scansione completa è utile quando cambia `bridge.peers`, all’inizio e dopo cambio nodo/censimento. L’unico aggiornamento nonzero di `bridge.peers[]` è dopo Heartbeat completamente validato in identity.c, sottoBridgeLock. Initbridge azzera e crea clock prima di ricevere. Mantenere anche il vecchio percorsoHeartbeat di clock_network_receive (con confronto esatto timestamp): non farvi affidamento per l’evento, non rimuoverlo.

Aggiungere un bit `peers_dirty` nello stesso byte bitfield diClockNetwork, senza crescita sizeof. Init1; nuovo helper **privato allo stesso moduloCAN**, chiamante possiedeBridgeLock, marca1 immediatamente dopo l’assegnazione validata bridge.peers. Non modifica known/prove/master/epoca/publisher; non prende un secondo lock e non chiama callback. Anche heartbeatlocale può marcare, poi collisione segue il percorso originale.

Nel giroclock, cambionodo marca1. Nel censimento32s che già cancella verified marca1. Nel bloccoowner/census/bus valido eseguire il ciclo125 originale con gli stessi filtri/local/lease soltanto se dirty, poi clear0 sotto lo stesso lock. Se nonowner/probe/busoff/censimento nonancoraammesso, conservare dirty fino al blocco originale: nessuna raccolta peer anticipata. Nessun heartbeat nuovo dopo ultima scansione significa che rieseguirla aggiungerebbe soltanto bit giàpresenti; scadenza non cancella known. Tutti gli altri percorsi/query/challenge/nonce/TID/fencing/domain/clock TX/100ms/900ms/3s/32s identici. Nuovopeer marca dirty e viene gestito al successivo giro1ms, comeprima. Nessun nuovo task, coda, allocazione, SDK, APIpubblica o timer.

## Rischi e risorse

Perdita di scritturepeers, dirty cancellato fuori lock o primo censimento saltato; verificare inventarioassegnamenti e init/nodechange/census. Stickyknown deve continuare a bloccare creazioneepoca con peer senza risposta anche se heartbeat sparisce. Nessuna ottimizzazione basata sui soli peerattualmentevivi. DMA non risolve una scansione amministrativa: si evita la ripetizione equivalente usando l’evento già validato.

Zero crescita statica/heap/sizeofClockNetwork; bit nel byte già esistente. Audit layouttarget e deltaframe<=32B, nuovohelper<=32B; stackallocati invariati. Build/config240MHz invariata, immagine/IRAM valide prima del caricamento. Se layout/codice non torna, fermare prima diOTA e aggiornare piano.

## Prova e scelta

UnaOTA e60s B/USB/nopeer/EMPTY, CPU/RX_COMPARE ON/CAN_PROFILE OFF e32logtuttiINFO; stesso percorsoRXottimizzato e contatoriRuntime della sonda0d0795fd (**usare la faseoptimized**, Core0 51,6596506/Core1 38,0034636%, Runtime502,7153giri/s). Non riusare i valoriRXreference56,64/39,23. Metadati/hash differenti non sono di per sé un guadagno: verificare coerenza di algoritmi/flag/ambiente e dichiarare confronto frabinari, non stessaimmagine. Criterio prima del codice: Core0 oltre1punto migliore, media dei duecore almeno0,5punti migliore, Core1<=50%, nessun errore/reset/perdita e RAMfunzionale invariata. Dubbio/borderline: riconferma breve; non selezione arbitraria.

Negativo: ripristinare **OFF3c601cb1** con percorsoOTAprotetto e confermaavvio, revert solo clock_network/identity/can_private, conservare fallimento. Non ripristinare la vecchiaR3, che perderebbe RX mantenuto. Nessun flashcieco dopo timeout. Dopo beneficio: clockcore/network/bridge normali eASanUBSan piùcan_threads, nuovi casi eventoHeartbeat con tempo spostato, owner perso/ritorno, nodocambiato epeerunanswered/malformed. Infine verificaOFF reale rispetto a RXOFF3c601cb1 prima di rendere definitiva questa nuova ottimizzazione. Tutte lefunzioni/retefisica/nuovaCI/CPU<5% ancora aperte.

## Esito successivo

Esperimento eseguito e respinto: Core0−0,9465punti, media−0,3151 sotto il criterio. RXOFF3c601cb1 ripristinato viaOTA e confermaavvio, tre filefunzionali revertiti. Nessun testhost ulteriore dopo fallimentoCPU; vedere [rapporto](../../tools/CORE0_CLOCK_PEER_DIRTY_REJECTED_2026-12-19.md). Non riapplicare questo piano come modifica mantenuta.
