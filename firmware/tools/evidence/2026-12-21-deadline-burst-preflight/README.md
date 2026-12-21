# Scadenze concorrenti — Burst64 pronto, NON caricato

**Checkpoint storico superato:** dopo il ricollegamento Burst64 è stato caricato
e misurato;16 ha avuto un caricamento interrotto. Vedere il
[rapporto successivo](../2026-12-21-deadline-burst/README.md) e la
[ripresa corrente](../../RESUME_2026-12-20.md). Il testo sotto descrive solo il preflight.


DEC-DEADLINE-BURST-BUDGET-20261221 approvato esplicitamente («Approvo il piano per le scadenze concorrenti»). Implementato con flag sperimentale defaultOFF. Sette crediti locali per giroRuntime,quantum64; max448istruzioni prioritarie come prima. Ognicheckpoint può servire piùPTscaduti, una visita perPT/checkpoint, ordine per scadenza/parità equa. Stop/Pause/configurazione/debug/D85/epoch prima di ogni turno; anche con zero crediti si processano i comandi e si aggiorna la scadenza. Nessun nuovo task/coda/timer/allocazione. Wrapper singolocheckpoint64 invariato.16/8 approvati solo se64non migliora, NON provati.

## Stato hardware: accesso USB da recuperare

Sessione29terminata suHello timeout,prima diFirmwareBegin,nessun chunk inviato. **Nuova variante NON caricata o misurata**. Ultima immagine confermatadff642dd,boot224,Stop/Delete/16righe isolate dopo i test; stato attuale non interrogabile.25d53 NON ripristinata a fine sessione (ultimo ripristino intermedio boot223). Porta chiusa, nessun proprietario seriale attivo al checkpoint. Richiesto scollegamentoUSB5s/ricollegamento e risposta «fatto»:attendere,nessun retryHello/flash cieco. closure.json e upload-preflight-failed.json distinguono questi fatti da una prova fisica fallita.

## Correzione del controllo stack e build pronta

Prima immagine22fa34fc,mai inviata: il controllo per-frame era incompleto, Budget64+helper64 controcheckpoint48 =80Bdi catena aggiuntiva, oltre64Bapprovati. Audit invalidato in first-resource-invalidated.json; nessun limite ampliato. Helperprivato reso inline per avere un solo frame: finaleBudget64−checkpoint48,Runtimeframe invariato48 = **+16Btotali di catena**, entro64. Verifica e motivazione inpreflight-corrections.json. Non riusare l’immagine preliminare.

Candidato corretto **b1d98b3906ad0f173ba78d751478765b0d8742265d2d62746d702ba9df0c3554**,1426240B. Totale dati+464B rispetto25d53,testo+11000B incl512BIRAM,configSDK identica,guardiecompiler/frame/IRAM/checksum/budget passate. Feature privateentry/Scheduler,nessuna opzioneSDK modificata. Source-manifest identifica basef66139b più hash esatti; questa build non ha una nuova prova heap/stackwatermark sulla scheda. Ultime misure248Bheapnetto e13128Bwatermark riguardano il genitoredff642dd, non trasferirle come nuovo risultato.

12gruppi normali+12ASan/UBSan sulla prima versione di logica; dopo correzione inline6gruppi normali+6ASan/UBSan interessati,3nativeASan/UBSanfinali e12normali con tutti gli esperimentiOFF passati. Sei nuovi casiScheduler coprono32contesti,quote/fairness/zero-credit/noearly/no-wait,Stopanche senza crediti,Pause/config/debug,epoch che cambia fra turni. Test software e build non provano il risultatoMCU. Nessuna nuovaCI/fourSDK/periferica attestata.

## Prossima prova già autorizzata

Dopo recupero: una sola sessioneUSB persistente, verificareUID30962499065124 eIdle/16righeisolate; eventuale primo riavvio deve completare l’isolamento prima di ogni test. Validare artefatto/config/budget, poiOTAconfermata del candidato corretto.60s totali:30s singolowait_until1ms+calcolo e30s trewait_ms1/10/100+calcolo,entrambi con sonda dinamicaOFF. Stesso programma del riferimentodff642dd per ciascun caso, dichiarare boot diverso. Nessun debugger durante le finestre. Conservare anche fallimenti e perdita di lavoro utile; non promuovere o faretag da uno screening.

Fixture/controllori predisposti in capture/ con risorse relative: **non eseguirli dentro la cartella di evidenze**, scriverebbero result.json. Copiare l’intero capture/ in una nuova directory di lavoro vuota. Eseguire screen_persistent.py tramite runpy passando EXISTING_CLIENT=client nella sessione già aperta e identificata (flow_cli.Client,protobuf generati secondo FLOW_CLI.md). Non aprono un’altra porta né caricano firmware: caricano i soli programmi di banco,registrano record,Stop/Delete e ripristinano livelli. Combinazione60s predisposta ma ancora NON eseguita; i due controllori componenti derivano dalle prove dff642dd. Le protezioniUID/stato sono intenzionali,non rimuoverle per adattare un altro banco.

Se beneficio valido,VM07originale600/60s e prove concorrenti/lifecycle. Se64fallisce,confrontare16poi8 nel perimetro approvato,nuovo artefatto/manifest e regressioni pertinenti,una variante alla volta; nessuna modifica alle tolleranze. Tutti defaultOFF,nessuna adozione implicita diR1/health/righe/burst. Ultimo caso singolo passa e600passa, ma caso concorrentedff642dd è ancora fallito: vedere [rapporto completo](../2026-12-21-row-admission/README.md).

Ripristino finale25d53esatta/SDK/60s+comandi/programma10s/StopDelete,16righeisolate,livelliINFO/USBchiusa resta da fare dopo il recupero. Nessun erase/eFuse/dumpRAMNVS pubblicato,nessun main/tag o criterio originale modificato/chiuso.
