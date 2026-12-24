# LED aggiornamento e margine RAM — 23 dicembre 2026

La variante **52eb5cad2f2437b7917578720a5dab8c3b65d7482957294e427c1ac1099de6f8** è installata, confermata dal SDK e identificata direttamente dal metadato ELF sulla scheda. Ultimo boot **433**, crash counter 0, programma fermo, tutte le 16 righe isolate senza errori, radio spente; archivio27/427 conservato. Owner USB93 chiuso su richiesta di stop, comando58 completo e porta rilasciata. Nessun debugger, test o proprietario USB in background. Lo stato433 è l’ultimo verificato prima della chiusura, non una nuova interrogazione successiva. Nessun main/tag/release o provisioning/eFuse.

## Comportamento osservato

LED completati blu fissi; solo il successivo pulsa, gli altri spenti. Triangolo 1,2 s fra24 e255 prima della luminosità configurata. A100% tutti blu fissi durante il completamento: significa trasferimento ricevuto, non verifica già promossa; esito/riavvio seguono il percorso normale. La limitazione di corrente usa il massimo possibile del frame, così il pulso non fa variare i pixel completati quando il cap è attivo. D57, priorità Safety/Recovery, palette21B, periodo20ms e ownership non cambiano.

Il primo caricamento è stato visualizzato dal precedente driver. Due ulteriori OTA della stessa immagine/versione, normalmente ammesse senza aggirare controlli, sono passate dal nuovo driver. Andrea non osserva la prima dimostrazione, chiede di ripeterla, poi conferma: **«Sì, comportamento corretto e senza lampi»**. Trasferimenti91,216/86,829/90,283s, tutti confermati. Non attribuire una qualifica visiva al tentativo non osservato. Nessuna prova negativa/rollback o misurazione elettrica della forma d'onda viene inventata.

## Costo reale della correzione

[Piano approvato](../docs/architecture/PROPOSED_LED_OTA_CACHE_SAFE_2026-12-23.md): tetto sperimentale4KiB statici+IRAM e2KiBheap. **Non sono i consumi effettivi.** Il confronto linker dà **+512BIRAM,0B di differenza negli altri statici**. Nessun nuovo buffer o task. CONFIG_RMT_OBJ_CACHE_SAFE, TX-handlerIRAM e encoderIRAM erano già attivi: unico delta SDK è CONFIG_RMT_TX_ISR_CACHE_SAFE n→y. Le strutture del driver erano quindi già interne; non sono stati aggiunti2KiB di riserve dinamiche.

La capacità dell'heap interno ordinario, letta sul dispositivo, passa da241227 a240715B: **−512B**, coerente con il linker. Restano distinti il cap delle22funzioniR2 (8KiB) e il nuovo percorsoTX. Gli stack dei quattro sorgenti coinvolti restano invariati nel confronto per-funzione. Il costo è persistente anche fuoriOTA; la sola animazione non aggiunge una riservaRAM.

## RAM con le radio e acquisizioni grandi

Una sola scheda, solaUSB, senza sorgente analogica esterna/carichi; Wi-Fi station domestica, Bluetooth acceso/READY. Un solo controlloreFlow: durante i dati è il clientTCP autenticato, non due controllori in concorrenza. GPIO10/ADC1 configurato INPUT dal normale programma; non una prova di accuratezza analogica su riferimento noto.

| Assetto misurato | Interna ordinaria libera | PSRAM libera |
|---|---:|---:|
| Radio spente, dopo il collaudo |75599B =73,8KiB |171588B =167,6KiB |
| Entrambe radio READY, prima del traffico |11571B =11,3KiB |131984B =128,9KiB |
| TCP ancora attivo dopo catture/Stop/Delete, entrambe radio READY |11431B =11,2KiB |131496B =128,4KiB |
| Minimi conservativi registrati nel collaudo grande |5159B =5,0KiB |120116B =117,3KiB |

I minimi sono la **somma dei minimi storici dei singoli heap**, dal boot433: alcune riserve possono essere state utilizzate in momenti diversi. Sono un limite conservativo, non una singola fotografia simultanea né la dimensione del blocco contiguo massimo. Restano inoltre7788B diRTC libera, esclusi dalla colonna interna perché non sostituiscono la memoriaDMA/ordinaria in tutti gli usi. Il topicMemoryUsed considera anche l'RTC e il massimo fra due pool: non tradurre la sua percentuale direttamente nei byte ordinari della tabella.

Primo screening60s con3×1000campioni PASS:56risposte, max topicMemoryUsed93,8053%. Secondo con3×15000campioni a10kS/s per1,5s, vicini al limite della finestra analogica: **60,031s,50risposte,90000B di dati, tutte3catture complete**, massimo topicMemoryUsed **94,6245%**, cleanup completo e nessun reboot/fault archivio nuovo. Nessun safety_trip boot433 osservato nei log consegnati. Non riempire artificialmente RAM e non modificare soglia95% per promuovere il test.

