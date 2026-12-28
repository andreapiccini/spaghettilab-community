# Riconnessione Flow, configurazione effettiva e programma attivo

## Richiesta corrente: implementazione FLOW-REC-01

Contratto funzionale richiesto: risposta autorevole in sola lettura dopo Hello
per UID, avvio, generazione, immagine realmente associata, stato VM/transizione,
staging distinto e riferimento di configurazione quando attestabile.
Collegamenti Flow: **048, 049, 051, 052**.

Ricognizione su `9eed26d9` completata: durante il trial lo slot persistente può
ancora indicare A mentre la VM esegue B; il digest dell'ultimo LoadBegin non è
un'identità per-slot. Serve quindi una pubblicazione esplicita dal proprietario
Runtime, non una semplice estensione di Status.

**Readback FLOW-REC-01 implementato e verificato nel perimetro approvato:**
[DEC-FLOW-REC-01-IDENTITY](../architecture/PROPOSED_FLOW_REC_01_IDENTITY.md),
[contratto/schema/fixture Flow](../protocol/FLOW_PROGRAM_IDENTITY_V1.md),
[esiti e limiti](../../tools/FLOW_REC_01_IMPLEMENTATION_CHECKPOINT.md).
Include la revisione HAL R1 esplicitamente approvata. Prove host e Backbone reale
sono distinte nel rapporto; il decoder dell'app Flow resta da integrare e verificare
sul commit consegnato. Manifesto progetto/sorgenti e attestazione dell'intero
cluster restano nei ticket successivi; nessuna chiusura implicita degli altri106.
La registrazione originaria seguente rimane la cronologia e il perimetro futuro.


Richiesta del 21 dicembre 2026. **Backlog futuro: nessuna implementazione,
modifica di protocollo o architettura approvata con questa registrazione.**
Affianca i 106 ticket/256 criteri originali senza modificarli né chiuderli.
La priorità di rilascio va concordata con Flow; non sostituisce il lavoro R2.

Fonte: [requisito Flow](../architecture/flow/riconnessione_programma_progetto_2026-12-21.md),
copia portabile del riferimento locale richiesto, con provenienza e hash nel
file adiacente. Originale non modificato. Verifica del codice sul ramo firmware,
base7ddf4ee: ricognizione statica, non nuovo collaudo hardware o interoperabilità
con il futuro Flow.

## Obiettivo e invarianti

Alla riconnessione, Flow verifica identità, cluster, configurazione applicata e
programma effettivamente associato alla VM. Riconcilia i binding e riprende
automaticamente le osservazioni compatibili nei permessi e nelle risorse
correnti. Le informazioni dettagliate sono interrogate dopo un Hello leggero.

Le interrogazioni non fanno deploy, reset, Start, cambio slot o modifiche di
configurazione. Una VM ferma resta ferma. Riprendere un’osservazione host non
avvia la VM e non autorizza implicitamente una nuova acquisizione con effetti
hardware. Gap e dati non disponibili restano espliciti. Un numero di topic,
un nodo CAN o uno slot riciclato non identificano da soli il vecchio segnale.

## Che cosa è già supportato

