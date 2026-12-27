# Ritardi RowManager: due letture condivise, confronto e candidata scelta

**Candidata selezionata: C, lettura atomica del riesame + hint di recupero.**
Due finestre fisiche da60s:75.591 attese, media extra **7,490191 µs**, massimo
**59 µs**, CPU occupata aggregata **90,028%**, lavoro concorrente **+2,64%**
rispetto al riferimento installato951c. Nessuna soglia allargata o funzione
rimossa. I picchi sotto10µs restano **aperti**:2.781 attese sono ancora >10.
Questi dati non sono una garanzia di worst case o una qualifica completa v1.

## Localizzazione prima delle modifiche

[Piano della sonda](../docs/architecture/PROPOSED_ROW_PHASE_DIAG_2026-12-27.md),
[piano e revisioni delle correzioni](../docs/architecture/PROPOSED_ROW_RECHECK_RECOVERY_2026-12-27.md).
Delega autonoma rinnovata esplicitamente dall'utente durante la campagna.

La sonda nativa sulla951c distingue settingVport, coda locale, fault, riesame
Safety, acquisizione lock, VPORT, scansione fisica, unlock, pubblicazione e
recupero. Tutti gli otto massimi sono coerenti. La scansione fisica905–909 non
compare in essi: il suo hint era già attivo e la evitava correttamente a riposo.
I ritardi sono localizzati in **due getter condivisi con Safety/Core0**:

| Massimo della sonda | Tratto dopo la scadenza |
|---|---|
|123µs|Riesame Safety86,75µs; recupero18,26µs; ritorno e checkpoint restanti|
|92/84/82/82/81/81/79µs|Recupero dominante:41,64–67,70µs dopo la scadenza|

Nel123 il getter del riesame dura106,41µs complessivi, iniziando19,66µs prima
della scadenza. La callback era arrivata65,24µs prima della scadenza; dal punto
«programma pronto» al clockVM passano circa5,45µs. Non è quindi il solo dispatch
finale a spiegare quel ritardo. I getter prendono il mutex Safety; quello del
recupero legge anche GPIO/READY. Gli intervalli sono **tempi trascorsi**, includono
interrupt, stall e sonda: non equivalgono a CPU esclusiva o alla durata per cui
un altro core ha trattenuto il lock.

Sonda:b06307a4,34.880 attese, media9,345327µs, max123,7oltre80/1oltre100,
0anticipi/crash.163 timeline non attribuibili conservate,zero unmatched;
nessuna statistica esclusa dal timer. IRAM8181/8192B inclusa callback completa;
nessuna funzione preesistente spostata in Flash. I costi della sonda non sono
prestazioni della candidata senza sonda. [Dati e patch congelata suae4faf9](evidence/2026-12-27-row-phase/checkpoint.json).

Dopo Stop/Delete/radioOFF la lettura debug ha riguardato soltanto report e
hashELF. Poi ripristino obbligatorio protetto951c, SDKconfermato, guardPASS,
boot710/crash0, prima di ogni prova successiva. Nessun debugger nelle finestre.

## Interventi circoscritti: codice già disponibile, attivazione misurata

Il censimento delle macro effettive ha mostrato entrambe le varianti OFF nella
951c. Sono attivati i percorsi sperimentali esistenti, senza riscrivere moduli:

- **A — SAFETY_RECHECK_ATOMIC:** il medesimo contatore uint32 diventa atomico,
  con init, unico writer sotto i lock originali e lettore acquire. Stesso valore,
  firma e wrap; il contatore non autorizza alcuna operazione fisica. Rimangono
  tutti gli altri lock e controlli Safety. Nessun dato/heap/IRAM aggiuntivo.
- **B — R2_RECOVERY_EMPTY_HINT:** Safety pubblica il solo numero del recupero
  riuscito; Runtime ricorda l'ultimo già elaborato. Se uguale, non c'è lavoro
  di ripristino. Se diverso, esegue il percorso completo originale con
  Safety.lock, GPIO, READY, isolamento, intenti pendenti e retry. Non è una
  copia di READY o dei consensi fisici. Fault, riesame e transizioni delle
  righe continuano fuori dal ritorno rapido.8B di oggetti, **16B effettivi**
  con allineamenti, zeroheap o IRAM aggiuntiva.
- **C:** combinazione misurata indipendentemente, non somma teorica di A e B.

L'unico writer che aggiunge restorePending resta il recupero al cambio epoch;
gli altri percorsi lo cancellano. Il done si aggiorna soltanto quando gli
intenti sono esauriti; i nuovi recuperi restano osservabili. Init e pubblicazione
release/acquire sono verificati. Il vecchio fallimento sperimentale del22dicembre
su una VM molto diversa resta conservato: non è riscritto come PASS. La nuova
prova è giustificata dalla localizzazione attuale.

## Confronti fisici senza sonde

Stesso UID `0x00001c2904c21524`, CPU240MHz, SDK5.5.4, flashDIO, PSRAM80MHz,
auto suspend/check status flashON,tSUS50µs. Due radio **READY**, nessun traffico
dati radio o acquisizione ADC in questa fixture. Un PT attende scadenze
`time_now+1000`, un altro calcola/pubblica. Finestra60s e progresso misurati sul
micro; ritardi finaliUSB esclusi dal contatore del calcolo. Riferimento precedente
riusato sul medesimo banco/configurazione. Sono screening, non qualifiche di un'ora.

