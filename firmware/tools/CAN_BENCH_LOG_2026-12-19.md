# Registro misure e prove CAN — 19 dicembre 2026

Documento di riferimento per riprendere la diagnosi senza ripetere o perdere le prove già eseguite. **Aggiornamento: la coppia B–C comunica nella prova successiva; il ricongiungimento a caldo interrompe la USB e la causa resta aperta.** Le prime prove negative riportate sotto rimangono storiche. Le quattro letture continue sono regolari nei punti misurati, ma non qualificano il funzionamento dei chip né escludono disturbi brevi.

## Assetto del banco

- Due schede Spaghetti LAB della stessa revisione dichiarata dall’utente, senza CH446/U77, unite magneticamente tramite pogo CAN/alimentazione.
- **Una sola USB al PC**, sul gateway. Non collegare due USB mentre le schede sono unite: l’alimentazione è condivisa. La scheda remota deve essere gestita attraverso CAN.
- Terminazioni automatiche prima/ultima scheda dichiarate dall’utente; loro funzionamento elettrico ancora da verificare.
- Gateway chiamato «master» e remota «slave» nelle letture manuali: queste etichette descrivono il collegamento al PC, non attestano l’elezione del master di sincronizzazione CAN.
- Ultima identità verificata del gateway: prima scheda, MAC `1c:29:04:c3:95:44`, UID `30962499163460`. Seconda scheda: MAC `1c:29:04:c2:15:24`, UID `30962499065124`. Le letture manuali sono associate ai ruoli indicati dall’utente, senza nuova identificazione elettronica durante ogni misura.
- Nessun programma avviato dalla prova. Gateway EMPTY/Idle e 16 righe isolate verificati; seconda scheda EMPTY nell’ultima verifica diretta, stato attuale non verificabile da remoto.

## Tensioni misurate dall’utente

Letture riportate in chat il 19 dicembre 2026, dopo il ripristino del firmware precedente. Misure manuali in continua, schede unite e una sola USB. Modello, precisione, taratura dello strumento, orario esatto e fotografie dei puntali non forniti. I punti sotto sono quelli richiesti in chat; il posizionamento dei puntali non è stato verificato dall’agente.

| ID | Grandezza e punto richiesto | Master / gateway USB | Slave / remota | Esito limitato alla lettura |
|---|---|---:|---:|---|
| M01–M02 | Rete 5 V, pogo pin1 rispetto a pin4 GND | **4,894 V** | **4,887 V** | Entrambe nel campo VCC dichiarato di 4,5–5,5 V |
| M03–M04 | Rete logica VCORE, tensione ai capi di C2 vicino a U2 | **3,307 V** | **3,318 V** | Entrambe compatibili con la rete nominale 3,3 V e con VIO dichiarato 2,8–5,5 V |

Ordine delle risposte: 4,894 V sul gateway; 4,887 V sulla seconda; 3,318 V sulla slave; 3,307 V sulla master. Non sono letture simultanee: non dedurne resistenza dei contatti o caduta del collegamento dalla sola differenza fra i numeri.

**Conclusione:** non osservata sottotensione stabile nei punti e negli istanti misurati. Non misurati ripple, minimi durante trasmissione, alimentazione direttamente sul piedino/saldatura del chip, qualità della massa o integrità dei segnali. L’ipotesi di una tensione continua troppo bassa dopo D6 non è supportata da queste letture; eventuali transitori restano da verificare.

## Prove già eseguite