| Esigenza | Riscontro nel codice | Limite attuale |
|---|---|---|
| Identità/versioni/capacità locali | `Info` in `definitions/flow.proto`, handler in `middleware/flow_channel/flow_channel.c`: UID, hardware, firmware, ISA/API/protocollo, limiti e presenza matrice/riferimento bufferizzato | Non comprende identità del programma, compilazione/progetto/revisione, né una fotografia completa delle capacità dei peer |
| Inventario raggiungibile | `Boards`/`BoardList` paginati: UID, node, firmware/ISA/API, stato, quota, versione topologia, last-seen; snapshot e generazione | La stringa dei peer deriva da major.minor GetNodeInfo, non identifica una build completa. Roster e raggiungibilità non provano che tutti i frammenti del deployment siano attivi |
| Configurazione e versioni | `TopologyDiff` classifica missing/incompatible/extra e restituisce snapshot/version/generation e prova di versione; piano applicato e ticket persistente interni in `topology_discovery` | Non esiste un GET pubblico completo del piano applicato. `Topology` e `TopologyTransfer` sono percorsi di applicazione; STATUS riguarda la transazione, non il download del piano |
| Stato VM | `Status`: program_state, board_mode, running e metriche. `ProgramExecution`, slot attivo/candidato/precedente ed epoch esistono internamente | Nessuna query pubblica unificata che distingua gli artefatti realmente attivo, soltanto caricato e precedente. `Status.running` è limitato a16 elementi: non è un inventario dei32 contesti VM |
| Identità del caricamento | `LoadBegin` trasporta dimensione, digest, ISA/API e nome; loader e verifica pacchetto esistenti | Il digest ricevuto e il nome della ricezione non costituiscono un manifesto leggibile dell’artefatto effettivamente attivo, persistente e associato allo slot corretto |
| Dispositivi, segnali, acquisizioni | Descrizioni di package/topologia interne; `ReadRows`, Subscribe, Capture, Recorder, ReadRecorder e epoch dei topic/sessioni | Non c’è un catalogo pubblico completo, versionato e associato all’artefatto attivo per ricostruire i binding. Non attestata ripresa automatica compatibile del futuro Flow |
| Disconnessione e obsolescenza | Sessione Flow/controllore, code e filtri resettati; bridge invalida al cambio epoch dei topic; recorder gestisce epoch e annulla download al cambio sessione | Questi meccanismi non costituiscono da soli il contratto di riconciliazione. Distinguere ripresa delle sottoscrizioni, nuova acquisizione e download della cattura precedente |
| Progetto originale/bytecode | Nessun manifesto progetto o GET generale di sorgenti/bytecode individuato nei messaggi e handler esaminati | Non dichiarare queste capacità presenti. Il solo bytecode non ricostruisce fedelmente canvas, nomi, commenti, dipendenze o distribuzione |

Altri riferimenti verificati: `definitions/flow.options`, `app/program_manager/loader.c`,
`swap.c`, `manager_private.h`, `middleware/topology_discovery/apply.c`, `diff.c`,
`middleware/flow_channel/bridge.c`, `middleware/meter/recorder.c` e
`tools/flow_cli.py`. Non sono stati verificati nuovi casi su CAN multi-scheda.

## Ticket FLOW-REC-01 — fotografia coerente di riconnessione

**Contratto:** interrogazione in sola lettura dopo Hello: UID, identità dell’avvio
ed epoch di sessione, versioni/capacità negoziate, stato VM, riferimenti di
configurazione e artefatti. Prevedere unknown/unavailable/unsupported espliciti.
Un token di fotografia associa tutte le pagine a avvio/configurazione/programma
coerenti. Non leggere direttamente la VM da Comm o da un worker di servizio.

**Compatibilità e limiti:** estensione additiva, vecchi Hello/Info funzionanti;
nessun manifesto completo in Hello, trasferimento automatico o scansione flash
nel percorso temporizzato. Definire contatori e wrap, validità, scadenza del
token e budget prima del codice. Protocollo attuale: pacchetto COBS massimo600B;
le nuove pagine devono rispettare anche gli effettivi limiti protobuf/CAN.

**Accettazione:** handshake leggero; query non alterano PC/stato/configurazione;
lettura su più pagine rifiutata o ritentata se avvio, programma o configurazione
cambiano. Risposte parziali non diventano una fotografia valida. Client legacy
continua a funzionare e non acquisisce capacità sconosciute per assunzione.

## Ticket FLOW-REC-02 — configurazione applicata e cluster

**Contratto:** GET paginato del piano effettivamente commesso/applicato, con
versione, generazione, identità del piano, UID dei membri e collegamenti a
risorse logiche e riferimenti di versione per scheda. Distinguere inventario
osservato, configurazione attesa, raggiungibilità e conferma del piano applicato.

**Compatibilità e limiti:** riusare inventario/snapshot e percorsi di storage
esistenti; mantenere capacità32schede e pagine attuali da massimo8 schede.
Nessun COMMIT di topologia per ottenere una lettura. Non inventare cablaggi o
hardware non rilevabili. Nodi CAN riassegnati non cambiano l’identità UID.

