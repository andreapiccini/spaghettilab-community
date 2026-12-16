# Banco concorrente PC — 17 dicembre2026

Classificazione: manutenzione delle fixture, usando il contratto SIM esistente sim_set_clock_divisor(1..16); nessuna modifica architetturale, API nuova o modifica al firmware target. Il piano OTA approvato e i suoi gate restano invariati. Nessun verde fisico dedotto dai test PC.

## Guasti conservati e diagnosi

Sorgente9fc096f: SIM152/152 e sanitizzata152/152 passate; native38/38 normali, sanitizzate37/38 (can_tunnel_threads), ripetizione identica37/38 con altro caso fallito (can_capture_i2c_missing_analog_threads). Il registro mostra Safety PWR_READING_FAILED0x0301 con età3584us e3149us oltre la soglia3ms. CI49922823248 tentativo1: SIM152/152, board e tre casi immagine passati; native34/38, età3191–4166us nei casi I2C e intervento Safety anche in capture_threads. Tentativo2 avviato con criteri identici; esito da registrare. Non continuare a ritentare fino al verde.

Confronto isolato col codice precedente a2025df, senza il worker: stesso compilatore CLT21, SDK macOS26.5, ASan/UBSan e stessi criteri. Dei cinque gruppi scelti fallisce can_tunnel_threads: età3299us, massimo sonno del motore2422us. Gli altri quattro passano. Il guasto è riproducibile anche senza il worker; questo non dimostra l’origine esclusiva di tutti i fallimenti. Sono prove di scheduling PC, non misure dei tempi ESP.

## Adeguamento limitato al banco

Solo test/can_tunnel e test/capture_flow: scegliere16, già accettato dall’API, anziché4 o1. Non cambiare API, limiti1..16, default1 o backend SIM. Il peer CAN conserva gli stessi intervalli in tempo firmware: i suoi ritardi host vengono moltiplicati per16/4. La fixture USB usa sim_advance_us per conservare gli stimoli GPIO20ms/5ms e le altre attese in tempo firmware. Controllo esplicito del rapporto wall/firmware nei timer e nelle code, errore per0/17, rifiuto dopo creazione risorse e reset al default restano verificati.

Timeout esterni CTest riscalati solo in tempo del PC: CAN100→400s, fault45→180s, capture10→160s. Limite del solo job SIM CI30→45min per ospitare il banco più lento, stessi runner/job e nessun servizio a pagamento introdotto. Nessuna variazione ai tempi di sicurezza3ms/1ms, watchdog, protocolli CAN/Flow, campioni, catture o timeout del firmware. Le pause Safety e i guasti I2C deliberati restano misurati sul clock firmware e devono ancora provocare l’errore atteso.

Ripetere tutti38 gruppi concorrenti normali e sanitizzati, test unitari del rapporto degli orologi, CI completa. Il codice ESP e le sue configurazioni devono restare identici; confrontare anche hash delle immagini SDK ricompilate. Se la nuova scala non elimina gli interventi estranei, fermare la qualificazione: non allargare le soglie né saltare i casi. Resta indispensabile il banco ESP senza debugger per ogni requisito fisico.
