# Ipotesi ritirata, nessun flash

L’ipotesi che hal_deadline_active ignorasse pending è smentita dal backendESP,
che restituisce active||hal_deadline_pending. Il timerISR e Runtime sono sullo
stesso core. La variante always-poll non viene qualificata o caricata come
correzione dimostrata; il cambiamento è stato ritirato dal sorgente.
La lettura diagnostica da sola non identifica la causa dei715µs prima diReady.
