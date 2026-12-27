# DEC-DEADLINE-PREVIEW-C2 — otto istruzioni, controllo per istruzione

Delega utente vigente. C1cdf46046 ha6,886897µs medi,max42,ma compute1778183,
meno di B1921884684 e riferimentoA2452750: non adottato. PatchC1 basata su
checkpointd846bc7 e artefatti congelati prima di questa revisione.

C2 mantiene budget,ammissione,scadenza vera,stop/epoch,whitelist,D10 e risorseC1.
Ammortizza bookkeeping eseguendo fino a8 istruzioni per r2_run,con nuova modalità
privata preempt2 disponibile solo nel flagC2. PRIMA di ogni istruzione verificare
margine>20µs,eleggibilità pura e debug inattivo; includere anche la prima.
L’istruzione non eleggibile resta intatta al proprioPC per il percorso normale.
La normale modalitàpreempt1 conserva il controllo pending esistente. Nessun
bypass generico del pending,nuova ISA,syscall anticipata o perdita di controlli.

Il controllo interno accetta lo statoRUNNING della singola VM proprietaria;
l’hint pubblico per lo Scheduler richiede ancoraREADY. Nessun nuovo task,heap
o stato rispettoai16BC1. Verificare IRAM<=8192 e catena stack<=64B aggiunti.
FlagOFF di default,richiedeC1 e il poll ordinario per istruzione già attivo.

Prima screening60s stessafixtureA epeer,radiosREADY; confrontare sia tempi sia
lavoro completato. Non basta migliorare la media: il costo compute va recuperato.
Se non migliora,ripristino63a ordinario confermato; se migliora,checkpoint e
regressioni elencate nel pianoC1 prima di adozione. Nessun bootloader/QE/eFuse.


## Revisione risorse R2 — prima del caricamento

La stima iniziale64B aggiunti non basta: il predicato di eleggibilità separato
aggiunge32B sotto l’interprete,oltre48B di preview,totale80B. Forzarlo inline
porta la riserva IRAM a8431B e viene respinto: il limite8192 non cambia.
Si sceglie la variante leggibile con funzione separata,8135/8192B e80B di
stack transitorio aggiuntivo; nessun aumento dello stack allocato o di RAMstatica.
È una revisione del costo stimato di questa prova,non una modifica di soglie
funzionali,timer,watchdog o protezioni di overflow.

La lettura aggregata dopo C1 misura stackRuntime16369B e prefisso libero13056B:
32B ulteriori sono piccoli rispetto al margine osservato,senza garanzia di ogni
carico. Il readout ha però tenuto i core fermi197ms anziché il guard50ms e resta
FAIL del guard,con entrambi i core ripresi. Nessuna finestra funzionale durante
la lettura; obbligatoria OTA normale confermata prima del testC2. Non ripetere
lo scan né trasferire il risultato a una qualifica temporale.

C2 mantiene allocazione e protezioni originali; massimo aggiunto ora dichiarato
80B e controllato nell’ELF completo,incluso il predicato annidato. Se il margine
osservato non fosse presente o il costo superasse80,non caricare. Le evidenze
con cap64 e tentativoIRAM8431 restano conservate come fallimenti offline.
