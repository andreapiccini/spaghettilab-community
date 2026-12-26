# DEC-RUNTIME-STATUS-PREFIX-20261225 — telemetria solo dei PT esistenti

Proposta successiva condizionata alla prova sul clock. LIGHT R2 attribuisce706
sforamenti su1891alla fase ProgramManager; il contesto non dimostra esclusività,
ma il sorgente individua un tratto non frazionato di telemetria ogni giro.
program_manager_runtime_round azzera sempre32massimi anche con2PT; status_submit
confronta/copia sempre32elementi; status_take interroga una coda anche senza alcun
buffer status in volo. Nessuna di queste operazioni aggiunge informazione utente.

## Correzione minima proposta

Flag defaultOFF, soloR2. Costruire e confrontare/copiare soltanto il prefisso
turn_max[0..count), con alive_mask/count sempre inizializzati. Il worker usa già
solo quel prefisso. Quando count è32, mantiene l'intera capacità; quando cambia
count o generation, pubblica il nuovo snapshot con lo stesso ordine. Nessun
accesso al tail non inizializzato: copiare esplicitamente campi/prefisso, mai
l'intera struttura dalla pila. Per count0 il prefisso ha lunghezza0 valida.

Se used==0, nessun job status possiede un buffer: status_take può tornare0 senza
prendere il mutex della coda. used viene pubblicato dal solo Runtime dopo un
submit accettato e resta settato fino al consumo, anche con generation ritirata;
un risultato legittimo non può essere nascosto da questo controllo. Eventuali
record privati non validi saranno drenati quando esisterà un nuovo job (used!=0),
senza perdere capacità o rilasciare slot prima della conclusione.

Nessuna frequenza/tag/coda/slot2/32/limite16running modificati. Stati lifecycle
immediati, Stop/unload/epoch, errore/coda piena e correlazione sequence invariati.
Zero RAM/PSRAM/heap/task aggiunti; dimensioni e proprietà delle strutture uguali.
Non trasferire nuove responsabilità a Core0 e non ridurre servizi.

## Verifica

Un confronto normale60s con stesso SDK/fixture/radioREADY, sondeOFF. Conservare
il clock post-capture solo se migliorativo, aggiungere un solo flag per volta.
Dopo beneficio: confronti logici su prefisso/cambio count/generation/coda piena
ed effettivo worker nativo con2000job/riuso/cancellazioni; fisici VM/debug/radio+
ADC/digitale pertinenti. Nessuna adozione senza beneficio netto e nessuna nuova
ora/qualifica generale dichiarata. Archiviare/ripristinare se non migliora.

## Esito e ripristino

Esperimento non adottato: beneficio complessivo non verificato rispetto al normale
clock corretto. Patch conservata nel resoconto; codice/test sperimentali rimossi.
Non cambiano capacità, soglie o frequenze. Vedere tools/TIMER_CLOCK_CAUSE_2026-12-25.md.
