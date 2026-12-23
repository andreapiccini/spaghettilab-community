# DEC-POWER-BOUNDED-RETRY-20261222 — piano prima delcodice

Perimetro: delegaesplicita21/22dicembre suarchitettura/timing preservandofunzioni,
richiestaRAM/CPU attuale ecollaudo delpool. Nessuna nuovaapprovazionepreventiva
richiesta perquesto esperimento documentato; nessunavariazione diSafetypermessi.
PWR-01/SAF-01/DEC-POWER-10HZ, comportamentoerrori da qualificare, non release.

## Riscontro e limiti

Poola72: duefinestre69454attese1ms,medie43,076/43,015µs,zeroanticipi/oltre+1ms,
RAMordinaria9167→29283B,PSRAM92,2395%. Andreaaccettacirca4µs inpiù per20KiB.
80RX: primotimeoutnormale,seguitoda2HAL_BUSYdurantecancellazione,poiRow2LOCKED.
81metadati mostranojobIDLE,slot255,maschere0,hardwarelibero;Safetyintervention
PWR_READING_FAILED0x0301. Non èdimostratala causa dell'errore originaleI2C.
83stessoasset su410a riproduceHAL_BUSY,ma nonSafetylock;3input-onlycold passano.
Non attribuire ilbloccoalpoolnéassolverlodallasingolaprovaOFF.

CodicePower: periodonominale100ms, pairoldmax3ms,cachemassimo150ms. Unprimo
fallimento ritenta a+100ms: il dato puòscadere primadellariprova. Questo èun
percorso conservativo esistente, nonalleggerireSafety. Migliorare la possibilità
di recupero conerrore breve senza accettare dati vecchi/invalidi o cambiare soglie.

## Modifica unica

FlagdefaultOFF SBB_EXPERIMENT_POWER_BOUNDED_RETRY. Inpower.failure(), dopoun
primoerrore diuna misura conINAgiàconfigurato, prossimo tentativo a+20ms invece
di+100ms. Soloun retryveloce;alla secondafailure statusFAILEDcomeprima ebackoff
100ms. Allaprimaletturabuona failures0ecadenza100ms ripristinate, nessuncatchup.
StartupCONFIGnonconfigurato mantiene100ms, conversionwait1000µs invariata.
Retryusalo stessobus/queue/owner;nessunreusebuffer finchépending. Nessunanuova
API/task/priority/stack/buffer/protocollo/persistenza. Tutti150ms/3ms/twofail,
errori edinterventi rimangono; dueerrori persistenti possono fararrestare prima,
nonpiùtardi. Oltre150ms continuafailclosedanchecolretryattivo.

Budget:16Bstatici massimi percontatori diagnostici failure/fastretry/lasttime
nell'esperimento; scrittisolonelpercorsoerrori,tempoletto giànecessario a next_cycle.
0heap/IRAM, nessunmessaggio aggiunto adognigiro, nessunaottimizzazioneCPUqui.
Nominale10Hzinvariato: unasolacoppiaextra pererrore isolato;errore persistente
nonproduceunloop50Hzindefinito. Nonmodificare ilFirmwareSDK néAssertion/Watchdog.

## Verifiche proporzionate e rollback

TestverocodicePower: erroreisolatopair>3ms, riperiodo20ms econtrolloa+160mscon
datofresco; flagOFFstessoregressione devefallire (negativoprivatosolotest).
Dueerrori prima150ms→FAILED; sensoreassente restaFAILED; scadenza150msimmutata;
nessunretryanticipato prima20ms; ritornonominale100ms. Safetyesistentenonignorata.
Solo gruppiPower/Safety pertinenti, noncampagnahostcompleta.

BuildSDK controlpoola72piùsoloflagRetry, contatori<=16B, IRAM7424invariata e
SDKconfigbyteuguale. Unupload,stessaprova1ms60s efixtureRXcorretta con10msfra
richieste; logpassiviSafety/PowerecronologiaStop/Delete. Statisticheerrori lette
fuoridallefinestre, se0errori nonprova fisicadelrecupero dopoerrore. Sepeggiora
timerocontrolli,rollbackesatto410aoa72secondoperimetrotest,mai una cachemutabile.
Colsensoresaldato/nonrimovibile, provaassenza reale restaaperta: testsensore
assente alPC nondiventa collaudofisico. Nonsimulareunrisultatohardware.

Ilpoolrimanesperimentale finchéquestocolloquiofunzionale/nonregressioni èchiaro.
CPUidleworker/notifiche ewatchmask restanoleve successive,separate e nonunite
adesso. Nessuna soglia/contratto cambiati perpromuovere i numeri, main/tag esclusi.

## Limite e primi esiti

Ilretrynoncopre untimeoutI2C50ms: restadato scaduto150ms eSafetypuòintervenire,
correttamente. Testaggiuntivi50ms/episodidisterrorerecupero PASS,implementazione
PowerstessahashdelfrozenSDK; nessunrebuildnecessario pertest-only.
87timer39,276595µs(max476,0early/oltre+1ms).88=10sessioni30RXtimeoutcorrecte
riuso/Stop/Delete senzaF008;89contatori3failure/3fastRetry,p.failures0,statusOK,
nessunSafetyhistory. Sièosservatorecuperorealesullascheda, nonprovala causa
delprimofallimentoe nonassenza delSensoresaldato. Slot/RMTfreeverificati.