| ID | Prova | Risultato osservato | Stato |
|---|---|---|---|
| T01 | Primo caricamento firmware completo sulla seconda scheda, USB individuale | Flow 1.0.0, programma vuoto, righe isolate; controllo iniziale di circa 60 s superato | Eseguita, precedente all’interruzione OTA |
| T02 | Aggiornamento diagnostico sulla seconda scheda | USB scollegata accidentalmente dall’utente dopo 1118 chunk confermati, prima di End; al ricollegamento LED arcobaleno | Interrotta; non dichiarare aggiornamento riuscito |
| T03 | Tentativo successivo e probe sulla seconda | Hello senza risposta, anche dopo attesa di avvio; nessun nuovo Begin o caricamento | Fallita; recupero diretto della seconda non ancora ricertificato |
| T04 | Identificazione e backup del gateway poi collegato | Era la prima scheda; backup privato salvato e firmware precedente 79ab riletto esatto, slot0/seq17/SDK VALID | Eseguita |
| T05 | Installazione diagnostica approvata sulla prima | Trasferimento completo 120,889 s; End 7,628 s; controllo avvio 60,027 s; notifica positiva, archivio516 invariato | Eseguita |
| T06 | Rilettura dell’immagine diagnostica | SHA ad41… esatto, slot1/seq18/SDK VALID | Eseguita prima del ripristino |
| T07 | Diagnostica CAN con una sola scheda | 60 snapshot completi; TX riusciti0, RX0; ultimo conteggio TX falliti308; errore di bit e un campione BUS_OFF | Nessuna comunicazione riuscita; confronto senza peer |
| T08 | Diagnostica con entrambe unite, una sola USB | Osservazione 60,224 s; 64 snapshot inclusi quelli iniziali accodati; nessuna perdita/incoerenza; TX riusciti0, RX0, ultimo TX falliti309; errori di bit, stati PASSIVE/BUS_OFF | **Comunicazione CAN non superata** |
| T09 | Inventario e accesso remoto nel banco unito | Quattro inventari mostrano soltanto il nodo locale; Hello indirizzato alla seconda restituisce COM_UNKNOWN_BOARD `0x0B05` | **Accesso remoto non riuscito**; assenza della rotta, non prova del tunnel su bus sano |
| T10 | Ripristino del firmware precedente sul gateway | Esattamente79ab trasferito viaOTA; 119,864 s; controllo avvio60,016 s e notifica positiva, archivio516 invariato | Eseguita; nessuna rilettura ROM finale mentre unite |
| T11 | Revisione schema, assegnazioni pad e pin software | TX39/RX38 coerenti con U2; pogo H/L coerenti; etichette H/L invertite sui soli connettori ausiliari J24/J25 | Revisione documentale; nessuna causa dimostrata e nessuna modifica hardware |
| M01–M04 | Quattro tensioni manuali | Valori riportati nella tabella precedente | Eseguite dall’utente |

I contatori TX riportano risultati terminali HAL, comprese scadenze prima della trasmissione: **non contano ogni tentativo fisico sul filo**. Lo stato ACTIVE campionato a 1 Hz non esclude transienti BUS_OFF. Il contatore `bus_errors` dell’SDK si azzera anche in recovery: uno zero non prova assenza di errori precedenti.

## Immagini e stato lasciato

- Firmware precedente: SHA-256 `79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c`, 1440048 B. **Ripristinato sul gateway**, tramite hash/End OTA e avvio Flow verificati; nessuna nuova rilettura ROM finale.
- Diagnostica temporanea: SHA-256 `ad41a6e72858f63f4ddf434250cb7dbaf8eb5359206b97ed6d15c1f5a2253d8d`, 1440432 B, runtime del commit `4acf5d6`. La rilettura slot1/seq18 riguarda questa fase storica, non lo stato dopo il ripristino.
- Seconda scheda: ultimo firmware noto79ab; dopo lo scollegamento accidentale non ricertificata direttamente viaUSB. Non dichiararla recuperata sulla sola base dei LED.
- Nessuna modifica di soglie, clock, pinout, algoritmo, SDK, eFuse o chiavi; nessuna cancellazione integrale. Dump completi conservati privatamente, non su GitHub.
- Punto3 del piano CPU ancora aperto. Non esiste ancora una misura CPU qualificata sotto traffico CAN reale; questi test non chiudono i ticket funzionali.

## Verifiche ancora da fare

1. **Oscilloscopio:** acquisire TXD (U2pin1 / ESPGPIO39), CAN-H e CAN-L (U2pin7/6), RXD (U2pin4 / ESPGPIO38), con schede unite e una sola USB. Conservare tracce e impostazioni delle sonde, non solo il verdetto. Nessuna forma d’onda acquisita finora.
2. Verificare che il cambiamento di TXD produca il segnale differenziale sul bus e che RXD lo riporti correttamente. Le possibili interpretazioni sono ipotesi da verificare, non diagnosi già effettuate.
3. Verificare comando ed effettiva chiusura delle terminazioni R8/U8 alle estremità. Sono attive: non assumere che una misura ohmica a schede spente debba mostrare60ohm. Non misurare resistenza su un circuito alimentato.
4. Se necessario, controllare continuità/saldature e tensioni direttamente vicino a U2. Le misure sui pogo non dimostrano continuità fino a ogni piedino.
5. Ricertificare lo stato della seconda con accesso individuale USB, **separando prima le schede**, qualora il CAN continui a impedirne l’accesso. Nessuna cancellazione o riscrittura automatica senza verificare identità e stato.
6. Solo dopo un bus sano, ripetere inventario, Hello/stato/righe remoti, prove CAN funzionali e carico rappresentativo; quindi riprendere attribuzione CPU e scelta delle ottimizzazioni.

Per le verifiche di strumentazione concordare prima punti accessibili e collegamento delle masse. La consultazione di questo documento non autorizza cambiamenti architetturali o elettrici: applicare la procedura di approvazione esistente.

