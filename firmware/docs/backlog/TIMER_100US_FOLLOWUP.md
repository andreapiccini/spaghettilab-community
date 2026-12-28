> 28 dicembre: [R53–R59, prove e limiti](../../tools/TIMER_FOCUSED_RESIDUALS_2026-12-28.md). Priorità picchi<10µs, poi media idealmente<5µs; obiettivo aperto. R59 non selezionato; nuovo controllo R50max52µs incluso avvio. Diagnosi task R60 separata, nessuna nuova chiusura o promozione.

> Richiesta futura separata: [delayMicroseconds, massimo 100 ns su 1 µs](DELAY_MICROSECONDS.md). Non cambia il criterio corrente sotto 10 µs e non ne interrompe l’ottimizzazione.

> Aggiornamento: R13, 3 finestre60s, 124.764 campioni/media6,996818µs/max34µs, 1.021oltre10. **Obiettivo medio e massimo<10µs ancora aperto.** [Diagnosi e ripresa](../../tools/TIMER_DIAGNOSIS_RESUME_2026-12-27.md). Nessuna nuova funzionalità o obiettivo di qualifica aggiunto.

> Ripresa fisica bloccata dalla USB dopo il tentativo di ritornoR13: nessuna nuova confermaSDK. [Stato corrente e recupero necessario](../../tools/RESUME_FLASH_TIMING_2026-12-26.md). R16non adottata,R17mai caricata; non chiudere iltarget da una compilazione.

> **Obiettivo corrente ribadito dall’utente:** extra **medio <10 µs e massimo osservato <10 µs**, entrambi stretti. Un massimo pari a10µs non supera il criterio, anche se il contatore `oltre10` è zero. Stato **APERTO**: riferimento normaleR13,83.184campioni,media6,995925µs,max30µs,691oltre10. La vecchia accettazione+100µs e i risultati sottostanti restano cronologia, non sostituiscono questo target. [Cause accertate, limiti e piano corrente](../architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md). Nessuna funzione/capacità/soglia può essere sacrificata per chiuderlo.

> 27 dicembre: [lettori Safety/Rows, A/B/C e prove](../../tools/TIMER_ROW_READERS_2026-12-27.md). C selezionata:75591attese/media7,490µs/max59,CPU90,028%,calcolo+2,64%vs951c. Stesse informazioni senza lock nelgetterrecheck e senza ripollare recuperi giàcompletati;controlli fisici invariati. 81casifunzionaliUBSan+GPIO/Stop/RecoverRefusedfisiciPASS,ASanMacbloccato prima delmain dichiarato. Targetpicchi<10 **APERTO**:2781oltre10;nessuna garanziaworstcase o nuovaguida di tuttefunzioni. Preset dedicata verificata,candidata20fe2cc4 installata,nessuna soglia allargata.

> 27 dicembre: [localizzazione nativa e watch mask](../../tools/TIMER_NATIVE_WATCH_MASK_2026-12-27.md). Candidata:36935attese/media8,161µs/max80/zerooltre80,calcolo+3,77%,CPU non peggiorata;watchattivo/remove/riaggiunta e8casi debugPASS. Nessuna funzione rimossa. Targetpicchi<10 **APERTO**:2760oltre10. La sondaR1 distingueva watchround5/8 daRows3/8;nuovo80 senza timeline,nessuna attribuzione automatica. FlagOFF perdefault,candidataSDKconfermata sulbanco.

> 27 dicembre: [correzione early handoff R1](../../tools/TIMER_EARLY_WAKE_HANDOFF_2026-12-27.md). Un minuto35704attese/media8,312µs/max84/0oltre100; lavoro concorrente conservato. Implementazione sperimentaleOFF perdefault,candidata installata con guard10sPASS. Nessun servizio saltato o soglia allargata. Criterio ancora APERTO per picchi rari/carichi nonmisurati; nessuna garanzia universale o picco<10 dimostrato.

