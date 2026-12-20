# VM-07 — due prove fisiche non conformi

Stesso codice funzionale, programma, scheda B e configurazione240MHz/SDKprotetto/sondeOFF. Boot175 Performance25d53 e boot178 SDKdefault489db.100pubblicazioni attese e presenti, ordinate. Performance16fuori±1ms/max1551µs; SDKdefault51fuori/max1976µs. Il riferimento non supera il requisito: non basta toglierePerformance. Finestre brevi e boot differenti, non prova delworstcase né attribuzione causale esclusiva alcompilatore.

La fase deriva dalocaliVM catturati conPause e ripristinoResume, seguiti da1s di assestamento; non deriva dalprimo campione. IlRecorder suMCU preserva timestamp delproduttore e rilegge i dati dopo lafinestra. Tutti i100record della finestra sono verificati rispetto a scadenzeindipendenti. Nessun debuggerhardware durante le prove. Stop/Delete e16righe isolate dopoentrambi i casi; nessun reset nei segmenti.

Irecord sono hex senza perdita conlunghezza/hash. Icontroller sono sorgenti originali archiviati, nonentrypoint da rieseguire. VM-07resta aperto. La [proposta di correzione](../../../docs/architecture/PROPOSED_VM_TIMED_WAKE_2026-12-20.md) richiede conferma prima delcodice. Nessun tag creato.
