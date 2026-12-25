# DEC-DIGITAL-CAPTURE-BLOCK-20261225 — piano prima del codice

Autorizzazione: richiesta corrente di risolvere la cattura lunga senza ridurre
capacità/frequenze, insieme alla delega documentata in AGENTS.md. Non è adozione
release. Codex opera su sorgenti e scheda; Claude propone tramite il registro.

## Problema e misura

FW-DIG-RAD-01: 15000 campioni digitali a1MHz passano con due radio, 150000
falliscono con errore descrittore DMA. DMA16128+FIFO8192 campioni possono
mascherare un consumatore lento per circa24ms, non una cattura sostenuta.
R1WiFi4 ha superato3604.6s/719catture brevi, non il caso lungo. Confrontare
anche il riferimento d241, prima di chiamarlo regressione della prioritàWiFi.

## Esperimento

Una sola modifica funzionale, flag SBB_EXPERIMENT_CAPTURE_RING_BLOCK defaultOFF.
Funzione privata al modulo Meter che alimenta lo stesso CaptureRing a blocchi:
prima del pretrigger e dopo il trigger usa memcpy per tratti contigui, con gli
stessi aggiornamenti di write/count/remaining/previous/complete. La ricerca del
trigger usa la funzione scalare esistente. Chiamante digitale soltanto; analogico
con calibrazione resta identico. Nessun task/priorità, clock, buffer, frequenza,
capacità, protocollo, trigger, pretrigger, protezione o gestione PSRAM cambia.
Zero nuova RAM funzionale; budget flash4KiB, stack aggiuntivo massimo128B nel
percorso coinvolto. Le sorgenti campioni non si sovrappongono all'anello.

Diagnostica separata defaultOFF, massimo64B: picco FIFO, pause producer econsumer,
conteggio campioni prodotti/consumati, stato FIFO al primo errore; aggiornamenti
nei proprietari e nelle sezioni critiche esistenti, nessuna nuova attività ISR.
Serve a distinguere consumatore lento da producer non schedulato. Solo metadati,
nessun campione o credenziale. Nessuna lettura live di questi contatori dal
firmware; debugger soltanto dopo Stop/Delete e prima di altre sonde.

## Rischi e verifiche rapide

Rischi principali: off-by-one al trigger, wrap, pretrigger100%, campioni scartati
dopo complete. Prima del flash confronto differenziale scalare/blocchi con tutti
i campi e dati, trigger0..4, percentuali0/1/20/50/99/100, forzato, wrap e blocchi
variabili; verifica funzionale breve, non stima delle prestazioni della scheda.
Poi un solo caricamento, tre catture150000/1MHz conentrambeREADY; prima finestra
~60s e decisione dal risultato. Nessuna campagna host completa esplorativa.
Se utile: ripetizioni, limiti massimi realmente ammessi con radio (262144 solo
se memoria disponibile; nessuna capacità nuova inventata), avvioWiFi, timer,
ADC/GATT/TCP e ricerca trigger prolungata dove la fixture lo consente. Sorgente
nota/ordine bit restano collaudi con strumenti. Non accettare perdite nascoste.

## Compatibilità e ripristino

API pubbliche/ISA/pacchetti/flash restano identici. Nuovo header soltanto privato
al Meter; OFF ricostruisce il percorso scalare. Ripristino OTA normale dell'esatto
3375a16a, conservando dati e protezioni. Non rimuoverePAIR_URGENT o cambiareWiFi4
in questo esperimento. Nessun eFuse, chiave, erase, main o tag. Se non migliora,
non adottare: leggere i contatori e correggere la causa dimostrata.


## Revisione R2 — copia diretta, prima del codice

Sul riferimento d241 tre150k/1MHz/due radio falliscono tutti. Il candidato
f0fe645 con blocchi migliora (2/3 poi2passaggi prima del primo errore), ma non
risolve. Metadati del fallimento: piccoFIFO8160/8192,56turni producer senza
spazio, gap massimo producer11215us/consumer8676us; descrittoreDMAHAL_IO,
FIFO1504 al momento della lettura errore dopo che il consumer ha ripreso.
Dunque la riserva è stata quasi esaurita; nessuna soglia può essere allargata.

Unica variazione R2: flag SBB_EXPERIMENT_SAMPLER_DIRECT_COPY, defaultOFF e ammesso
solo con FIFO_PSRAM. hal_sampler_read copia dalla FIFO al buffer del chiamante
fuori dalla sezione critica, senza il temporaneo intermedio. consumer_busy e
count riservano esattamente lo stesso prefisso finché la copia è terminata;
il producer non può sovrascriverlo e stop/quiescenza aspettano come prima.
La verifica dello stack interno resta con un marker locale. API, dati restituiti,
errori, stop e prenotazione invariati. Nessun buffer nuovo, task o priorità;
stack configurati invariati, eliminato soltanto un temporaneo locale da1024B.
Rischi: alias con storage privato (non esposto), uscita durantecancel, copia
PSRAM più lenta mantenendo la riserva; verificare cleanup e uso ripetuto.
Confronto rapido identico e metadati subito al primo errore. Se non basta,
servono i risvegli del consumer quando arrivano dati, da pianificare separatamente
tramite codaRuntime già esistente, non altre priorità o riduzioni di frequenza.


