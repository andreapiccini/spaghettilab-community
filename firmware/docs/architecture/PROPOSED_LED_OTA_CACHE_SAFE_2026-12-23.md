# DEC-LED-OTA-CACHE-SAFE-20261223

**Proposta da approvare prima del codice.** Ticket LED-OTA-01, LED-01/02, HAL-13, HAL-07/09; D57/D74/D79/D93. Andrea richiede questo lavoro dopo Bluetooth/ADC. Il23 dicembre conferma la correzione PowerPair; tale conferma non viene estesa automaticamente alle nuove risorse del driverLED.

## Comportamento e indagine

LedManager invia già tutti16 pixel azzerati ogni20 ms e attende il completamento: il codice non lascia volontariamente accesi i pixel oltre la percentuale. Il driver usa RMT nonDMA con64simboli per384bit di dati, quindi richiede rifornimenti durante il frame. CONFIG_RMT_TX_ISR_CACHE_SAFE èOFF nel riferimento. La flash disabilita temporaneamente la cache: il meccanismo è compatibile con il flicker osservato, **non ancora provato causalmente con un confronto fisico**. Non promettere che la sola animazione risolva la forma d'onda.

## Piano

1. Nel renderer esistente: completati=floor(percentuale×16/100), blu fissi; solo il successivo pulsa in blu con triangolo1,2s, intensità24..255 prima della luminosità configurata. Pixel oltre il successivo azzerati. A100%16blu fissi fino al cambio modalità: significa byte trasferiti, non verifica/boot già riusciti. Safety/Recovery conservano le proprie indicazioni e la precedenza del controller modalità. Nessun nuovo stato/API/IPC/timer/task. Periodo20 ms e completamenti invariati.
2. Conservare tetto corrente/luminosità D57. DuranteUPDATING calcolare il fattore del limitatore sulla corrente massima possibile del frame (successivo a piena intensità), non sull'intensità variabile del pulso: evita che il resto della barra vari luminosità quando il limite è attivo. Non superare cap per stabilizzare il colore; nessun aumento del limite.
3. Usare l'opzione standard SDK **soloTX CONFIG_RMT_TX_ISR_CACHE_SAFE=ON** (seleziona handler/encoder/objectcache-safe), senza modificare codiceSDK, clock, watchdog o priorità. Rendere il reset_symbolLED costante accessibile in RAM interna: ora è in rodataflash e il nuovo controlloSDK lo rifiuterebbe. grb è già interno e resta prestato fino a completamento. Nessuna riservaDMA/GDMA o canale aggiuntivo; stessoRMT,48B e reset300µs, timeoutguard50 ms.
4. **Audit e collocazioneIRAM del percorsoTXPulse condiviso obbligatori**: accendere il flagSDK per iLED influisce anche sugli altri trasmettitoriRMT. encode/copy_word/reset_encoder/on_sent in hal_pulse_esp32s3.c e la catena pulse_stream_encode/init/next/stream_half in pulse_symbols.c devono essere accessibili a cache spenta, inclusi callback,dati e dipendenze compilate. Usare collocazione Platform/linker già prevista, senza SDK sopraHAL. TXpool/job/encoder sono interni; verificare tutti i puntatori e l'intero callgraph, compreso reset inISR. Nessuna abilitazione arbitraria di RXcache-safe, nessun cambiamento capacitàRX/TX o formato impulsi. Se l'audit non si chiude entro il piano, fermarsi prima del flash.
5. Variante sperimentale default OFF SBB_EXPERIMENT_LED_OTA_CACHE_SAFE: controllo coerenza con sdkconfig, overlay/linker e manifest. File: LedManager e test; hal_led_strip_esp32s3.c; collocazione TXPulse/portablehelper Platform; CMake/SDKconfig di variante e guida. Nessuna migrazione/protocollo/partizione/chiave/eFuse o cambio del boot/rollback. La candidataPower5a666 resta congelata per ripristino.

## Budget e rischi

Tetto aggiuntivo prima del flash: **4 KiBIRAM+DRAM statici complessivi,2 KiBheap interno SDK** rispetto5a666; niente nuovi grandi buffer, stack/task invariati. Sono tetti sperimentali, non allocazioni da consumare necessariamente; misurare linker/sizeof/heap e catena stack (massimo128B aggiuntivi per funzione). Il cap8 KiB delle22funzioniR2 resta invariato e distinto. Se il budget è superato fermarsi e rivedere il piano, non allargarlo tacitamente.

Rischio principale: più memoria interna/ISR duranteflash, e regressione degli altri canaliTX se manca una dipendenzaIRAM. Nessuna adozione senza prova RAM sotto95% e capacità/funzioni preservate. Se necessario altro recuperoRAM richiede piano separato; non ridurre buffer o stack per far passare il candidato. L'animazione indica statoUI e non certifica la vitalità di rete oVM.

Alternative: DMA con framepre-encodificato richiede buffer~2 KiB+descrittori e un canaleGDMA, quindi amplia risorse condivise; non prima scelta. Sincronizzare flash eLED introduce contratto fra moduli e può rallentareOTA; spegnereLED duranteflash toglierebbe l'indicatore. Animazione sola non affronta cache/forma d'onda.

## Prove e ripristino

Dopo build/audit: caricare il candidato con percorsoOTA normale e confermaSDK. **Il primo caricamento è ancora visualizzato dal vecchio driver**: provare poi una veraOTA in uscita dal nuovo candidato, usando la stessa immagine verificata/versione ammessa dai controlli esistenti, senza bypass/versionedowngrade. Conservare conferme ehash; non ripetere erase o provisioning. OsservazioneAndrea necessaria a0%,passaggi,intermedio,99/100%,verifica/riavvio: pixel completati fissi, solo successivo pulsa, oltre spenti, nessun lampo. Eventuale pausa breve entro i timeout esistenti: pulso continua senza inventareprogresso. Fallimenti/rifiutiOTA mantengono segnalazioni e rollback.

Regressioni mirate renderer/currentcap/50Hz/buffer/completamenti;TXPulse encoding/reset/cache-safety/ownership eRX invariato; sulla scheda timer1 ms60 s e RAM con radio/ADC come prima (GPIO e strumenti mancanti restano limiti espliciti). Assenza flicker richiede riscontro fisico, non solo simulazione. Mantenere solo se migliora l'osservazione senza regressioni; altrimenti ripristinare5a666 e conservare prove. Nonmain/tag/release da questo screening.
