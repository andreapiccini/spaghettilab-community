# Timer: localizzazione del residuo nelle acquisizioni

## Risultato e limite attuale

La traccia fisica da 60 secondi localizza tutti gli otto eventi maggiori nel giro di Meter. Nessuna correzione funzionale è stata adottata: la USB ha smesso di rispondere prima del ripristino normale e della prova successiva.

Il riferimento senza sonda resta C `20fe2cc4`: 75.591 attese in due minuti, extra medio 7,490191 µs, massimo 59 µs, 2.781 oltre 10 µs. CPU aggregata 90,028% sul carico VM di banco; non è occupazione per core né misura a riposo.

## Diagnosi fisica

Sonda `742ccff3`, stesse collocazioni native del codice, nessuna acquisizione attiva e nessun traffico radio. In 60 secondi: 35.686 attese, media 8,154150 µs, massimo 62 µs, 2.593 oltre 10 µs, 150 oltre 40 µs, zero oltre 80 µs, anticipi o crash. La sonda altera il costo: questi numeri non sostituiscono quelli normali.

Tutti gli otto eventi maggiori attraversano Meter. Nell'evento da 59 µs: recorder 16,57 µs, controllo frequenza 15,67 µs, scansione stream 17,39 µs dopo scadenza; programma pronto → prima lettura circa 5,45 µs. Il callback arriva circa 64 µs prima della scadenza. Gli intervalli includono cache, interrupt e marcatori: non sono tempi CPU esclusivi né prova di mutex trattenuti. Il precedente massimo normale da 59 µs non è ricostruito retroattivamente.

La raccolta conta 99 timeline non coerenti, conservate nel rapporto; gli otto eventi maggiori hanno flag validi. Evidenze e patch diagnostica applicabile a `9e76912` in [2026-12-27-residual-phase](evidence/2026-12-27-residual-phase).

## Intervento successivo mirato

Verificare il percorso senza lavoro di Meter: recorder ha già uno stato di inattività e una richiesta pubblicata prima della coda; capture ha già un indicatore atomico di richiesta; gli stream possono avere un riepilogo attivo aggiornato da start/stop. Prima di scegliere la correzione verificare produttori, cancellazione, risposte e risvegli. Non diradare acquisizioni attive né saltare servizi. Il controllo frequenza ha già un ritorno rapido inattivo: il suo intervallo misurato non dimostra lavoro utile di 16 µs.

Una variante alla volta, un minuto fisico senza sonda, confronto di media, distribuzione, CPU e progressi compute con C. Non adottare miglioramenti solo apparenti dovuti a minore lavoro. Funzioni e soglie invariate; target tutti sotto 10 µs aperto.

## Blocco USB e ripresa obbligatoria

Dopo Stop/Delete/radio OFF e lettura della traccia congelata, il preflight Hello del ripristino normale è scaduto. Anche un nuovo Hello di sola lettura è fallito; owner154 ha chiuso la porta. Nessun byte del ripristino normale è stato caricato. Un solo tentativo di reset mirato tramite debug è fallito: `LIBUSB_ERROR_IO`, impossibile aprire il dispositivo con il seriale atteso. Nessun reset riuscito è dimostrato.

Ultima immagine confermata sulla scheda: diagnostica `742ccff3`, programma vuoto, righe libere e radio spente prima della lettura JTAG. La lettura debug modifica lo stato dei watchdog SDK: non dichiarare protezioni normali ripristinate. Servono scollegamento USB per cinque secondi e ricollegamento alla stessa porta dati, poi identificazione con nuovo owner esclusivo, ripristino esatto C `20fe2cc4`, conferma SDK e controllo finale. Nessuna prova funzionale o temporale ulteriore prima di questi passaggi.

Il sorgente locale è tornato al riferimento senza sonda; questo NON significa che il dispositivo sia stato ripristinato. Owner154 terminato, comando70 mai eseguito. Creare un nuovo owner e una nuova cartella di ripristino, preservando il fallimento precedente. Nessuna eFuse, chiave, erase, bootloader o dispositivo estraneo toccato.
