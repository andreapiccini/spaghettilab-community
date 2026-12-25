# Preparazione del collaudo con due Backbone

La [qualifica singola scheda USB/rete](SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md)
è chiusa. Questa è una campagna distinta: non riapre la checklist precedente.

## 1. Allineare il firmware della seconda scheda

1. Lasciare separate le due schede.
2. Scollegare la USB dalla scheda già qualificata e collegare **soltanto la seconda
   scheda al Mac, tramite la sua USB nativa**. Per ora niente pogo o periferiche.
3. Identificare la seconda scheda, conservare la sua identità e verificare il
   firmware. Installare il medesimo candidato qualificato, se non è già presente,
   tramite il normale percorso OTA e conferma SDK. Non dedurre la versione dal
   solo effetto arcobaleno dei LED.

Immagine di riferimento BIN SHA-256:
`06263594a7193c3025f2d9b0a61f356eda620d4bf11bad0bfd964ff6d811b685`.
Il profilo sorgente è `v1-candidate`; nessuna diagnostica provvisoria va confusa
con questa immagine. Non riutilizzare alla cieca una vecchia cache di build.

## 2. Collegare la coppia

1. Scollegare la USB: entrambe le schede devono essere spente.
2. Unire le due Backbone attraverso i **pogo magnetici** previsti dal progetto.
3. Collegare **un solo cavo USB** dal Mac a una delle due schede. Questa sarà il
   gateway verso Flow; l’altra sarà raggiunta tramite CAN.
4. Non collegare la USB anche all’altra scheda e non aggiungere alimentatori,
   adattatori UART, carichi, terminazioni o cavi CAN esterni in questa prima fase.
   L’alimentazione condivisa e le terminazioni alle estremità sono gestite dal
   collegamento previsto e dal circuito della scheda.

## Prima verifica

Leggere l’inventario e verificare che compaiano **due identità distinte**, quindi
provare la lettura dello stato della scheda remota tramite il gateway. Nessun
avvio automatico di programmi utente è richiesto per questa verifica.

Non iniziare con collegamento o distacco a caldo: nelle prove storiche il
ricongiungimento dei pogo ha interrotto la connessione USB. Il funzionamento
della coppia e il comportamento durante quel transitorio sono prove distinte;
la causa elettrica o firmware del vecchio episodio non è stata dimostrata.
Vedere [confronto CAN storico](CAN_TRANSITION_BOARD_2026-12-19.md) e
[revisione del recupero](CAN_RECOVERY_REVIEW_2026-12-19.md).

Registrare identità, immagine di entrambe le schede, gateway scelto, inventario,
eventuali reset e comunicazione remota prima di dichiarare riuscito il collaudo.
