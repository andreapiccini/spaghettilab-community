# DEC-CPU-DIAGNOSTIC-20261218 — misura senza halt dei core

**APPROVATA il18 dicembre2026. R1 implementata e verificata software nel ramo sperimentale; confronto fisico completato, osservatore respinto per aumentoCPU+1,279punti oltre il limite1punto.** [Rapporto](../../tools/CPU_PROFILE_BOARD_2026-12-18.md). Nessuna ottimizzazione CPU dichiarata. R1 ripristinoOTA scaduto aEnd30s;baseline343 recuperata con selezioneSDK e verificata,senza trasformare il recupero in successoOTA.
Questa proposta è distinta dal piano SDK Idle-hook e dal piano remote-scan:
non approva nessuno dei due e non ne richiede l'implementazione per la misura.

## Problema e obiettivo

CTX-01/2 resta sotto5% aggregato; la baseline343 ha circa98,92% sul core0 e46,47%
sul core1 nella precedente diagnosi separata, circa74% aggregato senza debugger.
Nessuna nuova percentuale normale viene adottata. I2C e Safety dominano il core0.
Il codice verifica Safety dopo timer e completamenti, ma non abbiamo ancora
contato quante volte al secondo né quanti campioni nuovi siano disponibili.

La lunga raccolta con halt è fallita; al recupero è emerso archivio516,
SYS_WATCHDOG/PART_SAFETY, limite heartbeat50ms, isolamento confermato. La causa
operativa specifica non è provata. Non disabilitare o allungare quel controllo
per permettere il profiling. [Guasto e recupero](../../tools/USB_HOST_RECOVERY_2026-12-18.md).
Serve misurare mentre i core continuano a funzionare, prima di scegliere una
modifica che riduca lavoro ripetuto senza perdere protezioni.

## Perimetro proposto

Una sola variante diagnostica temporanea, con opzione SBB_DIAG_CPU_PROFILE,
predefinita OFF. Niente nuova modalità per l'utente o funzionalità Flow.
Identificare ogni immagine con commit,flag,configurazione e SHA256; non usare
il solo numero0.0.0 per distinguere le varianti.

1. Aggiungere una lettura HAL diagnostica dei contatori Idle dei due core,
   hal_cpu_profile_read(HalCpuProfileSnapshot *), con tempo della finestra e
   delta per core in microsecondi. Nessun tipo SDK nell'header portabile.
   Backend SIM e ESP. Primo campione non valido/errore esplicito, sottrazione
   modulare nel tipo contatore SDK, controllo finestra e contatori incoerenti.
   Stato di campionamento separato: non richiamare hal_cpu_load e non alterare
   i suoi previous/last_time/sampled, altrimenti si falserebbe la CPU esistente.
   In produzione OFF nessuna raccolta o log aggiuntivo; API diagnostica non
   supportata. Le API esistenti conservano contratto e comportamento.
2. Nel contesto Safety contare giri, timer, completamenti Power, altri eventi e
   timeout di coda. Contatori privati dello stesso contesto, nessun accesso da
   Comm o nuovo lock. Non saltare giri, non cambiare attese/ordine dei callback.
3. Nel modulo Power contare coppie V/I completate ed errori e osservare il
   tempo trascorso fra avvio della coppia e completamento. Nessuna modifica
   a letture, timestamp operativi, scadenze o condizioni di errore esistenti.
   I completamenti Power osservati non equivalgono a una misura del costo CPU
   del driver I2C. Le durate trascorse includono attese e preemption: chiamarle
   tempi wall-clock, non tempo CPU puro o WCET.
4. Pubblicare snapshot periodici dei contatori dal loro proprietario con i log
   esistenti; da Health/System raccogliere i due delta Idle attraverso HAL.
   Nessuna dipendenza HAL verso middleware: il backend restituisce dati, la
   pubblicazione resta sopra la HAL. Nessun puntatore a stato di un altro task.
   Finestre nominali2s, al massimo8record/s complessivi,128B/s nei log esistenti.
   Timestamp/numero finestra espliciti; se manca un record o si perdono log,
   dichiarare il segmento incompleto, senza interpolare valori inventati.
5. Aggiungere soltanto gli ID diagnostici0xF070..0xF077 al catalogo, dopo aver
   verificato assenza di collisioni. Nessun ID esistente rinumerato. Frame e
   formato16B dei log restano uguali; nessun topic, servizio o comando nuovo.
   Il decoder host conserva i record grezzi e separa profilo da prove operative.

Budget massimo256B di nuovi dati statici interni nella sola varianteON;
nessuna allocazione heap, nuovo task, cambio stack, coda o capacità dei buffer.
Misurare overhead reale, memoria e stack: il budget è un limite della proposta,
non una misura già ottenuta. Evitare timing aggiuntivo per ogni registro I2C;
il tempo della coppia usa una misura limitata del percorso Power. Nessuna
contesa nuova tra proprietari o lock per condividere i contatori caldi.