| Variante60s | Attese | Media extraµs | Maxµs | >10µs | Giri calcolo/s | CPU occupata aggregata |
|---|---:|---:|---:|---:|---:|---:|
|Riferimento951c|36935|8,161365|80|2760|36335,97|90,630%|
|A, solo riesame atomico|36673|7,845881|82|2135|36005,59|90,830%|
|B, solo hint recupero|37838|7,752524|55|2030|37350,81|90,358%|
|C, entrambi|37797|7,478900|59|1355|37310,65|89,962%|
|C, conferma stessa immagine|37794|7,501482|55|1426|37282,80|90,094%|

Zero anticipi, casi >100µs o >1ms extra, crash o riavvii nelle prove senza sonda.
A è **non adottata da sola**: media migliore ma calcolo−0,91% e CPU+0,20punti.
B ha dato beneficio e resta il rollback migliore. C è selezionata per media e
CPU migliori, calcolo+2,64% sul riferimento iniziale. Contro B il calcolo di C è
circa−0,15%, sostanzialmente stabile, non identico; i valori non sono nascosti.
La coda intermedia di C migliora, ma il singolo max59 contro55 di B non dimostra
un miglioramento del massimo. La ripetizione C è stata motivata da questo dubbio,
senza nuova compilazione o caricamento.

CPU è la media occupata dei due core, con topic1Hz fra3e59s, sotto questo carico;
non è CPU per core o a riposo. I delta piccoli e quantizzati non dimostrano un
risparmio generale. Le due C insieme:75.591attese,7,490191µs medi,59max,
2.781oltre10(3,68%),zerooltre60. Un'attesa nominale1ms ha quindi misurato in media
1,007490ms e al massimo1,059ms in queste finestre. Nuovi massimi non appaiati:
non attribuire automaticamente il residuo59 a Rows, IRQ o cache senza una nuova
traccia. Il target tutti<10 non è raggiunto né garantito dal numero di campioni.

## Funzioni e limiti delle verifiche

Sul dispositivo, **stessa immagine C dopo le misure**: configurazione asincrona
riga2INPUT e riga3OUTPUT, scritturaHIGH e letturaHIGH dell'uscita, lettura digitale
dell'ingresso, rifiuto `SAF_RECOVER_REFUSED=0x0204` senza una causa valida,
Stop/Delete e16righeFREE. Nessun fault o riavvio. Non sono misure di accuratezza
con strumenti esterni né un guasto fisico/recovery reale provocato sul banco.

Host: **43 casi RowManager +38 Safety, zero failure**, con UBSan, su configurazione
funzionale R2 pertinente. Coprono anche generazioni di recupero, verifica fisica
simulata, retry, intenzioni e vecchie operazioni che non devono essere ripetute.
Sono controlli funzionali, mai evidenza di CPU o precisione sulla scheda.

Conservati gli inconvenienti di banco e harness:

- Prima fixture: dichiarava permessi senza configure_row; correttamente rifiutata
  in Trial con IO_ROW_MODE/PRG_TRIAL_FAILED. Non è un PASS funzionale.
- Una copia del vecchio risultato ha bloccato l'esecuzione successiva prima dei
  comandi; distinta dal risultato del programma corretto.
- Fixture con configurazione e wait lungo: Start riuscito, ma il tester chiedeva
  snapshot di una VM non fermata; rifiuto0x0906. Versione finale termina con HALT
  e viene letta nello statoDONE. Nessuna modifica firmware per far passare il test.
- Primo configure host: Python privo diPyYAML; corretto selezionando ilvenv.
- AddressSanitizer su questo Mac si bloccava nell'inizializzazione dyld/malloc,
  **prima del main**. Stack campionato e processi propri arrestati. Stesse
  aspettative eseguite con UBSan; nessun PASS ASan dichiarato e nessuna protezione
  della scheda cambiata. Limite dell'ambiente registrato per il consolidamento.

## Ripresa, configurazione e artefatti

C installata, SDKconfermato e guard10s finalePASS:
**boot713/crash0/Standby/programma vuoto/16FREE/radioOFF/logINFO originali**.
Nessun debugger dopo il ripristino951c seguito dalle normali OTA A/B/C.
Nessun bootloader/QE/eFuse/chiave/main/tag modificati. IRAM selezionata resta
**8007/8192B**, RAM statica C+16B rispetto951c, nessuna capacità o frequenza ridotta.

C BIN SHA256 `20fe2cc47ad3cc7ae99970365aa136d74c70d2b77e5e8a8044ab2eb0ac88abb6`.
Rollback B `47a8c3aceb5bd59707d1c2065a000adac493210375c707385b872f263080cd43`;
originale951c conservata. Nessun rollback è già stato eseguito dopo C.

Preset scelta **`timer-row-readers-candidate`**, sperimentale, con SDKconfig
congelata `c-sdkconfig.txt`. Una configurazione fresca del preset ha prodotto
**esattamente le stesse macro SBB** dell'immagine misurata, senza extra/mancanti.
Le altre due preset sono confronti A/B; default v1 invariato. Ricompilare produce
un nuovo artefatto che non eredita automaticamente il PASS fisico.

[Evidenze A/B/C e selezione](evidence/2026-12-27-row-readers/selection.json),
configurazioni e patch dei preset indipendenti suae4faf9. Fixture portable:
`fixture/score.sbs`, pacchettoSHAfd32c056 ricostruito e verificato; runner
`tools/timer_wait_score.py`, solo riformattato con ASTidentico a quello usato.
Il chiamante deve avere autorizzazione aLoad/Start/Stop/Delete e un ClientUSB
esclusivo su banco vuoto; il runner non apre seriali, non carica firmware,
non gestisce credenziali radio. Non trasferire i PASS a carichi non provati.

Owner154 esclusivo inattivo dopo65, prossimo66. I vecchi requires_attention
nei comandi58–63 riguardano fixture/harness e restano nella cronologia;
lo stato finale65 è verificato. Riutilizzare l'owner, non aprire un secondoClient.
