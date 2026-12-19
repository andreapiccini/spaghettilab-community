# Revisione schema CAN —19dicembre2026

Sola lettura della copia locale backbone-55x55, con modifichehardware preesistenti non alterate. [Identità dei file](evidence/2026-12-19-can-diagnostic/schematic-source.json). Non assumere che la revisione CAD corrente coincida esattamente con quella fabbricata: la revisione fisica è dichiarata dall’utente, non verificata contro i Gerber. Estratte netlist e assegnazioni padPCB; confronto con datasheet ufficialeSIT1051AQ V1.4 ospitato daLCSC, pp1–2 e10–11. Il controlloERC complessivo non passa e non certifica la scheda; nessuna modifica automatica ai file hardware.

## Percorso principale verificato

| Segnale | Collegamento schema/assegnazione padPCB |
|---|---|
| TX | ESPGPIO39/pad35 → U2pin1TXD; firmwaretx39 |
| RX | U2pin4RXD → ESPGPIO38/pad34; firmwarerx38 |
| Alimentazione CAN | U2pin3 sulla rete5V |
| Livelli logici | U2pin5 sulla reteVCORE3,3V |
| Modalità normale | U2pin8S aGND; nessun enable da impostare via firmware |
| Massa | U2pin2 e padtermico9 aGND nello schema/PCB; datasheet descrive i pinfunzionali1–8 |
| CAN-L | U2pin6 → CAN_N → pogoJ2/J9pin2 |
| CAN-H | U2pin7 → CAN_P → pogoJ2/J9pin3 |
| Alimentazione pogo | J2/J9pin1=5V, pin4=GND; pin5=controllo terminazioniIN/OUT |

Non emerge uno scambioTX/RX o H/L sui pogo usati. Mappa software `CanPins` è tx,rx, inizializzata39,38; il driver usa i campi nominati. L’assenzaU77/CH446 non controlla il chipCAN né il suo pinS nello schema; nessuna matrice da abilitare per avereCAN.

## Difformità e punti da misurare

- **Etichette ausiliarie invertite:** nel simbolo dei connettoriJ24/J25, pin2 è nominatoCAN_H ma collegatoCAN_N/L, pin3 nominatoCAN_L ma collegatoCAN_P/H. La difformità non riguarda i pogoJ2/J9 usati in questa prova e non dimostra la causa del guasto osservato. Non modificato hardware o pinout per correggerla.
- **Margine alimentazione da verificare:** USBVBUS → D6SS54 → rete5V → U2VCC e pogo. La caduta del diodo, cavo, contatti e carico riduce la tensione reale. Il datasheet richiedeVCC4,5–5,5V eVIO2,8–5,5V; soglia protezioneVCC3,7–4,3V. Una tensione sotto4,5V è fuori specifica operativa; non implica automaticamente che la protezione sia già intervenuta. Nella successiva misura manuale l’utente riporta4,894V/4,887V sulla rete5V e3,307V/3,318V suC2 rispettivamente gateway/remota: nessuna sottotensione continua osservata nei punti misurati; transitori e tensione su ogni piedino non verificati. [Registro completo](CAN_BENCH_LOG_2026-12-19.md).
- **Terminazioni attive:** R8=120ohm in serie all’uscita del relayU8GAQY221S fra H/L; ingressoLED tramiteR5=470ohm e PMOSQ2 controllato dal rilevatore di estremità. Il cablaggioIN/OUT è analogico, non richiede un comandoESP. Sono da verificare tensione di comando ed effettiva chiusura del relay sulla scheda assemblata; né vecchi modelli né sola netlist provano che funzioni fisicamente. Una misuraohmica a schede spente non certifica automaticamente60ohm, perché le terminazioni dipendono dall’alimentazione. Non misurare resistenza su circuito alimentato.

Il riscontro dei pad è un controllo dell’assegnazione delle reti, **non una verifica completa di continuità del rame né delle saldature**. Errori di bit e0RX/TXok sulla scheda singola e unita non distinguono da soli alimentazione, assemblaggio, rete fisica o driver/configurazioneGPIO. Nessun componente dichiarato guasto e nessun bypass suggerito sulla sola base dei log.

## Prossime verifiche fisiche

Le quattro tensioni continue sono state riportate dall’utente nel [registro misure](CAN_BENCH_LOG_2026-12-19.md). Proseguire osservando con oscilloscopioTXD, differenzialeH−L eRXD: TXD che cambia senza corrispondente bus indirizza la ricerca verso transceiver/alimentazione; bus corretto senzaRXD verso ricezione/assemblaggio; segnali corretti ai padESP richiedono rivedere configurazione/driver. Confrontare anche comando e chiusura della terminazione. Concordare punti di misura accessibili e mantenere una solaUSB, senza cambiare soglie/driver o logiche per tentativi. Le misure con oscilloscopio e quelle sulle terminazioni non sono ancora state eseguite.

Fonte primaria: [datasheetSIT1051AQ V1.4](https://datasheet.lcsc.com/datasheet/pdf/49c4e3e83bf6124167bcd1cc80ff1757.pdf?productCode=C5382549). [Risultati fisici](CAN_DIAGNOSTIC_BOARD_2026-12-19.md).