Il margine interno con entrambe le radio è **stretto**, anche se il costo LED è solo mezzoKiB. Questi numeri non autorizzano a promettere altre periferiche/allocazioni grandi nello stesso profilo senza collaudo. Sono heap residuo dell'intero firmware, non un nuovo limite della VM o una riduzione dei buffer già riservati. Collegare questa evidenza ai profili risorse già in backlog; nessun profilo nuovo implementato qui.

I debugger leggono solo bookkeeping dopo l'isolamento delle righe, **fuori** dalle finestre ADC/dati/timer. Nessuna lettura di payload/stack/credenziali, nessuna funzione chiamata sul micro. Metadati/immagine verificati, halt limitato150ms, ripresa sempre controllata. Minimi preservati dall'allocatore, niente reset dei contatori per migliorare il risultato.

## Timer e regressioni

Stessa fixture di attese1ms + calcolo: **32929campioni in60s**, extra medio **46,9389µs**, min7µs,max826µs;0anticipi e0oltre+1ms. Precedente5a666:media43,094µs,max563µs. Nel singolo minuto la media aumenta3,845µs; non dimostra causalità della patch né equivalenza statistica. Conservare entrambi i dati e non chiamarlo miglioramento di velocità. Il criterio fisico esistente passa; nessuna garanzia universale sul jitter.

Host:10/10gruppi nativi con profiloLED/PowerPairON (LEDmanager/HAL,PulseHAL,bus/cache,Power,Safety,CaptureFlow,Health,RuntimeServices);3/3LED/Pulse con flagOFF. ASan/UBSan non nuovamente qualificati: la sessione precedente si blocca anche su un mainvuoto, vedere il rapportoService/Power. BuildSDK5.5.4 passa, nessun codiceSDK modificato, clock/stack/quote/limiti/protezioni invariati.

L'audit del percorsoTX mette inIRAM i callback/helpers privatiPulse, le loro costanti e i callbackencoderSDK selezionati; reset_symbolLED è inDRAM. I payload attivi restano nei pool interni, non nello stagingPSRAM. Controllo dei blocchi raggiungibili, non disassemblato lineare che può interpretare paddingXtensa come chiamate spurie. Controlli di coerenzaCMake impediscono flagSDKcache-safe senza il profilo auditato. RMT_RX non modificato. Questo **non** prova fisicamente tutte le forme d'ondaPulse/TX/RX simultanee duranteflash con periferiche esterne.

## Utilità per Flow

La correzione è nella trasmissione comune dei LED, non un effetto riservato al caricatore: prepara una base più robusta per le indicazioni usate anche daFlow durante scrittureflash. Flow può già cambiare luminosità, limitecorrente e palette di7stati tramite settings0020/0021/0022. **Non aggiunge** comandi di disegno libero sui16LED, overlay per programma o nuove animazioni utente: richiedono un contratto dedicato con proprietà/priorità e rispetto delle indicazioniSafety, non implementato in questa patch.

## Ripresa e limiti

Candidato52eb mantenuto sulla scheda dopo i benefici osservati. Riprodurre il profilo esplicito con SBB_EXPERIMENT_LED_OTA_CACHE_SAFE=ON e il deltaSDK del manifest, oltre a tutti i flag precedenti; i default delle opzioni restanoOFF. Non flashare cache mutabili senza verifica. Riferimento5a666 congelato localmente per ripristino normale, niente erase o chiavi da rifare. Credenziali e binari non suGitHub.

Restano qualifica lunga, erroriOTA/rollback, percorsi esterniPulse/RX, pacchetti complessi/verificatore e altri criteri v1. Non chiudere l'intero ticket o la release da questi screening. [Evidenze](evidence/2026-12-23-led-ota-cache-safe/manifest.json) e [stato precedente Service/Power](RADIO_SERVICE_POWER_PAIR_2026-12-23.md).

## Recupero RAM avviato e sospeso

Dopo questi collaudi Andrea richiede più margine interno e approva il solo spostamento della cache8risposteFlow (4992B) inPSRAM. Nuova variante682e compilata e39casiFlow nativi passati, **non caricata/non adottata**, perché chiede push immediato e stop prima dei confronti fisici. [Piano e pausa](../docs/architecture/PROPOSED_FLOW_REPLY_CACHE_PSRAM_2026-12-23.md). Non cambiare i risultati52eb in risultati682e. CacheSDKmutable ora contiene682e; il52eb verificato resta congelato localmente.
