# Timer R19: diagnosi del picco e ripristino

**Problema non ancora risolto. Nessuna correzione promossa.** Due ottimizzazioni locali non hanno migliorato le misure e sono state scartate. Il nuovo [piano VM/bus](../docs/architecture/PROPOSED_VM_BUS_RETRY_2026-12-25.md) è pronto ma non implementato: richiede conferma esplicita per i nuovi contratti HAL/bus e la diversa sospensione della syscall. Questo stato prevale sui NEXT precedenti per il timing; non modifica le altre qualifiche dello stesso R19.

## Che cosa ritarda

Nella misura diagnostica più precisa, sulla stessa scadenza del peggior campione:

| Passaggio | Osservato |
| --- | ---: |
| Interrupt rispetto alla scadenza | −13 µs (nessuna esecuzione utente anticipata) |
| IRQ → VM pronta | 2.084 µs |
| VM pronta → ripresa | 23 µs |
| Tentativo immediato di ottenere il mutex bus | Fallito in 2 µs |
| Attesa successiva dentro la chiamata bloccante | 1.816 µs trascorsi |

Il controllo qualità System sul **Core 0** era osservato come detentore del mutex all'inizio dell'attesa. Il protothread concorrente sul **Core 1** era in `publish_at`; mentre la sua chiamata blocca il task VM, il programma col timer scaduto non avanza. Questo identifica un meccanismo reale di ritardo, non un errore del conteggio del timer.

Il rilascio del medesimo detentore non è stato correlato (flags11): non attribuire tutti i1.816µs al solo codice System o alla sola CPU. Il tempo include scheduling/IRQ. Il campione è strumentato: extra2.094µs fino alla ripresa VM e2.232µs fino alla misura utente. **Questi valori non sono le prestazioni del firmware normale**, né provano la causa esatta del singolo picco normale1.331µs della campagna precedente.

[Traccia completa](evidence/2026-12-25-r19-timer-diagnosis/v1-r19-mutex-split-witness-2026-12-25/timer-and-trace/trace-analysis.json) e [tempi separati](evidence/2026-12-25-r19-timer-diagnosis/v1-r19-mutex-split-witness-2026-12-25/timer-and-trace/split-analysis.json). La sonda finale scrive solo da Runtime; conserva8record più massimo,18eventi registrati/10sovrascritture dichiarate. Il massimo preservato corrisponde alla stessa scadenza. La prima sonda di acquisizione non limitava esplicitamente lo scrittore a Runtime: conservata con quel limite, superata per attribuzione dalla sonda divisa.

## Confronti fisici senza sonde, 60 secondi

Stesso bytecode originale: attese1ms con target assoluto per chiamata, calcolo concorrente, due radio pronte. Nessun JTAG nella finestra. Zero anticipi in tutte le prove.

| Variante | Attese | Extra medio | Extra massimo | Extra oltre1ms |
| --- | ---: | ---: | ---: | ---: |
| R19, controllo precedente | 29.121 | 40,530 µs | 768 µs | 0 |
| R19, tre scritture precedenti | 29.127 | 40,938 µs | 1.331 µs | 1 |
| R19, riferimento normale fresco | 29.030 | 41,397 µs | 813 µs | 0 |
| Guardia locale: niente notifica qualità vuota | 28.453 | 50,819 µs | 870 µs | 0 |
| Stessa guardia, tre scritture | 28.439 | 51,165 µs | 1.362 µs | 1 |
| Algoritmo qualità esistente su topic dichiarati | 28.860 | 43,897 µs | 1.172 µs | 1 |

La guardia locale non aggiungeva RAM/stack e l'algoritmo esistente non aggiunge stato. Entrambi esclusi: nessun beneficio verificato. Il flag qualità resta OFF, così come l'indice separato delle sottoscrizioni(+1024B), mai attivato in questa campagna. Le vecchie prove negative R18 restano valide per le loro immagini. Non avviare qualifiche lunghe su questi candidati scartati.

Un extra1.331µs significa2,331ms totali per1ms richiesto, non1,331ms totali. Le medie si riferiscono al tempo extra della singola attesa e non garantiscono un worst-case. Il requisito sui picchi resta aperto, nessuna tolleranza allargata.

## Ripristino e continuazione

Consegnato di nuovo il normale R19, BIN SHA256 `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501`, tramite OTA ordinaria con conferma SDK e guardia10s. Boot **522**, crash0, archivio invariato, Idle/nessun programma, slotFF,16righe libere/isolate, radioOFF. Livelli log INFO originali. Tutte le modifiche diagnostiche temporanee e la guardia locale sono state ripristinate; nessuna modifica funzionale sorgente trattenuta. [Stato finale](evidence/2026-12-25-r19-timer-diagnosis/FINAL_STATE.json).

JTAG è stato usato solo dopo Stop/Delete/radioOFF per leggere le sonde nominate. I debugger disabilitano watchdog: dopo ogni dump una OTA ordinaria/avvio pulito ha preceduto le nuove finestre normali. Nessun JTAG dopo l'ultimo ripristino. Owner125 chiuso, relativa caffeinate rilasciata; nessun dispositivo estraneo toccato e nessuna sospensione del Mac richiesta in questa sessione.

**CacheSDK mutabile da non caricare:** `work/v1-single-board-final-2026-12-25/sdk-work` contiene il candidato272ff2 con BUS_QUALITY_SCAN_INDEX=ON, scartato. Per riprendere usare il normale congelato sopra, oppure riconfigurare esplicitamente `v1-candidate` e ricompilare. Non attribuire al risultato di una nuova build le prove dell'immagine e76 senza verifiche pertinenti.

Passo proposto: [DEC-VM-BUS-RETRY](../docs/architecture/PROPOSED_VM_BUS_RETRY_2026-12-25.md). Se il mutex è occupato, la pubblicazione VM conserva istruzione/argomenti e cede il turno; nessun messaggio perso o successo comunicato prima della pubblicazione. Verificare anche la perdita di eredità di priorità nel tentativo non bloccante, fairness, debug e cancellazioni. Non introduce automaticamente una coda asincrona né autorizza a rimuovere servizi. È un piano da approvare, non un risultato dimostrato.

[AGENTS.md](../AGENTS.md) richiede: «Riprendi solo dopo conferma esplicita dell'utente a quel piano» per API/contratti/scheduling. Il generico invito a continuare da soli non autorizza quel nuovo contratto. Fino alla conferma non implementarlo; ripristino, prove compatibili e documentazione sono completati. Nessun nuovo push/tag/release e nessuna chiusura indistinta dei106ticket/256criteri.

## Tracciabilità

[Manifest](evidence/2026-12-25-r19-timer-diagnosis/MANIFEST.json): immagini/configurazioni, sorgenti delle sole sonde temporanee, risultati originari e hash delle copie normalizzate. Originali locali sotto `work/v1-r19-*2026-12-25`. Credenziali, chiavi, nome originale e seriali grezzi esclusi. Le sonde alterano sensibilmente la media(298–376µs), perciò servono per attribuzione, non per confrontare CPU libera o prestazioni del normale. Nessuna regressione funzionale viene dichiarata passata su un candidato scartato.
