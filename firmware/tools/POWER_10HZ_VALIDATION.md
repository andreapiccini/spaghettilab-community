# Mantenere e verificare acquisizione e Safety a10Hz

Le decisioni approvate sono [DEC-POWER-10HZ](../docs/architecture/PROPOSED_POWER_10HZ.md)
e la [eccezione refresh VPORT](../docs/architecture/PROPOSED_POWER_10HZ_REFRESH.md).
Leggere prima queste decisioni, CONTRIBUTING e gli header Power/Safety/righe.
Le specifiche originali1ms/10ms restano nello snapshot storico: non dichiararle
soddisfatte dal nuovo comportamento e non cancellarne le righe dal backlog.

## Comportamento da preservare

| Percorso | Contratto corrente |
|---|---|
| V/I a regime | Coppia ogni100ms, nessun recupero a raffica |
| Coppia V/I | Completamento entro3ms; attesa minima iniziale conversione1ms |
| Snapshot | Valido fino a150ms inclusi; oltre, errore e abilitazioni rifiutate |
| Valutazione delle soglie | Solo campioni nuovi: primo alto WARNING, secondo consecutivo TRIPPED; normale o gap oltre150ms interrompe la sequenza |
| Tempi software | Circa100–200ms più jitter per sovraccarico persistente; impulsi tra campioni possono sfuggire |
| Manutenzione Safety | Timer10ms, attesa massima20ms, heartbeat50ms invariato |
| Richieste righe/limiti/rollback | Avviso sulla coda Safety esistente; lavoro per round limitato, timer come recupero se avviso perso |
| Alert | Taglio ISR immediato e latch invariati; nessun filtro100ms sull'hardware |
| Cambio VPORT |5ms spento+5ms selezione+10ms verifica; richiesta monouso al contesto Safety dopo abilitazione |
| Prova della nuova tensione | Inizio acquisizione al/dopo `enabled_at`, non solo completamento;95–105%, enable reale e spegnimento su errore |
| Compatibilità | Nessun nuovo formato Flow/storage, layout `PowerReading`, task, coda o dimensione di stack |

Non leggere l'I2C interno da Runtime/Comm. `power_request_refresh` ammette una
richiesta coalescente; il buffer del job in corso resta posseduto dalla HAL
fino al suo terminale. Su errore non riprovare a raffica. Il chiamante usa
`power_last_reading_after` per distinguere una coppia iniziata prima del cambio.
Una lettura vecchia può ancora essere uno snapshot ordinario valido senza
costituire una prova della nuova tensione.

## Ordine di lavoro per le ottimizzazioni

Su istruzione esplicita dell'utente del19 dicembre2026, nelle prove di
miglioramento CPU: modifica approvata, compilazione del target, caricamento e
misura sulla scheda prima; simulazioni e uniformazione definitiva dopo che il
beneficio è dimostrato. Non far attendere lunghe suite host per scoprire che
un candidato non migliora. Preservare identità, immagine/backup, uscite isolate,
limiti e guardie esistenti. Se non migliora, conservare l'esito e analizzare la
causa, senza dichiarare il candidato qualificato. Le regressioni restano
necessarie prima dell'accettazione definitiva. L'ordine della compilazione e
dei controlli del formato reale dell'immagine non implica una simulazione.

## Regressioni da eseguire dopo il confronto utile

Configurare build nuove con i preset documentati in CONTRIBUTING, dipendenze
Python del progetto e `SBB_DIAG_CPU_PROFILE=OFF`; non riusare i risultati di un
binario compilato prima della modifica. Come controllo iniziale:

```sh
ctest --test-dir build/sim --output-on-failure --no-tests=error \
  -R '^(power|safety_supervisor|row_manager|settings_flow|entry|entry_health|capture_flow|firmware_usb|manual_rows|program_manager|can_tunnel)$'
```

Il sottoinsieme non sostituisce le suite SIM completa normale/sanitizzata e
nativa normale/sanitizzata richieste per bus, Safety e contesti. Costruire poi
board/bench/demo/usb_echo con SDK5.5.4 e controllare immagini/IRAM, usando le
configurazioni risolte approvate. Conservare limiti, assertion e watchdog.

