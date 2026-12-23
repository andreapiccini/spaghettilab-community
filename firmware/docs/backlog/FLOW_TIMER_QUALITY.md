---
aggiornato: 2026-12-22
stato: requisito_raccolto_contratto_da_concordare
---

# FLOW-TIME-01 — rendere visibili ritardi e qualità dei timer

Fonte: Andrea, sessione firmware22dicembre2026. Requisito esplicito: Flow deve
comunicare che sotto carico un timer può avere un ritardo aggiuntivo di X,
mentre il firmware continua a minimizzare quel tempo senza togliere, limitare
o peggiorare le funzioni. Collegamento F10/F54 e nuovoF75. Registrazione del
requisito, non approvazione di un nuovo protocollo o attuazione già disponibile.

## Comportamento richiesto

Mostrare durata/periodo richiesto e ritardo aggiuntivo separatamente, con unità
chiare:1ms+0,039ms dà1,039ms totali. Se il valore è disponibile, indicare se
è misurato nel programma corrente, stimato da un profilo compatibile oppure
limite garantito da un contratto verificato. Una media o massimo osservato
non è un limite garantito. Non ricavare X dalla sola occupazioneCPU.

Una sintesi comprensibile vicino al timer o nella diagnostica del programma,
con dettagli su media e massimo osservati, numero di eventi, durata/copertura,
carico e qualità del dato. Percentili solo se realmente disponibili; nessuna
p99 ricostruita da min/media/max. Perdita/gap/samples mancanti espliciti.
Lo stesso stato semantico deve essere disponibile ad agenti/API quando il
contratto sarà definito, senza introdurre un canale privilegiato.

Associare i dati a UID, avvio/epoch, firmware/profilo/clock, artefatto e revisione
del programma, timer/contesto e carico rilevante. Cambio programma/configurazione,
riavvio o riconnessione invalida i dati incompatibili; se sconosciuti o vecchi,
mostrare non disponibile/non rappresentativo, mai0ms di errore implicito.
Non trasferire dati di una scheda a un'altra, o di un programma vuoto auno con
periferiche, come garanzia. Se X è un intervallo stimato, dichiararne ipotesi e
incertezza; non promettere una previsione esatta in qualunque carico.

Distinguere attesa singola, attese relative ripetute e timer periodico a scadenze
assolute. Un ritardo di risveglio non prova da solo drift cumulativo; il timer
periodico mantiene il proprio ancoraggio e la politica sulle scadenze saltate
va dichiarata. Jitter, superamento della scadenza, deriva, perdita di eventi,
ritardo trasportoUI e sincronizzazione fra schede sono grandezze diverse.
Timer softwareVM distinto da forme d'onda e temporizzazione in periferica.

## Nessuna compensazione nascosta

Avviso informativo non autorizza deploy/reset/Start, cambio clock, periodo,
priorità o arresto dei servizi. Non rimuovere controlli di sicurezza, campioni,
debug o capacità per rendere migliore il numero mostrato. Un requisito temporale
non verificabile rimane tale; eventuali vincoli dell'applicazione seguono la
policy già concordata, non nuove limitazioni automatiche introdotte qui.
Obiettivo firmware resta ridurre le latenze e preservare le funzioni. Se necessario
proporre primitive hardware adatte, senza sostituire automaticamente il programma.

## Supporto attuale e confini

I risultati di banco firmware misurano il ritorno della VM dopo la scadenza con
programmi specifici; il profiler12fasi misura elapsed inclusiIRQ/lock, nonCPU
pura. Status/topicCPU non espongono un contratto generale di latenza per ogni
timer. Non attestata telemetria continua prodotta dalla versione di rilascio.
Nessuna nuovaAPI, ISA, task, formato persistente o misura continua implementata
con questo ticket. Il timer migliore misurato non è una garanzia per ogni evento.

## Decisioni prima dell'implementazione

1. Origine e precisione del timestamp: scadenza, primo dispatch o prima istruzione
   utile; clock/unità/overflow e semantica per timer periodico e scadenza saltata.
2. Identificatori/schema versionato, disponibilità e compatibilità firmwarelegacy;
   raccolta a richiesta o aggregati a costo limitato, permessi e budgetCPU/RAM/
   banda. Misurare l'effetto dell'osservatore, non aggiungere overhead illimitato.
