# DEC-PUBLISH-PATH-IRAM — piano prima del codice

Delega timing21dicembre e tetto8KiBIRAM autorizzato dall'utente. TIM-01/TIM-02,
VM-05 e BUS-01..03. Indici PSRAM eDRAM entrambi scartati: sul controllo899f
mean36,817µs/max287, indicePSRAM47,267/max303, indiceDRAM43,238/max285.
Tornare indiceOFF; nessun costo permanente1024B nel nuovo candidato.

Sonda3949: criticalwait10162/epoch1 valida, stesso publish0x0400/PC253;
319µs annidati nella finestra498µs, IRQsuRuntime. Phasepublish[121,27,101,13,
7,32,18,0]µs somma319. Sono tempiwall strumentati: fasi senza lavoro includono
overhead dell'osservatore, non CPU pura. Preparazione prima del bus e corpo
superano entrambi100µs nello screening, mutexRuntime max95in un altro evento.

## Modifica unica di collocazione

Nuovo flag sperimentale/defaultOFF SBB_EXPERIMENT_PUBLISH_PATH_IRAM. Linker
fragment con sei simboli precisi: internal_bus.publish_at e
internal_bus.internal_bus_try_publish; svc_bus.svc_publish,check_owner,
instance_topic; platform_services.hal_try_lock. Nessun algoritmo, controllo,
ordine, callback, filtro, API, core/priorità, stack, buffer o timeout modificato.
Servono R2 e wakeclusteresteso, incompatibile con profili meno definiti.

Dimensioni899f:1926+84+160+108+114+45=2437Bcodice. Wakecluster5599B:
somma8036B, entro8192; misurare anche letterali/allineamento dal nuovoELF.
Il delta fisicoIRAM deve restare≤2593B, oltre ai24Bstatici dati già presenti.
Nessun indice nuovo o heapPSRAM. I codici restano di task: questo NON rende
il percorso cache-off-safe né utilizzabile daISR; tabellePSRAM e chiamate
Flash continuano a richiedere cache attiva e contesti esistenti.

## Verifica e ripristino

Preflash: configSDK identica, tutte le diagnosticheOFF,28simboli esattiIRAM,
budget complessivo≤8192B e app≤partizione; protezioni/RMTaudit invariati.
Una60s normale stessafixture/radioREADY/calcolo, compararemedia/count/max e
progressione. Non attribuire la differenza esclusivamente aFlashcache senza
profilazione: è il risultato dell'intera collocazione. Se utile: controlli
memoria, radio+ADC/digitale, bus/debug/riconnessione/swap eOTA inuscita, senza
capacità ridotte. Se non utile/regressivo o margine insufficiente, flagOFF e
immagini congelate899f/0626. Preset espliciteOFF finché non qualificata;
nessuna nuova soglia o promozione20/20 implicita.

## Esito consolidato della sessione25dicembre

NONAMMISSIBILE: il primo audit ometteva i letterali.8036+568=8604B prima delpadding,oltre8192. Prova già eseguita41,032µsmedi/max174, non adottata indipendentemente dal risultato. La nuova guardia include letterali/allineamento e rifiuta questo artefatto.