> 27 dicembre: [localizzazione dei picchi sullo stesso evento](../../tools/TIMER_PAIRED_STAGE_DIAG_2026-12-27.md). Trovato un percorso early wake→manutenzioni→ripresa tardiva; confermata la ricorrenza anche con collocazione normale del codice. Nessuna correzione ancora adottata,criterio APERTO. Prossimo intervento mirato su questo passaggio; debug senza earlyflag distinto. Normale ripristinato,nessuna soglia modificata.

> 27 dicembre: [prova di ammissione dei servizi](../../tools/TIMER_SERVICE_ADMISSION_2026-12-27.md). Media conservata e meno ritardi intermedi, ma circa 2,5% di calcolo in meno e nessun beneficio dimostrato sui picchi più rari. Varianti non adottate; riferimento ripristinato dopo la prova. Obiettivo ancora aperto, nessuna soglia modificata.

# FW-TIM-100US — richiesta aggiuntiva al collaudo20/20

**Stato: APERTO, miglioramento parziale verificato.** Richiesta utente: portare
tutte le attese nominali1 ms entro 1,1 ms sul carico di prova, preservando funzioni,
capacità, frequenze e protezioni. Non allargare le soglie né nascondere campioni.
Non aggiunge altre righe o obiettivi alla checklist USB/rete storica 20/20.

## Ordine richiesto e campagna in corso

Andrea richiede prima individuare e ridurre i picchi299us senza peggiorare
le funzioni, poi cercare extra medio<10us. Prove fisiche60s,nessuna soglia
allargata. [Diagnosi e confronti progressivi](../../tools/TIMER_PEAK_SCAN_2026-12-25.md).
Correzioni ancora sperimentali/defaultOFF: VMtelemetria152B ha prodotto
34112attese/media19,954us/max248/108oltre100; nessun nuovo PASS100us.
Quattrogruppihost e thread2000job passano,non sostituiscono le misureMCU.
ControlloNOP sullo stessofirmware successivo:extra>100da134a6,media19us
invariata; nessuna funzionalità firmware rimossa nel candidato normale.
La pubblicazione contribuisce quindi fortemente alla coda,non spiega tutta
la media né ogni outlier. Sonda di unpicco249us esclude cambi task/kernel
switch inqueltratto,non altriIRQ/cachemiss. Non attribuire retroattivamente
il299storico a un solo evento nontracciato. Nuova provasliceIRAM in corso:
cap8192,funzioni/commit/consegna preservati,nessun dato definitivo ancora.

## Contratto di prova

Una scheda USB, Wi-Fi e BLE READY, fixture pubblica con un PT che attende una scadenza
`time_now+1000` e uno che calcola/pubblica ogni 1000 iterazioni. FinestraMCU60s,
stessa fixture/configurazione, hash immagine e sorgenti, logScheduler WARN nella
misura/INFO ripristinato. Riportare conteggio, media, massimo, oltre 100/500/800/
1000 µs, anticipi e avanzamento concorrente. Nessuna garanzia per carichi diversi
o periferiche non provate deriva automaticamente da questo contratto.

## Accettazione

- Tutti i campioni della finestra dichiarata entro+100 µs e nessun anticipo.
- Nessuna modifica di frequenza/capacità, soglie, watchdog, stack o buffer per
  promuovere il risultato; nessuna notifica/pubblicazione persa o successo anticipato.
- Controlli mirati di funzionalità, lifecycle/debug/sessioni e margini dopo il
  beneficio; conservare fallimenti e ripristino, distinguere observer e normale.
- Documentare le decisioni architetturali e la compatibilità prima del codice.
  La delega timing registrata consente gli interventi nel suo perimetro, non
  una modifica silenziosa della semantica dei servizi o delle protezioni.

## Diagnosi e correzione orologi —25dicembre2026

[Rapporto](../../tools/TIMER_CLOCK_CAUSE_2026-12-25.md): notificaISR~2µs,
READY→resume~6µs, prima lettura~2µs; attesa maggiore prima diREADY.
Abbinamento contatore/timestamp corretto senza nuova RAM/IRAM, lead32 invariata.
Due finestre normali70276attese:media27,526µs,max283µs,1571oltre100µs(2,235%),
nessun anticipo o caso oltre500µs. **Il criterio stretto resta aperto.**
Checkpoint/registro/prefisso telemetria non adottati: vantaggio complessivo non
confermato. Non riaprire altre qualifiche; non promettere hard-real-time o CPU
invariata dal solo numero di attese. Consolidamento fisico mirato PASS: immagine28669d0e,35107attese,media27,565µs,max299µs,753oltre100µs. VM/debug/sessioni e3ADC+3digitali con due radioREADY passati. Nessun criterio100µs chiuso.

