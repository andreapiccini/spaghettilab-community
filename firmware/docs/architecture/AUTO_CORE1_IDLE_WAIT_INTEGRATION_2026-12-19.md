# DEC-CORE1-IDLE-WAIT-INTEGRATION-20261219 — piano antecedente al codice
**Esito:** R1 da sola scartata per assenza di beneficio ordinario; predicati e notifiche sono riutilizzati dalla R2 esplicitamente approvata. [Contratto corrente](RUNTIME_IDLE_WAIT.md), [prove R2](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md). Non riapplicare R1 da sola.


Delega CPU/RAM corrente ancora valida; utente chiede di proseguire dopo R4. CTX-01/SCH-01/02, PRG, ROW, DEV, MEAS e DBG. Impatto esplicito: Entry può attendere2ms anziché1ms **solo in inattività verificata**; nuovi contratti readonly Runtime tra Entry e proprietari dei servizi e notifiche mancanti. D83/D85, appartenenza ai contesti e proprietà invariati. Revisione normativa solo se il candidato supera scheda, regressioni e provaOFF. Non applicare10–20ms né pretendereCPU<5% in questo piano.

## Comportamento e scelta

R4 dimostra Core1 37,3032→27,3595% a banco vuoto ma il solo count=0 non basta. Mantenere scheduler_wait_us/next_wake originali. Entry considera2ms soltanto se attesa originale1000µs, shutdown assente e interpreter_count==0; ogni altra situazione conserva l'attesa originale. Non saltare alcun round o servizio, non aggiungere ritardi dopo gli eventi. Una coda non vuota restituisce subito; un evento nuovo interrompe la ricezione. Il cap non è un limite minimo imposto al giro.

Predicati readonly Runtime-only, conservativi: false per modulo non inizializzato/errori. Nessun puntatore oltre lock, cache, nuova allocazione, task o coda; lock di un modulo rilasciato prima di consultare il successivo.

| Proprietario | Condizioni minime per dichiararsi inattivo |
|---|---|
| Program manager | nessun programma/slot attivo, job/busy/ready/factory/loaded/executing; nessun pending/trial; manual_IDLE senza owned/cancel; config_IDLE |
| Registro | inventario0, nessun wake retry, request, comando queued o rawtoken, incoming/outgoing remoto; replay terminali conservati |
| Righe | tutte FREE/Hi-Z senza owner/errore/locked, ChangeIDLE, nessuna barrier/restore/setting/VPORT/fault/sourcechange; Safety non tripped e recovery/recheck già osservati |
| Meter | holders liberi, nessuna frequenza, continuous riservata, capture claimed/reserved/stato nonIDLE, recorder attivo/claimed/subscribed/reply/download o leaseSamples |
| I/O | nessun job bus/pulse o shared pending/waiter/holder; nessun rilascio o annullamento forzato |
| Generator | quiescent esistente, incluso operation/stopping |
| Debug | nessun claim/trigger/reply/notices/allocated/snapshot/reconfigure/watch attivo; epoche/sessione già osservate |

Gli stati Runtime-owned non possono iniziare durante l'attesa senza un ingresso. I produttori concorrenti restano responsabili di pubblicare stato/payload **prima** dell'avviso: scheduler/remote/capture/recorder/debug/IRQ hanno già wake accodato. Queue full significa coda già nonvuota, non silenzio: non consumare l'avviso dal predicato. Comandi/debug/Flow vengono rivalidati dai percorsi originali, non dal predicato idle.

Aggiungere wake Runtime dopo ammissione di VPORT setting e callback fault/settings/SafetyState, fuori lock; riusare subscriber settings per SafetyState (nessun nuovo subscriber,1subscription nel pool esistente). Config begin/update_begin/finish e session disconnect del ProgramManager notificheranno scheduler_on_event dopo unlock. Debug notifiche di link anche su collegamento, senza cambiare invalidazione. Non modificare Safety o sue sequenze/timeout, ISR, SDK/tick, CAN, core/priorità, stack/buffer, formati/ISA/persistenza/rollback o criteri originali. Nuove API sono hint di scheduling, non autorizzazioni ad accettare risultati o rilasciare risorse.

## Risorse e confronto

RAM produttiva nuova0byte (verificare sezioni e layout); nessuna memoria per i predicati. Sonda esistente48byte soloON. Frame esistenti<=+32B, nuovi helper<=128B, extra annidato<=256B; stackRuntime16384B invariato. Se il budget cambia, rivedere il piano prima di flash.

Stessa immagine/boot,60s1ms+60s2ms,240MHz/configSDK identica, bancoB USB/nopeer/noapp/16righe isolate. SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE conserva selettore/gate e conteggi, ma entrambe le fasi valutano gli stessi predicati. OFF applica la guardia produttiva senza selettori. Attesa estesa deve essere testimoniata con copertura valida; i casi di attività possono correttamente tornare a1ms. Filtro consumo Core1>1punto, media>=0,5 e peggioramentoCore0<=1punto, nessuna anomalia. Niente altri candidati Registry/Flow riapplicati.

Se favorevole, regressioni normali/ASan e concorrenti mirate a entry/scheduler/righe/programmi/reconfigure/debug/meter/recorder/registry/I/O, con casi di predicato vs mailbox prima del giro, stato attivo/pending e race wake/coda piena. Prove fisiche aggiuntive sicure: SetRowsFREE (mai alimentare righe), comandi/cattura invalidi e correlazione risposte se utili al percorso; non equipararle a prove elettriche dei carichi assenti. Poi build tutti6flagOFF e confronto aggregatoOFF2716 prima di mantenere definitivamente. VerificheCPU sulla scheda precedono regressioni host del nuovo candidato. Se negativo: ripristinareOFF2716 con conferma e revert soltanto il funzionale; conservare prove fallite. Dopo timeout: solo controllo read-only nuovo prima di un altro flash, nessun retry cieco. Fine banco: sondeOFF e porta libera.

## Approvazione esplicita

Il19 dicembre2026, dopo il rifiuto automatico del primo commit, l’utente conferma alla domanda sul piano pubblicato03dc12d: «Approvo il piano». Approvati i predicati/risvegli e il confronto1/2ms nel perimetro sopra. Restano obbligatori misura fisica, regressioni e provaOFF prima della selezione; nessuna autorizzazione ad aumentare a10–20ms o a modificare altri contratti.
