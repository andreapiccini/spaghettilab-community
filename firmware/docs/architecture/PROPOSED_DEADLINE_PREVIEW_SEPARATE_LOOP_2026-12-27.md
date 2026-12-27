# DEC-DEADLINE-PREVIEW-SEPARATE-LOOP-C5 — preservare il percorso normale

Delega utente vigente. C4Q1285eb51628:33638 campioni,6,808193µs medi,max33,
236>10,0>80/100/anticipi/crash;peer2185784=89,12% diA2452750. MiglioraC3 ma
non95%,quindi nessuna adozione. C3/C4 congelati prima di questa revisione.

## Un cambiamento locale della VM

Istanziare dalla STESSA turn_loop.inc un percorso privato preview noinline in
Flash. Normalefast/debugfragment conservano i poll e il corpo originari,senza
ramo mode2/whitelist per ciascun opcode. Un dispatch all’ingresso di
interpreter_run_fragment seleziona il preview solo per modalitàprivata2.
Nessuna nuovaISA,duplicazione manuale di istruzioni o salto di validazioni.

Preview:stessi controlli iniziali PC/capitolo/stack,stesso ledgerD10 e limite,
poll stato hardware prima di OGNIistruzione (ancheprima),predicate puro dopo
validazione opcode/operandi e prima di avanzarePC. Prima operazione esclusa
resta intatta; niente syscall/I/O/buffer copy. Debug attivo sospende preview
senza eseguire istruzioni,poi usa il percorso normale. Gli errori e i trap
seguono il corpo canonico; non eliminare protezioni per velocizzare.

C3hardware,quantum128,budget/margini/IRQ/SDK/clock/capacità e hint restano
invariati. Nessuna nuovaRAM di stato; funzione previewFlash con frame/verifica
IRAM entro8192 e catene aggiunte entro128B. Il codice Flash aggiuntivo può
costare cache: misurare,non assumere che separare acceleri sempre.

## Screening e criteri

Stesso minuto fixtureA/radiosREADY/peer. Timer sotto le soglie invariate ecompute
almeno95% diA; nessun abbassamento del criterio per accettare89%. Se non
migliora,ripristino63a ordinario confermato. Se migliora,checkpoint e correzione/
verifica dei completamenti prima dei timeout,poi le regressioniC3. Nessuna
adozione definitiva prima di queste verifiche. Niente bootloader/QE/eFuse/erase.