## Cinque confronti successivi su publish — nessuna adozione

[Risultati e patch](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md):
consegna differita, bitmap delle iscrizioni vuote, validazione immutabile e
combinazioni provate fisicamente per60s. Nessuna migliora insieme media e
frequenza degli extra oltre100us; tutte ripristinate. Riferimento fresco1bb4:
35325attese,media37,277us,max353,1813oltre100 (5,13%). Non promettere il100%
entro1,1ms. Nessuna nuova soglia, funzione ridotta, ora o CI dichiarata.
Prossima indagine: attribuzione degli sforamenti frequenti a fase/PC e distinzione
tra lavoro CPU e attese prima di ulteriori cambi permanenti. CAN resta in pausa.

## Risultato precedente conservato


1bb48e23:35341 campioni, extra medio37,254 µs,massimo 322 µs,1863oltre100 µs (5,27%),
0oltre500/800/1000 e 0 anticipi. Il criterio100 µs quindi NONèsuperato.
Conservati soltanto getterepoch atomici e hint quiescenza ProgramManager,
24 B statici. Indici/polling/collocazioni ulteriori scartati. Pubblicazione sincrona
osservata fra le cause residue; non attribuire ogni campione a quella sola causa.

Prima di continuare leggere [rapporto completo](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md)
e [contratti correnti](../architecture/NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md).
La prossima proposta deve ridurre il costo dei percorsi non preemptibili senza
spezzare commit, ordine, filtri, ownership, consegna, debug o cancellazioni.
Non differire/rimuovere funzioni o sostituire il carico per ottenere il PASS.
CAN e misure elettriche su due schede restano in pausa.


### Esito Worker+confini, prova fisica60s dopo recupero USB
3fcc effettivamente identificato daELF e riavvio ordinario confermato prima della misura:33581attese,media21,372µs,max180µs,137oltre100µs,0anticipi/crash;peer2074437. Non adottato rispetto4059b0(18,741µs,max239,47oltre100,peer2418562): massimoinferiore ma media/frequenza/progresso peggiorano. Ripristinare4059b0; nessuna soglia allargata né capacità/funzioni rimosse. Entrambiobiettivi ancoraaperti,nessunPASS100µs oqualifica completa. Dati in tools/evidence/2026-12-25-peak-scan/worker-service-boundaries.json.


### Guardia pre-publish IRQpending: beneficio verificato, obiettivi ancora aperti
acccb379su4059b0:35658misure60s,extra17,060µsmedio/196max/35oltre100(0,0982%),0anticipi/crash,peer2444840. Contro18,741/239/47oltre100(0,1334%)/peer2418562. Rinviasoltanto tentativo SENZAeffetti prima della pubblicazione se richiestaIRQgiàpresente(lead32us),viaPCretryesistente;argomenti econtrolli/consegnepreservati,commitnoninterrotto. Nessuna RAMstatica/IRAMaggiuntiva.8logici+8debugfisici+8sessionefisiciPASS;nonqualificacompleta négaranziaworstcase. Candidatoprovvisoriosulbanco,presetreleaseinvariato,nessunsogliaallargata. Restano35superamenti100us e media>10us;nonchiudereticket. Evidenze tools/evidence/2026-12-25-peak-scan/publish-pending-deadline*.json e piano PROPOSED_PUBLISH_PENDING_DEADLINE_2026-12-25.md.

