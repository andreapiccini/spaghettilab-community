# Diagnosi dei percorsi CPU interrotta

Il tentativo successivo al commit8476915 prevedeva600 campioni statistici per core, senza modifiche firmware. La verifica iniziale ha riletto l'immagine343, slot1/seq12/SDKVALID, e confermato60,250s con programma vuoto, Idle1, righe libere e archivio515. È una verifica preliminare, non il recupero finale.

La raccolta si è interrotta dopo203 campioni completi: il nome del task Runtime non era più valido. Il log OpenOCD registra reset software di entrambi i core prima della lettura invalida. Non attribuire automaticamente quei byte a corruzione RAM o quei reset a una causa firmware: la sessione con debugger altera l'esecuzione e la causa resta da determinare. Nessuna nuova percentuale CPU o frequenza dei risvegli viene qualificata.

Il cleanup ha tentato una normale rilettura/reset SDK, ma la porta non ha risposto. Un successivo normale reset tramite OpenOCD è fallito all'apertura USB, prima di eseguire il comando sul target. Entrambi i processi sono terminati; nessuna sessione diagnostica rimane intenzionalmente attiva. Richiesto all'utente di togliere la USB per5s e ricollegarla. **Stato successivo della scheda non ancora verificato: attendere la risposta e recuperare l'accesso prima di altre prove.** Non riprendere automaticamente il campionamento fallito.

[Manifest e hash delle evidenze private](evidence/2026-12-18-cpu-path-interrupted/summary.json). Nessuna scrittura flash, variazione di watchdog o modifica architetturale in questo tentativo. I dati precedenti rimangono distinti; nessun ticket viene chiuso.


## Analisi offline della lettura invalida

Il PC finale del core0,0x403cd9b6, è esterno ai segmenti eseguibili dell'applicazione343. Ricade nel segmento codice bootloader0x403cb700/12104B, identico byte per byte nel backup flash storico precedente alle OTA e nel binario bootloader locale (SHA256 del segmento9c0462ea0802bdf06eb36c32ca17c2d76c19660583aad269ebd350b8abe25b9d). Il bootloader locale risolve quel PC in process_segment_data. Non è stata possibile una nuova rilettura flash dopo l'interruzione: il confronto è con il backup storico, non una verifica attuale del bootloader.

La lettura a0x3fce37dc, usata come nome del task Runtime, restituisce79746520616c69676e65640a006d6f73. Gli stessi16B sono presenti esattamente a quell'indirizzo nel segmento dati bootloader del backup storico, caricato da0x3fce2820 per5360B. Il campionatore stava interpretando come TCB dell'applicazione RAM già riutilizzata dal bootloader. Questo spiega il nome invalido senza dimostrare corruzione heap dell'applicazione; non spiega il motivo del reset.

Prima di un eventuale nuovo campionamento, il controllo dell'osservatore deve rilevare reset/riavvio prima di leggere puntatori TCB e invalidare la finestra, senza tentare di proseguire durante il boot. Questa è una correzione dello strumento host, non una proposta per cambiare watchdog o startup del firmware. La raccolta rimane fallita e il recupero USB rimane da confermare.


## Protezione host verificata offline

Aggiunto il solo helper host [diagnostic_reset_fence.py](diagnostic_reset_fence.py), senza accesso USB/JTAG e senza codice eseguito sul micro. Armare il controllo dopo l'aggancio del debugger su un log completo; a entrambi i core fermi leggere prima i PC e controllare il log prima di accedere ai TCB, poi ripetere il controllo prima di accettare il campione. Gli intervalli eseguibili del bootloader devono derivare dall'ELF pertinente. Reset tardivi, PC nel bootloader, log sostituiti/troncati o messaggi incompleti invalidano l'osservazione. Il controllo non verifica da solo l'identità dell'immagine, non individua la causa del reset e non sostituisce il cleanup obbligatorio.

Verifica host: python3 -m unittest discover -s firmware/tools -p test_diagnostic_reset_fence.py -v, eseguita dalla radice community:12/12 casi passati. Il replay del log reale respinge il riavvio registrato: [esito e limiti](evidence/2026-12-18-cpu-path-interrupted/guard-replay.json). Non è un nuovo test hardware e non chiude CTX-01.

Una copia privata del campionatore è stata preparata con il controllo prima delle letture TCB e prima dell'accettazione del campione; compilazione sintattica host riuscita. Non è stata eseguita sulla scheda e non possiede una nuova attestazione preliminare di identità: serviranno recupero, verifica dell'immagine e della normale operatività prima di usarla. Non attribuire al vecchio campionatore questa protezione retroattivamente.

## CI del controllo host

Commit4fa022d: run50229112155 completato verde,153SIM/38POSIX/1demo,buildESP32 e3controlli immagine simulati. I12test del fence rimangono una verifica locale separata, non aggiunti ai153. [Manifest CI](evidence/2026-12-18-cpu-path-interrupted/ci.json). ImmagineCI9c0ba627,non flashata: non confonderla con la baseline fisica343. RecuperoUSB della diagnosi ancora da confermare; nessuna nuova attestazione fisica.

## Esito successivo della registrazione automatica

CI50235451600/sorgente0f61b16 interamenteverde:154gruppiSIM,incluso diagnostic_reset_fence(#151)con12casiPython,38POSIX/1demo/board. Download/hash/formato del nuovo binario84c99499 verificati separatamente;mai flashato. [Manifest finale](evidence/2026-12-18-observer-ci/summary.json). Questo supera la precedente attesa di qualificazioneCTest,non il fallimento della diagnosiCPU o i criteri fisici.
