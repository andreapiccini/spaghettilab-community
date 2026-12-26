# DEC-PUBLISH-HELPERS-INDEX-COMBINED — piano prima della configurazione

Delega timing/RAM21dicembre ancora valida; cap completoIRAM8192B invariato.
Le due opzioni isolate non sono adottate: indiceDRAM43,238µsmedio/max285;
helpersIRAM-R2 39,420µs/max281, contro899f36,817µs/max287. Scopo del nuovo
confronto è la combinazione, non sommare risparmi o promuovere gli isolati.

La fase0publish(preparazione) e la fase2(corpo/scansione) risultano entrambe
lunghe nella sonda correlata; provare insieme collocazione dei sette helper
e indiceDRAM già implementato. Nessun nuovo algoritmo o codice logico, API,
contesto, priorità, frequenza, filtro, ordine, capacità o protezione cambiati.
IndicePSRAMscartato e non presente. Tutti gli osservatoriOFF.

Costo atteso: dati+1048Bcontro0626, IRAMfisica+768B, totaleincremento1816B;
PSRAMcome899f, nessun nuovoheap/stack/task/coda. Verificare semprecode+literal+
padding del cluster≤8192B primaOTA, non il vecchio controllo dei soli simboli.

Una60s fisica stessafixture/radioREADY/calcolo, media/count/max e avanzamento.
Solo se migliora realmente la media e/o il requisito100µs senza regressioni,
controlli ADC/digitale con due radio, bus/ordine/capienza/riuso, debug/sessioni/
swap eOTA, con soglie e capacità immutate. Non trattare una maggiore occupazione
RAM come risparmio. Se non utile o margine insufficiente, entrambiOFF e899f
o0626 congelati. Nessuna promozione oltre i risultati fisici documentati.

## Esito consolidato della sessione25dicembre

SCARTATO:40,408µsmedi/max201,4,39%oltre100, costo1816Binterni rispetto0626. Non batte la media del controllo leggero e non raggiunge100µs; nessuna adozione degli isolati o del bundle.
