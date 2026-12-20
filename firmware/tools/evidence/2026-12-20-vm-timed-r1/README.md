# R1 temporizzata — prova reale, non promossa

Piano DEC-VM-TIMED-WAKE approvato con «ok prova!». Immagine043d2be4, sola schedaB
USB,240MHz,SDK protettoDebugOg,Performance,sei sondeOFF.11gruppi mirati passati;
la serie finale comprende i nuovi casi32contesti/wait0,epoch e wrap. Non sono
state avviate suite complete o altre build di consolidamento per una variante
che non supera lo screening fisico.

VM07:100/100valori ordinati,1oltre±1000µs,max1005µs. Rispetto alla precedente
finestra25d53:16oltre,max1551µs; mediana682,5→281,5µs,p951235→643µs.
Finestre/boot diversi: beneficio descrittivo, nessuna garanzia universale.
L’utente valuta una tolleranza, poi chiede esplicitamente di tentare prima la
correzione: nessuna soglia è stata cambiata e VM07 resta non superato.

Calcolo con pubblicazione100ms:101record/~10s, stesso pacchetto e sondeOFF.
Candidata37839,57iter/s contro69703,20del riferimento ripristinato,−45,71%.
Sono iterazioni utili, non percentualiCPU. Non attribuire tutto il delta a una
singola chiamata senza separarne i contributi. Nessun pin energizzato.

Budget: statica0B,text+1372B; frame entro+64B rispetto ai percorsi equivalenti.
Il primo checker ha erroneamente confrontato80B assoluti del nuovo ingresso
con un budget incrementale64B: ingresso originale80B, incremento0B. Il checker
corretto confronta varianti equivalenti senza cambiare il limite approvato.

Ripristinata esattamente25d53,OTA e avvio confermati,60s/31campioni CPUaggregata
30,0645%,programma10s e cleanup superati,boot182 invariato,EMPTY/Idle e16righe
isolate. Segue breve throughput del riferimento, poi chiusura USB documentata
nella ripresa. Nessun tag né aggiornamento main.

`experiment.patch` conserva codice sperimentale e test, non viene compilato
nella produzione. La fixture nuova `timed_round.sbs` è separata perché era
untracked al momento del diff; per ricostruire serve aggiungerla sotto
test/programs. Il manifest iniziale precede i tre ulteriori casi di regressione;
il codice funzionale misurato resta identico. ELF/binari e dump privati locali
non vengono pubblicati; non eseguire controller storici senza riesaminare UID,
porta, hash e configurazione. Il tentativo successivo richiede il pianoR2.
