# Scansione impostazioni: variante scartata —19 dicembre2026

Sourcee6e72fc, pianoAUTO_CORE0_SETTINGS_SCAN. Raggruppate le verifiche di19flagdirty con pubblicazioni sempre fuori cache_lock. Statica0B e frame48B invariato; SDKconfig byte-identico, immagine eISR superati.

Screening fisico60,047s suB/UID30962499065124, USB sola, EMPTY/Idle/nopeer, CPU240MHz eCPUobserverON/CANOFF. Core0 56,7812→57,5765%, Core1 37,4942→38,0734%: peggioramento, non mantenuta. TaskComm14,0600%, CANapp33,3758%: un lieve calo locale non attesta un beneficio complessivo né isola la causa dell’aumentoCAN. Nessuna issue/errorePower nel segmento, boot_count79→79, archivio invariato e righe isolate.

Ripristinato il riferimentoON0aa08206 medianteOTA protetta, conferma di avvio osservata; controprova60,027s senza nuovo caricamento: Core0 **56,7537%**, Core1 **37,5886%**, boot_count81 stabile. Conferma il riferimento e lo scarto. Revert del solo settings.c; non eseguiti nuovi test host della variante scartata, né la prova fisica di scrittura del nome prevista soltanto dopo beneficioCPU. Nessuna impostazione è stata modificata da quel controllo.

CandidateON24c7f5ca01ab921786275018e120ac2df24e7295a13b2e22681b19ba30cd93bf,1443360B; non installato al termine. Runtime mantenuto d02116b, immagineON0aa08206dd85c4244760b82a75cd7f502d35fdba2a14e27870c3f2b9e2a5769e. ReadbackSDK/journal rinviati, nessun nuovo slot/seq attestato. [Evidenze](evidence/2026-12-19-core0-settings-rejected/comparison.json), [ripristino](evidence/2026-12-19-core0-settings-rejected/bench-state.json), [controprova](evidence/2026-12-19-core0-settings-rejected/baseline-manifest.json). DiagnosticaON nella sessione eOFF alla fine; nessun ticket chiuso o qualifica di rete/carico pieno.
