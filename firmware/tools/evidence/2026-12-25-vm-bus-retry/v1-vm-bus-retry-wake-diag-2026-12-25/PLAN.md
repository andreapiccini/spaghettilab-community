# R3: osservatore temporaneo leggero del risveglio

Diagnostica sola,nessun cambio scheduling/SDK/priorità/funzionalità. R3dettagliato0364:media244,883µs/max625,nessunover+1ms,perworst524µsripresaIRQpuntuale;389µs nella pubSyscall,nessun lungoHALlockcorrelato. La strumentazione altera ilcarico e nonriproduce ilpicco normale1407:non dichiararecausa risolta.

Usare DEADLINE_TRACE base senza sonde dei mutex,SysContext,CriticalWindow,Row oPublishCost. Alle sole scadenze giàosservate registra taskattivo inIRQ e ilnomeSDK massimo16B, letto subito dalTCBcorrente(nonpuntatori ataskritirati). IlgetterSDKpcTaskGetName è verificato localmente: lookupTCB/assert/returnnome,nessun lock/heap/callback. Gptimer cacheSafe restaOFF comeSDKcorrente:noncambiarlo. Nonaggiungere funzioneutente nell'ISR.

Datiaggiuntivi privati atomici20B+record36B=56B;budgetcomplessivo512Bdiagnostici. Nessun formato/APIpubblicoo nuovo task/coda. Recordmassimo correlato ascadenza/IRQ;IRQcoerente verificato prima/poi,altrimentinomeinvalidato. NienteassertCPUcostesclusivo. Stessotest60s con3scritture/due radioREADY. SoloStop/Delete/radioOFF poi dumpnamed fields;JTAGdopo finestra eOTAordinaria pulita dopo.

Quattrofilesorgente saranno ripristinati byte-per-byte dopo congelamento artefatti. La sonda nonècodicedapromuovere. Produrreconclusione solo dalcampionemisurato e non mutarealtrepriorità(la cui eventualecorrezione sarebbe unnuovo piano).
