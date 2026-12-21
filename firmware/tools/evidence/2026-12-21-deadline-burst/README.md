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