**Accettazione:** scheda aggiunta, rimossa, silente, versione incompatibile,
configurazione nuova o transazione ancora pendente producono differenze
esplicite. Un cluster parzialmente leggibile non viene dichiarato interamente
riconciliato; le associazioni indipendenti possono restare utilizzabili.

## Ticket FLOW-REC-03 — artefatto effettivo e stato dei pacchetti

**Contratto:** esporre separatamente artefatto associato alla VM, stato di
esecuzione/pausa/stop, pacchetto candidato verificato ma non attivato e slot
precedente di rollback. Ogni riferimento include identità stabile dell’artefatto,
formato/ISA/API, lunghezza ed epoch pertinenti. Uno slot non è un’identità.

**Compatibilità e limiti:** derivare la risposta dai proprietari esistenti del
lifecycle e dalla decisione persistente, non dal solo ultimo LoadBegin. Definire
il significato di trial, stop con programma ancora associato, demo locale,
rollback, pacchetto rifiutato, nessun programma ed eventuale metadata legacy.
Non cambiare la semantica di Start/Load o il formato pacchetto senza decisione.

**Accettazione:** programmaA attivo conB solo caricato identifica ancoraA;
Start/Swap/rollback cambiano il riferimento nel punto di commit concordato;
VM ferma non è avviata dalla query. Identità e stato non appartengono a due
generazioni diverse; dopo reboot rimangono coerenti con il codice realmente scelto.

## Ticket FLOW-REC-04 — manifesto versionato di compilazione/progetto

**Contratto:** manifesto separato e interrogabile su richiesta, con schema_version,
identità artefatto/compilazione, riferimenti opzionali a progetto e revisione,
versione toolchain/contratto quando disponibile e indicazione delle parti note.
Per deployment distribuiti: identità del piano globale, frammento locale,
scheda destinataria e relazione con gli altri frammenti, senza assumere che
una Backbone contenga l’intero progetto. Le identità di integrità sono normali
metadati del deployment; riusare meccanismi consolidati senza nuovi algoritmi.

**Compatibilità e limiti:** scegliere con Flow schema, codifica, campi opzionali,
limiti delle stringhe e dimensione totale, sorgente dei dati e persistenza atomica
con l’artefatto. Valutare metadati incorporati o allegato laterale; non scrivere
un nuovo formato NVS/partizione/ISA per sola registrazione del ticket.

**Accettazione:** manifesto leggibile perA anche durante caricamentoB; versioni
nuove/legacy e campi sconosciuti gestiti esplicitamente; metadata mancanti non
inventati. Progetto/revisione guidano la ricerca della copia corretta senza
sovrascrivere modifiche locali né applicare automaticamente il progetto alla scheda.

## Ticket FLOW-REC-05 — catalogo dispositivi/segnali/acquisizioni

**Contratto:** descrittori paginati o riferimenti risolvibili associati a
artefatto, configurazione e scheda: identità logiche, dispositivi/classi,
segnali/topic con tipi/unità/qualità pertinenti, acquisizioni disponibili,
limiti e risorse richieste. Dichiarare origine e versione del descrittore.

**Compatibilità e limiti:** preservare ID esistenti e capacità del package;
non confondere il solo network numerico con il significato del segnale.
Non estrarre cataloghi da Runtime tenendo lock lunghi o copiando buffer di
cattura; concordare snapshot e budget di RAM/CPU/traffico con R2.

**Accettazione:** stesso numero di topic riutilizzato da un nuovo programma non
riprende il vecchio binding; risorsa/matrice assente non viene offerta; dispositivo
scomparso o descrittore sconosciuto sospende i soli consumatori dipendenti.
La mancanza del progetto sorgente non impedisce letture diagnostiche autorizzate
su descrittori effettivamente disponibili.

## Ticket FLOW-REC-06 — riconciliazione e ripresa delle osservazioni

**Contratto condiviso con Flow:** nuova sessione, confronto della fotografia,
conferma della compatibilità dei binding, quindi riattivazione automatica delle
osservazioni ammesse. Il firmware espone capacità, stato e motivi di rifiuto;
Flow conserva intenzioni di acquisizione e progetto. Specificare quali operazioni
siano sole letture, sottoscrizioni passive o nuove acquisizioni hardware con effetti.

