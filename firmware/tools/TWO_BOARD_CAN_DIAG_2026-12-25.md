# Diagnosi CAN della coppia: primo confronto

**La comunicazione non è superata.** La prova localizza il problema al trasferimento dei frame CAN, prima del riconoscimento del peer. Non dimostra ancora una causa esclusivamente hardware e non attribuisce il problema alla VM o a Flow.

L’utente conferma arcobaleno in movimento su entrambe le schede. USB sul gateway con finale 15:24, peer atteso 11:50. Entrambe hanno completato l’avvio; non dedurne che l’interfaccia CAN sia sana.

## Metodo

Attivato sul solo gateway l’osservatore già approvato DEC-CAN-DIAG-20261219 (`SBB_DIAG_CAN_PROFILE=ON`), senza modifiche funzionali. Unica differenza macro rispetto alla versione qualificata; SDK e protezioni invariati, +16 byte statici, nessun task/coda/heap nuovo, massimo quattro record al secondo. Diagnostica BIN `dad7404b647fa44ad6d74bfc45754bb3333c73e3ed383c895bf33e6bb0390059`. Nessuna modifica al peer, a bitrate/soglie/capacità o a programmi e radio.

Finestra host 60.012 secondi, 59 snapshot completi e nessun errore del decoder. I record includono quelli ricevuti durante la preparazione iniziale: primo timestamp 1,094 s, ultimo 62,424 s, intervallo MCU 61,330 s. Le differenze dei contatori si riferiscono a questi estremi, non a una finestra MCU artificiosamente identica al tempo host.

| Osservazione | Valore |
|---|---|
| Invii riusciti | 0, anche nel cumulativo dall’avvio |
| Invii falliti | 2 → 310; differenza 308 |
| Frame validi ricevuti | 0, anche nel cumulativo |
| Categorie di errore rilevate | `bit_error`; nessuna categoria ACK registrata |
| Stati osservati | ACTIVE 56, PASSIVE 1, BUS_OFF 2 |
| Massimo TEC/REC campionato | 176 / 0 |
| Seconda scheda nell’inventario | Mai |

Lo zero del contatore SDK degli errori in molti snapshot non significa bus sano: viene azzerato durante recovery. Anche ACTIVE è solo uno stato campionato dopo recupero; i bit di errore software restano cumulativi dall’avvio. Il massimo `bus_errors` campionato è 7, non un totale monotono del minuto. Non trasformare assenza della categoria ACK in prova di ACK ricevuti.

## Interpretazione e passo necessario

Il controller segnala errori di bit e non completa alcuna trasmissione né riceve frame validi. Prima di indagare tabelle di scoperta, routing o identificazione Flow, distinguere configurazione/driver CAN da transceiver, collegamento, terminazioni e alimentazione. Non sono state acquisite forme d’onda o misure elettriche attuali; le tensioni del 19 dicembre non attestano questa nuova coppia.

Prossimo confronto mirato: stessa scheda USB da sola rispetto alla coppia, dopo separazione dei soli pogo da parte dell’utente. Il peer perderà alimentazione; la USB deve restare sulla stessa scheda. Nessuna seconda prova o richiesta di cambio schema/driver già applicata.

## Ripristino

Reinstallato tramite normale OTA l’esatto BIN qualificato `06263594a7193c3025f2d9b0a61f356eda620d4bf11bad0bfd964ff6d811b685`, conferma SDK ricevuta. Controllo finale di 10 secondi superato: boot 538, zero crash, programma assente, slot FF, 16 righe isolate e radio spente. Nessun debugger usato in questa campagna; porta USB chiusa.

La cache SDK mutabile contiene ancora il binario diagnostico: non caricarla alla cieca. Usare il binario normale congelato o ricostruire dalla preset `v1-candidate`, che lascia la diagnostica OFF. La qualifica originale singola scheda resta 20/20 nel proprio perimetro; questa diagnosi non è una misura CPU/timer.

[Evidenze e hash](evidence/2026-12-25-two-board-can-diag/manifest.json) · [Inventario precedente](TWO_BOARD_INVENTORY_2026-12-25.md).
