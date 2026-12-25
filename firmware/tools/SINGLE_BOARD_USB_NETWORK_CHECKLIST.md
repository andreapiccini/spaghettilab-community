# Checklist definitiva — una scheda, USB e rete

**Perimetro fisso: 20 righe. Il timer è l’ultimo punto.**

Questa è l’unica lista operativa di chiusura per questo banco. Le liste precedenti restano cronologia e non aggiungono altri obiettivi. Non cambia i requisiti originari e non equivale alla qualifica elettrica completa o al tag V1.

Riferimento storico, mantenuto per confronto: R19, BIN SHA-256 `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501`. I PASS storici riguardano R19; la tabella corrente distingue nuove evidenze e riuso motivato dei componenti non influenzati.

## Stato

**CHIUSA nel perimetro concordato: 20/20 PASS.** Immagine normale qualificata `06263594a7193c3025f2d9b0a61f356eda620d4bf11bad0bfd964ff6d811b685`, preset `v1-candidate`. Nessun tagV1 o qualifica elettrica/cluster implicita.

| ID | Prova | Stato | Evidenze |
|---|---|---|---|
| SB-01 | Avvio, USB e variante senza matrice | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/guard-final-3/result.json) |
| SB-02 | VM e verifica dei programmi | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/vm/result.json) |
| SB-03 | Sessioni e gestione programmi | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/program-session/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/program-session-cleanup/result.json) |
| SB-04 | Segnali ed eventi | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/events/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/events-overflow-qualified/result.json) |
| SB-05 | Debug e watchpoint | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/debug-retry/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/debug-functional-qualified/result.json) |
| SB-06 | Impostazioni | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/settings/result.json) |
| SB-07 | Recorder | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/recorder/result.json) |
| SB-08 | ADC1 e trasporto dati | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/tcp-protected/result.json) |
| SB-09 | ADC2 con radio | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/adc2-protected/result.json) |
| SB-10 | Cattura digitale lunga e limiti | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/twenty/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/limits/result.json) |
| SB-11 | Trigger e preistoria | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/trigger-level/result.json) |
| SB-12 | Wi-Fi dati | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/tcp-protected/result.json) |
| SB-13 | Bluetooth dati | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/ble-data-now/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/ble-data-now/controller-result.json) |
| SB-14 | Coesistenza radio, riconnessione ed errori | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/wifi-overlap/result.json) |
| SB-15 | OTA normale, rifiuti e LED | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/candidate-install-3/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/ota-negative/result.json) |
| SB-16 | Watchdog, rollback e recupero | PASS | [prova1](evidence/2026-12-25-single-board/v1-bench-console-2026-12-25/trial-verified/result.json); [prova2](evidence/2026-12-25-single-board/v1-bench-console-2026-12-25/trial-restart/result.json); [prova3](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/healthy-recovery/result.json) |
| SB-17 | Spegnimento, autoboot e Delete | PASS | [prova1](evidence/2026-12-25-r19-followup/coldboot-verify.json); [prova2](evidence/2026-12-25-r19-followup/coldboot-delete-verify.json) |
| SB-18 | Stabilità e memoria nel carico concordato | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/hour-complete/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/after-hour-final/result.json) |
| SB-19 | Chiusura delle prove precedenti al timer | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/guard-final-3/result.json) |
| SB-20 | ULTIMO: picco sporadico del timer | PASS | [prova1](evidence/2026-12-25-fixed-checklist/sb20-candidate/timer/result.json); [prova2](evidence/2026-12-25-fixed-checklist/sb20-candidate/timer-flash-writes/result.json); [prova3](evidence/2026-12-25-fixed-checklist/sb20-candidate/screen-decision.json) |

## Ultimo punto: candidato consolidato

Timer: **66.253 attese** in due finestre da 60 secondi, zero anticipi e zero extra oltre 1.000 µs; medie 47,68/47,62 µs, massimi 819/783 µs. La media è circa 6 µs superiore al riferimento, ma il contatore del calcolo concorrente cresce circa del 14%, senza aumento di RAM statica. Non è una percentuale di CPU libera né una garanzia universale sui picchi.

Bluetooth dati: **60,091 secondi**, 45 risposte di stato e tre acquisizioni ADC da 15.000 campioni, con Wi-Fi pronto. Ora continua: **3.607,200 secondi**, 571 acquisizioni (285 ADC e 286 digitali); nessun nuovo intervento Safety, reset o crash. Le prove interrotte per il pairing restano NON PASS.

[Rapporto finale, riuso motivato delle prove non influenzate e limiti](SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md).

## Regole di chiusura

- L’elenco resta di 20 righe: nuove funzioni, perfezionamenti o vecchie note non diventano automaticamente nuove condizioni.
- I PASS restano validi sullo stesso R19. Se cambia il firmware, motivare quali prove sono influenzate e ripetere quelle; non attribuire gli esiti di un’immagine a un’altra.
- Un guasto concreto durante queste prove riapre la riga pertinente. I fallimenti storici restano conservati.
- La checklist è chiusa soltanto con 20 PASS e stato finale verificato. Il criterio del timer non viene allargato per chiudere.
- Le prove temporali esplorative restano di 60 secondi; il consolidamento segue solo dopo una correzione utile. Non avviare altre ottimizzazioni CPU/RAM.

## Fuori da questa campagna, fissato ora

Questi punti restano documentati nei rispettivi requisiti e non sono dichiarati superati. Non vengono aggiunti alla checklist USB/rete:

- Accuratezza elettrica ADC, fronti, PWM/RMT/IRQ, bus esterni e Safety con carichi o guasti: richiedono segnali, periferiche, carichi o strumenti.
- CAN/cluster/OTA remota e matrice U77/CH446: richiedono altre schede o una diversa variante hardware.
- Alimentazione interrotta durante scrittura e slot fisicamente corrotto: campagna invasiva con recupero e intervento fisico dedicati. OTA normale, rifiuto di immagini invalide, rollback e due spegnimenti sono già coperti sopra.
- PRG-01/70 KB in conflitto con il limite implementato, rollover ordinale degli eventi a 2³² e lettura diretta del contatore interno dei persi: decisione di requisito e casi esaustivi distinti da quelli funzionali provati. Restano aperti nei 256 criteri.
- Infallibilità Wi-Fi con qualsiasi access point e raffinamento del codice errore OTA: nessuna garanzia infinita richiesta da questo banco. La checklist comprende dati, riconnessione, recupero e rifiuto effettivo dell’immagine malformata; l’errore Wi-Fi storico resta conservato.
- Flow/MCP, profili risorse, clock a 160 MHz o adattivo e ulteriori ottimizzazioni: backlog successivo.

## Limiti già registrati

- SB-14: le ultime dieci associazioni sono riuscite; questo non attribuisce una causa certa al singolo errore storico e non lo cancella.
- SB-15: l’immagine malformata è stata rifiutata. Un codice errore più specifico è un miglioramento diagnostico, non un mancato rifiuto.
- SB-20 storico: R19 ha mostrato un extra di 1.331 µs su 29.127 attese nella prova con scritture. Le varianti precedenti restano storiche; il candidato combinato successivo chiude esclusivamente i criteri finiti riportati sopra.

[Registro strutturato con gli hash delle evidenze](SINGLE_BOARD_USB_NETWORK_CHECKLIST.json). Nessuna dichiarazione indistinta di chiusura dei 106 ticket o dei 256 criteri.