**Compatibilità e limiti:** rispettare proprietà del controllore, permessi,
saturazione, risorse e arbitraggio del cluster; niente deploy, reset, Start,
SetRows o modifica del piano impliciti. L’attuale selezione del controllore e
Hello/sessioni deve essere concordata prima di introdurre osservatori separati:
non attestare oggi un modello multi-client con permessi che non è implementato.
Invalidare richieste/risposte delle vecchie sessioni. Nessun recupero fittizio
dei campioni persi e nessuna garanzia di continuità del recorder non verificata.

Distinguere ritorno del trasporto e riavvio elettrico: la policy di boot del
firmware può ripristinare un programma salvato. Hello e riconciliazione non
aggiungono Start né Stop; un nuovo identificativo di avvio rende visibile il
cambio di epoca. Un eventuale requisito di persistenza dello stato fermo anche
attraverso il power-cycle richiede una decisione sulla policy di boot esistente,
non una modifica implicita in questo ticket.

**Accettazione:** riconnessione invariata riprende automaticamente le letture
compatibili senza azioni di controllo; con VM ferma non parte il programma.
Programma/configurazione cambiati bloccano riuso di associazioni obsolete.
Nuova acquisizione con effetti richiede controllo/autorizzazione validi;
risorse occupate producono sospensione motivata e retry limitati, senza tempeste
di richieste o impatti sulle scadenze Safety e Runtime.

## Ticket FLOW-REC-07 — associazione e recupero del progetto originale

**Contratto:** progetto/revisione nel manifesto permettono a Flow di ricercare
il canvas originale nei depositi autorizzati. Se assente, mostrare esplicitamente
la sola vista diagnostica disponibile. Nessun autorecover grafico promesso dal
bytecode o dalla topologia fisica, soprattutto per programmi distribuiti.

**Compatibilità e limiti:** valutare un archivio sorgente/grafo sulla scheda
come capacità opzionale separata. Concordare dimensioni, quota flash, dipendenze,
accesso e durata prima di aggiungere storage o trasferimenti. Nessun archivio
sorgente obbligatorio per usare programma, manifesto o osservazioni.

**Accettazione:** sorgente disponibile apre la revisione corrispondente; sorgente
mancante/privato/non autorizzato resta dichiarato tale. Niente overwrite del
progetto locale, deploy o trasformazione silenziosa della vista diagnostica in
un canvas originale modificabile. Per un frammento distribuito non dichiarare
recuperato l’intero progetto.

## Ticket FLOW-REC-08 — download opzionale dell’artefatto

**Contratto da decidere separatamente:** eventuale download paginato del bytecode
identificato da artefatto/slot/generazione e dimensione verificati, con limiti
esatti, annullamento e continuità della fotografia durante il trasferimento.
Non dipende dall’archivio sorgente e non è necessario all’associazione progetto.

**Compatibilità e limiti:** capacità opzionale esplicita, nessuna lettura generica
di flash/NVS/RAM. Riusare il normale controllo di integrità e le librerie
esistenti. Definire permessi, banda, durata, errori, disponibilità durante
Swap/OTA e costo di memoria; non mappare bytecode obsoleto dopo cambio programma.

**Accettazione:** lettura esatta e completa dell’artefatto dichiarato oppure
esito esplicito parziale/obsoleto/non supportato; mai byte di artefatti differenti
nello stesso trasferimento. Nessun Start/deploy, perdita di funzioni o promessa
di ricostruzione del grafo dal risultato.

## Ticket FLOW-REC-09 — collaudo end-to-end e compatibilità

**Contratto:** matrice firmware/Flow per versioni attuali, legacy e metadata
parziali, su scheda reale e cluster quando disponibile. Test host e di protocollo
non attestano comportamento elettrico o completezza di un cluster reale.

**Criteri di accettazione obbligatori:**

