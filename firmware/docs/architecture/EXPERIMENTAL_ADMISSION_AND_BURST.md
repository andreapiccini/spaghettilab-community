# Ammissione non bloccante e scadenze concorrenti — contratti sperimentali

**Ultimo stato21dicembre — prove concluse:** Burst16 è migliore di64/8
nel concorrente, ma resta fallito (3/1000,1/200,0/50oltre+1ms). Singolo1ms e
VM07originale600 passano;nessuna garanzia generale1ms. Diagnosi:1196µs fraReady
eVM in un caso,causa interna ancora da distinguere. **Riferimento25d53 esatto
ripristinato/confermato boot237**,60s+funzionali passati,INFO/16righeisolate,
USBchiusa. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md),
[ripresa corrente](../../tools/RESUME_2026-12-20.md).
Nuova [sonda di ammissione](PROPOSED_DEADLINE_ADMISSION_TRACE_2026-12-21.md)
proposta,NONapprovata; nessun’altra politica implementata. Tutti defaultOFF,
nessuna adozione/main/tag o criterio originale chiuso. Questo stato prevale
sui checkpoint storici sotto.


Tutti i flag sotto sono defaultOFF, non adottati inmain/tag. [Ripresa corrente](../../tools/RESUME_2026-12-20.md) e [preflight](../../tools/evidence/2026-12-21-deadline-burst-preflight/README.md) descrivono lo stato reale: candidatoBurst pronto ma NON caricato,USBda recuperare,25d53NONripristinata a fine sessione. Caso singolo/VM07600passano su dff642dd; multiscadenza ancora fallita. Non dedurre una garanzia generale1ms o precisioneGPIO.

## Healthstop: una sola fonte dello stato

SBB_EXPERIMENT_HEALTH_STOP_ATOMIC rende atomica32bit l’attuale health.state, non aggiunge una cache parallela. La queryis_stopping legge quel booleano; gli scrittori continuano sotto il lock e lo stato0→1→2 èsticky fino alreset. Lo stop è pubblicato fail-closed prima del completamento della capsula, che rimane accessibile soltanto nei percorsi protetti. Heartbeat64bit,armamento,cleanup/watchdog,fault/retained ealtreAPI mantengono il lock. Init solo prima dei contesti. IlSDK mantienehardwareRMWdisabilitati; usare solo load/store allineati e verificare oggetto/ELF, non presupporre la proprietà da una macro generica.

## Righe: riepilogo derivato,query soloRuntime

SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT pubblica il medesimo risultato attuale:barrier oVPORTnonIDLE→HAL_BUSY,altrimentidetach_error. Le query generiche da altri contesti conservano il lock; soloScheduler usa row_manager_runtime_detach_status. Non autorizza letture dirette degli altri dati. Comm scrive anchevport.stage durante ilcommit: non presumere che tutti i campi siano esclusivamenteRuntime.

Nuove operazionipubblicanoBUSY prima che possano essere osservate; ogni uscita da rm.lock usa row_unlock,che pubblica sotto lock il risultato coerente. OKsolo dopo le verifiche di isolamento/commit già richieste. Ogni futuro scrittore deve mantenere questo punto di pubblicazione; non introdurre unlockdiretti, refresh periodici o cachedOK. La queryRuntime non è un’API concorrente generica: Runtime non si reentra durante le proprie transizioni; gli altri contesti usano la query protetta. Errori sticky,barriere multiple/idempotenti,recovery e prioritàBUSY/errore restano invariati. Un erroreVPORTsegue il contrattooriginale (sorgente tagliata e vport_state segnala errore), non reinterpretare detach_error.

## Burst: stesso massimo di istruzioni,distribuzione diversa

SBB_EXPERIMENT_DEADLINE_BURST_BUDGET richiedeR1. Ogni giroRuntime crea7crediti sul proprio stack, condivisi fra i sette checkpoint esistenti. scheduler_deadline_checkpoint_budget consuma un credito soltanto per un turno realmente eseguito; massimo7×64=448istruzioni prioritarie/giro, normaliD10=1000 invariati. OgniPT al massimo una volta nel singolocheckpoint; scelta per scadenza e cursore equo32contesti. Nessun polling delclock finché compare lavoro. Restano tutti i servizi e comandi nei confini sicuri; con zero crediti si processano i comandi e si aggiorna la scadenza,senzaVM.

GuardieStop/Pause/debug/configurazione/health/modalità/isolamento prima di ogni turno,epochricontrollata dopo il turno. Crediti non si accumulano né si ricreano a metà giro; unvecchio wait non sopravvive aStop/Unload/nuovaepoch. Wrapper singolo checkpoint resta64 per compatibilità; percorsoRuntime nuovo usaquantum64,solo se necessario16poi8 già approvati (SBB_DEADLINE_URGENT_INSTRUCTIONS). Non cambiare schemaISA, timer,coda o eseguireVM dall’ISR. I servizi/syscall già in corso restano non interrompibili: nessuna promessa1ms per32PTarbitrariamente pesanti.

Concentrare i crediti può ritardare la manutenzione fino a448istruzioni nello stesso punto; serve prova fisica su code/completamenti/lifecycle e requisiti originali,non un solo timestampfavorevole. Non adottare una variante che migliora ilprimo opcode ma peggiora la pubblicazione richiesta. Quantum16/8 non provati al checkpoint. Tutti defaultOFF e nessuna conferma implicita di adozione/costoCPU.

## Risorse e riproduzione

Tetto512Bdati statici rispetto25d53,heapiniziale≤4096B,frame≤+256B,testo≤24KiB. Burstaggiunge≤16Bstatici e≤64Balla catenaRuntime. Candidato corretto:b1d98b39,464Bdati totali,11000Btesto incl512BIRAM,catena+16B; NON misure di heap/watermarkMCU della nuova immagine. Prima catena+80Binvalidata,nessunflash,nessuna soglia ampliata.

FlagROWsoloRowManager/Scheduler,Burstsoloentry/Scheduler con sbb_module(DEFINES),SDKinvariato e riusato. Non fare dipendere moduli terzi dai defineprivati. Cache di banco conservano esperimentiON: usare build nuove o disattivare esplicitamente tutti i flag,con quantum64 seBurstOFF. Piani e prove collegati nella [ripresa](../../tools/RESUME_2026-12-20.md); nuovi cambi di politica,contratti o budget seguono sempreAGENTS.md.


## Esperimento Vport Comm hint — 22 dicembre, default OFF

DEC-R2-VPORT-COMM-HINT usa lo stesso publisher row_unlock, soltanto con R2 e
snapshot righe abilitati. Quando selezionato, ogni rilascio del mutex deve anche
pubblicare se lo stato Vport è VP_COMMIT. Comm usa il bit soltanto per saltare
il caso vuoto, poi ricontrolla sotto mutex prima di qualsiasi persistenza.
Nessun campo RowManager letto senza lock e nessuna nuova autorità. Nuovi
scrittori dello stato Vport devono rispettare entrambi i publisher; non sostituire
row_unlock con hal_unlock diretto. Inizializzazione prima dei contesti, percorso
NVS/errore/annullamento e frequenza Comm invariati. Piano e limiti in
[PROPOSED_R2_VPORT_COMM_HINT_2026-12-22.md](PROPOSED_R2_VPORT_COMM_HINT_2026-12-22.md).
Non è ancora una modifica adottata o una prova fisica di precisione.
