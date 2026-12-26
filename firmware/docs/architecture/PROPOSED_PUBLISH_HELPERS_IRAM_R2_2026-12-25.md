# DEC-PUBLISH-HELPERS-IRAM-R2 — correzione del budget, prima del codice

La prima selezione d916 è stata caricata e la prova avviata prima di scoprire
un errore nel budget:8036B di funzioni +568B di letterali =8604B prima degli
allineamenti, oltre8192. Il controllo precedente contava solo i corpi e il
delta fisico contro il riferimento; non bastava per il totale del gruppo.
Conservare il risultato eventuale come esperimento NONammissibile, mai
promuoverlo. Nessuna protezione o capacità è stata disattivata; codice di
task identico, ma costoRAMoltreilperimetro. Errore riconosciuto all'utente.

Delega timing e cap8192B invariati. Nuova selezione: sette funzioni piccole,
senza il grande publish_at: svc_publish,check_owner,instance_topic,
internal_bus_try_publish,find_topic,hal_try_lock,hal_unlock. Logica invariata;
indiceOFF, tutte le diagnosticheOFF. Costo atteso~637Bcodice più letterali,
ben sotto il limite complessivo insieme ai22simboli precedenti.

Prima del prossimo OTA contare code+literal dal nuovoELF/map e un margine
conservativo15Bper inputsection (allineamenti massimi16B del percorso);
richiedere bound≤8192, non la sola somma dei corpi. Verificare anche la
collocazione di tutti29simboli e il delta fisicoIRAM/dati/SDK immutato.
Una60s normale stessafixture/radioREADY/calcolo, poi regressioni mirate e
margine memoria solo se beneficio. Se non utile: flagOFF e899f/0626.
Nessuna adozione oltre il cap, soglia ampliata o nuova funzione implicita.

## Esito consolidato della sessione25dicembre

SCARTATO:39,420µsmedi/max281,3,89%oltre100; budget7515Bconservativo rispettato ma media peggiore899f e768BIRAMinpiù. Codice/opzione sperimentale rimossi dal profilo e archiviati.
