# FW-USB-RECOVERY-01 — accesso USB intermittente dopo aggiornamento

## Dati nuovi22dicembre — trasporto,sessione e reset distinti

Durante il primo restore25d53 dopo il candidato412213 la scheda risponde ancora
ai ping conCOM_INVALID_MESSAGE/IDvalidi,ma non concludeFirmwareEnd. Il codice
rifiuta i comandi diversi daHello quando linked=0:non chiamare questo caso
«USB assente». La causa del ritiro della sessione non è ancora attribuita.
Riaperture60..65 riportanoROM USB_UART_CHIP_RESET. La nuova sessione66 mantiene
la porta aperta e,onerror,prova una sola nuovaHello/status di lettura,senza replay,
Start,reset o deployautomatico. Il drain precedente unbyte/5ms era limitato a200B/s;
ora drena i byte disponibili entro4096,helper tools/usb_bench_drain.py. Non basta
per dichiarare risolti tutti i guasti:anche una cattura senza debugger è fallita.
Probe completo528ms e successivo archivio watchdogRuntime boot302 suggeriscono
anche interferenza del banco;limitarne in futuro la pausa e usare aggregati
conservativi. Archivio watchdogRuntime21/boot309 distinto,durante ripristino:
nessuna prova che sia lo stesso problema. Escludere l'altro adattatore/camera.
Stato e ripresa nel checkpoint corrente del timing;nessun requisito D47 allargato.


## Ultimo checkpoint22dicembre — ritorno temporaneo USB, recupero fallito

Dopo il primo salvataggio a8092ab è ricomparsa /dev/cu.usbmodem101. Sessione56
respinta dal limite di accesso del processo prima dell'apertura; sessione57 con
accesso autorizzato:HelloUID B30962499065124,boot296,Idle/nessun programma attivo,
16righe isolate e senza errore,USB stabile10s. Nessun upload né Start VM.
Non letta l'appdescriptor:identità binaria corrente non nuovamente attestata.

Preflight richiesto dall'utente prima di OTA:aperto handle di controllo sul solo
ESP303a:1001/seriale1C:29:04:C2:15:24,senza claim/detach. Chiusa pulitamente la
sessione57,eseguito **un solo reset USB mirato** sull'handle già aperto.
libusb_reset_device ritorna **−7,TIMEOUT**;porta scomparsa,nessun recupero dimostrato.
Handle chiuso,nessun reset globale né modifica del firmware/eFuse/NVS.
**Nessun nuovo caricamento consentito nel banco attuale**,utente assente e
recupero autonomo non affidabile. Non ripetere reset ciechi. Dato completo in
[usb-preflight-2026-12-22.json](../../tools/evidence/2026-12-21-r2-row-lock/usb-preflight-2026-12-22.json).

L'ultima verifica esatta del binario resta25d53/SDKboot292 nella sessione53;
la successiva lettura di stato èboot296,prima del tentativo USB. Nessun upload
intermedio da questa sessione. Le precedenti annotazioni «nessun reset eseguito»
descrivono i tentativi21dicembre,non questa nuova prova22dicembre.


## Aggiornamento22dicembre2026 — dispositivo non enumerato

Dopo il ricollegamento indicato dall'utente nessun dispositivo ESP né porta nativa
visibili nel bus del Mac. Nessun upload dopo il riferimento verificato25d53/boot292.
Il reset mirato libusb non è stato eseguito: controllo identità fallito prima
anche dell'apertura handle. Controllo UI degli avvisi OS interrotto per errore del
servizio, quindi nessuna conclusione sulle autorizzazioni. Non attribuire la causa
al firmware o al Mac senza dati. Utente assente: nuovo vincolo di recupero automatico
verificato prima dei caricamenti; nessun reset cieco o cambio globale di sicurezza.
[Stato e ripresa](../../tools/evidence/2026-12-21-r2-row-lock/README.md).


Estensione del backlog,21dicembre2026. Non sostituisce i106ticket/256criteri
originali e non costituisce una modifica approvata dei contratti USB/Flow.

## Problema osservato

SchedaB30962499065124,solaUSB nativa,nessun peer/carico/matrice. Dopo OTA riuscita
fino aFirmwareEnd/trial-selection,Hello può andare in timeout; anche riapertura
seriale eJTAG possono fallire. In un casoOpenOCD termina prima del target-halt con
`libusb_get_string_descriptor_ascii() failed with -1`. Il Mac conserva il device
nel registro ma non riceve risposte. Su una porta diversa non viene enumerato
alcun device; tornando alla precedente si recupera l'accesso. L'utente riferisce
LEDarcobaleno. Non è attribuita la causa aMac,cavo,scheda o firmware.

Riprodotto sia dopo candidato13e328f0 sia dopo ripristino25d53; Q16bb22b1cb invece
ha fornito subito la notifica di confermaSDK. Dopo recupero,il descrittore pubblico
dell'applicazione corrisponde all'immagine attesa e le righe sono isolate. La
conferma delle altre due immagini è dedotta dalla sopravvivenza ai riavvii
successivi conrollbackSDK abilitato,non da una notifica ricevuta né da dumpflash.
[Prove e cronologia](../../tools/evidence/2026-12-21-r2-continuation/README.md).

## Contratti e limiti da preservare

- USBnativaESP,nessun cambio pin/console o richiesta di doppi collegamenti fra
  schede; non presumere pulsantiBOOT/RESET disponibili su questa revisione.
- Rilevare endpoint non più valido/nuova enumerazione e distinguere trasferimento,
  selezione del trial,confermaSDK,identità dell'app e collegamentoFlow.
- Hello non causaStart,deploy,reset o cancellazione automatica; richieste vecchie
  non riutilizzate nella nuova sessione. Conservare permessi,dedup e scadenze.
- SDKrollback,validatori,watchdog e isolamento invariati. Nessun erase/eFuse/chiavi,
  firmware-call dal debugger o dumpRAM/flash/NVS per aggirare il problema.
- Recupero verificato con UID/appdescriptor/boot/mode/righe/archivio. Una versione
  testuale1.0.0 uguale non identifica il binario; non ripetere OTA alla cieca.

## Accettazione

1. Separare le cause con log/identità di porta e tempi correlati:serialeFD/OS,
   enumerazione,USBcontroller e protocollo/app. Conservare anche i fallimenti.
2. Almeno5aggiornamenti controllati della stessa scheda,profilo/porta/cavo noti,
   identificazione dell'immagine e Hello dopo ogni riavvio,senza scollegamento
   manuale. Testare anche riapertura e scollegamento/ricollegamento ordinario.
3. Ripetere su altro host o porta/cavo dati noto quando disponibile,senza
   attribuzione automatica del risultato negativo al firmware o all'host.
4. Nessun programma avviato o risorse energizzate come effetto del recupero;
   nessun archivio diagnostico cancellato,nessuna confermaSDK falsamente attestata.
5. Documentare limiti e procedura manuale affidabile se il recupero automatico
   non è dimostrato. Il solo arcobaleno non certifica USBné tutti i servizi.

**Prima dell'implementazione:** concordare un piano se servono nuovi contratti,
reset USB/controllore,tempi di riconnessione,gestione sessioni,watchdog o pinout.
Sono ammesse letture e riproduzioni controllate già autorizzate; questa pagina
non autorizza modifiche architetturali o nuove prove hardware fuori sessione.
