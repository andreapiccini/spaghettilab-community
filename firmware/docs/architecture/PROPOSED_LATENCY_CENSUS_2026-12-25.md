# DEC-LATENCY-CENSUS-20261225 — attribuire gli sforamenti frequenti

L'utente autorizza diagnosi degli extra oltre100us e correzione mirata, prove
fisiche60s, senza soglie allargate o funzioni peggiorate. Le cinque varianti
precedenti non sono adottate; riferimento1bb4, base sorgente a5d9f75.

## Diagnosi prima del prossimo intervento

L'osservatore precedente conserva soltanto il massimo. Questa variante di banco
aggiunge un censimento dei casi in cui il PRIMO resume della VM supera100us:
numero, media/massimo, fase all'IRQ, task Runtime o altro task, syscall/PC se
coerenti, IRQ→READY e READY→resume. Al massimo16 gruppi esatti; gruppi eccedenti,
attribuzioni mancanti e overflow sono contati esplicitamente, non ignorati.
La soglia di classificazione non cambia alcuna soglia del prodotto.

Il latch ISR include la scadenza associata all'allarme e il lettore ricontrolla
IRQ/seq prima di attribuire il contesto, evitando di associare un altro timer.
Non campiona ogni istruzione, non copia stack o dati utente, non logga nella
finestra; nessun nuovo task, coda o allocazione. Flag defaultOFF, richiede le
sonde deadline/syscall già esistenti. Budget aggiuntivo totale al normale:
1024B statici interni e512B IRAM; nessuna PSRAM/heap o stack aumentato.

I tempi strumentati NON sono quelli del firmware normale e non sono una nuova
qualifica temporale. Separare conta al primo resume dalla time_now nel bytecode.
Dati aggregati letti soltanto dopo Stop/Delete/radioOFF tramite la sonda mirata
esistente, controllo hash ELF e halt<50ms. Poi normale OTA per ripristinare anche
watchdog SDK che il debugger sospende; nessun JTAG dopo la guardia finale.

## Correzione successiva

Scegliere il percorso mostrato dal censimento, registrare il piano concreto
prima di modificarlo e confrontarlo senza osservatore per60s contro1bb4 con
stessa fixture/due radioREADY. Conservare solo un beneficio reale con verifiche
mirate di lifecycle/consegna/debug se cambiano quei contratti. Nessun callback
perso, successo anticipato, capacità/frequenza ridotta o protezione allargata.
CAN resta in pausa; la checklist20/20 storica non viene riaperta.

## Revisione del budget prima del caricamento

La verifica ELF, ancora prima del flash, misura896B statici e768B IRAM aggiuntivi:
la stima iniziale512B non comprendeva tutto il codice delle sonde esistenti.
La sola sessione diagnostica usa quindi un tetto1024B statici+1024B IRAM, senza
cambiare il normale o le soglie. Il controllo completo codice/letterali/padding
delle22funzioni approvate è6975B, sotto il tetto8192B che resta invariato.
Il primo tentativo di compilazione è stato fermato anche da un warning di
indentazione corretto prima dell'uso. Nessun caricamento ha preceduto i controlli.

## R2 diagnostica: durata della notifica nell'ISR

Prima cattura:29388riprese,1758oltre100us al primo resume, tutte attribuite,
nessun overflow. Solo40con publish attivo all'IRQ; le fasi sono diffuse. In1756
casi il task interrotto è Runtime. I tempi bytecode sono più alti perché la
sonda stessa lavora prima della time_now: non confonderli con il normale.

Prima di correggere i servizi, isolare con due timestamp la durata della sola
hal_runtime_deadline_signal/xTaskNotifyFromISR, inclusi eventuali blocchi SDK.
La riga conserva somme/massimi della notifica al posto degli estremi del lagIRQ;
il lag medio si ricava comunque dalle tre durate aggregate. Versione struttura2,
stesso numero16righe e capacità672B, un solo atomic32 aggiuntivo (4B). Nessuna
notifica saltata in questa diagnosi. Nuovo flash/cattura60s/JTAG a programma
fermo, poi normale OTA. I tempi diagnostici non attestano una regressione del
firmware normale e non sono usati come criterio di scelta del candidato.
