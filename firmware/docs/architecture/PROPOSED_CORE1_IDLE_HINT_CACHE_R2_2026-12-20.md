# DEC-CORE1-IDLE-HINT-CACHE-R2 — proposta, non implementare senza conferma
**Esito:** revisione esplicitamente approvata e mantenuta nel banco senza applicativo, peer o carichi. [Contratto corrente](RUNTIME_IDLE_WAIT.md), [prove e limiti](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md). Il piano originale sotto resta storico.


## Motivo misurato e ambito

L'integrazioneR1 approvata4322cbf ricontrolla tutti i servizi ogni giro: fase wait_policy332–335µs contro circa35µs del precedente banco. Il confronto strumentato1/2ms è favorevole solo internamente al candidato (Core1 54,1192→38,2609%), ma il prodottoOFF81d1b469 misura42,2903% aggregato contro41,9677% storicoOFF2716: nessuna selezione. OFF2716 ripristinato e avvio confermato; nuova misura del riferimento in corso, senza altroflash. Non chiudere ticket o dichiarare un risparmio nettoR1.

PropostaR2: conservare i predicati/risvegli del piano approvato03dc12d/4322cbf, ma evitare di rivalutare lo stesso stato di inattività a ogni timeout. Modifica l'uso del suggerimento di scheduling e aggiunge memoria Runtime: serve conferma esplicita a questa revisione. Ticket CTX-01/SCH-01/02 e servizi PRG/ROW/DEV/MEAS/DBG/I/O. Nessun aumento dell'attesa oltre2ms;10/20ms e obiettivo5% restano fuori ambito.

## Stato e transizioni della proposta

Un solo flag privato Runtime-owned `idle_hint`, iniziale0 e resettato anche in contexts_start; nessuna lettura/scrittura concorrente. Non conserva risorse, identità, token o puntatori. Non autorizza risultati o rilascio risorse.

1. Prima della ricezione mantenere scheduler_wait_us originale. Se non è1000µs o shutdown è richiesto, azzerare il suggerimento. Un suggerimento valido permette2ms sulla coda; senza suggerimento resta l'attesa originale. Nessun ritardo aggiunto dopo un evento.
2. Qualsiasi ricezione diversa da HAL_TIMEOUT (incluso evento generico, timer, completamento o errore) invalida subito il suggerimento, prima di smistare il contenuto.
3. Eseguire ogni modulo nel medesimo ordine e con il medesimo lavoro esistente. Nessun round saltato. A fine giro, se il suggerimento è invalido, la ricezione non era un errore, shutdown assente e il turno aveva attesa>=1000µs, rivalutare i predicati completiR1. Solo tutti inattivi possono riarmarlo. Quando un programma è pronto (wait0), non introdurre scansioni aggiuntive dei servizi.
4. Su timeout, con suggerimento valido, evitare soltanto queste scansioni ripetute; tutti i servizi continuano a girare. Il predicato aveva escluso qualsiasi lavoro/deadline Runtime pendente: nuovo lavoro può arrivare solo dai produttori già notificati. Se un errore o un percorso non notificato è scoperto, invalidare/scartareR2 finché corretto; niente ipotesi silenziose.

## Correttezza dei risvegli

I produttori devono pubblicare stato/payload prima di notificare: scheduler/Start/Stop/manual rows/factory usano la coda comandi più wake; remote/capture/recorder notificano dopo l'ammissione; debug mantiene il secondo avviso dopo la copia payload; IRQ notifica l'anello; fault/settings/VPORT e config begin/update/finish usano i risvegli aggiuntiR1. Factory_begin già invia CMD_DELETE e non richiede un altro hook. Sessioni/link notificano la pulizia.

Nessun lost-wake: un evento durante o dopo un timeout rimane in coda, quindi la ricezione successiva torna immediatamente anche se richiede2ms. Se l'invio fallisce perché piena, la coda è già nonvuota e la prossima ricezione invalida il suggerimento. Getter e callback non consumano avvisi. Attività iniziata da Runtime durante il giro avviene dopo invalidazione da evento; se prosegue, i predicati negano il riarmo. Dati Comm che non richiedono lavoro Runtime (es. pacchetto in ricezione/READY prima di Start) non creano una scadenza Runtime; l'effettivo comando al confine del turno deve comunque notificare.

L'inattivitàR1 esclude manual/reconfigure/trial, inventario/trasferimenti remoti, righe connesse/locked/VPORT, misure continue/capture claimed, recorder/download/lease, I/O/generator, debug/watch/risposte e tutte le epoche non osservate. Nessuna scadenza viene allungata in attività. Safety/ISR/CAN/SDK/core/priorità/frequenze/protezioni restano invariati. Non usare questa dimostrazione per altri futuri ingressi senza avviso.

## Memoria, file e confronto

File produttivo nuovo rispettoR1: solo app/entry/contexts.c; conservare i contratti readonly e risvegliR1. Budget nuovoRAM statica **massimo8byte effettivi** per flag/allineamento, nessuna allocazione/task/coda. Frame esistenti<=+32B, helper<=128B, extra annidato<=256B; stackRuntime16384B invariato. Se il budget o i produttori cambiano, rivedere il piano.

Sonda defaultOFF esistente: massimo64byte complessivi (oggi48), due contatori aggiuntivi soloON di rivalutazioni e riusi; nuovoID append-onlyF093, senza riutilizzare ID storici. Nella stessa immagine/boot60s+60s: WARNING seleziona il percorso originale1ms **senza predicati di inattività**, INFO applica l'integrazioneR2 a2ms; notifiche aggiuntive comuni a entrambi. Dichiarare confronto dell'intera integrazione, non puro costo della sola attesa. Verificare che il numero di rivalutazioni scenda e che i riusi/estensioni siano effettivi. OFF applicaR2 senza selettori/contatori.

Filtro preliminare: Core1 migliora>1punto, media>=0,5 e peggioramentoCore0<=1punto, nessuna anomalia. Poi provaOFF contro il riferimento ordinario attuale; occorre miglioramento aggregato>=0,5punti prima della selezione, oltre alle regressioni pertinenti. Nuove prove funzionali su mailbox prima del giro, eventi durante attesa, backpressure/coda piena, completamenti/trial/reconfigure/Stop/Start, capture/recorder e ritorno all'inattività. Scheda prima per prestazioni; host solo correttezza dopo beneficio. Operazioni fisiche sicure: sole righeFREE e comandi senza attivare alimentazioni/carichi. Nessuna qualifica di funzioni elettriche/applicativo/rete assenti.

Fine banco: prodotto qualificato con sondeOFF, oppure ripristinoOFF2716 con conferma; porta libera. Dopo timeout nessun flash cieco, controllo read-only nuovo e recupero esplicito. Main/release invariati finché non qualificato e richiesto. Conservare fallimentiR1 e proveR2, ticket originali invariati.

## Approvazione e precisazioni di misura

L’utente conferma esplicitamente «Approvo la revisione R2» alla domanda sul piano pubblicatobdf1ef7. La misura fresca del riferimentoOFF2716 è41,8710% aggregato, contro42,2903% del candidatoR1: R1 resta scartato (+0,4194punti). Predicati/notificheR1 sono riutilizzati soltanto come base della revisioneR2 ora approvata, non come ottimizzazione qualificata. Le rivalutazioni a fine giro sono contabilizzate dalla sonda nella fase wait_policy(0), separatamente da program_manager(11); il tempo resta lordo di IRQ/preemption. Nessun nuovo contratto di temporizzazione oltre quello descritto.