3. Finestre, carichi comparabili, validità/scadenza, aggiornamento e soglieUI
   configurabili; differenziare stima/misura/garanzia. Nessun tettoX universale
   deciso in questa fase e nessuna tolleranza firmware allargata implicitamente.

## Criteri di accettazione

- Timer1/10/100ms, a riposo e sotto carico: periodo richiesto ed extra distinti,
  identità corretta, unitàµs/ms coerenti; nessuna falsa promessa di hard real-time.
- Picco raro visibile come massimo osservato separato dalla media; perdita/gap e
  dati parziali non diventano zero o finestra interamente valida.
- VMferma, firmwarelegacy, programma sostituito, riavvio e riconnessione: dato
  non disponibile oppure invalidato, senza riprendere laVM o riusare associazioni.
- Timer periodico e attese relative ripetute: spiegazione e dati coerenti con il
  loro diverso comportamento, nessuna deduzione automatica del drift dal soloX.
- Osservazione attiva/disattiva: overhead quantificato e limitato nel contratto;
  funzioni/campioni/protezioni restano operativi. Nessuna modifica automatica del
  comportamento del programma per sopprimere l'avviso.

Riferimenti Flow: [[flussi_tempo_sincronizzazione]], [[percorsi_timeout_recupero]],
[[attivazione_coerenza_ingressi]], [[riconnessione_programma_progetto]].
Raccordo firmware: docs/backlog/FLOW_TIMER_QUALITY.md e
 tools/TIMING_RESULTS_2026-12-22.md nel repositoryfirmware.

Copia portabile del requisito registrato anche nel vaultFlow,
`06_backlog/FLOW-TIME-01_qualita_temporale_timer.md`. Nessuna implementazione
attuale o modifica dei106ticket/256criteri originari.


## Chiarimento Andrea — avvisi preventivi e frequenza degli scostamenti

Priorità: avviso PREVENTIVO calcolato daFlow con programma/configurazione e profili di prova confrontabili, senza imporre nuova diagnostica continua, log per evento o lavoro aggiuntivo nei timer firmware. Usare identità/versioni/capacità già disponibili; eventuali nuovi contratti firmware vanno concordati separatamente. Nessuna implementazione con questa nota.

Presentazione preferita: frequenza empirica e ampiezza dello scostamento, anziché un generico «tempi non verificati». Esempio reale sul profilo rappresentativo10ms finale7adc: «Nelle prove:1scostamento oltre1ms su12470attese; ritardo massimo aggiuntivo1,07ms». Distinguere il periodo10ms dal ritardo aggiuntivo, usare µs/ms leggibili e mantenere soglia, numero di eventi, campioni, durata e contesto accessibili nei dettagli. Media, frequenza di superamento e massimo sono informazioni distinte.

Una frequenza osservata1/N non significa che lo scostamento avvenga regolarmente ogniNeventi, né predice esattamente il prossimo programma. Un singolo evento dà una stima poco stabile: evitare certezza implicita. Zero superamenti va presentato come0suNnelleprove, mai assenza garantita di picchi. Aggregare solo serie compatibili con stessa soglia/definizione, mantenendo separati timer, immagini e osservatori; non mischiare la serieCPUstrumentata con il finale senzaosservatori.

Se manca un profilo confrontabile, indicazione qualitativa neutra sulla precisione e sulle dipendenze dalcarico, con riferimenti di banco chiaramente distinti se disponibili. Non inventareX/Y e non mostrare0implicito; non indicare come misurato nel programma corrente ciò che è una stima preventiva. L'assenza di diagnostica continua significa cheFlownon può notificare con certezza ogni picco reale mentreavviene. Un eventuale monitoraggio online rimaneopzionale/separato, con budgetmisurato e contrattoapprovato.

Accettazione: avviso preventivo suconfigurazione compatibile;numeroeventi/N,soglia eYcorretti;stima/campione/garanzia distinti;nessuna falsa periodicità;0suNcorretto;profilo nonconfrontabile senza numeri inventati;nessuna nuova raccolta continua richiesta;nessun deploy/reset/cambiofrequenza automatico.

Decisione successiva Andrea: lasciare APERTA la definizione UX/contratto di frequenza e ampiezza degli scostamenti per concordarla meglio; requisito memorizzato, nessuna implementazione né testo UI definitivo.
