# DEC-CPU-LEAD-COMPARISON-20261222 — costo reale della latenza

Piano autorizzato dalla delega22dicembre: dopo beneficio verificato16/32µs,
confrontare CPU percore con identico osservatore e carico. Non dedurre CPU dal
ritardo o dal progresso del calcolo. Prima terminare regressioni58/59 sul32.

## Metodo e confini

Usare l'osservatore già esistente `SBB_DIAG_CPU_PROFILE`: delta dei contatori
Idle FreeRTOS percore divisi per lo stesso intervallo del clock monotono.
Aggiungere soloflagdiagnostico defaultOFF `SBB_DIAG_CPU_SKIP_TASKS` per omettere
la tabella aggiuntiva dei12task: nessuna rimozione di servizi, solo osservazione.
Questo evita nuove referenze a API SDK di scansione/metadati e relativo costo
IRAM. Restano le misure percore e i normali controlli. ConflagOFF comportamento
profilatore storico invariato; produzioneCPU_PROFILEOFF invariata.

Stesse immagini base22+bitmap+recordermodello10B, lead16 o32 come unica variabile
fra i due profiliCPU. SDKconfig esattamenteuguale, nessunwatchdog/assertion/stack
cambiato, IRAMR2<=8KiB. Nessun nuovoheap/task, massimo1024B statici diagnostici
aggiuntivi, da verificare allink. TracciaNVS/A2 NONaggiunte qui.

## Carico e raccolta

Stesso pacchetto congelato: una attività utente con cadenza assoluta1ms,
incremento e pubblicazione di progresso circa1Hz, nessunI/O. SchedaUSBsola.
Trialprogramma5s e6siniziali esclusi solo da questo testCPU dichiarato steady;
non sostituisce le prove temporali integrali con picco21ms. Dopo Start e warmup,
60s suclockMCU/hostconkeepalive. Registrare soli metadatiCPU esistenti, finestra
percore ogni2s; selezionare quelle interamente nel periodo, almeno56s validi.
NessunGDB durante la misura, nessun SDKbuild o altra scheda.

Filtrare Header/Idle diHealth, errori e perdite espliciti. Nienteinterpolazione:
fallire su buchi interni/contatori incoerenti; esclusione dei bordi dichiarata.
La misura è tempo nonIdle secondoSDK, conISR eventualmente addebitate al task
interrotto: non accuratezza a ciclo. Riportare media ponderata percore, range e
copertura, codice/asset/hash/boot. Pausa e snapshot finale verificano progresso;
Stop/Delete/INFO/16isolate/archivio eboot invariati.

## Interpretazione e ripristino

Confrontare differenzaCPU16→32 con guadagno medio~14µs; costo diretto non è
l'intera occupazione delcore. Non trasferire numeri delprofilo strumentato alla
produzione senza dichiararlo. Carico singolo1kHz non prova32contesti sfasati o
periferiche reali: test32di capacità/progresso separato. Non aumentare leadoltre32
prima di questi dati. Alla fine ripristinare esatto candidato senzaosservatore
scelto dai risultati, verificare confermaSDK e stato sicuro. Nessunmain/tag.
