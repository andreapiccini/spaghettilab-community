# DEC-R2-ROW-LOCK-OWNER-TRACE-20261221 — approvato

## Problema misurato e requisito

TIM-01/TIM-02 rimangono aperti. La cattura publish-cost approvata mostra una
finestra diversa:1511µs oltre la scadenza,1399µs fino aReady e112µs daReady alla
prima istruzione.1201µs nella faseRowManager,310µs nel checkpoint;nessun altro
frammento VM/syscall/publish sovrapposto. Non inventare fasi publish assenti.

Il massimo intervallo di acquisizione mutex è1001µs,da scadenza+62 a+1063:
**sta nella stessa finestra**. Caller0x42029d7c,ELF29938768…,mappa inline
vport_round:461 → row_manager_round:333,subito dopo hal_lock(rm.lock):332.
[Prove](../../tools/evidence/2026-12-21-r2-publish-cost/README.md).

Questo misura il tempo fra ingresso/uscita da xSemaphoreTake,non la sola attesa
mutex oCPU esclusiva. Non sappiamo chi possedeva il lock,quando lo abbia rilasciato,
o quanto Runtime sia rimasto pronto prima di riottenere CPU. Nessuna prova che
il solo vport_round oI2C consumino1001µs. Prima della correzione separare questi
intervalli,conservando sicurezza,isolamento e verifica tensione post-cambio10ms.

## Diagnosi proposta,nessuna nuova politica

Nuovo flag sperimentale/defaultOFF richiedeR2/finestra critica. Osservare soltanto
rm.lock,registrato una volta dopo la sua creazione e prima dei task. Query e hook
HALdiagnostici; nessuna modifica al risultato,ordine,attesa o durata richiesta
alle normali operazioni Lock/Unlock. Nessuna try-lock che salti controlli.

- Dopo l'acquisizione,annotare generazione,core/contestoHAL,PCchiamante e ora.
- Prima del rilascio,annotare l'ora e completare il record. Nessuna scrittura
  dell'exproprietario dopo xSemaphoreGive,che potrebbe sovrascrivere il successore.
- Per l'acquisizione Runtime,conservare istanti ingresso/ritorno,proprietario
  osservato all'inizio e rilascio correlato quando dimostrabile. Distinguere
  attesa totale,possesso sovrapposto e tratto rilascio→riacquisizione/ripresa.
- Conservare il massimo intervallo rm.lock sovrapposto a un'attesa PT0 insieme
  al **proprio** waitID/epoch e ai confini deadline/Ready/primaistruzione copiati
  da quella finestra al suo completamento. Clip/wrap/saturazione,cancel e assenza
  espliciti. Questo testimone può differire dalla finestra globalmente peggiore
  già conservata dalla sonda:mostrare entrambi gli ID e NON usarlo come causa di
  quella globale se gli ID differiscono. Nessuna associazione a massimi di altre
  scadenze. Se più proprietari passano o la correlazione non è coerente,marcare
  non attribuito,non scegliere quello più conveniente.

Core0 eCore1 partecipano alla misura del proprietario: stato condiviso atomico32bit
con pubblicazione sequenziata,generazioni e snapshot a un tentativo,senza spin o
retry. Un mutex ha un solo detentore,ma letture dei waiter possono sovrapporsi:
nessun campo non atomico letto concorrente. Finestra Runtime resta a proprietario
unico; pubblicazione della traccia del detentore separata. Il contestoHAL usa
identità task,non il solo core. Registro diagnostico bounded≤CONTEXT_COUNT se
necessario,gestito nella HAL;backend nativo con identità thread/TLS corretta,
SIMdeterministico con contesto. Proprietario sconosciuto è un esito valido.
Nessun nuovo lavoro ISR e nessun dato/stack/valore del programma letto.

## File,compatibilità e limiti

HALplatform_services/watch/query,backendESP/SIM/native,inizializzazioneRowManager,
collegamento alla sonda finestra e decoder/test/documenti. Questa nuova durata
condivisa dei dati eAPI richiede conferma prima del codice. Non migrare adesso
RowManager suCore0,non modificare la proprietà delle transizioni e non creare
cache/flagdi lavoro che possano scartare aggiornamenti.

Sonda publish compilataOFF per questa prova. Incremento massimo256Bstatici
(compreso eventuale registro contesti),zeroheap/task/code/lock,frame esistenti
≤+32B,testo≤4KiB,IRAM invariata;entro tettiR2 complessivi4KiBstatici/12KiBheap/
64KiBtesto/4KiBIRAM/app1536KiB. Al massimo3 letture clock aggiuntive per ciclo
Lock/Unlock osservato,riusando i timestamp esistenti quando possibile. Gli altri
mutex non leggono nuovi clock. Documentare costi effettivi e limitiON.

Clock240MHz,frequenze,priorità,stack,buffer,timeout,watchdog eguardie invariati.
Nessun nuovo messaggioFlow/ISA/persistenza/partizione o avvio VMautomatico.

## Verifiche e accettazione

1. Owner/Release/Wait correlati,assenza,wrap,generazioni/epoch,cancel e record
   ritirato;nessuna attribuzione se snapshot incoerente o più holder ambigui.
2. Due thread che si contendono lo stesso mutex,terzo mutex escluso;nessun dato
   misto,loop di attesa diagnostico o alterazione dei risultati originali.
3. SDKON/OFF e auditbudget/configurazione. FlagOFF elimina gli hook. Nessuna nuova
   precisione attestata dai test host.
4. Una cattura MCU18s dello stesso pacchetto noto,suuna scheda solaUSB; lettura
   solo aggregati inIdle,senza dump/chiamate firmware. Distinguere misura di
   parete daCPU e dal semplice intervallo in cui il detentore conservava il lock.
5. Dopo l'attribuzione,proporre la correzione concreta. Nessuna autorizzazione qui
   a nonblocking-defer,migrazioneCore0,nuovoarbitraggio,soppressione di manutenzione
   o rilassamento requisiti. Se inconclusivo,conservare e dichiarare il limite.
6. Ripristino25d53esatto,identità/confermaSDK,60s+funzionali/StopDelete/INFO e16righe
   isolate,archivio conservato,USBchiusa. Nessun main/tag o criteriooriginale chiuso.

Alternative:spostare subito il gestore o evitare il lock senza identificare il
proprietario modificano contratti e rischiano di perdere verifiche;ulteriori
quantum non risolvono una chiamata già bloccata. Non sono implementati qui.

**Approvazione esplicita21dicembre2026:** «Sì, approvo e continua con le modifiche».
L'utente approva anche i successivi interventi architetturali necessari al timing
nella sessione autonoma,con piani documentati e funzioni/protezioni conservate.

Precisazione implementativa:il reset del backend nativo attende la terminazione
dei task/engine prima di azzerare la diagnostica condivisa; il gate Runtime
azzera solo i propri candidati e non lo stato del detentore che può essere attivo.
Nessun nuovo lock,task o modifica del comportamento MCU per tale verifica.

Controllo preliminare:due test di integrazioneRowManager falliscono anche con la
nuova sondaOFF inR2,perché il fixture lega la codaRuntime ma non inizializza/avvia
il worker richiesto dalla guardia esistente. Correzione del solo fixture:stesso
avvioService diEntry,senza bypass o modifica delle aspettative di timeout/cancel.
I logON/OFF precedenti sono conservati.
