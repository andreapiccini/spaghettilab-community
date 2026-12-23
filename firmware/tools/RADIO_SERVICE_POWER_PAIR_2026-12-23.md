# Radio e ADC — correzione Service e coppia INA226,23 dicembre 2026

## Risultato corrente

Candidata sperimentale protetta **5a66678eb36c571abe35dcf1dc657a87102cf5567e21d99b9b7dbf5d7afb7afd**,1436000B, boot430/crash0, confermata dal normale percorsoOTA/SDK. Scheda unica, solaUSB, senza sorgente analogica esterna né carichi. Radio spente, VM ferma,16 righe isolate senza errori, archivio27/427 conservato. OwnerUSB93 resta unico proprietario, comando47completo/prossimo48; nessun debugger attivo.

| Prova fisica su5a666 | Risultato osservato |
|---|---|
| TCP autenticato, Wi-Fi+BLE attivi, ADC1 |60,043s,56risposte,3×1000campioni a10kS/s; cleanup completo; massimo topic memoria94,42549% |
| ADC2 GPIO17, entrambe radioREADY |10/10 lettureoneshot ERR_OK; catturaDMA rifiutata HAL_NOT_SUPPORTED; **tutte16 righe state0/last_error0 dopoStop/Delete** |
| Timer1 ms + originale fixture di calcolo |33502attese,mediaextra43,09399µs,max563µs,min7µs;0anticipi e0oltre+1 ms; stesso carico/60 s |
| BLE GATT autenticato con Wi-Fi attivo |60,031s,55risposte; boot430/crash0/archivio invariati, cleanup completo |
| LogSafety consegnati, boot430 |Nessun safety_trip osservato; assenza di record non prova assenza di drop. Confermata anche assenza di righe bloccate |

Il primo setupBLE su5a666 non completato è conservato: Andrea conferma esplicitamente di aver mancato l'autorizzazione delMac; non attribuirlo a una regressione radio. Il secondo, dopo comunicazione anticipata delPIN, passa. Non pubblicare PIN,PSK o password; pairing/permessi/cifratura invariati. Entrambe radio accese non significa due controlloriFlow simultanei: l'autorità resta singola, con USB temporaneamente in scadenza durante il controllo radio.

## Due cause distinte

1. Su0cbf ServiceCore 0prio2 poteva essere pronto ma non eseguito oltre500ms durante BLE+WiFi; RuntimeCore 1 era vivo. Piano Service2→3 approvato. Candidatae9f2c15b: priorità reale3 verificata; due screeningBLE60 s positivi dopo un setup non completato, senza reset. Timer33772attese,media41,51868µs,max501µs. Nessuna riserva statica/IRAM nuova. Condividere priorità non dimostra una garanzia universale di fairness sotto ogni carico.
2. Il problemaINA226 restava: su e9 ADC2 legge10/10 ma riga10LOCKED dopo richiestaDMA. Il vecchio observed_pass controllava solo letture e rifiutoDMA, cleanup solo mode0: **non** è unPASS del caso intero. Evidenza originale conservata e recupero ordinarioSAF-04 effettuato con esito positivo. Un breakpoint readonly cattura failure chiamato da power_on_completion:226: coppiaV/I oltre3000 µs, anche senzaADC/righeattive. Non è stato dimostrato unNACK, né la quota esclusiva dovuta a code/IRQ/SDK. I timestampdiagnostici non quantificano il jitter naturale; pause20,22/12,73 ms, breakpoint rimosso e core ripresi. reading.status letto32bit include padding: enum16bit basso=0.

## Contratti approvati e implementati

[DEC-RADIO-SERVICE-FAIRNESS](../docs/architecture/PROPOSED_RADIO_SERVICE_FAIRNESS_2026-12-23.md) e [DEC-POWER-PAIR-JOB](../docs/architecture/PROPOSED_POWER_PAIR_JOB_2026-12-23.md). Nuove opzioni default OFF; profilo fisico esplicitamenteON. Power richiede una sola operazione HAL di due normali lettureI²C allo stesso indirizzo, eseguite consecutivamente dal worker/coda esistenti, con unico completamento. Nessun autoincremento di registri ipotizzato. I timestamp delworker delimitano l'intervallo fisico e non sono sostituiti dall'orario di consegna alSafety. Se intervallo>3000 µs, errore e nessuna nuova misura pubblicabile. Freschezza150 ms, refresh postcambio/10 ms,10 Hz, retry precedente, watchdog,limiti/isolamento e tutte le capacità invariati. Nessun cambioSDK,core/priorità aggiuntivo, chiave/eFuse/erase.

