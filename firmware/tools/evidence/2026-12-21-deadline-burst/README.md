# Scadenze concorrenti — Burst64 misurato, Burst16 interrotto

21 dicembre 2026. Piano DEC-DEADLINE-BURST-BUDGET-20261221 approvato esplicitamente; tutti gli esperimenti restano default OFF. Sorgente ee7721f, nessuna modifica funzionale in questa iterazione: quantum scelto nella configurazione privata di Scheduler/entry. Nessun main/tag o criterio originale chiuso.

## Banco e sequenza

Scheda B UID30962499065124, MAC1c:29:04:c2:15:24, sola USB, senza carichi, peer o matrice; 240MHz. Sessione30: identità/righe lette, poi disconnessione; nessun upload. Sessione31: nuova enumerazione su /dev/cu.usbmodem1101, attesa iniziale5s e verifica attiva10s, boot228. Burst64 caricato, conferma SDK osservata, prove sul boot229. Riferimento dff642dd su boot224: stessa scheda, configurazione, flag e pacchetti; boot differenti dichiarati. Nessun debugger durante le finestre.

Un minuto attivo per versione: 30s singola scadenza assoluta1ms con calcolo, poi30s tre attese relative1/10/100ms con calcolo. Riscaldamento separato: gate2s e attesa iniziale del programma10s; registrazione avviata dopo Start. La sonda dinamica è OFF in entrambe le catture; il suo codice rimane compilato. I campioni temporali sono finiti (1000/200/50), il calcolo prosegue fino al termine: non è un carico temporale continuo né worst case. Le misure sono software interne alla VM, non tempi di un pin.

## Risultati fisici Burst64

Immagine b1d98b3906ad0f173ba78d751478765b0d8742265d2d62746d702ba9df0c3554,1426240B.

| Prova | Riferimento dff642dd | Burst64 | Esito |
|---|---:|---:|---|
| Singola1ms: massimo oltre scadenza |981µs|877µs|1000/1000 entro+1ms, nessun anticipo|
| Singola1ms: calcolo utile |38192,57iter/s|38211,90iter/s|+0,051%, differenza troppo piccola per attribuire un recupero di CPU|
| Concorrente1ms: oltre+1ms / campioni |29/1000|15/1000|Fallisce, massimo1534µs|
| Concorrente10ms: oltre+1ms / campioni |26/200|19/200|Fallisce, massimo1582µs|
| Concorrente100ms: oltre+1ms / campioni |1/50|1/50|Fallisce, massimo1021µs|

Mediana singola345,5µs, p99=681µs. Nel concorrente mediane362/391,5/342,5µs e p99=1087/1552/1021µs. Nessun anticipo. Pause del programma di calcolo stabile, Resume con avanzamento verificato, Stop/Delete, livelli INFO ripristinati, 16 righe isolate, boot invariato229. Dati grezzi, statistiche e hash dei pacchetti in quantum64/bench e quantum64/multi.

Il numero di sforamenti diminuisce nel campione, ma il requisito concorrente NON passa. Nessuna adozione o garanzia generale1ms, nessuna nuova VM07 da600 dichiarata per Burst64. La precedente VM07 del genitore resta una prova del genitore.

## Burst16: build valida, nessuna misura fisica

Il piano già approvato consente16 e poi8 se64 non supera il concorrente. Candidato16: 8f9bfd889aeb9981b24d23bec930b761f32e36aa243ea1e3ed1d44c16866c4f3,1426240B. Stesso sorgente/SDK/protezioni; cambia soltanto SBB_DEADLINE_URGENT_INSTRUCTIONS=16. Tre gruppi ASan/UBSan (Scheduler, Interpreter, Entry) passati; guardie build/compiler/IRAM/checksum/frame passate. Non sono prove sulla scheda.

Durante OTA, USB scomparsa al chunk1744, prima di FirmwareEnd/conferma SDK. Installation-interrupted.json conserva il fallimento. NON chiamare questa immagine installata, verificata o fallita nel timing: nessuna prova temporale16 è partita. Sessione31 terminata su SerialException Device not configured e porta chiusa. Nessun nuovo tentativo cieco; richiesto scollegamento5s/ricollegamento. Ultima immagine confermata Burst64, stato attuale non interrogabile. Riferimento25d53 NON ripristinato a fine sessione.

## Risorse e ripresa

Entrambe le build: +464B data/BSS e +11000B testo rispetto25d53, inclusi512B IRAM; catena Runtime aggiuntiva16B entro64 approvati; SDK config identica. Nessun nuovo task/coda/heap previsto dal Burst. Nessuna nuova misura heap o watermark MCU: non trasferire quelle del genitore. Il primo audit per-frame incompleto è conservato nel preflight precedente, non torna valido con questi risultati.

Dopo il recupero verificare UID/Idle/isolamento e stato firmware prima di ritentare16 con directory di output nuova. Non richiedere nuovamente l’approvazione dello stesso piano. Una variante per volta, stessi pacchetti/flag,60s; se necessario8 già nel perimetro. Nuovi budget/politiche o cambi di protezioni richiedono un nuovo piano approvato. Infine ripristino esatto25d53, conferma SDK,60s più comandi/programma10s/StopDelete, livelli INFO e porta chiusa. Mai eseguire i controllori dentro le evidenze: copiarli in una directory vuota.

## Recupero successivo al ricollegamento