Casi significativi in `test/power/test_power.c`: cadenza e nessun burst dopo
ritardo, confine150ms, durata coppia3ms, refresh con coppia iniziata prima del
cambio ma completata dopo, richieste ripetute coalescenti e retry non accelerato
su errore. In `test/safety_supervisor`: due campioni distinti, lettura ripetuta,
gap, impulso non osservato, alert immediato, coda piena e richiesta comunque
ammessa. ROW-04 deve conservare i vecchi controlli5+5+10ms e95–105%, errore di
lettura, tensione sbagliata, commit fallito e cancellazione. Non allargare questi
tempi per far passare il candidato. Verificare anche swap/trial di programmi,
acquisizioni e risposte Flow: il solo test Power non copre il servizio Safety.

## Confronto sulla scheda

1. Identificare scheda, alimentazione e variante; preservare immagine e backup.
   Verificare sorgente, flag OFF, configurazione risolta e hash dell'immagine.
   Scheda nuda/soloUSB, programma EMPTY/fermo e16righe libere/isolate sono un
   assetto specifico, non una prova sotto carico o di tutte le funzioni.
2. Usare un solo proprietario della portaUSB e un solo oggetto `Client` di
   `flow_cli.py` per segmento. L'apertura della porta può causare un reset su
   questo banco: non aprirla ogni due secondi e non confondere quel reset con
   un riavvio spontaneo. Conservare preludio e tentativi falliti separatamente.
3. Hello/Info, capacità e archivio iniziali. Con gli ID di sistema esistenti
   sottoscrivere CPU0x000b e memoria0x000c. Non aggiungere contatori al candidato
   per misurare il candidato senza prima quantificarne l'effetto.
4. Per600secondi mantenere la stessa sessione con keepalive e acquisire301
   campioni Status+16righe+identità archivio, ogni2secondi. Confrontare tempi
   monotoni effettivi, non solo il numero dei giri. Rifiutare riavvii, modifiche
   archivio, programma avviato o righe attive. Nessun debugger/halt.
5. Sospendere tutto il traffico Flow per60secondi mantenendo al massimo lettura
   passiva della stessa USB; poi un Hello deliberato e ricontrollo stato/archivio.
6. Ripetere assetto e procedura sulla nuova immagine dopo installazione validata.
   Registrare minimo/media/massimo CPU, campioni, durata, memoria, errori,
   immagine, SDK VALID e configurazione. Il valore Status è complessivo sui due
   core: non dividerlo o trasformarlo in una nuova misura del core0.
7. Con flag OFF non si contano fisicamente le coppie I2C tramite questi topic:
   i topic V/I erano già limitati a10Hz nella vecchia versione. La cadenza del
   codice e le prove SIM sono prove distinte da una misura sul bus reale.

Senza carichi e strumenti non dichiarare verificate soglie/tempi elettrici,
ADC delle righe, alimentatori, matrice assente, RF o comunicazioni con peer.
La telemetria RAM è il peggiore pool in percentuale: non sono byte liberi DMA,
heap totale o margini degli stack. Una compilazione con frame più piccoli non
sostituisce i watermark fisici.

## Installazione, esiti e recupero

Usare percorso OTA e guardie esistenti; conservare Begin/trasferimento/End,
notifica di boot e hash letto dalla flash. End oltre30s è un fallimento, anche
se i chunk sono arrivati. Non rilanciare End o un secondo job alla cieca.
Per il recupero leggere la guida OTA e il report storico del18 dicembre: la
selezione SDK di una baseline già riletta e validata è recupero, non un End
riuscito. Non scrivere chiavi/eFuse né cambiare partizioni o guardie.

Aggiornare rapporto corrente, ripresa, audit come osservazione successiva e
Vault. Preservare i106ticket/256criteri originali e i fallimenti. Un miglioramento
CPU a programma vuoto non chiude il requisito originale sotto5% né i collaudi
simultanei; registrare il valore reale e il perimetro di ogni risultato.
