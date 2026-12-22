# DEC-DEADLINE-CLOCK-BRACKET-20261222

Piano registrato prima del codice22dicembre,autorizzato dalla delega timing
ribadita dall’utente assente. DefaultOFF,nessuna adozione o precisione garantita.
La prova indicebus nel nuovo profilo è preparata ma NON caricata: precedenza
alla correzione della conversione del clock,una sola variazione per confronto.

## Difetto osservato e contratto

HAL-03,SCH-02,VM-05/07,TIM-01..05;R1/R2,deadline assoluteD86 e GPTimer1MHz.
Single diagnostico18s,a1ebab/boot326,wait65:deadline455331064µs,
IRQ455331059µs,5µs prima. Totale589µs,485primaReady e104dopo. PiccoOFF1093µs
NON riprodotto e non ancora attribuito. La vecchia sequenza in hal_deadline_arm
legge il contatoreGPTimer e POI il clockµs; usa count+(deadline-now). Il tempo
trascorso dopo il campionamento del count viene sottratto dalla scadenza fisica:
spiega il bias anticipato senza attribuire tutto il ritardo osservato a esso.
SDKlocale5.5.4:gptimer_get_raw_count cattura sotto spinlock;set_alarm_action
programma poi abilita il comparatore,non controlla di nuovo il clockassoluto.

## Intervento

SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET richiede il timerR1. Solohal_deadline_arm:
leggere il clockµs PRIMA del contatorehardware; costruire il target dallo stesso
campione precedente,aggiungendo un tick1µs di guardia per la quantizzazione1MHz.
Non usare una letturaµs successiva per retrodatare il target. Se la deadline è
ormai trascorsa prima/dopo la lettura o dopo la programmazione,pubblicarepending
persistente: Runtime ricontrolla sempre il tempo reale prima di eseguire.
Nessunbusywait,retry,nuovoIRQ,nuovafrequenza o esecuzione utente inISR. Clock240MHz,
GPTimer1MHz,priorità/core,limiti/stack/watchdog e contrattoHAL invariati.
Errori realiSDK restanoHAL_IO con arresto previsto; per deadline già trascorsa
non interrogare inutilmente il driver. Idempotenza/cancel e avvisoRuntime invariati.

La guardia1µs è bias di conversione,NON nuova tolleranza del collaudo; la deadline
software restaidentica e vieta ripartenze anticipate. I due clock possono avere
quantizzazioni e ritardi di lettura: non promette rispostaVM entro1µs o10µs.
IRQ leggermente tardivo può evitare riarmi immediati dovuti all’anticipo; questo
beneficio è ipotesi da misurare,non fatto già provato. Una syscall giàin corso
rimane cooperativa e potrebbe ancora dominare il picco.

## Risorse e prove

ZeroRAMstatica/heap/ISR/IRAM nuova,frameHAL<=+16B,testo<=1KiB controa1ebab.
Controllo identico first-resume,R2/Q16/reentry/post-wake/finalizer1ON,indicebus e
altri esperimentiOFF,stessi osservatori/gateOFF nei60s comparativi.

Regressione contro il VERO backendESP32S3 con SDKfinto: contatori con basi e tempi
di campionamento diversi,assenza di allarme fisico anticipato,deadline passata
mentre si legge/programma,erroreSDK,cancel/idempotenza. È correttezza,non misuraMCU.
SDKON/oggettoOFF,auditIRAM/config/frame; poi un upload e60s stessiasset/controlli
controa1ebab,conservando i fallimenti e nessuna tolleranza piùlarga. Se beneficio,
VM07originale600/60s,32contesti e diagnosticaIRQ separata. Alla fine qualifica senza
osservatori/ripristino dichiarato prima di scegliere una nuova baseline. Nessun
main/tag,nuovaCI o criteriooriginale chiuso.
