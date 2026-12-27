# DEC-DEADLINE-TWO-STAGE-PREVIEW-C3 — prova hardware reversibile

Delega utente vigente per modifiche temporali anche architetturali documentate.
Checkpoint5dafc52; riferimento63a ordinario,boot684/crash0,Standby/righeFREE/
programma vuoto/radioOFF. C1/C2 scartati e rimossi,patch/evidenze congelate.
Non allargare soglie funzionali o ridurre capacità/frequenze/protezioni.

## Meccanismo attuale

Solo con candidato puroREADY/debugOFF,attesa≥200µs e budget extra disponibile,
primoIRQ a−192µs. Auto-reload GPTimer con periodo172µs produce il secondoIRQ
a−20µs,poi il callback disabilita l’allarme tramite API SDK. Il primo apre la
preparazione,il secondo chiude uno stato atomico controllato PRIMA di ogni
istruzione. Il target ESP originale resta invariato; ack attende la scadenza
vera e wake_waits rimane quello originale. Nessun utente eseguito inISR.

C3:massimo16istruzioni per frammento,ledgerD10/round-robin attuali. Dopo la
validazione opcode/operandi e prima di avanzarePC,interrompere davanti a
qualsiasi istruzione non pura: niente syscall,I/O,copie buffer o divisioni.
Stop/epoch/ammissione a ogni frammento; debug esclude preparazione. A confine
frammento restano anche il clock e il margine20 come fallback perIRQ tardivo.
Il getter non apre finestre oltre192µs. Nessun cambio priorità/interrupt mask.

Budget extra128 prenotati al massimo una volta per finestra≥1ms,limite200;
altrimenti64comeora. Se contatore non permette reload valido,nessun auto-reload.
Il solo clock di prenotazione è32bit con sottrazione unsigned: wrap attivo
corretto; dopo lunga inattività può solo negare conservativamente preview per
meno di1ms,non concedere budget extra o cambiare un’attesa. Clock utente e
coppia clock/contatore sono64bit come prima.

## Stato e concorrenza

Stato16B:window32,reserved16,hint8,padding,fase32,fault32. Fase enum IDLE0,
ARMED1,OPEN2,SETTLE3,con load/store atomici di word allineati; nessunRMW.
Runtime scrive fase prima/dopo aver spento il timer,ISR durante l’armata.
Fault sticky con store idempotente: errore SDK disabilitazione viene rilevato
al successivo arm comeHAL_IO,non nascosto. Cancel spegne allarme prima di
ritirare target/fase; ogni nuova armata azzera le fasi anche se cancel era già
inattivo. Ack spegne un eventuale auto-reload residuo. Zeroheap/task/code/PSRAM.

Contratti privati flagOFF:HAL preview_admit,preview_remaining,preview_open;
Interprete preview_eligible. Niente nuovaISA,formatiwire,puntatoriVM condivisi
conISR o risorse sottratte alle capacità esistenti.

## Contatore e cache

Auto-reload cambia il contatore privato del soloGPTimer,non hal_time_us né altri
periferici. Nuovo arm annulla PRIMA l’allarme e soltanto dopo acquisisce count e
clock come oggi: la coppia conta/tempo resta coerente. SDK ISR riabilita auto-
reload PRIMA del callback; il secondo callback lo spegne.

La funzione SDK gptimer_set_alarm_action è ammessaISR,ma era inFlash:
collocare codice/letterali immutati inIRAM tramite frammento di progetto,senza
modificare SDK/configurazione. Nel callback si usa soltanto timer valido e
configNULL; percorso raggiungibile,chiamate e dati verificati per cacheOFF.
Nessun logging inISR. Contare callback completo e getter,non soltanto gli altri
28simboli. Non disabilitare controlli o nascondere le chiamate dalla riserva.

Finanziamento: switch generico dei servizi in helperFlash noinline,corpo unico
in include condiviso identico al riferimento. Ricerca ServiceInfo,controlli
stack e protocollo retry invariati; solo time_now chiama direttamente il suo
caso DOPO gli stessi controlli. Tutti gli altri servizi rimangono implementati.
Verifica source-level dei tre corpi e costo del passaggio aggiuntivo; non
qualificare tutte le syscall dal solo test timer.

## Risorse e prima misura

SDK/config/clock uguali a63a,sonde eB192 OFF. IRAM esatto8104/8192B (32simboli,
SDK/callback inclusi),RAM statica+16B,IRAM totale immagine invariata. Catene
aggiunte:preview48B,IRQ32B,generici32B; stack allocati/protezioni immutati.
Due assert offline hanno respinto atomici8bit eRMW32 non garantiti lock-free:
prima di caricare si è scelto solo load/store32,verificati nell’ELF. Nessun
firmware di quei tentativi è stato caricato.

Primo screening:C3cd300dd9,33965attese,6,825438µs medi,max28,244>10,
zero>80/100/anticipi/crash. Peer2021559 contro2452750 diA:82,4%,sotto95%:
C3 NON adottato. Nessun abbassamento del criterio. C4 confronta quantum128,
lasciando la verifica hardware prima di OGNI istruzione.

## Compatibilità ancora aperta e ripristino

Preview prolunga la finestra senza giro completo dei servizi. Resta da
verificare/correggere la raccolta di completamenti eIRQbus prima dei timeout,
nonché interleaving di globals. Non basta che il precedente spinB avesse già
questo rischio. Nessuna adozione prima di beneficio e regressioni su Stop/debug/
epoch,eventi-timeout,8PT,100µs,publish,ADC,digitale/flash e altri servizi.

Prima screening60s identicofixtureA/radiosREADY/peer; valutare insieme tempi e
progressi:almeno95% diA senza perdere beneficio temporale. Se fallisce o non
migliora,ripristino63a ordinario SDKconfermato eguardia10s,conservando patch/dati.
Target10µs resta obiettivo,non garanzia. Nessun eFuse/bootloader/QE/erase.