## Revisione R3 — risveglio dati coalescente, prima del codice

R2dee0e01 conserva2/3catture150k riuscite, terzaHAL_IO. FIFO8192/8192 piena,
50turni producer senza spazio; gap producer11999us/consumer9480us. Ilframe
hal_sampler_read scende1072→64B, stack configurati invariati, ma non basta.
Il consumer Meter è nel RuntimeCore1, mentre il producer èCore0; oggi la coda
Completion viene usata solo al termine e il consumer può aspettare il tick.

Unica variazione R3: SBB_EXPERIMENT_SAMPLER_DATA_WAKE defaultOFF, richiedeR2.
Dopo ciascun giro producer che pubblica dati, una funzione PRIVATA della
PlatformESP32S3 segnala il Runtime già associato alla codaCompletion se la coda
è proprio runtime_events. Usa lo stesso bit xTaskNotify/eSetBits della ricezione
R2: notifiche ripetute si fondono, nessun elemento aggiunto alle code e nessun
falso completamento. Coda e handle rimangono posseduti dal Runtime esistente;
nessun handle conservato dal sampler, nessun task creato. Altri utilizzatori
HAL con coda propria mantengono il comportamento precedente.

Segnalazione solo dopo pubblicazioneFIFO e fuori dal critical, una per giro
producer anziché per campione; zero notifiche quando inattivo. Consumatore e
producer conservano i budget32/16, stack, priorità, code e gestioneerrore/stop.
Zero nuova RAM funzionale e zero nuovaAPI pubblica/protocollo; massimo64Bstack
aggiuntivo nel percorso di chiamata da controllare. Rischi: CPU/IPI durante
acquisizione, risvegli superflui ma limitati, alternanza con VM e latenza timer.
Non chiamare la funzioneISR di deadline dal contesto task. Le notifiche non
vengono cancellate prima del controllo coda, quindi un producer concorrente non
si perde. Se arrivano dopo uno stop, sono solo un risveglio innocuo, non un
campione o completamento attribuibile a un'altra acquisizione.

Tre150k identiche e lettura dei contatori prima di altre sonde. Se utile:
5ripetizioni ai massimi già ammessi, radioOFF/WiFi/entrambe, avvioWiFi, timer,
ADC/GATT/TCP econtrolli CPU/RAM. Se inefficace ripristino normaleR1; non ridurre
capacità/frequenze o togliere altri servizi. I costi di polling non vanno nascosti
con un giro attivo a vuoto. Restano valide delega esplicita e invarianti iniziali.


## Revisione R4 — percorso nativo del producer, prima del codice

R3bbb087 fallisce al primo150k: FIFO8064/8192,14giri senza spazio,
producerGap11009us/consumerGap9891us, errore descrittore. La notifica non è
una soluzione dimostrata; nel nuovo confronto èOFF, riferimentoR2dee0e01.
I gap comprendono anche il lavoro della funzione, non solo attesaCPU: non
attribuire11ms integralmente allo scheduler. A1MHz il producer continua oggi
ad aggiornare phase/offset/count condivisi per ogni campione, pur senza decimare.

Unica variazione funzionale rispettoR2: flag SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK,
defaultOFF. Solo rate==NATIVE_HZ: calcola una volta il tratto disponibile del
medesimo descrittore, copia in ciclo locale mascherando rows e aggiorna offset
/count una volta. phase resta invariata: conrate1MHz ogni iterazione originale
aggiunge e sottrae esattamente1MHz. Frequenze inferiori restano sul percorso
originale. Nessuna variazione di nativeclock, buffer/descrittori, sincronizzazione
cache, controlloerrore, owner, stop, capacità o maschera. Nessun campione saltato.
Zero nuovaRAM funzionale; budget flash1KiB/stack+64B da verificare.

Diagnostica64Bv2: l'ultimo campo starts (costante1 nelv1) diventa
producer_work_max_us, con misura di tempo trascorso del giro di elaborazione.
Non confrontare quelcampo fra layoutdiversi. Permette di separare lavoro e
intervallo fra giri; nessuna nuova attivitàISR. Lettura dopoStop e primadi
altre sonde. Tre150k identiche prima; se migliora, ripetizioni e245k/due radio,
262k/radioOFF, avvioWiFi, timer, ADC/TCP/GATT. Non applicare altre priorità.


## Diagnosi R5 — fasi e tempo CPU, nessuna nuova modifica funzionale

R4ea80fd5 fallisce il primo150k, FIFO8160/full45, producerGap11397us,
consumerGap8921us, producer_work_max10416us. Il ciclo locale non basta:
non ipotizzare ancora un cambio clock o priorità. Aggiungere solo64B di dati
privati sotto SBB_DIAG_SAMPLER_STAGES defaultOFF: massimi e chiamate per lettura
backend, trasformazione campioni, cachemsync, copiaFIFOproducer e copiaFIFOconsumer;
tempo RTOS effettivamente accumulato dal task sampler (due vTaskGetInfo senza
scansione stack, inizio/fine acquisizione), timestamp operazione. ContatoreRTOS
inµs, può escludere l'ultimo frammento in esecuzione: limite della misura,
non datoCPU esatto per ogni funzione. Nessun dato/credenziale osservato.