## File, requisiti e architettura interessati

- CMakeLists.txt e configurazione del profilo privato: flag OFF di default,
  senza cambiare compilatore, ottimizzazione SDK/progetto o protezioni.
- hal/system/include/hal_system.h: sola estensione HAL diagnostica leggibile.
- platform/esp32s3/hal_system_esp32s3.c e platform/sim/hal_system_sim.c:
  campionamento indipendente; codice SDK originale non modificato.
- app/entry/contexts.c e middleware/power/power.c: soli contatori proprietari.
- middleware/health_supervisor/resources.c: report profilo a frequenza limitata;
  controlli di risorse e soglie già presenti conservati.
- definitions/system.yaml e generatori esistenti: catalogo, mai edit manuale
  dei prodotti generati. Decoder/test/docs sotto tools/ e test/ pertinenti.
- Contratti HAL-03,CTX-01,HLT-01,PWR-01,LOG-01/03; D58 per buffer diagnostici,
  D59 per pressioni risorse, contesti/esecuzione e interfacce del manuale.
  Copie storiche reference/ immutate, differenza nel registro corrente.

È impatto architetturale: aggiunge un contratto HAL e diagnostica con costi
misurabili. Serve conferma esplicita PRIMA del codice, secondo AGENTS.md.
Non è autorizzata dalle approvazioni del compilatore o dal generico continua.

## Invarianti

Restano CPU240MHz,core/priorità/task,watchdog hardware1s,heartbeatSafety50ms,
Runtime500ms,Comm2s,periodoSafety1ms,freschezzaPower3ms,Flow3s e tutti gli altri
limiti attuali. Nessun ridimensionamento di stack/descrittori/RMT/recorder,
nessuna variazione di Safety, rollback, firme, storage persistente o chiavi.
Scheda soloUSB/senzaU77 resta tale; nessuna uscita o carico esterno richiesto.
Nessuna patch SDK, riordino di controlli, cache o soppressione di valutazioni.

## Verifiche e decisione successiva

1. Dopo conferma registrare perimetro e sorgente. Verifiche host di finestre,
   wrap, primo campione, record mancanti e isolamento fra osservatore e CPU
   esistente. Normale/sanitizzata e controlli modulari pertinenti.
2. Confrontare OFF/ON a configurazione identica: codice diagnostico non attivo
   in OFF, limite statico256B in ON,nessuna nuova allocazione, stack e wrapper,
   assertion/watchdog/IRAM conservati; build quattro profili SDK. DefaultOFF
   non viene presentato come binario identico bit per bit a un vecchio SHA.
3. Prima della variante MCU conservare backup privato e baseline343 recuperabile.
   OTA soltanto secondo percorso già qualificato, conferma/readback esatti;
   mai debugger con halt durante la raccolta, nessuna cancellazione globale.
4. Baseline e diagnostica:600s senza debugger più60s senzaFlow, stesso assetto,
   programma vuoto, medesime sottoscrizioni, memoria/stack/archivio verificati.
   Se c'è nuovo guasto, dato incoerente o incremento CPU medio oltre1punto
   percentuale, fermare la qualificazione diagnostica e ripristinare baseline.
   Questa soglia è solo un controllo dell'osservatore, non un nuovo requisito
   accettabile del firmware. Registrare anche i fallimenti e i limiti statistici.
5. Confrontare core0/core1, tassi di giri/completamenti/coppie V/I e durate.
   Non sostituire durate I/O a tempo CPU né medie a WCET. Il requisito CPU<5%
   e le deadline già fallite restano aperti, anche se la diagnostica funziona.
6. Ripristinare baseline e verifica normale. Proporre POI un intervento CPU
   motivato dai dati; qualunque modifica a osservazione, tempi o logiche
   richiede una nuova conferma. Nessuna riduzione CPU viene promessa dal
   semplice inserimento dei contatori.

## Alternative e ripristino

Continuare soltanto con letture Status non dà tassi o core separati. Ripetere
la lunga raccolta con halt rischia di perturbare proprio il limite50ms e non
è il metodo proposto. Ridurre frequenze/controlli o disabilitare watchdog
falserebbe i criteri e non è autorizzato.

Ripristino: immagine baseline343 già qualificata e dati persistenti conservati;
OFF ripristina il percorso operativo senza contatori. Dopo OTA confermare hash,
slot/SDKVALID, stato/righe e archivio; non cancellare l'evento516 o altri guasti.
Non promuovere ON a versione operativa permanente o spostare task/core senza
un piano distinto. Nessun codice dipendente finché l'utente non conferma.

## Conferma dell’utente

Dopo la spiegazione breve della diagnostica temporanea,l’utente risponde «si procedi». Conferma riferita a questo piano,non a SDKIdle-hook o remote-scan. Implementare soltanto il perimetro descritto;nessuna ottimizzazione operativa o rilassamento dei criteri autorizzati implicitamente.