Aggiornamento esplorativo: E8,35350campioni/17,138557µs medio/162max/25oltre100,0anticipi/oltre500/crash. Nessuna chiusura target100µs o10µs. CodaScheduler vuota ottimizzata senza capacità ridotte; prove native funzionali PASS, regressioni fisiche mirate e consolidamento ancora da completare. Diagnostica separata osserva un caso21703µs legato aIRQflash tardivo; verificare standardSDKauto-suspend dopo compatibilità chip/bootloader. Conservare fallimento, non filtrare primi5s trial. Dettagli nel rapporto TIMER_PEAK_SCAN_2026-12-25.md.

## Candidato precisione: obiettivi osservati, limite flash aperto

Profilo separato `timer-precision-candidate`, BIN3ca9da3f: due finestre fisiche da60s,72769attese,7,660061µs medi,96µs massimo,zero anticipi e zero sforamenti oltre100µs. Superati controlli attese/debug8/gestioneprogramma8/ADC3×15000@10kHz/digitale3×150000@1MHz con due radioREADY. Standby finale16FREE/radioOFF,nessun crash o reset; nessun JTAG dopo boot SDK confermato.

Il requisito è osservato in questo carico, non garantito per tutti: flash concorrente e precedente casoNVS21,703ms restano aperti. Il margine interno64µs non allarga il criterio100µs e non permette riprese anticipate; può costare CPU(upper3,2%a1kHz vs32µs,peer−1,7%vsPMIRAM32). PMIRAM occupa1536B interni in più, nessuno stack/buffer ridotto. Nessuna promozione della preset `v1-candidate`, main, tag o release. [Profilo e manutenzione](../architecture/TIMER_PRECISION_CANDIDATE_2026-12-25.md); evidenze `tools/evidence/2026-12-25-peak-scan/precision-candidate-summary.json`.

Nuova istruzione dell’utente dopo il candidato: pubblicare codice/evidenze/ripresa e proseguire sui picchi durante scritture flash, prove fisiche60s senza perdere progressi o funzioni. Obiettivo aspirazionale picchi vicini10µs e media ancora inferiore; nessuna modifica dei criteri per promuovere i test. Riferimento congelato3ca, due finestre normali72769attese. La nuova campagna flash deve confrontarsi con questo riferimento e mantenere una via di ripristino esatta.


## Aggiornamento26dicembre — scrittureFlash, non nuova checklist

Il checkpoint normale4f426c8 conserva72769attese/7,660061µs medi/96max/zerooltre100. Nei tre uploadinattivi/minuto il migliore massimo osservato è1496µs extra(B), non adottato; i tentativi locali/map/tabelle/PSRAM non chiudono il criterio. SondaSDK: zero invalidazioni su123chiamate e picco timer1968µs inaltroistante; non attribuire più il picco maggiore a un’invalidazione senza una nuova prova. IRQin tempo, ritardo residuo principalmente prima della ripresa nel campione osservato.

Prossimo fast-tail: usa solo coda nonassegnata degli esistenti4KiBVM, preserva capacità e fallback; compilato/audit7787/8192B,6suiteUBSanPASS,**NONcaricato**. USB bloccata dopo ritornoOTA; richiede ricollegamento e preflight positivo, nessuna prova fisica inventata. Seguire tools/RESUME_FLASH_TIMING_2026-12-26.md e tools/TIMER_FLASH_FOLLOWUP_2026-12-25.md. CriterioflashrestaAPERTO; nessunmain/tag/release o sogliaallargata.


### Ripresa dopoUSB — copia interna realmente provata

Bidentificataall’avvio;fast-tail36441611 caricatoSDKconfermato.60snormale35439attese/7,824120µs medi/85max/0oltre100;60sflash35231/9,180977µs/1831max/49oltre100/27oltre1ms. Nessunanticipo/crash,8casi programmaPASS. Witness266B reali inRAMinterna,offset0/4096disponibili. Nonèfallback e nonmigliora ilcriterioFlash:nonadottare. Ritornoesatto3ca conconfermaSDK,10sguardiaPASS,boot650/crash0/16FREE/radioOFF/programmavuoto. CriterioFlash ancoraAPERTO; nessunnuovoobiettivo. Evidenze fast-tail-*-physical e outcome26dicembre;Resume aggiornato.


## 27 dicembre — residuo Meter, ripristino bloccato