Ogni fase ha un solo writer, reset nel puntoIDLE già protetto; nessun observer
periodico o ISR, nessun task/coda/lock nuovo. Misura per blocchi, non campioni.
Budget statico aggiuntivo64B, stack aggiuntivo128B. Invarianti funzionaliR4
identiche. Primo150k che fallisce, Stop/Delete, sonda dopoisolamento. Niente
altre variazioni fino all'esito; rimuovere diagnostica dal profilo finale.


Il controllo di sezioni prima del caricamento ha rilevato64Bstatici e256BIRAM
aggiuntivi per la routineSDK vTaskGetInfo appena collegata. Estensione del solo
budgetdiagnostico a256BIRAM, documentata prima del flash sotto la delega corrente;
nessuna RAM funzionale permanente. Protezioni e clock invariati. Il profilo
senza questa diagnostica non collega la routine in conseguenza di questo uso.


## Revisione R6 — collocazione codice caldo, prima del codice

R5solo osservazione49c287:2PASS poiHAL_IO. CPUtaskaccumulata98032us su135726us
trascorsi, circa72%Core0 nelcaso, escluso frammento finale non ancora contabilizzato.
Massimiwall perlettura1456us, trasformazione1421us, cache336us,
producerFIFOcopy3349us, consumerFIFOcopy234us. Sono massimi separati conpreemption,
non sommabili. Corregge l'ipotesi di sola attesa: la lavorazione pesa realmente.
PSRAM40MHz eICache16KiB condividono accessi esterni con flash e radio.

Unica variazione funzionale rispettoR5: collocare tre funzioni esistenti inIRAM
via frammentold dedicato, flag SBB_EXPERIMENT_SAMPLER_HOT_IRAM defaultOFF:
sampler_digital_read, hal_sampler_read, capture_ring_push_block. Nessun cambio
algoritmo, clockCPU/PSRAM/flash, task/priorità, stack/buffer, formati o tassi.
Budget aggiuntivoIRAM2048B (codice), staticDRAM64B massimo inclusi eventuali
literal; selezione precedenteR2+questi3 entro8192B autorizzati. Verificare immagine,
nm e budget prima del flash. Il costo inRAM va misurato e dichiarato; zero nuovi
buffer o heapallocazioni funzionali. NON è promessa di esecuzione cache-off:
le funzioni restano task normali, concallees che possono usare flash/PSRAM.

La diagnostica64Bstages cambia calls[5] in total_us[5], perattribuire iltempo
cumulativo alle5fasi invece del solo numerochiamate. Layoutv2 dellefasi, nessun
nuovo byte. Maxima rimangono; versionare l'interpretazione dei JSON storici.
Prima3catture identiche, sebeneficio reale20consecutive e massimi giàammessi,
poiADC, timer, TCP/GATT e memoria/stack. Non cambiare l'ottimizzazione globale:
compile_commands effettivi hanno -Og seguito da -O2 sui componenti delprogetto.
R3wake rimaneOFF. Se inefficace, non adottare; scegliere dai tempi totali.


## Revisione R7 — PSRAM40→80MHz, piano prima della compilazione/caricamento

R657274b8 non risolve: primo150kHAL_IO, producer132576/consumer127104,
FIFO8192/full28. IRAMaggiuntiva1536B, simboliprogetto7085B entro8KiB.
Profilov2: backend65505us totali, di cui trasformazione64089us ecache519us;
copiaFIFOproducer38853us econsumer15163us (altrocore). CPUattribuita al task
94075us su146933us, includeISR e puòescludere frammentofinale. Totaliwall
includono preemption e alcune fasi sono annidate: non sommare backend+trasformazione.
Il grande costo è trasferimento/elaborazione memoria, non solosincronizzazionecache.

Unica variazione R7 rispettoR6: SDKconfig PSRAM da40 a80MHz, mantenendoFlash80,
CPU240, campionamento1MHz, buffer, capacità, priorità, bus e algoritmi identici.
Configurazione attualeQuad, tipoAUTO,2MiB rilevati; CONFIG_SPIRAM_BOOT_INIT e
CONFIG_SPIRAM_MEMTEST giàON restanoON. Nessun eFuse, tensione o pin cambiato.
Il datasheet Espressif WROOM-1/1U v1.8 tabella6-9 riporta80MHz perPSRAM:
https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
Non è overclock oltre la frequenza pubblicata. Verificare che differiscano
soloCONFIG_SPIRAM_SPEED_80M, _40M e _SPEED; eventuali derivati richiedono
riesame prima del flash. Budget RAMfunzionale0, stackconfigurati invariati;
riesame di sezioni SDK entro128Bstatici/512BIRAM, osservatori invariate.

