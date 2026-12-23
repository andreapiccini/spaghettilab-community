> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

# Collaudo radio domestico — 23 dicembre 2026

Una scheda nativaUSB UID0x1c2904c21524, nessun carico o programma; Mac viaWiFi lasciato sulla rete originale. Immagine sperimentale protetta7118b94ddf2c59edd16cab1130850745832b178a948bf1827a610bbd1719e9fc, boot414, clock240MHz, mallocDEFAULT preferiscePSRAM, codiceWiFiSDKFLASH, NimBLEhostEXTERNAL. Osservatori diagnostici temporaneiON. Nessuna nuova eFuse/erase/modifica firmware durante queste prove; pairing normale viaUSB, credenziale conservata solo privatamente.

| Prova fisica | Esito | Misura |
|---|---|---|
| Station rete domestica | PASS avvio | DHCP192.168.1.217, LISTENING60s |
| DatiTCP dal Mac | PASS screening | 60.024s, 58risposte stato, 57campioni memoria |
| BLE scanMac | PASS | NomeSBB-00001c2904c21524 e servizioFlow corrispondenti |
| Primo abbinamentoMac | FALLITO | linkchiuso insetup; utente confermaPINinserito; causa non isolata |
| Nuovo abbinamento e datiBLEMac | PASS screening | setup12.202s, dati60.041s, 56risposte stato |
| WiFi e BLE insieme | FALLITO | WiFiLISTENING, BLEinitESP_ERR_NO_MEM257 |

Le prove dati impiegano il client esistente con autenticazione reciproca, identitàUID, Hello, stato, righe isolate e sottoscrizione memoria1Hz. TCP prova anche inventario. LaUSB resta alimentazione ma il proprietarioUSB smette di inviare keepalive durante la sessione radio; alla fineUSBriacquista il controllo. Nessun deploy, VMStart o modificaI/O. MassimaPSRAM: TCP93.82496%, BLE94.51733%. Le percentuali sono quelle della telemetria di memoria esistente; non sono misura di margineDMA/internal. Nessuna qualifica throughputmassimo, CPUpercore o ADCconcorrenza implicita.

## Fallimento combinato e ripresa

Il codice osservato dopoilfallimento indica step2nimble_port_init, result257ESP_ERR_NO_MEM, HAL3848HAL_IO. Prima dell'avvioBLE DMAfree10607B, bloccomax10240B; minimo storico1183B. Questi minimi non sono valori istantanei al punto di errore. WiFi e Bluetooth funzionano separatamente ma **l'uso simultaneo non è ancora supportato con margine verificato** su questa variante. Non ridurre capacità o allargarelimiti per dichiararePASS. Prossimo lavoro: liberare ulterioreRAMinterna o rivederne collocazione, con piano architetturale se necessario, poi ripetere simultaneo e dati suentrambeleinterfacce. ControlloreFlow resta unico secondoilcontratto, nessun doppioownerintrodotto.

Stopdi entrambele radio completato, boot414 e contatorecrash1 preesistente invariati; archivio invariato prima/dopoilcombinato. VMferma e16righe isolate. Immagine sperimentale7118b94 ancora installata; nonèunrilascio/tag. Riferimento7adc congelato.

PasswordWiFi e codiceassociazione non copiati nelle evidenze né inGit; restano solo sotto work/v1-radio-home-2026-12-23/private/ con permessi700/600. IlPINdiabbinamento è stato mostrato all'utente per la richiestamacOS. Non committare quella directory, nélogprivatifactory/chiavi. Evidenze pubbliche: tools/evidence/2026-12-23-radio-home/.

## Bilancio memoria richiesto dall'utente

Lettura metadati allocator a radioOFF, dopo le prove, stesso boot414: RAM interna ordinaria libera39907B (38.97KiB); RTCseparata7788B; PSRAMlibera143180B su2097132B. Non sommare RTC al margineDMA dei driver. Durante datiTCP PSRAMlibera minima circa126.46KiB, duranteBLE circa112.28KiB (ricavate dalla percentuale telemetrica e pool); margineBLEalla soglia95% circa9.89KiB.

Deficit simultaneo esatto NONmisurato: conosciamo solo DMAfree10607B/blocco10240B prima del BLE e nimble_port_init NOMEM; manca dimensione dell'allocazione rifiutata e fabbisogno fino al completamento. Il minimo storico1183B non consente di calcolare il deficit. Obiettivo prudenziale per un esperimento: recuperare24–32KiBinterni, non dichiararlo deficit provato o garanzia di avvio.

Candidato da concordare, NON applicato: BT_CTRL_RUN_IN_FLASH_ONLY, KconfigSDK esp32s3 importa esp32c3; documentazione locale indica oltre20Kbytes risparmiati, con prestazioniBLE inferiori e possibili problemi durante eraseflash, raccomanda flashautosuspend (attualmenteOFF). Richiede valutazionecompatibilitàflash/OTA e dati/timer prima di adozione. Nessun recupero effettivo misurato sulla nostra immagine finché non costruito/provato.

Altro candidato da studiare: FIFOcopiata del sampler8192xuint16=16KiB inRAMinterna. Eventuale spostamentoPSRAM non ridurrebbe numero campioni, ma oggi supera da solo il margineBLEdi9.88KiB: prima recuperarePSRAM e valutare lock/cache/tempi. Non spostare indiscriminatamente bufferDMA/ISR o contestiVMcritici. Nessuna modifica firmware applicata per questo bilancio.
