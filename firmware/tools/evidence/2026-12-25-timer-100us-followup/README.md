# Prove aggiuntive timer da 1 ms —25dicembre2026

Il limite aggiuntivo+100 µs NONèraggiunto. [Rapporto](../../TIMER_100US_FOLLOWUP_2026-12-25.md).
`manifest.json` identifica immagine scelta, stato finale e verifiche; `comparison.json`
contiene tutte le finestre normali, non le medie strumentate. I file normalizzati
non contengono credenziali, binari,ELF,logseriali o payload della scatola nera.

## Ricostruzione e confronto

Il riferimento storico è commit18926ddd (immagine06263594 congelata prima dei
nuovi sorgenti); una preset con codice corrente NONricrea da sola quel codice
storico. `consolidated-source.patch` registra le modifiche C/header contro quel
commit. Il profilo corrente mantiene i flag `v1-candidate`, le configurazioni SDK
originali e tutti gli osservatoriOFF. `final-candidate-build.json` conserva gli
hash dei sorgenti e immagine, le opzioni e la collocazione. Ricompilare su un altro
PC può produrre un hash diverso: non trasferire automaticamente la misura fisica.

La fixture `histogram.sbs` si assembla con `tools/asm/asm.py`; hash atteso nel
manifestoasset. `runner_histogram.py` si importa nel controller che possiede già
il solo client USB: non apre porte da sé. Verificare identità, assenza di programma,
16 righe isolate e ambito prima di Load/Start. Nessun secondo client seriale;
non usare la porta della cameraESP32 estranea. Un minutoMCU, stop/delete e
ripristino livelli INFO/radio OFF. Il controller deve conservare gli errori.

## Sonde e limiti

I file `*-trace-analysis.json` riportano soltanto metadati temporali derivati.
Le prime sonde lock sono Core 1-wide, quelle nuove Runtime-only; non reinterpretare
una fase come stack né un massimo di un altro evento come causa del worst.
Frammenti/syscall/publish sono annidati: non sommarli. I tempi strumentati non
sono prestazioni normali. Ogni sessioneJTAG è seguita da OTAordinaria/SDK confirm;
nessun debugger dopo il caricamento finale. CAN fisico resta in pausa.

Gli esperimenti scartati hanno file separati e NONsono opzioni da riattivare
senza piano, budget e confronto. La variante IRAM `d916` supera già il cap con
codice+letterali; `iram-audit-regression.json` prova che la nuova guardia la
rifiuta. Patch/frammenti archiviati servono a riprodurre le prove, non al profilo
corrente. La versione dell'indice in PSRAM è rimossa, indice DRAM tornaOFF.

## Verifiche

20casi fisici su manual/debug/sessioni/programmi,3ADC 15000 e 3digitali150000 con
entrambe le radio; aggiornamento in uscita e guardia10s completati, ultimo boot 561,
crash 0,nessun programma,16righeisolate,radio OFF e portaUSB chiusa.
10 gruppi host passano, `firmware_usb` conserva gli stessi7 fallimenti del riferimento
con il profiloR2: non èPASS né una nuova regressione dimostrata. I3 gruppi nativi
concorrenti passano. Le prove host non attestano microsecondi sulla scheda.
La checklist 20/20 originale rimane storica: non è una nuova qualifica completa
su tutti106ticket/256criteri né una nuova ora continua su questa immagine.
