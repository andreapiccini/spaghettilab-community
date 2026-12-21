# Revisione del percorso worker4KiB

Decisione DEC-RUNTIME-R2-WORKER-STACK-4K approvata21dicembre2026.
Il worker esegue soltanto context_task → runtime_services_round: heartbeat
atomico (hal_time_us/esp_timer_get_time), notifica iniziale, attesa richiesta,
preparazione riepilogo su2buffer statici e invio completamento/notifica Runtime.
Nessun puntatoreVM, callback utente, formatter, driver periferico o allocazione
periodica. Copie su stack a dimensione fissa; nessuna ricorsione o VLA. Anche
queue-full mantiene il descrittore privato e cede il processore senza ricorsione.

Il frame compilato runtime_services_round è96B, ma non è una prova dello stack
complessivo: i percorsi profondi comprendono hal_queue_receive/xQueueReceive,
hal_queue_send/xQueueGenericSend e notifica SDK e possono subire interrupt.
I frame approvati sono controllati da resource-audit.json; nessun limite stack
SDK è stato ridotto. La conferma richiede watermark fisico almeno2048B liberi
sul worker4096B sia dopo avvio sia dopo carico/lifecycle. Tali campioni non
qualificano servizi IO non migrati o carichi futuri.

Soli contatori aggiunti:2snapshot uint32_t all’allocazione del nuovo task per
heap interno libero/blocco massimo. Nessuna scansione periodica dello stack:
lettura della zona A5 mediante debugger solo a VMferma, fuori dalle finestre di
timing. Nessun dump RAM viene creato: il debugger restituisce soltanto il conteggio
aggregato dei byte A5 iniziali, senza trasferire il contenuto dello stack.
La differenza heap prima/dopo task/code può includere allocazioni concorrenti:
non va dichiarata attribuzione esclusiva o garanzia di worstcase.
