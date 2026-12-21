# DEC-R2-SYSCALL-CONTEXT-TRACE-20261221 — approvato

## Problema e dati

R2 worker4KiB avvia e supera le prove funzionali pertinenti, ma non elimina tutti
i ritardi. Nel confronto60s sulcore0 rimane1/1000attese1ms oltre+1ms (max+1271µs).
Una traccia separata18s, con pacchetto diverso e osservatoreON, registra:
scadenza155621180,IRQ155621173,Ready155621895,VM155621976µs. IRQ vicino alla
scadenza (orologi/allineamento non qualificati al singoloµs),Ready+715µs,
Ready→VM81µs. FaseIRQ/VM4=Scheduler.1000recordvalidi,invalid0,canceled0.
Non attribuire questo campione al peggior caso del confrontoOFF.
Il massimo lock245µs riguarda un’altra scadenza; non dimostra la causa del caso.

L’ipotesi che hal_deadline_active ignorasse pending è smentita: il backendESP
restituisce active||pending. Variantealways-poll ritirata, mai caricata; non
presentarla come correzione o causa dimostrata. Serve distinguere il lavoro
interno allo Scheduler, in particolare l’eventuale chiamata di servizio in corso.

## Proposta minima, solo diagnostica

Aggiungere una sonda opzionale/defaultOFF per associare all’interrupt del timer
il contesto VM e la chiamata di servizio eventualmente in corso: IDprotothread,
PCvirtuale e IDservizio, validità e correlazione temporale. Nessun byte del
programma, dato utente o dump RAM. Segnare esplicitamente «fuori syscall» quando
non è in una chiamata; non inventare un’attribuzione a una syscall precedente.

Runtime pubblica ingresso/uscita soltanto attorno aSYSCALL nei percorsi normali
e debug, comprese uscite anticipate/errori. ISR legge una fotografia limitata
senza attese; se la pubblicazione è incompleta/incoerente marca invalid, senza
spin o tentativi illimitati. Latch associato al timestampIRQ/record di ripresa;
non correlare l’ultimo stato disponibile a un’interruzione differente.

Nuovo flagdiagnostico richiedeR2+deadline_trace; produzioneOFF elimina hook,
contatori e lavoroaggiuntivo. Record separato versionato, mantenendo layout e
significato attuali e il tetto160B della sonda esistente. Nessun messaggioFlow pubblico, ISA,
persistenza o slot modificato. Lettura soltanto dei risultati aggregati/ID a
VMferma dopo la prova, mai contenuti RAM né chiamate firmware dal debugger.

## Impatto e limiti

Contratto privato condiviso Interpreter/HAL/backend e relativo lettore di banco:
AGENTS.md richiede approvazione prima del codice. File: turn_loop.inc e
interpreter.c,headerHALdeadline,deadline_trace.inc e backendESP/SIM,fixture e
lettore/versione della sonda. Nessun trasferimento di servizi fra task o core.

Massimo64B statici aggiuntivi,zeroheap/task/code; frame esistenti≤+32B,
testo≤4KiB conIRAM≤256B, dentro i tettiR2 complessivi4KiBstatici/12KiBheap/
64KiBtesto/4KiBIRAM/app1536KiB. Nessuna allocazione/log/lock nell’ISR, nessuna
modifica a clock,frequenze,quantum,budgetD10,soglie/heartbeat/watchdog,stack o
buffer esistenti. Se non rientra nei limiti, fermare e proporre revisione.

## Verifiche e ripristino

- Test mirati sucorrelazione,ingresso/uscita/errori/debug e pubblicazione
  interrotta; nessun record attribuito a contesto obsoleto. Backend pthread
  deve trattare letture concorrenti senza corse sui dati; niente assunzioni
  implicite del singolocore nel backendhost.
- BuildON/OFF e audit risorse/IRAM daELF reale. OFF non cambia il comportamento
  funzionale; confrontare un minutoOFF sul dispositivo solo se serve un nuovo
  riferimento a parità di banco, senza replicare campagne600s.
- Prima traccia fisica18–30s con attese1/10/100ms+calcolo. È diagnosticaON:
  non usarla come confronto prestazionale conOFF né come prova di worstcase.
  Riportare invalidi,metadati immagine,clock,configurazione e contesto esatto.
- Stop/Delete,righeisolate,archivio e assenza riavvii. Debugger solo dopo la
  cattura; nessun dump. Ripristino25d53 esatta,confermaSDK,60s+funzionali e USBchiusa.

Accettazione: ottenere almeno un record valido correlato al lavoro in corso
vicino a una ripresa tardiva, distinguendo chiamata di servizio da altre fasi.
Se il ritardo non si riproduce o la sonda non lo identifica, esito inconclusivo;
non modificare la politica di scheduling o migrare moduli sulla base di ipotesi.
La sonda non garantisce di spiegare tutti gli outlier e non chiudeVM-07/v1.

Alternative: sonda attuale (insufficiente a distinguere operazioni della fase4),
GPIO/strumentazioneesterna (banco aggiuntivo),migrazione o variazioni di priorità
senza attribuzione (non proposta). Dopo i dati proporre separatamente la modifica
funzionale necessaria, se esce dal pianoR2 già approvato.

**Approvazione esplicita21dicembre2026:** «approvo, ma prima dimmi…»,
seguita dopo il chiarimento da «ok prosegui». Implementazione nel solo
perimetro diagnostico descritto, senza nuova modifica di scheduling.


## Esito dell’implementazione approvata

FlagdefaultOFF implementato. ON/OFFSDK e audit64Bstatici/256BIRAMallocata,
frame+16Interprete/+32callback; IRQsenzahelperatomici/lock.4gruppi ASan/UBSan,
2pthread e2OFF pertinenti passati. Due catture18s sul dispositivo:1000riprese
valide ciascuna,zero pubblicazioniIRQ incoerenti. Nei peggiori campioni il codice
è fuori da una syscall all’IRQ; timerPT0 non marcato armato in quel campione.
Ready→VM887/989µs. **Attribuzione causale inconclusiva**,nessuna correzione di
scheduling giustificata. [Prove complete](../../tools/evidence/2026-12-21-r2-syscall-context/README.md).
Riferimento25d53 esatto/SDKboot273,60s+funzionali,INFO/righeisolate,USBchiusa.
[Nuova finestra critica](PROPOSED_R2_CRITICAL_WINDOW_TRACE_2026-12-21.md) proposta
separatamente e NON implementata; richiede conferma per il nuovo contratto.