## Come aggiungere una futura prova

Per ogni nuova riga registrare: data e operatore; ruolo e identità della scheda; hash firmware; collegamenti/alimentazione/terminazioni; strumento e precisione o sonde e impostazioni; punto e massa di riferimento; procedura e durata; valore o traccia originale; esito e limiti; file di evidenza; stato finale/ripristino. Conservare anche fallimenti e interruzioni. Non sovrascrivere una misura storica con un valore successivo.

## Collegamenti alle evidenze

- [Rapporto completo della diagnostica CAN](CAN_DIAGNOSTIC_BOARD_2026-12-19.md)
- [Revisione elettrica](CAN_SCHEMATIC_REVIEW_2026-12-19.md)
- [Dati della prova con schede unite](evidence/2026-12-19-can-diagnostic/joined-result.json)
- [Prova di installazione diagnostica](evidence/2026-12-19-can-diagnostic/first-gateway-installed-proof.json)
- [Ripristino del gateway](evidence/2026-12-19-can-diagnostic/first-gateway-restoration.json)
- [Ripresa corrente](RESUME_2026-12-19.md) e [piano di collaudo generale](COLLAUDO_FUNZIONI.md)
- [Datasheet SIT1051AQ V1.4](https://datasheet.lcsc.com/datasheet/pdf/49c4e3e83bf6124167bcd1cc80ff1757.pdf?productCode=C5382549), riferimento dei campi VCC/VIO già consultato nella revisione elettrica.

## Osservazioni oscilloscopiche riferite successivamente dall’utente

Queste sono descrizioni in chat, **non acquisizioni strumentali archiviate**. Modello, impostazioni, esatto punto per ogni traccia e riferimenti di massa non documentati completamente; non assegnare loro un verdetto di guasto già provato.

| ID | Descrizione riferita | Interpretazione limitata |
|---|---|---|
| U01 | Su TXD di U2 impulsi occasionali verso il basso, circa40µs; RXD fisso3,3V | Attività sul puntoTX osservata; ricezione non dimostrata nella cattura |
| U02 | Tracce triangolari senza massa della sonda; piatte con massa | Le forme senza riferimentoGND non sono evidenza attendibile del segnaleCAN |
| U03 | Onde quadre su H/L con una scheda sola; nessuna attività visibile con due unite | Cambiamento osservato collegando la seconda; tensioni piatte, simultaneità conTX e impostazioni non registrate, causa aperta |
| U04 | La seconda scheda, provata da sola, non mostra segnaliCAN; collegata una terza per confronto | Ipotesi utente di problema sulla seconda; **non ancora confermata** mediante sostituzione controllata |

Nessun componente dichiarato guasto. Per il confronto sostitutivo distinguere le identità: A/prima=MAC`1c:29:04:c3:95:44`; B/seconda iniziale=MAC`1c:29:04:c2:15:24`; C/nuova terza=MAC`1c:29:04:c2:11:2c`. Non trasferire automaticamente alla nuova scheda le misure di tensione effettuate suB.

## Scheda sostitutiva C — primo caricamento

Su richiesta dell’utente programmata la nuova terza scheda C, MAC`1c:29:04:c2:11:2c`, UID`30962499064108`, ESP32-S3rev0.2 N4R2. Identità e sicurezza lette prima della scrittura; backupprivato4MiB salvato. Bootloader/tabella inizialmente vuoti; nessun firmware preesistente avviabile rilevato. Installati gli artefatti standard e la stessa immagine79ab della schedaA, con4verifiche di trasferimento riuscite, senza cancellazione integrale o scritturaeFuse/chiavi.

ControlloUSB60,306s con30Status superato: Flow1.0.0, identitàC confermata, programmaEMPTY/Idle,16righe isolate, assenza matrice riconosciuta e archivioHAL_EMPTY. Inventario iniziale: soloC/nodo46. Questo **non prova ancora il CAN con un’altra scheda**. Richiesto di unireC adA, USB soltanto suC eB da parte, per il confronto sostitutivo. Le tensioni precedenti diB non sono misure diC; nessuna prova con oscilloscopio o aggiornamento della schedaB eseguiti dall’agente in questa fase.

[Evidenze del primo caricamento e avvioC](evidence/2026-12-19-can-replacement/initial-programming.json). LetturaROM indipendente dell’immagine selezionata/journal non eseguita dopo il primo caricamento; non attribuire aC il readbackSDK delle altre schede.

### Confronto della coppia C–A

L’utente conferma«unite» dopo aver ricevuto l’istruzione di mettereC conA, lasciareB da parte e mantenere una solaUSB suC. Eseguita osservazione di circa60s con inventario ripetuto e sole richieste di lettura. Quattro inventari restituiscono soltantoC; Hello indirizzato all’UID noto diA restituisce COM_UNKNOWN_BOARD0x0B05. Nessun recordlog perso; archivioC rimastoHAL_EMPTY, programmaCEMPTY/Idle e righe isolate. [Dati e durata esatta](evidence/2026-12-19-can-replacement/pair-C-A-result.json).

**La sostituzione diB conC non ha ripristinato la comunicazione.** Non attribuire quindi il guasto solo aB né dichiarareA oC funzionanti sulCAN perché iLED sono accesi o si osserva attività isolata. La prova non include i contatori diagnosticiCAN sulla nuovaC: non trasferirle automaticamente l’errorebit misurato prima suA. Non è stato applicato alcun cambio di pin, bitrate o indirizzo per tentativi.

Prossimo confronto manuale richiesto: scollegareUSB, separare le schede e ricollegare soloC; osservareTXD(U2pin1) eRXD(U2pin4) nella stessa cattura con riferimentoGND e trigger sulla discesaTXD. Attendere il risultato dell’utente. Nessun nuovo caricamento necessario; suC resta il firmware completo79ab. L’assetto fisico dopo questa richiesta non è ancora riconfermato.

## Confronto continuo B–C — aggiornamento successivo

[Rapporto completo](CAN_TRANSITION_BOARD_2026-12-19.md): identitàB eC verificate nell’inventario, USB suB. Diagnosticaad41 installata; con schede unite si osservano148TXriusciti/118RX in28,243s senza errori, mentre B sola restaPASSIVE e accumula384TXfalliti/0RX e circa3506eventiACKmancanti/s in28,408s. Contatoreavvii39 invariato ai quattro estremi dei due segmenti; nessuna riaperturaUSB fra essi. **Questa è evidenza di comunicazione della coppia B–C**, non del completamento di tutte le funzioni né di un guasto certo suA/B.

Al ricongiungimento guidato la USB cade (utente conferma cavo non toccato): segmento finale non acquisito e confronto completo non superato. Successivo ripristino1 interrotto per collegamento accidentale dei pogo durante il trasferimento, dichiarato dall’utente. Retry2 trasferisce79ab e ne mostra l’avvio, ma il gate conservativo si ferma sul messaggioSDK `task not found`. Lettura indipendente finale e stabilità ancora da verificare prima di dichiarare ripristino concluso. Nessuna patchSDK o modifica di retry/cadenze applicata.

Le osservazioni manuali precedenti includonoP≈3,15V/N≈1,6V durante impulsi eP=N≈2,435V a schede unite, non associate a unaUID verificata o tracce archiviate. Il valore comune di riposo non è prova di bus bloccato; i contatori della successiva coppia B–C dimostrano TX/RX. Non usare un’apparente traccia piatta per sostituire una cattura sincronizzata o i dati dei pacchetti.

### Ripristino B: verifica indipendente completata

[Esito finale](evidence/2026-12-19-can-transition/final-restoration-verification.json):79ab riletto esatto, slot0/seq3SDKVALID; controllo60,008s senza variazione del contatoreavvii49,HAL_EMPTY invariato,16righe isolate eprogrammaEMPTY/Idle. Compare ancora all’avvio la segnalazioneSDK `task not found`, conservata come questione aperta; non è una prova di timeout o resetwatchdog e non è stata corretta/soppressa. La verifica finale supera lo stato«in attesa» delle note precedenti, **senza trasformare il retryOTA2 in clean-pass**. SchedaB lasciata sola suUSB con firmware normale, nessun jobhardware attivo.

## Nuovo controllo di avvio e recupero dopo reset

L’utente propone di gestire il riaggancio firmware dopo il transitorio e dichiara di aver preparato le schede unite aUSBspenta prima di alimentarle. Nuovo test sul gatewayB: Hello iniziale senza risposta; anche successivo probeHello/Ping/Hello sulla stessa apertura non riceve risposte, e il controllo remoto non è stato eseguito. Cattura passiva35s senza dati; consoleapp configurataUART0, quindi non dedurne assenza di attività o reset in assoluto. [Revisione del recupero e prove](CAN_RECOVERY_REVIEW_2026-12-19.md). Nessuna nuova scrittura o modificaarchitetturale, ultimo firmwareB fisicamente verificato79ab; disponibilità strumentoUART richiesta per distinguere startup incompleto e problema di sessione.

## Rinvio a favore della CPU

Utente: rinviare recupero/disconnessione e UART alle prove multi-scheda; priorità Core0 su scheda singola. Nessun nuovo test elettrico, collegamento UART o fix recupero eseguito. Prova coppia/cold-start ancora aperta, non qualificata.