La traccia nativa localizza tutti gli otto picchi maggiori nel giro Meter senza acquisizioni attive. Nessuna correzione funzionale adottata: USB persa prima del ripristino normale. Sonda archiviata e rimossa dal sorgente, ma ancora ultima immagine confermata sulla scheda. Dettagli, limiti e procedura obbligatoria in [TIMER_RESIDUAL_PHASE_2026-12-27](../../tools/TIMER_RESIDUAL_PHASE_2026-12-27.md). Target tutti sotto10µs aperto.


## 27 dicembre — cause accertate e due interventi misurati

[Registro chiaro di cause, TODO, piani e limiti](../architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md): recorder inattivo ottimizzato, poi nuovo checkpoint fra turno VM e servizio dispositivi. Due60s finali77.407attese/media7,096632µs/max55/1.326oltre10;CPUaggregata89,648%,lavoro utile38.447,64/s. RAMstatica+0B,IRAMselezionata8.007B invariata,defaultOFF. R3 confermataSDK eguard10sPASS,boot723/crash0/Standby/vuoto/16FREE/radioOFF.75casiUBSan e8casi fisicidebugPASS;Entryprofilocompatto9/10confallimentomemoria minima preesistente riprodottoOFF,profilooriginale10/10:nonqualifica totale. Targettutti<10aperto;residui55da localizzare prima dialtra correzione. Nessun nuovo obiettivo della checklist fissa e nessun tag/main/release.


## Ciclo atomico residuiR4–R6 — ancora aperto

[Cause,pianoedati](../architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md):letturasonda via log finale senzaJTAG,R5WakeBitsnonadottata(picco1440),R6DebugEmpty positiva e verificata. R6normal5c8,due60smedia7,062453/max53/1.145oltre10su78.827,CPUaggregata89,972%,work39.121,09/s. RAMstatica+0,IRAM8.007B invariata,defaultOFF. Regressioni3gruppiUBSan eThreadeddebug+9casi fisiciPASS,guardfresco/SDKconfermati boot732/crash0. Targettutti<10ancoraaperto:nuovalocalizzazione prima dialtra correzione,nonchiuderesessioneperrisultatoparziale. Ricevuteguardcopiate17/22NONvalide conservatecomeerrore;nuoviguardfreschi. Nonqualifica totale e nessun nuovo criterio della checklist20.


### Checkpoint R8, ciclo atomico ancora aperto

R8 c4e18959, preset timer-row-empty-prefix-candidate:82.248attese/due60s,
media7,021447µs/max38/897oltre10/zeroanticipi/crash,CPUaggregata89,009%,
work41.401,07/s. RAMstatica+0,stackcatena+48Bentro64,IRAM8155/8192B,SDKinvariato.
3gruppiUBSan+2threaded+nuovocasocompletamentilocali+8casifisicidebugPASS.
Guard49frescoPASS,boot735/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
Piano/cause/limiti inTIMER_CAUSES_AND_PLAN_2026-12-27.md ed evidenze row-empty-r8.
Solo checkpoint,nonchiusuratarget<10;continuare diagnosi mirata sulresiduo.
Nessunmain/tag/release;ritorno5c8R6. Owner156attivo,dopocomando49,prossimo50.


### Checkpoint R9, continuare sul residuo

R9BIN5f91fa98,preset timer-bus-empty-wake-candidate:82.019misure/due60s,
media7,000866/max36/737oltre10/zeroanticipi/crash. CPU/work nelcombined-summary
bus-empty-r9;static+0,IRAM8155,framepublishinvariato.3gruppiUBSan+threadedbus+
composizioneWakeBitsONhost+watchcapturefisicoPASS. Guard55frescoPASS,boot736/
crash0/Standby/vuoto/16FREE/radioOFF/INFO. Targettutti<10ancoraaperto,prossima
sonda tick appaiata senza spostare i simboli normali. Owner156attivo,prossimo56.
Nessunmain/tag/release. RitornoR8c4e esatto. PresetbaseOFFespliciti impediscono
flag residui nella cache;nuovabuild riproducestessaimmagine5f91.
