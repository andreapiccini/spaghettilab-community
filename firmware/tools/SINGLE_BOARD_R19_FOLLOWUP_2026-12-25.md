# Singola scheda R19 — collaudi aggiuntivi del 25 dicembre

Questa campagna aggiorna [ripresa](RESUME_2026-12-25.md) e [residui](SINGLE_BOARD_REMAINING_2026-12-25.md), conservando gli esiti precedenti. Firmware invariato: BIN SHA-256 `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501`, preset `v1-candidate`, sola scheda USB e rete. Nessun JTAG nella campagna, nessuna modifica a soglie, capacità, codice o eFuse.

## Esiti

| Prova reale | Risultato |
| --- | --- |
| [GATT con Wi-Fi e ADC](evidence/2026-12-25-r19-followup/ble-data.json) | PASS: connessione autenticata, 60,061 s, 46 risposte Status e tre catture da 15.000 campioni sulla stessa riga. Supera il blocco del Mac della campagna precedente. |
| [Wi-Fi con BLE pronto e digitale armato](evidence/2026-12-25-r19-followup/wifi-overlap.json) | PASS: dieci nuove associazioni su dieci; nessun errore nelle acquisizioni. Il precedente errore Wi-Fi non viene cancellato né spiegato da questo risultato. |
| [Debug](evidence/2026-12-25-r19-followup/debug-functional-qualified.json) | Otto casi PASS: condizione e terzo passaggio, snapshot stabile, altro protothread indipendente, step, log senza pausa, due richieste invalide rifiutate, watchpoint VM 29→31 con cattura correlata di 10.000 campioni digitali a 1 MHz. Nessuna attestazione di accuratezza elettrica dell'ingresso statico. |
| [Sessioni/programmi](evidence/2026-12-25-r19-followup/program-session.json) | Otto casi PASS: caricamento parziale senza fermare il programma, annullamento su nuova sessione, pagine debug obsolete rifiutate, ripresa dalla pausa, rollback dopo trap e riconnessione a programma fermo senza Start. [Pulizia separata](evidence/2026-12-25-r19-followup/program-session-cleanup.json) PASS. |
| [VM-07 originale](evidence/2026-12-25-r19-followup/vm07-qualified.json) | PASS: 101 pubblicazioni nei dieci secondi, sequenza continua, massimo errore assoluto di fase software 365 µs, entro ±1 ms nel caso provato. |
| [Programma e impostazione dopo spegnimento](evidence/2026-12-25-r19-followup/coldboot-verify.json) | PASS: avvio 510→511, stesso artefatto/slot, contatore attivo senza Start inviato dal banco, impostazione conservata, nessun crash nuovo. Il nome originale è stato ripristinato e il programma di prova cancellato. |
| [Delete dopo secondo spegnimento](evidence/2026-12-25-r19-followup/coldboot-delete-verify.json) | PASS: avvio 512, slot FF, programma assente, nome originale conservato, archivio invariato, crash 0. I due spegnimenti sono stati eseguiti dall'utente. Il primo verifica l'autoboot, non una riconnessione che ordina Start. |
| [Overflow eventi VM](evidence/2026-12-25-r19-followup/events-overflow-qualified.json) | PASS per ordine/scarto/timeout: dopo il primo evento, nove pubblicazioni nella coda da otto conservano 3…10, poi IO_TIMEOUT. Non misura direttamente il contatore interno dei persi o il wrap ordinale 2^32: BUS-02 non è chiuso indistintamente. |

## Timer: beneficio medio e limite ancora aperto

| Prova 60 s con due radio pronte e lavoro VM concorrente | Attese | Extra medio | Extra massimo | Extra oltre 1 ms |
| --- | ---: | ---: | ---: | ---: |
| [Controllo](evidence/2026-12-25-r19-followup/timer-control.json) | 29.121 | 40,530 µs | 768 µs | 0 |
| [Tre scritture ordinarie del nome](evidence/2026-12-25-r19-followup/timer-flash-writes.json) | 29.127 | 40,938 µs | 1.331 µs | 1 |

Nessun anticipo. Il massimo della seconda prova corrisponde a 2,331 ms totali per un'attesa richiesta di 1 ms. È esterno agli intervalli delle tre richieste di scrittura: non prova che quelle scritture lo abbiano causato. Non è stato riprodotto il precedente picco di circa 20,7 ms né forzata una garbage collection. Il criterio stretto sui picchi resta NON SUPERATO universalmente; nessuna soglia allargata. Per attribuirlo servono sonde mirate e un piano approvato prima di cambiare architettura o sincronizzazione.

## Evidenze e limiti

[Manifest](evidence/2026-12-25-r19-followup/MANIFEST.json): undici risultati con campi selezionati, hash degli originali e delle copie. Originali e harness sono conservati localmente in `work/v1-gatt-final-r19-2026-12-25`. Le copie escludono credenziali e nome originale.

[Primi tentativi](evidence/2026-12-25-r19-followup/harness-first-attempts.json) conservati: unità assembler errata, breakpoint registrato dopo il trial di cinque secondi, asserzione su WAITING transitorio, Stop ripetuto e fixture eventi oltre i sedici locali. Le correzioni del banco non sono modifiche del firmware. Il verificatore ha correttamente rifiutato il fixture con registri locali fuori limite.

[Stato finale](evidence/2026-12-25-r19-followup/usb-closed.json): boot 512, crash 0, Idle, nessun programma, sedici righe libere/isolate, radio spente; owner USB chiuso. Nessun nuovo push, tag o release. La matrice originale di 106 ticket / 256 criteri rimane invariata.

Restano separati: attribuzione dei picchi timer; errore Wi-Fi storico non spiegato; decisioni PRG-01/70 KB e diagnostica OTA invalida; casi interni non osservabili dal protocollo senza sonde dedicate; power loss durante scrittura/slot corrotto non eseguiti. Per accuratezza ADC/fronti/PWM/bus/sicurezza elettrica servono collegamenti o strumenti; cluster e matrice richiedono altro hardware. Non ripetere una nuova ora sana per sostituire queste prove mancanti.