DescriptorPower32B, p112→144B; BusRequest28→32B, quindi+16B per coda attiva e massimo+64Bpayload se tutti4bus vengono creati. Linker+32 B statici,0IRAM. Stack: Powerround/completion64B invariati; bus_task208B invariato ma i2c_run passa da inline a funzione96B, quindi catena bus+96B, entro128Bapprovati. Nessun aumento degli stack. Il datoCPU deltopic ordinario è aggregato: queste prove non attestano nuove percentuali percore.

La variante conserva i22simboliR2 nel cap8 KiB, stesse opzioniSDK del riferimento, HMAC protetto collegato. Build in manifest con hash del prodotto sorgente e overlay locale; successive modifiche ai soli test non alterano il binario fisico. Il vecchio riferimentoe9 e il nuovo5a666 sono congelati localmente; non usare alla cieca la cacheSDKmutabile.

## Regressioni host e limiti

Dopo il beneficio fisico: **7/7 gruppi nativi con PairON e7/7 con PairOFF**: bus_hal/cache,Power,Safety,CaptureFlow,Health,RuntimeServices. Inclusi nuovo lavoro indivisibile, ordine,pressione completamenti,errori prima/seconda lettura e tempo fisico>3 ms. Il vecchio testPower di ritardo software era inadatto al nuovo contratto: OFF invariato; ON distingue ora letture fisiche veloci consegnate tardi (timestamp fisico conservato) da coppie fisicamente lente (rifiutate). Il fallimento iniziale non è un esito positivo storico e resta nei dati locali.

**ASan/UBSan non verificati in questa sessione:** tutti7gruppi raggiungono il limite10s prima di produrre output. Anche un programma separato con il solo `int main(void){return0;}`, senza codice firmware/librerie progetto, non termina entro3s con gli stessi sanitizer. È un controllo che dimostra un problema più generale dell'ambiente/runtime; non prova l'assenza di bug nel prodotto. Non classificare la suite comePASS. Processi di test bloccati fermati esplicitamente, nessun altro processo/app/dispositivo toccato. FrameworkUnity usato per queste regressioni è la copia locale distribuita con ESP-IDF, percorso nei comandi; non nuova esecuzioneCI.

Questi sono screening60 s, non qualifica integralev1, radioThroughput, stress prolungato, accuratezzaADC su sorgente nota, periferiche elettriche, CAN2/3schede o timing sotto ogni carico. ADC2DMA non supportato e non forzato. Complessi pacchetti/verificatore con radio, cattura digitaleDMA/margine, OTA/rollback e criteri restanti restano distinti e aperti. Il compitoLED è il prossimo, non già implementato.

## Ripresa

[LED-OTA-01](../docs/backlog/OTA_LED_PROGRESS.md): piano [cache-safeTX e pulsazione](../docs/architecture/PROPOSED_LED_OTA_CACHE_SAFE_2026-12-23.md) preparato, **in attesa di consenso specifico prima di modificareSDK/IRAM**. La sola UI non viene spacciata per correzione del flicker. Leggere AGENTS.md; nessun main/tag/release. Owner93unico, prossimo48 solo dopo controllo ultimo stato. Identificare sempre UID0x1c2904c21524; ignorare l'adattatoreUART della camera. Non riprovisionare le chiavi. Per rifareBLE dare ilPINprivato prima e attendere l'approvazioneOS normale. Binari e credenziali non sono suGitHub; ricostruire usando i comandi manifest adattando percorsi.

[Evidenze pubblicabili](evidence/2026-12-23-radio-service-power-pair/manifest.json): includono fallimenti/limitazioni e hash, escludono log privati/credenziali/seriale grezza. Le versioni storiche dei report non diventano qualifiche della nuova immagine.
