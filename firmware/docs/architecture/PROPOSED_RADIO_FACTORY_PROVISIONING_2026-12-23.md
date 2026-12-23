> ESEGUITO23dicembreconconsensoesplicito: solaKEY3/HMAC_UPsuUID30962499065124;read/write/purposeprotettieverified,noerroriRS. Radicegiàconfigurata:NONripetereprovisioning. Filetemporaneosegretoeliminato; evidenzepubblichetools/evidence/2026-12-23-radio-factory/.

# Radio: configurazione di fabbrica della scheda di banco

Stato: PROPOSTA PRONTA, IN ATTESA DI CONFERMA ESPLICITA. Non è stato generato o scritto alcun segreto, nessuna eFuse modificata.

## Necessità e diagnosi verificata

RAD-04, T22/T23. La richiesta di testareWi-Fi/Bluetooth autorizza i collaudi, ma la delega corrente escludeeFuse/chiavi/erase. Nessun bypass o riduzione delle protezioni. Il firmware esistente richiede una radicehardware dedicata per proteggere la credenziale radio persistente. Non serve cambiare algoritmo o codice per soddisfare questo prerequisito.

Scheda unica autorizzabile in questo piano: UID30962499065124, USB303a:1001serial1C:29:04:C2:15:24. Boot402, appBIN7adc45d4d3872f57ad280265ee8143f0fd7394595cd5403b9d108d510d09c2be, ELF558984819c57d35add79d0f8bca236d1969865144c278c79f63b3200abf46a54, programma assente e16righe isolate.

Sola lettura fisica conhalt22,8ms/resume: partizioneradio_sec presente all'indirizzo0x374000,24576B; KEY_PURPOSE_3=0, protezione letturaKEY3=false, protezione scritturaKEY3=false, protezione scopoKEY3=false. Sono stati letti solo tre registri pubblici di configurazione BLOCK0 e descrittori partizione, NON il bloccochiave, credenziali o dati cifrati. Il fatto che lo scopo sia0 non prova da solo che tutti i bit delblocco siano vuoti.

La tabella non è vecchia:HAL_NOT_SUPPORTED0F0Aè coerente con prerequisitoKEY3 mancante. Il codice inplatform/esp32s3/hal_radio_secret_esp32s3.c richiede scopoHMAC_UP8 e tutte e tre le protezioni prima di inizializzare laradio_sec con il backend sicuro ESP-IDF.

## Perimetro dell'autorizzazione richiesta

Solo questa scheda: provisionare una chiave casuale unica256bit inBLOCK_KEY3, scopoHMAC_UP, bloccare lettura,riscrittura e modifica dello scopo con il normale toolEspressif. È permanente: la chiave così protetta non è rileggibile, sostituibile o cancellabile dalfirmware. La capacità delblocco è impegnata perquesta funzione. Non autorizza configurazione di altre schede, cambi aSecureBoot/FlashEncryption/JTAG/USB, altri blocchieFuse, calibrazione, partizioni/firmware o resetdifabbrica.

## Procedura dopo approvazione

1. Congelareevidenze e verificare nuovamente UID/serial/app/slot, statoIdle e righeisolate; tenere la scheda da solaUSB. Conservare firmware/ripristino già verificati; chiudere in modo ordinato l'unicoprorietarioUSB prima deltoolROM.
2. Usare il toolespefuse installato con ESP-IDF5.5.4 perESP32-S3. Entrare nel caricatore con il percorso standardUSB; verificare identità anche nel caricatore. Se l'accesso nonriesce, fermarsi prima diqualsiasi scrittura: nessun comando alternativo opassthrough improvvisato.
3. Verificare che il blocco dedicato sia veramente vuoto/non assegnato e che il tool nonrilevi altreprecondizioni occupate. Fermarsi in caso di contenuto inatteso, scopo diverso, protezioneesistente incompatibile o erroreRS. Niente opzioniforce. Nessun dump di segreti in log/chat.
4. Generare32byte con il generatore crittografico del sistema, in file privato0600 fuori dalla repository/Git, con gestioneconservazione esplicita nella procedura di banco. Nessun segreto fisso, derivato dall'UID o condiviso fra schede. Non generare finché non confermato questo piano.
5. Operazione standard prevista: `espefuse --chip esp32s3 --port <porta-verificata> burn_key BLOCK_KEY3 <file-privato> HMAC_UP`. Sintassi confermata nel tool installato: esp32s3/operations.py; lo scopoHMAC_UP richiede readprotect, e i default proteggono blocco e scopo. Non usare no-read-protect, no-write-protect, show-sensitive-info o force-write. La scelta delmetodo diresetROM resta quella standard supportata daltool/dispositivo.
6. Verificare l'esito con i metadati pubblici: purpose8, readprotect=true, keywriteprotect=true,purposewriteprotect=true. Nessuna lettura della chiave. Controllare che nessuna altra configurazione di sicurezza sia stata modificata.
7. Riavviare e verificare UID/app/boot/archivio/slot255/16righeisolate e USB. Inizializzare soltanto il percorso radio_sec tramite le librerie già presenti. Un erroreNVS non autorizza cancellazioni automatiche: fermarsi e registrare. Non leggere o stampare PSK.
8. Solo dopo prerequisito riuscito: attivareAPdi prova con credenziale temporanea forte e verificare stato/heap/USB, poiBLE. Pairing e interoperabilità con client secondo il contratto esistente; protezioniSDK eprotocollo intatte. Il test potrebbe rivelare insufficienza RAM o altri errori: non è garantito il PASSradio dalla sola configurazionedelblocco.
9. Verificare60s per trasporto, uscita/riattivazione, riuso, convivenza ADC e mantenimentoUSB; fermare le radio alla fine e documentare memoria/CPU/campioniperfronti. Per un collegamento end-to-end servono un clientWi-Fi/BLE e l'eventuale pairingdi sistema: concordare la connessione senza interrompere la rete di lavoro delMac.

## Ripristino e limiti

L'applicazione resta ripristinabile con i normali binari eOTA. La radiceeFuse non ha rollback; dopo il provisioning il blocco resta permanentemente dedicato. Il ritorno a radioOFF conserva protezioni e radice. Revocaassociazione e riprovisionamentocredenziali sono operazioni radio distinte, non cancellazione della radicehardware o altri dati. Nessuna adozione automatica di un cambio architetturale o tagv1.

Alternativa senza consenso: continuare i collaudi USB/CAN e lasciareWi-Fi/Bluetooth BLOCCATI per prerequisitodifabbrica, non dichiararli superati. Non implementare una variante che aggiri il controllo dello storageprotetto.

Evidenze: tools/evidence/2026-12-23-radio-prerequisites/. Riferimenti: platform/radio_core/CREDENTIALS.md, RAD-04, tools/RADIO_BLE.md, firmwareAGENTS.md.

## Approvazione esplicita23dicembre2026

Andrea autorizza: «metti il tuo firmware prima di questo brucia l'efuse e procediamo». Perimetro: ripristino esatto7adc protetto e soloKEY3/HMAC_UP/protezioni suUID30962499065124. Nonserve ripetere l'approvazione per questi passi. Verifica precedente e attuale metadati ancora purpose0/protezionifalse; nessuna chiave scritta al momento diquesta nota. Confermare blocco fisico vuoto contoolstandard prima diqualsiasi scrittura; stop nonblank/errore/identitàdiversa, nessunforce. Restano esclusi altri blocchi, SecureBoot/FlashEncryption/JTAG/USB, cancellazioni NVS o firmware nonpreviste.
