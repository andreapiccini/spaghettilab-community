# DEC-TIMER-NOTIFY-WAITING — proposta di prova isolata

Delega timing corrente. Non implementato al momento della proposta; scegliere il riferimento dopo la misura dei4helperIRAM. Targetextra100µs/media10µs,nessuna soglia/frequenza/capacità ridotta.

Attuale: ogniIRQdeadline imposta pending1 poi xTaskNotifyFromISR anche se Runtime è già in esecuzione. In quel caso non è necessario sbloccarlo: l’interruzione cooperativa usa già pending, mentre la notifica prende comunque le protezioniSDK. Catture mostrano quasi tutti i picchi nelRuntime già attivo, nessuncambiotask nel caso maggiore. Il costo esatto della notifica non è ancora isolato: beneficio da verificare fisicamente, non promesso.

Proposta defaultOFF: SOLOl’IRQdelGPTimer(core1verificato) usa un wrapperprivatopiattaforma che notifichi se Runtime si trova nel tratto di attesa. Tutte le notifiche di completamento/I/O/comandi conservano il percorsooriginale. pending continua a essere impostato PRIMA della decisione di notifica,controllato a ogni checkpoint comeprima; nessun IRQ o scadenza eliminato. Runtime resta proprietario VM.

Handshake necessario: in hal_runtime_receive, dopo la prima verifica queue/pending e PRIMA di xTaskNotifyWait, pubblicare waiting1 e ricontrollare pending. Se è1, azzerare waiting e ritornare senza bloccare; altrimenti stessa xTaskNotifyWait(clear-onEXIT), poi waiting0 prima di elaborare il risultato. Un IRQ prima di waiting è coperto dal secondo controllo pending; uno dopo è coperto dal bitnotifica latched. Entrambi sullo stesso core1,comunque usare atomiche sequenzialmenteconsistenti per il nuovo flag; pending conserva release/acquire. Falsi positivi(notificare quando Runtime si è appena svegliato) ammessi,nessun falso negativo che permetta dormire con pending. Nessuno storeclear dell’attuale pending aggiuntivo.

File: platform/esp32s3/{hal_deadline,hal_platform_services}, headerprivato deadline_notify;CMakeflag. Nessuna API pubblica o ABI/ISA/persistenza cambiata. +4Bstatici,nessun heap/coda/task,stackmassimo32B extra. BudgetIRAMaggregato codice/letterali/padding≤8192B; includere esplicitamente nuovo wrapper,nessuna deroga al cap. Se non entra, noncaricare e scegliere un riferimento più leggero giàmisurato. SDK non modificato,assert/watchdog/clock/stack/safetyinvariati.

Prova: build/deltaSDKidentico/auditLED/exactbudget,OTAappordinaria+confermaSDK,60s stessa1msfixtureconpeer e due radioREADY. FrequenzaGPTidentica. Se utile: prove reali attesa idle,comandiStop/Start/debug/singolostep e programsession oltre ADC/digital perRAM. Nativeeventuali solo funzionali,non timing. Ripristinare riferimento se nessunbeneficio,anticipo/lostwake/starvation/crash;nonpermettereStartimplicito. Nessuna garanzia hardrealtime da un minuto.

## Riferimento e dettagli prima dell’implementazione

Helperse37b:37583attese/13,879866µs medio/121max/17oltre100/peer2583115,0anticipi/crash. Rispettoa627media13,777877/8oltre100 nonbeneficionetto,quindi helperOFF; riferimentoa627PMruntimeIRAMsolo. Nella nuova attesa marcare waiting solo se ticks>0; xTaskNotifyWait(...,0) non può dormire e resta identica per azzerare eventuali bit giàlatched. Per ticks>0 secondo controllopending dopo waiting1. Logicalstate4B,staticlayoutpuòaggiungereallineamentofinoa16B; documentare deltaesatto,nonridurrestack/bufferpercompensare. MaxIRAMnuovo128B,sempre capcomplessivo8192inclusowrapper.

Guardia primaOTA ha rilevato delta layoutIRAM0/static0 (padding giàallocato assorbe codice/dato),non un’assenza delnuovocodice. Conservato fallimento stimaIRAMpositivo. WrapperIRQ ora selezionato esplicitamente da linkerfragment invece di IRAM_ATTR,permette conteggio uniforme text/literal/fillexact con23simboli precedenti. Nessuna variazione funzione o soglia; +4Bstaticilogici verificareconNM,deltaheapcomplessivopuòessere0. Cap8192sempreinvariato.

## Esito non selezionato

62cc normale36197attese,13,441805µs medio,131max,22oltre100,peer2478585;0anticipi/oltre500/crash. A627ha13,777877/144/8oltre100/peer2534094:piccolomiglioramentomediononcompensafrequenzasforamenti eprogressopeggiori. Nessuna adozione;nuovoflagrestaOFF. HandshakeidlefunzionalepreparatomaNONeseguito,nondichiararlotestato. Prossimaprovaparteda a627senzaquestamodifica.
