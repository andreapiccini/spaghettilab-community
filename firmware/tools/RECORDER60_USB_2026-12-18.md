# Recorder fisico:60secondi e tre segnali

Sulla baseline0.0.0/SHA343f6ff3,con solaUSB e nessuna uscita attiva,registrati e scaricati **1792record**:600valori consecutivi del contatore a100ms,596valori di tensione interna e596di corrente interna. Osservazione reale oltre60s; intervallo fra primo eultimo record59,975798s. Timestamp crescenti per ciascun segnale e valori interni finiti; pacchetti scaricati con sequenza/finale validati dal client. [Riepilogo](evidence/2026-12-18-recorder60-usb/summary.json),[trace completo ricostruibile](evidence/2026-12-18-recorder60-usb/trace.json).

Il contatore usa lo stesso pacchetto senza contesto infinito già verificato,SHA307d108567335c764f2aeddadaabd3922733c1a787f3c4513876ceb06e9b4712. Sono tre segnali reali pubblicati sulla scheda; non è una prova di precisione elettrica dei sensori. Per l'ordine si verifica la sequenza di ogni segnale,come nel test concorrente del recorder; non si assume un ordine globale dei callback provenienti da core diversi. La trace conserva timestamp,eventi e bit esatti delle misure,senza chiavi o flash della scheda.

La registrazione positiva non implica streamingFlow completo né risolve le deadline:rispetto alla fase ricostruita daPause/fence/snapshotPC36,ritardi424..2634µs,107su600oltre1ms. **Il limite±1ms resta non superato.** I salti dello stream non provano salti dellaVM; il recorder mostra600contatori consecutivi.

Stop del recorder,Stop/Delete del programma e cleanup completati:programmaEMPTY,righe libere,archivio515invariato. Nessuna patch firmware/SDK,priorità,periodo,stack o capacità modificati; nessun debuggerCPU o API del firmware chiamata daGDB. Il debug applicativoPause/lettura variabili è un comandoFlow già esistente.

T17 ora contiene un minuto reale con tre segnali,oltre alle precedenti prove10s. Restano da verificare overflow/wrap,interruzioni/disconnessioni/crash,leak e carico massimo:nessun ticket intero o criterio originale viene chiuso per deduzione. La correzioneSDK del watchdog resta una proposta separata in attesa di conferma; questa prova indipendente non la approva.
