# DEC-CAN-DIAG-20261219 — proposta da approvare

Stato: APPROVATA il19dicembre2026 con risposta «si» al piano collegato in chat; implementazione e prova fisica in corso. Punto3 del piano CPU: rete reale a due schede senza applicativo utente. Riferimenti HAL-09, CAN-01, CAN-04, TOP-01, HLT-02; strati HAL/Platform e diagnostica System.

## Banco e problema osservato

L'utente precisa il19 dicembre: schede unite magneticamente tramite pogo che trasportano CAN/alimentazione, terminazioni automatiche prima/ultima. Usare **una sola USB**, sul gateway; mai chiedere USB simultanee alle due schede mentre unite, per evitare conflitti di alimentazione. Entrambe mostrano animazione arcobaleno. Accesso alla scheda remota via tunnel CAN già implementato; per accessoUSB individuale separare prima le schede, solo su istruzione concordata. La USB identifica un gateway di gestione; non assumere che coincida necessariamente con il master di sincronizzazione eletto dal protocollo.

Gateway seconda scheda UID30962499065124, MAC1c:29:04:c2:15:24, firmware79ab,500kbit/s. Prima UID30962499163460, ultima immagine nota79ab. Inventario ripetuto e osservazione30s restituiscono solo nodo locale44; Hello indirizzato alla prima restituisce COM_UNKNOWN_BOARD0x0B05. Quattro log CAN_QUEUE_FULL0x0C02 con argomenti0/1 indicano scarti/fallimenti aggregati di invio, non provano da soli coda piena o mancanzaACK. Nessuna conclusione ancora su guasto hardware/driver/protocollo. PinTX39/RX38 del firmware corrispondono alle etichette nello schema backbone-55x55 locale commit9027140afcb304293ae7fe50d7bbc71e04798c93; questa verifica non misura continuità elettrica della scheda.

## Intervento proposto

Aggiungere un flag diagnostico separato SBB_DIAG_CAN_PROFILE, predefinitoOFF e mutuamente esclusivo con SBB_DIAG_CPU_PROFILE. Nessuna ottimizzazione funzionale. In una sola immagine temporanea sul gateway, pubblicare al massimo4 record16B/s attraverso il log esistente:

1. Stato controller, contatori erroreTX/RX SDK.
2. Errori cumulativi bus SDK e maschera cumulativa delle categorie di errore osservate (ACK, bit, forma, ecc.).
3. CompletamentiHALTX riusciti/falliti, distinti dall'ammissione in coda.
4. FrameRX validi e scarti per coda ricevente piena.

Nuovo snapshotHAL solo lettura, a dimensione fissa; chiamata una volta/s da Health/System nel giro risorse esistente. Nessun puntatore/handleSDK sopraHAL. Platform legge twai_node_get_info ufficiale senza tenere il lockprogetto; node è persistente dopo ready. Prima di ready ritorna errore/nonpronto, senza avviare o riconfigurare controller. Campioni non disponibili espliciti, mai zeri inventati. Contatoriuint32 modulari, cinque parole protette dal lock già esistente; callback erroreISR conserva solo bit/counter, senza log/allocazioni. Massimo32B statici interni aggiuntivi rispettoOFF79ab e snapshot locale limitato64B; verificare map/frame e fermarsi se il budget è superato. Nessun nuovo heap/task/coda/timer/stack aumentato. BackendSIM unsupported, non falsa misura hardware.

File: hal/comm/include/hal_comm.h; platform/esp32s3/hal_can_esp32s3.c; backendSIM; middleware/health_supervisor/resources.c; definitions/system.yaml; CMake per il flag; decoder e rapporto in tools/. Generati solo tramite generatore. Nessun cambio a protocolliCAN/Flow, formati persistenti, partizioni, pin, tempi, priorità/core,500kbit/s, limiti, watchdog, Safety, recovery/abort/ownershipTX. Nessuna modifica SDK/eFuse/chiavi.

## Alternative, rischi e verifica

I log attuali non distinguono mancatoACK, errori fisici, controllerpassivo, assenzaRX o inventario. Non forzare inventario/indirizzi ignorando l'identità, non abilitare loopback al posto del bus reale. Accesso separatoUSB e strumentiCAN/osciloscopio restano alternative, richiedono riassetto fisico concordato. La strumentazione aggiunge lavoro nelle callback; misurare e dichiarare il suo costo, non usarla come benchmarkdefinitivo.

Ordine: approvazione; modifica minima/buildSDK con budget verificato; OTA locale già esistente sul solo gateway mantenendo assetto normale e backup privato; conferma avvioSDK/identità/righe; cattura30–60s e lettura inventario/tunnel, preservando fallimenti. Nessun traffico aggressivo o fault intenzionale prima di un collegamento sano. SeOTAfallisce non ripetere alla cieca; percorso di recupero concordato, mai dueUSB mentre unite. Ripristinare esattamente79ab e verificarlo tramite percorsi esistenti; se occorre letturaROM separare le schede prima, su accordo. Dopo utilità fisica completare regressioni proporzionate. Proporre la correzione solo sulla causa dimostrata; un nuovo impatto architetturale richiede altra approvazione.

Questa proposta non autorizza ottimizzazioni CPU/DMA, modifiche del ruolo master o dei collegamenti di alimentazione. Punto4 (alternative) e punto5 (scelta) restano successivi al punto3.

## Esito e precisazioneSDK

[Diagnostica implementata e prova fisica](../../tools/CAN_DIAGNOSTIC_BOARD_2026-12-19.md): utilità verificata, ma CAN non funzionante nel banco. Misura su prima scheda identificata e ripristino79ab viaOTA completato; nessuna nuova ottimizzazione. SDK5.5.4 azzera il contatorebuserrori anche inrecovery: non trattarlo come totale monotono. La maschera software conserva invece le categorie fino al riavvio. [Revisione schema](../../tools/CAN_SCHEMATIC_REVIEW_2026-12-19.md), nessuna causa dimostrata o modifica hardware.
