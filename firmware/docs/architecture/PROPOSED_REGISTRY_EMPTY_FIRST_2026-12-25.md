# DEC-REGISTRY-EMPTY-FIRST-20261225 — prossimo confronto condizionato ai dati

Autorizzazione: diagnosi/correzioni mirate al timer,60s fisici, conservare funzioni
e soglie. Il censimentoR2 rileva739riprese tardive con IRQ nella fase Registry;
la notificaISR dura in media2us. L'etichetta non prova da sola la causa esclusiva,
ma il sorgente individua lavoro ripetuto e verificabile nel percorso vuoto.

## Difetto concreto nel percorso sperimentale già presente

REGISTRY_QUIET_GUARD prende il mutex ed esamina gli slot remoti,32richieste e
quote anche quando non c'è alcun lavoro. Il riepilogo autorevole EVENT_SERVICES_B
viene letto solo DOPO quel controllo. Inoltre il return anticipato quiet non
pubblica mai il riepilogo zero: dopo lavoro precedente il bit può restare1.
Non è un errore funzionale, è lavoro superfluo prima di tornare inattivo.

Proposta: usare EVENT_SERVICES_B già esistente, leggere il suo riepilogo PRIMA
del mutex e, nel ramo quiet, pubblicare zero sotto il mutex prima dell'unlock.
Tutti i producer mantengono registry_mark_work_locked prima del wake: build con
dispositivi, enqueue/completamenti e trasferimenti remoti. Device attivi tengono
il bit1: percorso di manutenzione completo invariato. Un producer successivo al
clear riporta1 sotto lo stesso mutex e conserva il risveglio ordinario.

## Contratti e limiti

Nessun comando, retry, risposta o notifica eliminato/coalesciuto; capacità32/128,
quote/token, replay, epoch e scadenze invariati. Nessun getter senza permesso o
cache temporizzata. Il riepilogo è solo scheduling, non ammissione; un falso
positivo può aggiungere lavoro ma uno zero deve certificare assenza di lavoro.
Audit dei producer: i validi driver richiedono registry.count>0; le transazioni
remote entranti/risposte pubblicano lavoro attraverso wake_locked; le cancellazioni
non creano lavoro dal nulla. Un errore di allocazione mantiene i rifiuti originali.

Budget4B interni già previsti da EVENT_SERVICES_B, nessun heap/PSRAM/nuovo task,
nessuna modifica di clock, stack o ISA/protocollo. Confrontare prima la variante
normale dei checkpoint; conservarli nella nuova prova solo se migliorativi.

## Verifica

Fonte e BIN distinti, tutte le sondeOFF, stesso SDK/fixture/radioREADY,60s MCU.
Contare distribuzione completa e avanzamento peer; nessun PASS imposto dal piano.
Dopo beneficio: test Registry/commands/remote/lifecycle e nativi concorrenti,
prove fisiche VM/debug/ADC/digitale pertinenti. Particolare attenzione a lavoro
che arriva dopo una precedente quiete, queue piena e teardown/epoch. Se non
migliora o altera funzioni, patch archiviata e ripristino del riferimento.
Nessun test CAN a due schede autorizzato: CAN rimane in pausa.

Preflash: build completata,3gruppi logici mirati passati (Registry,comandi,
remoti),SDK invariato. Il riepilogo è4B ma il totale .dram0.bss cresce8B nel
linker: usare8B come costo reale del candidato, non la sola variabile. Nessuna
IRAM aggiuntiva. Nessuna soglia/stack/buffer modificata. Confronto normale con
checkpoint conservati provvisoriamente: prima finestra0B media35.572us,max304,
1900oltre100su36278; beneficio medio parziale, limite100us non raggiunto.

## Esito e ripristino

Esperimento non adottato: beneficio complessivo non verificato rispetto al normale
clock corretto. Patch conservata nel resoconto; codice/test sperimentali rimossi.
Non cambiano capacità, soglie o frequenze. Vedere tools/TIMER_CLOCK_CAUSE_2026-12-25.md.