| Caso | Esito richiesto |
|---|---|
| Riconnessione invariata | Binding verificati, osservazioni compatibili riprese, nessun deploy/reset/Start |
| Schede aggiunte/rimosse | Roster e risorse riconciliati per UID; elementi interessati sospesi senza modificare il piano |
| Configurazione cambiata | Generazione/piano diversi rilevati; vecchi collegamenti non applicati alla nuova configurazione |
| Programma sostituito | Nuovo artefatto e descrittori identificati; topic numericamente uguali non riutilizzati alla cieca |
| VM ferma o nessun programma | Stato conservato, osservazioni ammesse distinte dall’avvio del programma |
| Letture parziali/concorrenza | Interruzione, snapshot scaduto, reboot o Swap fra pagine producono incomplete/stale; retry limitati |
| Progetto sorgente non disponibile | Diagnostica/metadati accessibili nei permessi; nessuna falsa ricostruzione o ricerca non autorizzata |
| AttivoA, caricatoB, precedenteC | Tre riferimenti distinti; manifesto e bytecode interrogati riguardano il riferimento richiesto |
| Cluster distribuito parziale | Nessuna deduzione di attivazione globale da un solo frammento leggibile |
| Permessi/risorse cambiati | Ripresa automatica ammessa solo dopo verifica, altrimenti sospensione motivata |

Misurare anche peso del Hello, numero di richieste/pagine, memoria e ritardi sotto
carico. Budget numerici, tempi di validità e protocolli vanno approvati nel piano
prima dell’implementazione; nessuna tolleranza Safety o Runtime ampliata.

## Decisioni architetturali da concordare prima del codice

1. Identità e granularità: avvio/sessione, configurazione, artefatto e compilazione,
   progetto/revisione, deployment globale e frammento locale; semantica degli stati
   attivo/caricato/precedente/trial/fermo.
2. Messaggi/versioni/capacità aggiuntive, snapshot coerenti, paginazione, errori,
   letture obsolete e legacy. Nessun numero protobuf o ID persistente riutilizzato.
3. Proprietà dei dati e pubblicazione: Comm/worker leggono snapshot validati;
   VM e lifecycle rimangono ai proprietari esistenti. Budget di CPU/RAM/flash/banda
   espliciti e compatibili con le scadenze dell’architettura R2.
4. Persistenza e commit del manifesto insieme all’artefatto, power-loss e rollback;
   metadati legacy o non disponibili non inventati.
5. Controllo del cluster, osservatori e acquisizioni con effetti: autorizzazioni,
   sessioni e criteri per la ripresa automatica senza azioni di controllo implicite.
6. Archivio sorgente e download bytecode opzionali, separati e con budget propri.

Preparare un piano concreto con Flow e fermare l’implementazione finché
l’utente non lo conferma, secondo [AGENTS.md](../../AGENTS.md). La presente richiesta
approva la registrazione nel backlog, non queste decisioni o un nuovo protocollo.

## FLOW-REC-01-SAF — permesso Safety del loader e fencing della revoca

Richiesta utente28dicembre2026, implementazione da1653b724 in
`firmware/loader-safety-readback`. Contratto e budget nel
[piano](../architecture/LOADER_SAFETY_READBACK_PLAN.md).

Accettazione: query read-onlyUID/boot/controller/config/attempt; decisione e
motivo autorevoli; IDstabile per validità e nuovo dopo revoca/riarmo/authority;
vecchio tentativo mai riammesso automaticamente; fence settoreBegin/Chunk e
finalizzazioneEnd, prefisso confermato anche con revoca in volo; dedup non
riattesta vecchio permesso; schema/nanopb/codecfixtures/manifest nello stesso
commit; casi deterministici SIM e prove Backbone dichiarati separatamente;
procedura senza sovraccarichi, seriale rilasciata al termine. Non chiuso da
sola documentazione o build. Stato: implementato e collaudato SIM e Backbone
singola; [contratto/schema/fixture](../protocol/LOADER_SAFETY.md) e
[risultati distinti](../../tools/evidence/2026-12-28-loader-safety/README.md).
Revoca dentro una chiamata flash coperta dal modello, non attestata fisicamente;
nessuna prova cluster reale aggiunta a questa consegna.
