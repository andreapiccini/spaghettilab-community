# DEC-DEADLINE-ADMISSION-TRACE-20261221 — proposta, NON approvata

## Problema e perimetro

TIM-01/TIM-03,VM-07,SCH-01..04 eC1/D10/D11/D12/D85. Vedere
DEADLINE_SCHEDULING.md,EXPERIMENTAL_ADMISSION_AND_BURST.md e il rapporto
../../tools/evidence/2026-12-21-deadline-burst/README.md. Burst16 riduce gli
sforamenti concorrenti a4/1250,ma il requisito non passa. VM07originale600
passa. La sonda mostra1196µs fraReady eVM in un caso; non spiega quale parte
sia selezione,guardie,crediti o altri turni. Non cambiare scheduling per tentativi
senza questa attribuzione.

## Proposta concreta, senza correzioni funzionali

Aggiungere soltanto una sonda privata diScheduler, nuovo flag diagnostico
SBB_DIAG_DEADLINE_ADMISSION defaultOFF, ammesso solo con R1/Burst e trace
esistenti. Usa i punti già presenti di scadenza/Ready, ingresso checkpoint,
fine guardie e selezione delPT0 nel checkpoint o nel giro ordinario. Registra
la scadenza effettiva, i tempi di ingresso/guardie/selezione e i crediti/maschera
disponibili sul caso peggiore correlato. Stato invalidato suStop/Pause/Unload/
nuovaepoch; campioni incompleti segnalati,mai interpretati come tempi zero.
La sonda è posseduta esclusivamente daRuntime; lettura a core fermi dopo
StopDelete, come già fatto, senza nuovo protocollo o API tra moduli.

Nessun cambiamento a crediti,quantum,ordine/frequenze,task/core/priorità,
capacità32PT,ISA,servizi,guardie,SDK,clock240MHz,timeout o tolleranze. Nessuna
allocazione,log per evento o nuovo lavoroISR; nuovo stato soltanto diagnostico.
File previsti:Scheduler,CMakeprivato,test scheduler,manifest/documentazione.
Non toccare le fonti storiche o i256criteri originali.

## Limiti e rischi

Al massimo48Bstatici nuovi:totale massimo512B rispetto25d53. Nessun heap/task/
coda/timer aggiunto. CatenaRuntime aggiuntiva della sonda≤32B e totaleBurst+
sonda≤64B; ciascun frame resta≤+256B. Testo totale≤24KiB,heapinit≤4096B,
SDK/protezioni invariati. Se un limite fallisce,fermare prima delflash senza
ampliarlo. La misura aggiunge lavoro e può perturbare le latenze: tenerla
separata dal confronto prestazionaleOFF. Non attribuire il periodo a sola CPU
o a un lock senza correlazione.

## Verifica e ripristino

Dopo approvazione: test mirati normali/ASan/UBSan su correlazione,invalidazione,
wrap e percorsoOFF; build/compiler/IRAM/checksum/frame/budget prima dell’OTA.
SchedaB solaUSB,stesso pacchetto concorrente con marcatori,60s totali (30OFF e
30ON),warmup separato,nessun debugger durante le finestre. Conservare tutti i
fallimenti e distinguere timestamp diReady,ammissione eVM. Snapshot separato
solo dopo pulizia,entrambi i core ripresi. Ripristino esatto25d53/SDK/60s+
comandi/programma10s/StopDelete,INFO eUSBchiusa. Nessun main/tag o adozione.

La sonda introduce nuovo stato diagnostico persistente e richiede conferma
esplicita secondoAGENTS.md. Questa pagina NON approva né implementa un nuovo
algoritmo di scheduling. Una correzione funzionale successiva richiederà un
piano distinto basato sui dati.
