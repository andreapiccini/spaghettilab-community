# Diagnosi picchi timer R19

Autorizzazione utente: attribuire e correggere il picco senza peggiorare funzioni né allargare soglie; prove brevi reali. Primo passo classificato diagnostica esistente: nessuna nuova API, sincronizzazione, task, politica o strumentazione implementata. Profilo R19 invariato, sole sonde preesistenti DEADLINE_TRACE/SYSCALL_CONTEXT/CRITICAL_WINDOW/ROW_LOCK/RADIO_START_REASON. Nessuna ablation, CPU profiler o codice radio di sviluppo.

Confronto: stesso bytecode60s, stesso compute concorrente e due radioREADY. Conservare firmware normale e risultati separati: una misura strumentata attribuisce la causa ma non sostituisce le prestazioni R19. Dump limitato delle sole sonde esistenti dopo Stop/Delete/radioOFF; niente payload utente o chiavi. Se si usa JTAG fuori finestra, ripristinare normaleR19 via OTA e avvio pulito prima di qualifiche successive, perché il debugger disabilita watchdog. Nessuna mutazione di contatori privati.

Ipotesi: contesaRowManager già osservata suR16; arresto flash/cache; latenzaISR/SDK. Massimi diversi devono essere correlati per scadenza, non sommati a caso. Nessuna causalità assegnata dal solo picco medio o da una singola coincidenza.

Un intervento che modifica sincronizzazione/proprietà/priorità/API richiederà piano concreto e conferma esplicita ai sensi di AGENTS.md prima del codice. Ripristino: artefatto normale congelato e76c50f7. Nessun erase/eFuse/tag/push.
