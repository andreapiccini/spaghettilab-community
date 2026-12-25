# Comandi hardware CAN e confronto della coppia

## Esito della revisione

Sul ramo `backbone-55x55`, controllati in sola lettura schema e reti dei pad PCB. Gli hash dei quattro file coincidono con quelli della revisione del 19 dicembre. Le modifiche hardware locali preesistenti non sono state alterate né pubblicate. Questa lettura non certifica saldature, componenti effettivamente montati o corrispondenza alla fabbricazione.

**Nessun enable software manca al transceiver:** U2 è SIT1051AQTK/3; S/pin8 è su GND e dispone la modalità normale, non silent. TXD/pin1 va a GPIO39 e RXD/pin4 a GPIO38, coerenti con il firmware. Pin3 è sulla rete 5V e pin5 su VCORE. Nessun pin MCU controlla S o le terminazioni. [Datasheet del componente, pin e modalità](https://datasheet.lcsc.com/datasheet/pdf/49c4e3e83bf6124167bcd1cc80ff1757.pdf?productCode=C5382549).

**Il comando hardware delle terminazioni esiste:** pin5 dei pogo J2/J9 (`TERM_CTRL_IN/OUT`) → Q9/Q10 e D7 → `TERM_GATE_N` → PMOS Q2 → R5/LED del relè U8 → inserimento di R8 da 120Ω fra CAN_P e CAN_N. R4 da 10k tiene il gate di Q2 a 5V quando il transistor di comando non conduce. Questa catena è analogica, senza comandi Flow o GPIO.

| Presenza dei vicini sulla singola scheda | Terminazione prevista |
|---|---|
| Nessun vicino | Inserita |
| Solo precedente o solo successivo | Inserita |
| Precedente e successivo | Disinserita |

Con due sole schede ciascuna è un’estremità: entrambe dovrebbero inserire la propria resistenza da 120Ω. Il parallelo nominale è circa 60Ω, con la resistenza dei relè e dei collegamenti. Non è una misura effettuata. Poiché il relè dipende dall’alimentazione, una misura ohmica a schede spente non dimostra lo stato operativo; non usare un ohmmetro sul circuito alimentato.

C’è una nota testuale obsoleta nel foglio terminazioni: indica pin4 come segnale di controllo. Le connessioni effettive dello schema principale e dei pad PCB sono **pin4=GND, pin5=TERM**. Non modificato il CAD. Non attribuire automaticamente questa annotazione al comportamento della scheda fabbricata.

Il netlist XML esportato da KiCad10 espone le reti nominate ma non tutte le reti interne automaticamente nominate del foglio; per queste ultime sono stati verificati separatamente i pad PCB e la rappresentazione del circuito. Non sono state dichiarate interruzioni soltanto da quell’omissione dell’export.

## Confronto fisico ottenuto

Stessa scheda USB e identico binario diagnostico `dad7404b…`; configurazione CAN a 500kbit/s invariata, nessun programma utente o radio attivati. L’utente ha separato soltanto i pogo lasciando la USB sulla stessa scheda; ogni immagine è stata avviata normalmente tramite OTA prima della misura. Non è un confronto senza reset fra le due immagini.

| Prova | Coppia unita | Gateway da solo |
|---|---|---|
| Finestra host | 60,012s | 20,023s |
| Snapshot completi | 59 | 22 |
| Errori osservati | bit error | soltanto ACK mancante |
| Stati osservati | ACTIVE/PASSIVE/BUS_OFF | soltanto PASSIVE |
| TX riusciti / RX validi | 0 / 0 | 0 / 0 |
| Differenza TX falliti fra estremi | 308 | 115 |

Gli snapshot includono quelli ricevuti nella preparazione; gli intervalli MCU degli estremi sono rispettivamente 61,330s e 22,050s. Non confrontare i totali come se avessero la stessa durata. Da sola l’assenza di ACK è prevista: non dimostra comunicazione riuscita. Il cambiamento da ACK mancante a errori di bit/BUS_OFF quando si aggiunge il peer concentra l’indagine su ciò che cambia con il collegamento: alimentazione condivisa, carico/terminazioni, contatti e interfaccia dell’altra scheda. Non identifica ancora un componente guasto o esclude ogni problema di driver.

## Prossimo riscontro necessario

Misurare il comando reale `TERM_GATE_N`, accessibile a Q2pin1 o R4pad2, rispetto a GND: su una scheda sola e su ciascuna delle due estremità dovrebbe essere basso, attivando Q2. Verificare anche la rete 5V e l’alimentazione del transceiver: il funzionamento dei LED a 3,3V non attesta la sua alimentazione 5V. Se il comando è corretto, verificare LED d’ingresso U8, valore R8 e commutazione effettiva del relè. Nessun ponticello o modifica hardware già autorizzati o eseguiti.

Stato lasciato: gateway 15:24 da solo su USB; peer scollegato dai pogo e non alimentato. Esatto firmware normale `06263594…` ripristinato, conferma SDK e controllo di10s superati, boot540/crash0, nessun programma,16righe isolate,radioOFF eUSBchiusa. La cache SDK mutabile contiene ancora la diagnostica; non caricarla alla cieca. Qualifica singola scheda20/20 invariata; comunicazione della coppia ancora non superata.

[Evidenza coppia](evidence/2026-12-25-two-board-can-diag/manifest.json) · [Evidenza singola](evidence/2026-12-25-two-board-can-solo/manifest.json) · [Controlli schema e pad](evidence/2026-12-25-can-controls/controls-check.json).