Rischi: timing memoria/boot, integrità dati, consumo, margine termico e
concorrenza radio. SDKmemorytest resta obbligatorio. OTAconSDKtrial/rollback
preservati e riferimentoR6 valido mantenuto, prova breve prima diqualifica.
Se non avvia o non supera il test, non forzare conferma né disabilitare controlli;
ripristinoSDK automatico o recupero normale del firmware. Prima3catture150k,
poi20consecutive senzaerrori, massimi giàammessi e membraneVM/radio/ADC/timer,
memoria/stack. Non dedurre stabilità universale da una finestrabreve.
Se utile valutare separatamente di recuperare1536BIRAM togliendo ilcollocamento
caldo, non aumentare ancora clock o spostare task come parte della stessa prova.


## Verifica RAM separata R8, pianificata prima del codice

R75b0e22e PSRAM80 ha superato i primi3/3, FIFOmax4032/full0, gapproducer4090us,
consumer4058us, CPUtask65238us/155784us. È in corso20consecutive, nonancoraPASS.
Preparare ma noncaricare prima dell'esito una variante con solo collocamento
SamplerHOT_IRAM=OFF, mantenendoPSRAM80 e tutti gli algoritmi/clock/tassi.
Scopo: recuperare1536B diRAM interna se il beneficio dipende dalla bandaPSRAM.
Unica variazione rispettoR7; budgetdeltaIRAM fra-2048 e0, nessunabbassamento
di capacità. Prima3poi20, scartare se compare perdita o margine insufficiente.
RipristinoR7se peggiora. Non usarla perpromuovereR7prima dei dati20.

## Consolidamento e integrità PSRAM — piano prima del codice

R7 e R8 hanno entrambe superato20/20 catture150000/1MHz/due radioREADY.
R8 mantiene il margineFIFO4032/8192 senza IRAMSampleraggiuntiva: selezionata
per proseguire, non ancora qualifica di tutti i carichi o di produzione.
CLAUDE-073 richiama correttamente integrità dati variabili e riqualifica globale.

Aggiungere unicamente una sonda di banco `SBB_DIAG_PSRAM_INTEGRITY`, defaultOFF,
privata alla piattaforma. Nessun nuovo task: dopo il normale giro System,
al massimo una pagina1024B ogni100ms, su una propria allocazionePSRAM16384B
allineata64. Scrittura con pattern pseudocasuale deterministico per indirizzo,
pagina e generazione; writeback+invalidate tramite API SDK, rilettura e confronto
completo. Zero accessi a dati applicativi o bufferDMA. Budget64B metadati,
16KiBheapPSRAM e massimo256B stack aggiuntivo; nessuno stack configurato ridotto.
Se allocazione/cache/verifica falliscono, conteggiare l'errore e fermare la sola
sonda, mai occultarlo o continuare scritture su memoria altrui. La sonda non
cambia protezioni; la sua interferenza va dichiarata e rimossa dal profilo finale.
Durata minima10min contemporanea a radioREADY e catture; poi dati variabili
VM/recorder e ora combinata sul profilo senza sonda. Non chiamare il memtest
all'avvio sufficiente né il digest di ingressi statici prova di integrità.

Il profilo riproducibile finale è un nuovo preset separato: opzioni funzionali
qualificate esplicite, PSRAM80/Flash80/CPU240, osservatori/selftestOFF, DATA_WAKE e
SamplerHOT_IRAM OFF. Preservare i preset storici, formati/protocolli/partizioni,
protezioneSDK e limiti. Nessuna promozione main/tag/release. Prima verifica
rapida del nuovo hash, poi regressioni mirate e ora finale con catture lunghe.
Ripristino esattoR8 o R1 se emerge errore; nessuna soglia allargata.
Autorizzazione: delega esplicita corrente sui collaudi e cambi ragionati, utente
assente; non chiedere nuovi consensi già compresi né operare dispositivi estranei.

Prima del caricamento della sonda: il censimento storico PSRAM sotto radio
riporta minimo118272B;16KiB aggiuntivi rischiano di avvicinare/superare il limite
D59 del95%. Ridurre **solo l'area della sonda temporanea** a4096B (4pagine1024),
non buffer/capacità di prodotto. Pattern differenti a ogni generazione; durata
sempre10min e>=5000pagine verificate. Budget metadati64B+16B puntatori/tempo,
heap4096B. Build diagnostica16KiB d913 mai caricata, conservata.

R8 timer1ms/60s conentramberadio:27142attese,mediaextra46,335us,max1242us,
zeroanticipi,1oltre+1000us. Il criterio storico zerooltre+1ms è **FALLITO**,
non cancellare né allargare la soglia. VM/cleanup integri. Proseguire le verifiche
indipendenti e confrontare il profilo senza osservatori, mantenendo questo residuo;
non attestare garanzia temporale universale o chiusura del requisito dal solo medio.

La prima associazione WiFi della sonda4KiB è terminataERROR prima delle catture;
nessunerrore delpattern nei330blocchi osservati, néSafety/reset. Non presumere
OOM né correggere tempi/capacità per ipotesi. Aggiungere solo nella diagnostica
radio giàesistente due contatori atomici (ultimo motivo disconnessioneSDK e
numeroeventi, totale struct<=80B), generazione giàfiltrata dalcallback.
Nessun datoSSID/password, nessun protocollo ocomportamento cambiato. Leggere
anche risultato startSDK per distinguere memoria da timeoutRF/DHCP. Il profilo
finale DIAG_RADIO_START_REASON=OFF non incorpora questi dati.

