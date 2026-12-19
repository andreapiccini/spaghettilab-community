# DEC-CAN-QUOTA-EMPTY-20261219 — passo3 del giroCore0

CommON280 favorevole+regressioni, driveridle scartato eComm280 ripristinata/confermata. Riferimento45,9287388/36,1972549%, stessiCPU/RX_COMPARE/COMM_PROFILE ON/CAN_PROFILE OFF e livelli32INFO/B/USB/nopeer/EMPTY/240MHz/SDKconfig. Ordineutente: questo è il giroCANapp, poi riepilogoCore0 eCore1. Nessuna nuova conferma nella delegaCPU/RAM attiva.

## Percorso e modifica conservativa

power_can_round richiama remote_reserved ogni giro1ms, anche senza una singola quotaremota. La scansione31peer è necessaria con peerregistrati per lifetime/uncertainty/admission; non si riducono periodi oservizi. Solo power_quota.c: maschera31bit privata che rispecchia `peers[i].node!=0`, usata esclusivamente per riconoscere il caso completamentevuoto. A mascheranonzero **intero ciclo31 originale**, senza esclusione dipeerLOST/quotascaduta o nuovecachetime.

Campo uint32_t peers_mask dopo observer, nelpadding di allineamento prima dell’array (verificare sul target), zero inmemsetinit. Sola assegnazionenonzero in receive_quota: settarebit nello stesso lock subito dopo sostituzione del record. Sola cancellazione runtime in remote_reserved quando identity/lifetime noncorrisponde: azzerare record ebit nello stesso lock. Expiry3s della solaquotacon identitàviva **non cancella ilbit/record**: mantiene riserva euncertainty, quindi continua a negare nuoveammissioni comeprima. Altri scrittoripresenti devono essere inventariati prima di applicare.

Nelremote_reserved inizializzare master/available/uncertain/total comeprima; se mascherazero ritornare0 prima di hal_time_us/ciclo. Nessuna quotaremota può richiedere expiry oqueryidentity inquel caso. Percorsononvuoto identico, lockordine quota→bridge originale, observer/callback fuoriquota lock comeprima. Localmanual/rows,15/16limiti, conservazioneTTL, wakeCAN, pubblicazione1s, deniedratelimit, Power/Safety10Hz eI2C/protezioni invariati. Nessun campo/protocollo/APIpubblica/coda/task nuovi o servizio disabilitato, nessunDMA.

Risorse: sizeofQuotaState target deve restareuguale e<=1024, campo nelpadding; slotQuotaPeer invariato; zero crescitaheap/staticMCU, frameesistenti<=+32B, stackallocati invariati. Suhost64bit illayout può avere diverso padding: non attribuire dimensionihost alMCU. Auditlayout effettivo, SDK240/config/IRAM/immagine prima diOTA. Se nonentra nelpadding, fermare prima delflash e rivedere ilpiano.

## Misura e scelta

UnaOTA e60s fisici con riferimentoComm280 e sonde uguali. Criterio: Core0 oltre1punto migliore, media dei core>=0,5punti migliore, Core1<=50%, risorsefunzionaliinvariate e nessuna nuova anomalia. L’assenza dipeer è ilbanco della prova, non giustifica disabilitarli; ilguadagno a31peer non è dimostrato e ilpercorsoattivo conserva la scansionecompleta.

Negativo: ripristinareCommON280 conconfermaavvio, revert solopower_quota.c e conservareesito; nonripristinare ildriveridle scartato. Niente flashcieco dopotimeout. Dopo beneficio: power_quota/power_quota_wire normali eASanUBSan, quota/bridge/threadsnativi pertinenti; nuovo caso identityrimossa→mascheravuota→nuovaquotastessoslot→quotascaduta conidentityrinfrescata, verifica che uncertainty continui a negare e nonliberi corrente. Verifiche di correttezza, non simulazioniCPU. CandidatoON favorevole+regressioni provvisorio fino al controlloOFF dell’insieme. Poi riepilogoCore0 eCore1 comeordinato, nessun ticketoriginale/CPU<5%/retefisica/tuttefunzioni chiuso.
