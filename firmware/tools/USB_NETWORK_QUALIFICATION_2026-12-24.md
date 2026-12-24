# Collaudi USB/rete — 24 dicembre 2026

**Ora recorder, VM, segnali, debug, impostazioni, recupero e persistenza superati
nei casi indicati sotto. Riavvii radio con ADC: NON SUPERATI.** Non è la chiusura
di tutti i collaudiV1. Nessuna modifica firmware, soglia o architettura in questo giro.

Una sola scheda `1C:29:04:C2:15:24`, solaUSB e rete; nessuna periferica o carico.
Immagine `d2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93`,
ELF `6b34636dc8144e2d95336e25bc0c1fefcd1764d328ecf3ba8a32cf72914f58ae`.
Sorgente di riferimento48bf2e7. Profilo fisico sperimentale già installato:
URGENT eSELFTESTON, STAGES/EVENT_YIELDOFF, baseI2C4; non è il profilo release.

## Esiti fisici

| Gruppo | Esito e copertura effettiva |
|---|---|
| Recorder3600s | PASS:3601,47s, Wi-Fi+BLEREADY, ring pieno43690record/524280byte; ordinali297905..341594 tutti corrispondenti ai valori e alle16reti, senza perdite o duplicazioni nella sequenza. Cursore finale, rifiuto cursore futuro e riusoPASS. Nessun eventoSafety rilevato nella finestra. |
| VM | PASS17controlli: interi/float/bitwise/stack/salti/call/globali/buffer, trap isolate e altroPT sano, rifiuti verificatore, conservazione artefatto attivo, confini caricatore, pacchetto esattamente131072byte verificato ed eseguito. |
| Segnali | PASS15controlli con raccoglitore corretto: limite5Hz su pubblicatore nominale20Hz, soglie, eventi consecutivi, payloadbyte, GOOD/STALE/recupero, deadband, rifiuti e unsubscribe. |
| Debug | PASS11controlli:16breakpoint/8watchpoint, saturazione, rifiuti, riuso slot e nuova generazione watchpoint. Non prova tutti i trigger contemporanei sotto massimo carico. |
| Impostazioni | PASS17controlli: nome/24byte/vuoto/UTF8, rifiuti, permessi, valori protetti invariati. Nome originale ripristinato. |
| Cicli radio+ADC | **FAIL nel terzo ciclo**. Due cicli completi passati, ciascuno con3catture da1000campioni a10kHz con entrambe le radioREADY e1cattura dopo lo stop. Nel terzo, entrambeREADY ma interventoSafety prima del completamento delle catture: PWR_READING_FAILED, riga2LOCKED, Capture rifiutata conMEAS_ROW_NOT_READY. |
| Recupero SAF-04 | PASS tramite il servizio esistente, dopo salvataggio della causa; senza reset, rimozione del programma e righe nuovamente disponibili. Non sana l'esito negativo dei cicli radio. |
| Rollover timestamp | PASS:5899record attraversano un limite naturale2^32µs, con1wrap nei timestamp grezzi, ordinali/mappa reti/cursori/riuso corretti. Nessuna manipolazione del clock. Non è il wrap del contatore ordinale2^32eventi. |
| Metadati Power/RAM | LetturaPASS, fuori dalle finestre funzionali e prima dei reset. Contatori coppiePower failure/retry0, lease expire0; non equivalgono a zero interventiSafety, che ne ha registrato uno distinto. NumeriRAM sotto. Stack/blocco massimo non qualificati. |
| Persistenza | PASS2reset normali: programma scalare e nome conservati senza nuovoStart; dopoDelete il programma resta assente al reset successivo e il nome originale è conservato. Boot459→460→461, crash0, archivio27/427 invariato. Nessun power-loss dedotto. |

Il carico recorder è nominalmente100pubblicazioni/s complessive; non è una prova
di accuratezza a100Hz. Nell'ultima finestra conservata i gap medi osservati sono
10524,33µs. L'ora già superata conVM/radio/719catture è
[una campagna distinta](I2C_PAIR_URGENT_HOUR_2026-12-24.md).

## Anomalia da risolvere

[FW-RAD-FRESH-01](../docs/backlog/POWER_FRESHNESS_RADIO_RESTART.md): intervento
PWR_READING_FAILED a3959574735µs, riga2, durante i cicli radio. I contatori delle
coppieI2C sono0; una lettura divenuta troppo vecchia è l'ipotesi principale, ma
età precisa al fault e faseSDK responsabile non sono ancora misurate.
Non attribuire già il problema a un task specifico né allargare le soglie.

La sequenza si è fermata, ha salvato la storiaSafety prima di ogni recupero/reset,
poi ha completato soltanto i gruppi indipendenti. Il primo cleanup del ciclo
fallito lasciava correttamente la rigaLOCKED; il recupero ordinario successivo
e il cleanup finale sono attestati separatamente. Nessuna nuova immagine caricata.

## RAM rilevata prima dei reset

| Memoria | Libera al rilevamento, radioOFF | Somma conservativa dei minimi per regione durante il boot459 |
|---|---:|---:|
| Interna ordinaria |80155B|10135B|
| PSRAM |166564B|123376B|

I minimi delle singole regioni possono riferirsi a istanti diversi: la somma
non è una misura del minimo libero totale simultaneo. Questi valori includono
la storia di carico dello stesso boot, non un nuovo campione con radio eDMA
attivi. RTC separata7788B, esclusa dall'interna ordinaria. Non dedurre il blocco
massimo allocabile, margini stack o capacità di future periferiche.

## Evidenze e correzioni del banco

[Manifest verificabile](evidence/2026-12-24-usb-network-qualification/manifest.json).
Le sottocartelle contengono risultati, fixture e diagnostica; la traccia integrale
del recorder resta locale, con hash nel risultato. Niente credenziali, nome
originale della scheda o log integrali esportati.

Conservati: primo armamento errato del recorder, interruzioneUSB confermata
dall'utente, prima prova segnali che ascoltava soloFrame.values invece diFrame.event.
Il raccoglitore corretto è `events-retry`: il firmware non è stato modificato.
Le correzioni delle fixture fatte prima dell'esecuzione sono in `fixture-review.json`.
I percorsi originali nei sorgenti sono quelli del banco locale: non sono un
runner portabile autonomo. Le prove sono fisiche, non simulazioni.

## Stato finale e residuo

Boot461/crash0, Idle, nessun programma,16righe isolate senza errori, radioOFF,
nome originale ripristinato. Owner112 e relativi processi di supporto chiusi.
Archivi conservati. Nessun main/tag/release o promozione del profilo firmware.

Restano il difetto nei riavvii radio, RAM/stack e frammentazione dettagliati,
perdita reale del collegamento radio e casi OTA/watchdog/power-loss non coperti,
consolidamento del profilo definitivo e conflittoPRG-01/70KB. Servono strumenti
o periferiche per accuratezzaADC, trigger/segnali, bus, GPIO/PWM/IRQ e protezioni
elettriche. CAN e matrice sono campagne separate. Vedere
[lista dei collaudi rimanenti](SINGLE_BOARD_REMAINING_2026-12-24.md).
