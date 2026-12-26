# DEC-BUS-INDEX-PSRAM-R3 — piano prima del codice

TIM-01/TIM-02, BUS-01..03. Delega timing/RAM21dicembre ancora valida. Stessa
schedaUSB, radioREADY/calcolo, nessuna soglia allargata né capacità ridotta.

## Stato e ipotesi

Normale899f:35291misure,mediaextra36,817µs,max287µs,1745oltre100µs,0anticipi
o oltre500/800/1000; math2448810giri contro2292713del riferimento0626 (+6,81%
in questa finestra, non una garanziaCPU). Obiettivo tutte≤100µsextra ancoraaperto.
SondaRuntime-onlyffa8:worst wait2439/epoch1,deadline14370151,
IRQ14370144 (−7µs),READY14370523,resume14370542,flags31: IRQ suRuntime.
Altro frammentoPT1 311µs, publish0x0400/PC253 annidato242µs; maxlockRuntime29µs
in un altro evento. Non sommare tempi nested o massimi diversi. Sonda perturbata.
Il normale ha BUS_SUBSCRIPTION_INDEX=OFF: publish scansione256posizioniPSRAM.

L'indice esistente conserva ordine fisico, filtri, qualità, callback, wake e
capacità256topic/256subscription/48subscriber. Precedenti piani del22dicembre
e risultati scartati restano validi storicamente: media non conclusiva e picco
10ms+1563µs. Nuova baseline, getter/hint corretti, fixture diversa: nessun
trasferimento dei vecchiPASS né promessa che l'indice risolva tutto.

## Unica variante coerente

Attivare SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX, ma incorporare head[256] e
next[256] nel BusCold già inPSRAM, invece di usare1024Bstatici interni.
Stesso algoritmo di indice, sentinelUINT16_MAX, ordine crescente; nessuna
nuova allocazione separata: la calloc esistente cresce1024B inPSRAM.
Nessun indice è letto daISR o durante cacheFlash disabilitata; ingressiIRQ
restano nella ring esistente, dispatch nel contesto task. Cold/init/lifetime
immutati, accessi sempre sotto lo stesso mutex. Init, insert, unsubscribe,
remove/redeclare conservano aggiornamento atomico e no liste parziali.

Budget: dati statici interni non oltre24B aggiuntivi già presenti nel candidato;
PSRAM richiesta+1024B con overhead del blocco esistente, zero nuovi task/code/
stack/buffer. Dichiarare il delta reale BusCold dal debugELF. Nessuna modifica
di capacità/tempiSDK/pin/ISA/Flow, nessuna protezione disabilitata. Macro globale
resta defaultOFF fino al beneficio verificato. Non è una cache di autorizzazione.

## Rischi e confronto

Rischi: lista obsoleta dopo riuso, ordine callback, accessiPSRAM più lenti della
DRAM, maggiore lavoro durante rebuild256in rimozione; piùPSRAMconsumata.
La prova è della variante completa indice+collocazionePSRAM, non separa i due
effetti. Confronto fisico60s stessa fixture contro899f e0626; medie,count100,
picchi,anticipi,progresso calcolo. Regressioni mirate bus/ordine/limiti/filtri,
debug/sessione/swap, acquisizioni radio dopo beneficio; controllare marginePSRAM
e test memoria pertinenti. Nessuna promozione dalla sola build o da un massimo
favorevole. Ripristino: flagOFF e immagine0626 oppure899f congelate; conservare
patch e fallimenti. Nessun aggiornamento automatico della checklist20/20.

## Esito consolidato della sessione25dicembre

SCARTATO:47,267µsmedi/max303 e8,87%oltre100, peggiore del controllo899f. CodicePSRAM rimosso; patch e misure conservate, nessun indice nel profilo finale.