## Revisione R11 — trigger assente/ritardato, piano prima del codice

Finaled966: immediate3+20 e limiti12, livelli/pretrigger4,ADC2,VM17,segnali15,
impostazioni17,recorder60s,TCP60s+digital150k eOTAnegativa/ripristinoPASS.
Il nuovo test78 tieneengine1MHz giàarmato prima dell'associazioneWiFi, pre50%,
livello inizialmente statico opposto al trigger: abortisceHAL_IO0xf08 prima di
Stop. L'oraNONèpartita, bloccata dal prerequisito corretto. Non dichiarare
MEAS-03 completata dai soli trigger immediati.

Ipotesi da verificare: raggiunta la prehistory, capture_ring_push_block ricade
ancora in capture_ring_push perogni campione, inclusa scrittura/modulo/metadata.
Separare ricerca delprimo trigger nelblocco dalla copia della storia: ricerca
lineare privata conmaschera/confronto epreviouslocale, copiare il prefisso senza
trigger inblocchi contigui, applicare la stessa funzione scalar al solo campione
che lo soddisfa. Gestire forced e kind0 come indice0; edge1/2 devono usare
have_previous e precedente fra blocchi, livelli3/4 e soglie analogiche identici.
Nessun campione saltato/fabbricato, start/remaining/count/write/history invariant.

Una sola modifica locale delpercorso sperimentale giàON; nessunaAPI/ISA/persistenza,
clock/frequenza/descriptor/FIFO/window/task/priorità/controllo cambiato. Budget
static0,heap0,stack aggiuntivo<=64B, eventuale allineamentoIRAM<=128B; niente
IRAMSampleraggiuntiva. Piano sotto delega corrente CPU/RAM/collaudi.
Confronto immediato realeboard nuovo hash vsd966 stessoassetto: testarmato e
cancellazione/riuso, prima breve; differenziale originale scalar tutti trigger,
pre0..100,wrap,analogico/digitale,forced prima della prova. Se nonmigliora,
scartare e misurare fonte/FIFO, non alterare soglie o capacità.
Solo dopo beneficio:immediate20/limiti/trigger/TCP/ADC/timer e ora combinata.
Ripristino esatto d966 tramiteOTAordinaria se regressione, SDKguard/rollback intatti.

R11 ha superato3/3 associazioni conengine giàarmato(13.366/13.425/7.806s),
cancelIO_TIMEOUT0x0502atteso e150kcompleti successivi; zeroerrori prima della
cancellazione,nessunfault/boot/crash/archivio nuovo. Controllo d966/R11 a3s
OFF/BOTH passaentrambi: il beneficio misurato è sotto pressione duranteassociazione,
non dichiarare ched966fallivaogni attesa. BudgetR11 static0/IRAM0,frame48B.

