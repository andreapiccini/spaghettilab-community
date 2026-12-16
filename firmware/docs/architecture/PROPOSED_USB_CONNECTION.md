# Proposta DEC-USB-LINK-20261216 — transizioni del collegamento nativo

**APPROVATA il16 dicembre2026; implementata e verificata nel perimetro USB-only.**
Conferma esplicita: «si approvo il piano se necessario al funzionamento della scheda, continua». Approvato soltanto il filtro30ms del piano, nessun cambio a SDK, watchdog, Safety, priorità, stack o capacità.

## Problema e contratti interessati

Il candidato240MHz supera software/build ma fallisce la sessione600s dopo256s.
Una riproduzione diagnostica distinta intercetta l’evento USB_DISCONNECTED dalla
HAL, mentre il monitor SDK è già tornato connected=true; l’ultimo RX è vecchio
di circa0.83s, non3s. [Prove e limiti](../../tools/CPU240_2026-12-16.md).
Non è dimostrata la causa fisica/host dell’assenza di SOF. I240MHz non vengono
promossi a main per questo esito.

HAL-08, COM-05, CTX-01 e criteri comuni di collegamento/Safety; D47 link Flow3s,
D79 isolamento SDK, D83 contesti/priorità. Riferimenti originali immutati:
reference/12_backlog/backlog_e1_hal_bsp.md, backlog_e4_canale_caricatore.md e
capitoli relativi a contesti, interfacce HAL, verifica e fatto. Consultare
REFERENCE_INDEX.md per i nomi originali. Modificare la latenza di riconoscimento
del distacco è impatto architetturale, anche se confinato in una HAL.

## Piano approvato, perimetro invariato

1. Nel solo worker USB esistente, mantenere la lettura e l’inoltro dati e le
   scelte di task/core/priorità/stack/buffer attuali. Non modificare ESP-IDF.
2. Confermare la transizione connected→disconnected solo se il monitor SDK
   resta continuamente false per **30ms monotoni**; la prima lettura false
   apre una candidatura privata, una true la annulla. Non contare semplicemente
   tre giri, perché con dati disponibili il worker può girare più velocemente.
   Solo alla conferma inviare l’evento esistente una volta. La latenza reale
   include l’attesa di lettura10ms e il ritardo di scheduling, non è un limite
   hard di40ms. Nessuna nuova API/evento/coda/task né allocazione dinamica.
3. Se è stato emesso un vero disconnected, una successiva lettura true emette
   il connected esistente. Nessun Hello automatico; dopo distacco confermato il
   client deve ristabilire esplicitamente la sessione come oggi. I dati ricevuti
   non vengono usati da soli come prova di connessione, perché possono essere
   residui nel buffer dopo un distacco.
4. Non modificare il timeout Flow3s, la rimozione della sessione su evento
   confermato, la supervisione o la catena Alert/isolamento elettrico. La nuova
   finestra30ms ritarda comunque il riconoscimento applicativo del distacco:
   è il rischio/compromesso da approvare, non una garanzia di sicurezza aggiunta.

File previsti: platform/esp32s3/hal_comm_esp32s3.c ed eventuale helper privato
puro per il filtro; test del backend USB con SDK modellato, registrazione nel
relativo test.cmake; note HAL-08/COM-05, architettura e guida di ripresa. Le
modifiche CPU240 restano nel ramo di prova fino alla nuova qualificazione.
Nessun formato persistente/protocollo/versione/eFuse cambia; stesse immagini per
le due varianti matrice e capacità Flow invariate.

## Alternative

- Lasciare l’inoltro immediato attuale: conserva il contratto ma non risolve la
  continuità osservata.
- Riconnettere automaticamente con Hello: nasconderebbe la perdita e non è il
  collaudo richiesto; non proposto.
- Patch al monitor SOF nell’SDK: amplia la superficie mantenuta e non è inclusa.
- Ottimizzare il carico CPU0: problema distinto, con profilo e piano propri;
  nessun aumento di priorità o watchdog autorizzato qui.

## Verifiche e ripristino

Modello di backend: avvio collegato/scollegato, false breve poi true, false
continuo oltre30ms, letture immediate senza avanzamento temporale, eventi
esattamente una volta, riconnessione, dati e ordine degli eventi, coda piena,
wrap/inizializzazione dei tempi. Nessuna soppressione di un vero distacco
continuo. Suite normali/sanitizzate/native e quattro profili SDK; IRAM e immagine.

Sulla scheda: nuovo600s senza debugger/un solo Hello/nessun auto-recovery,
black-box stabile, dati e Info senza matrice; poi ExitSafe esistente solo dopo
stabilità, righe isolate e60s senza Flow. Provare anche un distacco reale e
ricollegamento con intervento dell’operatore, verificando eventi/sessione e
stato sicuro; i test elettrici e gli strumenti mancanti restano aperti.
Ripetere CPU/heap/stack e segnalare CTX-01/2 se il carico non è sotto5%.

Se30ms non basta o occorre cambiare altro, fermarsi prima di estendere la
finestra o modificare scheduling. Rollback: rimuovere soltanto il filtro,
ricostruire in directory separata; nessuna migrazione. Conservare usb_echo160MHz
verificata per recupero, senza NVS/calibrazione/partizioni/OTA-data/eFuse.

## Esito successivo

[Report e prove](../../tools/USB_LINK_2026-12-16.md):150/150 normali/sanitizzati,38/38 nativi in entrambi, quattro SDK e CI150/38/1;600s senza interruzioni/un solo Hello, ExitSafe,60s senza Flow,10KiB e avvio dopo ciclo fisico superati. Il ciclo soloUSB spegne la scheda e non prova l’evento di distacco con alimentazione esterna. CPU0 idle circa0.69%, carico70–76%: CTX-01/2 e prove sotto carico restano aperti. Resta obbligatorio fermarsi prima di altri budget/tempi.
