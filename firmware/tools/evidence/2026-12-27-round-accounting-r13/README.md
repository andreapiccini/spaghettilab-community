# R13 — contabilità ordinaria in IRAM

Candidato sperimentale, preset `timer-round-accounting-candidate`; basiOFF.
BIN `4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f`.
La riproduzione dopo l'aggiunta della preset produce un BIN identico. Nessuna
main/tag/release modificata. Piano prima del codice nel documento R13.

Il medesimo blocco di contabilità dopo il frammento ordinario passa in un helper
IRAM. Restano tutte le operazioni, gli aggiornamenti di stato e il loro ordine
prima dei comandi e del checkpoint. La chiamata al helper aggiunge il proprio
piccolo tempo alla metrica di durata del turno; il clock `time_now` del programma
non cambia. Nessun checkpoint ricorsivo o VM sotto lock.

Il solo completamento/fallimento della prova iniziale è separato in Flash:
stessi stato/CAS/5s/emit/restore, medesimo ordine, nessun rinvio della persistenza
né cambiamento di rollback. Il timer della prova resta nel percorso IRAM.
Non sono nuove responsabilità, task, code, formati o API pubbliche.

Due minuti fisici, fixture identica e Wi-Fi/BLE READY, avvio incluso:

| Prova | Campioni | Media extra µs | Max µs | Oltre10 |
|---|---:|---:|---:|---:|
| R13-1 |41598|6,996707|30|353|
| R13-2 |41586|6,995143|26|338|
| Insieme |83184|6,995925|30|691|
| R9 precedente, insieme |82019|7,000866|36|737|

**Target media e massimo strettamente<10 ancora APERTO.** Non è una garanzia
worst case o sotto carichi/periferiche non provati. Zero anticipi/crash/>80/
>100/>1000. Lavoro concorrente42466,43giri/s (+2,33%vs41501,07),CPU aggregata
circa88,57%vs88,99; nessun valore per-core dedotto dalla telemetria aggregata.

Dati staticiDRAM+0,IRAM selezionata8027/8192B (codice7358,literal616,padding53),
SDK/config/protezioni invariati. Nuovi frame diretti32/48B su percorsi separati,
nessuno stack allocato ridotto. Due gruppiUBSan Scheduler/ProgramManagerPASS,
otto casi fisici debug e watch→capture10000campioni1MHzPASS. Segnale statico
senza strumento esterno: non è una misura della precisione elettrica.
Guard84:boot747/crash0,Standby/vuoto/16FREE/radioOFF/INFO,nessun fault.

Tentativo inizialeR13 non caricato: definizioneCMake arrivava troppo tardi ai
componenti e fragment aggiunto alla lista errata. L'audit ELF intercettava il
simbolo mancante; manifest di fallimento conservato. R13b corregge la costruzione
ed è l'unica immagine del confronto. Nessuna modifica delle soglie per promuoverla.