ConsolidamentoR12: limitare la ricerca anche al segmento contiguo della ring,
così non si riesamina il suffisso al wrap (evita costo quadratico con capacità
private molto piccole, pur se l'arena di produzione è grande). Identica semantica,
budgetR11 invariato; ripetere differenziali e screeningfisico sul nuovo hash.
CIboard deve compilare/pubblicare `v1-candidate` con Performance esplicita del
preset, non il baseline sdk-default. Nessun nuovo job o runner aggiunto; mantenere
nomi/politica pubblica/scadenza1giorno degli artifact. Il diagnosticoUSB richiede
LED_OTA_CACHE_SAFE=ON percoerenza con SDKdefaults giàcache-safe. La CI nonattesta
collaudihardware né identità byte-per-byte con buildMac; hash e prove distinti.

## Protocollo consolidato di qualifica e watchdog, prima dell'ora finale

Espressif5.5.4 documenta cheOpenOCD fermaIWDT/TWDT ai break e non li riabilita
al resume: https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/system/wdts.html#jtag-watchdogs . Le campagne precedute da halt conservano i dati
funzionali/temporali, ma non sono prova indipendente delwatchdog abilitato.
Non attribuire l'assenza di reset delle vecchie ore a quellaprotezione.

Prima dell'ora consolidata: completare testfunzionali e lettureRAM, poiOTAordinaria
valida dell'esattoR12 con riavvio e confermaSDK. Nessun OpenOCD dalnuovoboot
fino alla fine della finestra3600s. Ripetere TCP/ADC e timer dalbootpulito;
debugVM è APIsoftware e nonhaltJTAG. CensimentoRAM/stack dopo Stop/Delete al
termine dell'ora, fuori finestra, prima di spegnere gli stessi driver radio.
Il bancoWDTsuccessivo verifica fisicamente il riavvio1s senzaJTAG collegato.
Dopo tutte le sonde/riavvii diagnostici: ultimaOTAordinaria dellostessoR12,
confermaSDK, guardiaUSB senza ulteriori sondeJTAG prima della consegna/sospensione.
Nessun timeout/soglia/protezione firmware modificato per questo protocollo.

## R13 — riproduzione intermittente e dati prima delle priorità

R12consolidato512979e: controlloarmato3sOFF/BOTHPASS, ma associazione conengine
armato abortisce ancora0xf08 (primo ciclo,5letturestatoSTARTING). Non promuovere
R11da3soli successi e non attribuire il nuovo esito al limitecontiguo senza dati.
Cattureimmediate e limiti rimangono sani, l'ora èdeferita, nessunWDT/Safety/reset.

Prima del nuovo confronto abilitare solo sonde giàesistenti Pipeline64B,
Stages64B,RadioStart<=80B ePowerFreshness/lifecycle. Budgetstatic<=1200B,
IRAM<=1024B,nessunbufferheapnuovo; stessoR12 e priorità/rate/capacità identici.
Riprodurre avvioWiFi conengine giàarmato,fermarsi alprimofallimento, leggere
metadati dopoStop/Delete, senza altra cattura cheli resetti. Fonte/FIFO e gap
producer/consumer separati, codiciSDKe disconnessione; dati non payload o chiavi.
Le sonde non sono qualifica delprofiloOFF e saranno tolte prima della consegna.

Il sorgente conferma samplerworker Core0priorità4 eSDKwifi portato a4; Safety5,
I2Cbase4 con elevazione temporaneaMAX durante la coppia critica. Non alzare
alla cieca il sampler sopraI2C/Safety. Se i dati confermano producerstarvato,
confrontare separatamente WiFi4→3 mantenendo sampler4/I2C4/Safety5 eboostI2C
immutati. Impatto da misurare: latenza/throughputWiFi e condivisioneComm/CAN3;
nessuna funzione o clock o buffer ridotti. Non cambiareBluetooth non misurato.
Implementazione delselettore solo dopo diagnosi, sotto delega corrente.

## R14 — confronto WiFi3, dopo dati R13
R13 riproduce HAL_IO: FIFO8064/8192,11turni pieni, gapconsumer19226us,
gapproducer9018us,19msconsumer non attribuiti esclusivamente alla CPU.
LavoroPBKDF2 WiFi4 inizia13msprima dell'errore. Prova circoscritta WiFi4→3
nel wrapper SDKesistente, mantenendo sampler4,Safety5,I2Cbase4/boost24,
Runtime2Core1,stessi clock/rate/capacità e tutte le protezioni. Nessuna RAM
aggiuntiva, formati/migrazioni invariati. Rischio throughput/latenzaWiFi e
condivisioneComm3: confronto armato/associazione prima, poiTCP/ADC e timer.
Non prova causalità esclusiva. Se non migliora ripristinare4 e analizzare
consumer/cache/lock. SondeR13 uguali. Delega esplicita corrente per risolvere
e completare autonomamente i collaudi; non eFuse/main/tag/release.

R14abdf6099 ha superato3/3 associazioni armate(7.963/7.976/7.894s),
cancellazione attesa0x0502 e cleanupradioOFF/righeisolate; nessuncrash/reset.
Non prova ancora robustezza. R15 toglie tutte le sonde (profilo v1-candidate),
conserva solo WiFi3 invece4: stesso budgetstatic0/IRAM0 relativoR12.
Ripetere associazioni10volte e campagne di consolidamento, ripristino4
se regressione; nessuna promozione senza test sul nuovo hash.

R15 BIN3b5aefebb147ecbf5540c0afb0512383aab5c24a0d77ad381702b3ced36ce7d1
SDKconfermato,10/10 associazioni conengine1MHz giàarmatoPASS, cancellazione
attesa0x0502,nessunDMA/Safety/reset/crash, cleanupradioOFF/righeisolate.
Budgetstatic0/IRAM0 relativoR12 verificato. Consolidamento restante IN CORSO,
non oraPASS. La precedenza3 delsoloWiFi è candidata, non garanzia worstcase.

### Consolidamento R15 aggiuntivo concordato con CLAUDE-075
Senza interrompere l'ora e senza cambiare codice: dopo Stop/Delete e la sonda
RAM, OTA ordinaria dello stesso3b e altre3finestre timer60s, per5totali,
più10associazioni armate per20totali. NessunJTAG nelle finestre aggiuntive,
bancoWDT dopo queste. Riportare tutti gli esiti, anche picchi/criteri falliti;
non estendere l'assenza di picchi osservati a garanzie universali. Ipotizzare
`rm.lock` condiviso Core0/Core1 non ne prova la causalità: traccia esistente
ROW_LOCK possibile indagine separata se resta il problema,non prerequisito
per modificare o saltare `ready()`. Nessun cambioatomico o controllo rimosso.
Non attribuire agli80MHz le code rare senza un confronto causale separato.

## R16 — sole sonde esistenti, dopo criterio temporale non superato
R15oraPASS3602.1s/574catture/Powerretry0/Safety0,ma5finestre timer hanno
unpicco20729us su~140kmisure (terzafinestra,MCU15613324us,+5025337us
dall'inizio). Media44.614us. Quarta906us e quinta578us. Non chiamare il
criterio dei picchi superato e non escludere l'osservazione. Altre associazioni:
3PASSpoiWIFIERRORsenzaDMA;13successi/14tentativi finora, non20/20.
Prima di nuove modifiche funzionali: abilitare solo diagnostica già presente
DEADLINE_TRACE,SYSCALL_CONTEXT,CRITICAL_WINDOW,ROW_LOCK eRADIO_START_REASON.
StessoWiFi3,clock,buffer,capacità,Safety/I2C/SDK;static<=2048B,IRAMdelta<=2048B
e22simboliR2<=8192B;nessunheap/timer/tasknuovo. Confronto breve60s e lettura
metadata solo dopoStop/Delete,profilononstrumentato3b congelato come ripristino.
Scopo distinguere IRQ→ready/turno/lock e ottenere motivoSDK della radio,
non provare a correggere senza attribuzione. Nessuna ipotesi flash confermata:
settings_write/NVS sono sincroni prima della risposta,non attribuire ad essi
ilpicco per sola coincidenza temporale. L'ora3b resta evidenza valida.
Sonde tolte prima della consegna; niente allargamento di soglie né correzioni
di protezione oarchitettura funzionale inquesta fase diagnostica. Delega
esplicita corrente per completare autonomamente USB/rete.

## R17 — DEC-ROW-RUNTIME-PENDING-HINT-20261225, prima del codice
R16sonde: worstcompleto1632us,IRQ -2us rispetto scadenza,IRQ→ready1611us,
ready→resume23us. Fase9(RowManager)1569us. Lockmax1545us nel Runtime,
caller setting_vport_round588; altra attesa1308us correlata alSystemCore0
inrow_manager_row_state159 che rilascia dopo1533us. Causa20.7msR15nonprovata,
ma questo percorso bloccante è misurato e viene eseguito anche senza lavoro.

Prova minima: un atomic_uint privato (<=16B conallineamento), pubblicato
release sotto rm.lock nel row_unlock esistente, indica (a)settingstage1/2,
(b)qualunque rowChange.stage/event oVPORTnonIDLE. Acquisizione acquire nel
soloRuntime. setting_vport_round evita ilmutex se nessuna richiesta e
source_changed0; row_manager_round continua SEMPREcompletamenti/localqueue,
fault_rows,epochSafety/recheck e recovery_round, ma evita lock/scansione
hardware quando non ci sono job/eventi/VPORT. Tutti i percorsi attivi originali,
controlli fisici,settle5ms,verifica10ms,timeout/code/capacitàrimangono uguali.

Comm pubblica prima di sbloccare e conserva wake_runtime; i completamenti
pubblicano prima della lettura del flag. Se una richiesta concorrente non è
ancora pubblicata il risveglio esistente la farà elaborare al giro seguente,
come il normale confine di ammissione; nessuna lettura stale di stato fisico
è usata per autorizzare un'operazione. NOTIFY/queueFULL restano pending.
Inizializzazionezero prima contesti; detach_all iniziale pubblica i job.

Opzione sperimentaleOFFdefault, dipende ROW_ADMISSION_SNAPSHOT per riusare
unico row_unlock. Define privato del modulo, nessuna API/protocollo/migrazione,
nessuntask/heap aggiunto; stackdelta<=32B,IRAMdelta<=128B,static<=16B.
Prima confronto60s stesse sondeR16 e carico; solo dopo beneficio, R17senza
sonde e regressioni significative queue/eventi/VPORT/Safety/admission/righe,
confrontofisico/timer/radio/ADC e nuovaqualifica. RipristinoflagOFF eBIN3b
tramiteOTAordinaria se regressione. Delegaesplicita attuale dell'utente per
risolvere autonomamente senza strumenti, nonautorizzazionepermanente.

R17strumentato69f13e:media298.300vs299.995R16,campioni22477vs20843,
max1071vs1758,2oltre+1msvs12. RowTraceworst0 (sparitaattesa osservarighe),
nuovoworst966us fase4scheduleraltraVM880us/publish799us. Non chiamare la
medianormale298us né attribuire già20ms alla riga: sonde molto costose.
Passo successivo stessoR17consondeOFF,stessocodicebytecodeoriginale e60s
reali vsR15; mantenereopzionepresetOFFfinoabeneficionormaleconfermato.

R17normale7f6c3526:29153attese,media40.227558us vsR15aggregata43.9095,
1174oltre100usvs~2500,1oltre1ms/max1353a+105309us. Beneficio reale medio,
code ancoraaperte;non dichiarare risolto20729né tutti criteriPASS.

## R18 — indicizzazione della qualità, nessuno stato nuovo
SondaR17: maggiore attesa residua publish_at339/internalBus.lock,phase4
altraVM; controllo Systemqualità ogni100ms scansione256topic più512
iscrizioni PSRAM anche conchanged[]tuttozero. Nuovo indice NONnecessario:
esistono già index_local/topic_count e subscription_head/next protetti dallo
stessolock,giàusati dapublish. Prova algoritmo uguale sui soli topicinuso
e listeiscrizioni dei topic conqualitycambiata; stesso timestamp unico,
D28factor/minimum,campi,filtri,has_last,qualitàwake/noSystemAction,nessuna
notifica/dato falso. Nessuna frequenza,limite,memoria/task/protezione cambiata.
Ordine scan non contrattuale: s.changed e wakebitset commutativi,hook sempre
fuorimantiene lock; ogniiscrizioneappartieneadunsolo topic. DefaultOFF,define
privatoModuloBus,richiede BUS_SUBSCRIPTION_INDEX;RAM0,stackdelta<=32B,
IRAMdelta<=128B,API/protocolli/persistenzainvariati. Confronto60s fisici
R17nodiag→R18nodiag,prima di adozione; regressioni qualità/subscriptions e
RowPending dopo beneficio,poi consolidamento. RipristinoflagOFF/BIN7f o3b
se peggiora. Delega corrente CPU/RAM/timing per risolvere e chiudereUSB/rete,
non estesa a release/main/hardware. Non attribuire già20ms aquestoscanner.

R18revisioneprima delcaricamento: preflightCMake impedisce la variante
perché ilprofiloattuale haBUS_SUBSCRIPTION_INDEX=OFF. Attivarlo aggiungerebbe
1024B: NON adottato. Correggere conteggio:256topic/256iscrizioni/48subscriber,
non512iscrizioni. Nessunacaricamentosuquesta primaconfigurazione respinta.
R18R2 usa SOLO index_local/topic_count giàallocati sempre: i controlli
periodici visitano tutti i topic inuso; quality_changed_locked verificaprima
se qualsiasi topicinuso abbiachanged, e ritorna0senonci sonocambiamenti.
Se cisonocambiamenti,esegueIDENTICA scansioneoriginale256iscrizioni/filtri.
Nessunnuovoindice,state,memoria;stesso timestamp/atomico/wake. BUS_SUBINDEX
restaOFF,nessun suo requisito. Budget0RAM/<=32stack/<=128IRAM invariato.

R18R2nodiag5078:29059attese,media41.909357vsR17normal40.227558,
max1063/1oltre+1ms,1365oltre100usvs1174. Nessun beneficio medioverificato:
BUS_QUALITY_SCAN_INDEX RESTAOFF,nonadottato; preservare codice/opzioneOFF
e risultati negativi,nessuna mascheratura delcriterio sui picchi.

## R19 — consolidamento del solo R17 utile
Selezione:WiFi3/PSRAM80 eRowRuntimePendingHintON (mean40.227vsR15agg43.909,
>100usquasi dimezzati,mutexrighe delwaiteliminato nelle sonde),BusQualityOFF,
tuttelesondeOFF. Presetv1-candidate esplicita questa selezione,flagglobali
experimentalidefaultOFFnonsonoautorizzazione futura. Adozione entrodelega
esplicita correntea risolverein autonomiaUSB/reteconfunzionipreservate,
nessunsoglia/capacitàabbassata. R17haancora1picco1353us,quindi criteri
peaksaperti finchériportate tutte lefinestre; miglioramentoNONgaranziart.
Ricompilarealberocorrente(conR18disattivato),stessoSDK/flagrispettoR17,
verificarecodiceeseguibile uguale salvo metadata; artifactnuovoverificato
su scheda,regressioniRow/Bus/setting e servizi fisici/5finestretimer,radio
associazioni conerroripreservati,poi nuovafinestraora senzaJTAG. BancoWDT/
rollback eultimabootpulito dopo sonde comeprotocollo. Nonchiamare l'ora3b
unaqualifica dellanuovaRowHint;storica3b rimanePASS. Ripristino3b se guasti.

## Collaudo aggiuntivo dopo l'ora R19 — impostazione non sensibile con DMA attivo

Delega USB/rete corrente, piano prima dello script; nessuna modifica al firmware.
Usare lo stesso R19 e proprietario USB, dopo l'ora e prima del banco watchdog.
Wi-Fi/BLE READY, programma di sola acquisizione già usato, ingresso statico
verificato, digitale 1MHz armato150000campioni con trigger di livello assente,
preistoria50%. La cattura continua a ricevere DMA: non è una misura elettrica.
Cambiare soltanto il nome scheda (SETTING1), tre valori di banco a tempi
prefissati prima/dopo i5s della conferma programma; massimo tre scritture più
ripristino originale. Nessun dato di calibrazione/alimentazione/credenziale,
nessun erase esplicito, chiave/eFuse o ciclo fino a ottenere il PASS.

Registrare tempi host richiesta/risposta (non durata NVS pura), MCUprima/dopo,
lettura di verifica e terminali/fault del DMA. Valore originale privato, mai
pubblicato. Stop/Delete poi ripristino nome e lettura; boot/crash/archivio
invariati,16righe isolate/radioOFF. Un errore DMA/Safety resta un fallimento;
nessuna soglia aumentata. Un setupWiFi fallito è disponibilità distinta,
non un PASS della prova. Tre scritture riuscite non dimostrano l'assenza di
pauseNVS/GC in ogni stato: nessuna forzatura di compattazione o100cicli.