L’utente ha ricollegato la scheda. Porta cambiata1101→101, identitàUSB corretta.
Il primo tentativo sul vecchio nome non ha aperto il dispositivo. Sessione33
sul nome effettivo:5s di lettura passiva senza byte, un soloHello termina in
timeout, porta chiusa. Nessun caricamento, reset o scrittura flash. Un singolo
controllo JTAG fallisce prima di init con errore di lettura descrittoreUSB;
la periferica resta enumerata nel registro. Non è una diagnosi di cavo guasto
né un’attribuzione al firmware: servono ulteriori verifiche. Richiesto collegamento
diretto a un’altra portaMac e altro cavo dati se disponibile; attendere risposta.
Esito e chiusura in recovery-after-replug.json e session33-closure.json.

## Risultato finale dopo il secondo recupero USB

Il successivo ricollegamento ha consentito una sessione stabile34, porta1101,
UID corretto, boot iniziale233. Non attribuire la causa precedente al cavo o
al firmware: il recupero è osservato, la causa non è dimostrata. Nessun'altra
perdita durante tre caricamenti diagnostici, il ripristino e le prove seguenti.

| Variante | Singolo1ms: massimo extra | Concorrente1ms: oltre1ms |10ms: oltre1ms|100ms: oltre1ms|
|---|---:|---:|---:|---:|
| Genitore dff642dd |981µs|29/1000|26/200|1/50|
| Burst64, boot229 |877µs|15/1000|19/200|1/50|
| Burst16, boot234 |970µs|3/1000|1/200|0/50|
| Burst8, boot235 |764µs|3/1000|5/200|1/50|

Stessi pacchetti e60s per variante, sonda dinamicaOFF, boot differenti. Nessun
anticipo; pausa/ripresa/StopDelete e ripristino livelli/isolamento passati.
Burst16 è il miglior candidato nel caso concorrente osservato, **NON un requisito
chiuso**. Massimi concorrenti16:1102/1084/868µs extra. Una richiesta1ms ha quindi
callspan massimo2102µs, circa102µs oltre il tetto di prova2000µs. La misura include
il setup del syscall: non chiamarla latenza pura dell’ISR. I quattro sforamenti
sono campioni di questo programma, non una probabilità garantita.

Singolo: calcolo37868,01iter/s per16 e38110,15 per8, contro38192,57 genitore;
non è CPU per core né autorizza una perdita tacita.8 non migliora16 sul
concorrente, quindi scartato. Immagine8 f9b898740654cfb0f5ce20fcb746e375392c806aac5e13cfc7928ec7cf565493,
1426240B, stessa configurazioneSDK/budget;3gruppi ASan/UBSan passati prima
delflash. Build/manifest e risultati completi inquantum8/.

### Programma periodico originale e diagnosi, sulla variante16

Ricaricata esattamente8f9bfd88, boot236, perVM07originale:600/600pubblicazioni
entro±1000µs, massimo767µs; fase derivata dallo statoVM in pausa, non dal primo
evento osservato. Questo non cancella i fallimenti del concorrente. Nessuna
VM07 dichiarata su8 o64.

Cattura diagnostica mirata30s con sondaON e pacchetto diverso, dotato di
pubblicazioni aggiuntive per la correlazione: non confrontare il consumo con
multiOFF. Risultati1/10/100ms:7/1000,18/200,1/50oltre1ms, massimi1397/1457/1111µs.
PT0campione315:prima125813300,scadenzaeffettiva125814322,ingresso125813342,
Ready125814460(+138µs),inizioVM125815656(+1334µs),letturadopo125815697(+1375µs).
Callspanextra1397µs include22µs fra lettura precedente e base della scadenza.
**Ready→VM1196µs**,faseVM13(checkpoint),IRQadvisory125814024(−298µs),faseIRQ4.
Flags13,nessun armamento specificoPT0 osservato; non dedurre un guastoIRQ.
1000campioniC validi,invalid0/canceled0. Massimo intervallo di lock412µs su
scadenza125271304, diversa dall’outlier: non attribuirgli il ritardo osservato.
Il dato non distingue ancora crediti esauriti, attese nelle guardie, altri turni
o interruzioni RTOS: nessuna nuova politica implementata per supposizione.

DopoStopDelete, snapshot separato a core fermati per0,168s, poi entrambi ripresi:
Runtime13256B di watermark libero su16377B osservabili (allocazione16KiB), costo
netto init timer260B, ISRcore1. Solo scalari/hash pubblicati, nessun dumpRAM.
Delta statici464B e testo11000B incl512IRAM, catenaRuntime+16B; limiti invariati.

### Ripristino verificato e stato lasciato

Riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91
ripristinato viaOTA e confermatoSDK,boot237. Sessanta secondi senza riavvii o
variazioni archivio, comandiFREE/rifiutoCaptureinvalido,programma reale10s,
StopDelete,Idle e16righe isolate,livelliINFO. CPU riportata daStatus durante lo
screening:media30,0645%, aggregata, NON per core; programma fermo e diagnostica
OFF, non confrontare con il carico dei candidati. Sessione34completata eUSBchiusa.

Tutti gli esperimenti restano defaultOFF, nessuna adozione/main/tag. Restano
aperti TIM-01/TIM-03 e i collaudi fisici originali: non dichiarare tutte le
funzioni verificate da questo banco solaUSB. Proposta successiva solo
diagnostica, NON approvata: DEC-DEADLINE-ADMISSION-TRACE-20261221.
