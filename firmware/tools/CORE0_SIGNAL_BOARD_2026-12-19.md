# Core 0: percorso segnali a coda vuota —19 dicembre2026

**Screening fisico60s favorevole: Core0 62,1897→58,8423%, −3,3474punti.** Core1 38,0724→37,2966%. Candidato mantenuto nella sessione di banco, diagnosticaON. GiroCAN1ms e scadenze invariati. [Piano e approvazione](../docs/architecture/PROPOSED_CORE0_SIGNAL_EMPTY_2026-12-19.md).

## Banco e misura

StessaB/UID30962499065124, solaUSB, senza matrice, programmaEMPTY/Idle,16righe isolate. CPU240MHz eSDKconfig byte-identico, osservatoreCPUON/CANOFF. Riferimento riusato dal precedente screeningON9db31c9a/sourcef7a2bab; nessun nuovo caricamento del riferimento. [Confronto](evidence/2026-12-19-core0-signal/comparison.json).

| Misura | Riferimento60s | Candidato60s |
|---|---:|---:|
| Core0 occupato |62,1897%|58,8423%|
| Core1 occupato |38,0724%|37,2966%|
| TaskCANapp, capacità di un core |37,7379%|33,9983%|

Candidato60,041s e31Status;28finestre percore/59,073s. Boot_count68 prima/dopo, archivioHAL_EMPTY invariato, righe isolate senza errori, nessuna issue diagnostica o errorePower nel segmento. CPUcomplessivaStatus media48,3871% (48–49%): non è la percentuale del soloCore0. Segnale RAM del peggiore heap94,973564%, invariato; non sono byte liberi misurati. Nessun minuto senzaFlow aggiunto. I tempi per task possono includere ISR e altre attribuzioni del kernel; non chiamare il guadagno tempo puro della singola funzione né isolare causalmente la variazioneCore1. [Manifest](evidence/2026-12-19-core0-signal/profile-manifest.json).

## Comportamento e costo

Source72c0e9b, solo `middleware/can_bridge/signals.c`. Dopo la revoca/mapping originale, un predicato sotto signals.lock controlla la presenza di campioni o drop. Se entrambi assenti evita il percorso clock/ora/selezione/invio senza lavoro. Se almeno uno è presente, percorso originale integro. Nessun contatore persistente o lettura non protetta, nessun lock annidato, nessun prelievo dalla coda prima di verificare il clock.

Sono mantenuti32slot, budget8, priorità, eviction, rate limit, campioni immutabili generation-tagged, timestamp, guardie e scadenze. Drop presenti impediscono il ritorno anticipato: la segnalazione differita resta attiva anche se la coda si è svuotata. Un enqueue successivo al punto di osservazione vuoto viene servito dal giro successivo; il servizioCAN1ms resta invariato. La proposta non equivale a spegnereCAN quando inattiva.

A traffico attivo si aggiunge una breve acquisizione del mutex e una ricerca della presenza di lavoro. Lo screening vuoto non qualifica il costo a pieno carico né garantisce un beneficio nelle condizioni sature: mantenere questo compromesso esplicito e verificare la rete al consolidamento.

RAMstatica nuova0B e frame can_signals_round208→208B: nessun aumento di stack, heap o code. Nessun cambioSDK, task/core/priorità, formato, persistenza o pinout. Boardbuild, immagine eISRIRAM superati. [Audit](evidence/2026-12-19-core0-signal/build-audit.json).

## Immagine e procedura snella

Installato diagnosticoON SHA256 **3f28a7745fb368d45d502ff35e08b29008674f79aac93423de28ba885a49cee1**,1443344B. Un caricamento118,390s inclusa finalizzazione, con controlli e timeoutOTA esistenti. Connessione mantenuta attraversoOTA e misura; riscaldamento/handshake separati dal minuto. Conferma di avvio osservata, nessun nuovo backup/readback completo o secondo flashOFF. **ReadbackSDK e journal rinviati al checkpoint finale**: non attribuire un nuovo slot/seq o un’immagine esatta riletta fisicamente. [Trasferimento](evidence/2026-12-19-core0-signal/upload.json), [stato banco](evidence/2026-12-19-core0-signal/bench-state.json).

DiagnosticaON soltanto nella sessione di ottimizzazione; defaultdelprogettoOFF e disattivazione alla fine. RiferimentoON9db31c9a e vecchioOFF164bb209 disponibili per recupero. Nessun processoUSB di prova rimasto attivo. Backup privati precedenti conservati localmente, non pubblicati.

## Verifiche mirate dopo il beneficio

can_bridge33casi ecan_clock_network40casi, tutti superati normalmente e conASan/UBSan:73perconfigurazione. Passata anche la prova concorrente can_threads sanitizzata. Totale circa19,17s inclusa compilazione. [Comandi ed esiti](evidence/2026-12-19-core0-signal/checks.json).

Nuovo caso funzionale `test_signal_loss_report_survives_empty_queue_after_throttle`: due overflow attraverso il publisher pubblico, svuotamento dei campioni, prima segnalazione emessa e seconda differita dal rate limit. Dopo la scadenza, a coda ormai vuota, la seconda perdita deve ancora essere segnalata. Il test protegge il fallback perdrop; non misura CPU e non sostituisce un collaudoCAN fisico. Gli altri casi coprono mapping/remapping, priorità/eviction, clock non pronto e invalidazione di vecchie epoche; il test concorrente verifica publisher e servizio nei contesti reali dell’host.

## Limiti

Screening su singola scheda e senza applicativo, con riferimento storico dello stesso banco. Non certifica soak, worst case, tutti i servizi o precisione/rete multi-scheda. Questi e il recuperoUSB/resetSDK/hotplug restano aperti, così come nuovaCI e consolidamento completo. Non è stato applicato alcun fixSDK. Nessun criterio originale chiuso; CPU<5% resta non soddisfatto. L’obiettivo operativoCore0 sotto50% non è ancora raggiunto.
