# Prima verifica della coppia CAN

**Esito: scheda remota non rilevata; comunicazione CAN non superata.** La qualifica USB/rete della singola scheda resta chiusa: questa è la campagna distinta con due schede.

L’utente dichiara pogo uniti e una sola USB. Il dispositivo USB effettivamente rilevato è la scheda con finale 15:24 (gateway, nodo 44), non quella con finale 11:50 aggiornata nella fase precedente. Entrambe sono note e hanno lo stesso firmware qualificato: questo scambio di ruolo non è, da solo, un errore. Non è stato richiesto di spostare il cavo per correggere il nome del ruolo.

Il gateway risponde a Hello, Status, lettura righe e impostazioni. Boot 536, zero crash, programma assente e 16 righe libere/isolate. In 15 inventari distribuiti sulla finestra di 30 secondi compare soltanto il gateway; l’identità della scheda remota non è stata ottenuta e nessuna lettura del suo stato è dichiarata riuscita. Il controllo finale di sola lettura del gateway conferma lo stesso boot e stato Idle.

Sono presenti log 0x0C02 (`CAN_QUEUE_FULL`). Nel punto di emissione osservato, `can_bridge_round`, arg1 indica frame persi/scaduti e arg2 tentativi falliti: i record riportano arg1=0 e arg2=1/2. Il nome del codice non dimostra da solo una coda piena come causa primaria, una mancata alimentazione, un guasto del transceiver o una terminazione errata. I record iniziali possono essere riproposti dalle sessioni: non contarli come eventi unici senza correlazione.

Nessun aggiornamento firmware, reset, attivazione radio, scrittura impostazioni o Start di programmi richiesto durante questa prova. Nessun accesso debugger; USB liberata al termine.

Prossima osservazione richiesta: verificare se entrambe le schede hanno l’effetto arcobaleno in movimento. Per ora mantenere i collegamenti invariati. Serve a distinguere una scheda non alimentata/avviata dal problema di comunicazione; non è una prova CAN positiva. Eventuali altre misure verranno scelte dai dati, senza dichiarare già identificata la causa.

[Evidenze e hash](evidence/2026-12-25-two-board-inventory/manifest.json) · [Allineamento della seconda scheda](SECOND_BOARD_ALIGNMENT_2026-12-25.md).
