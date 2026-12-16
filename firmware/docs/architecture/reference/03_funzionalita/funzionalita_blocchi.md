---
tipo: architettura
livello: 3
area: []
aggiornato: 2026-12-11
tags: [architettura, firmware, funzionalita, funzioni]
---

# 3.1 · Funzionalità dei blocchi

[[00_indice|Indice]] · [[moc_funzionalita|Cap. 3 · Funzionalità]] · Indietro: [[moc_funzionalita]] · Avanti: [[moc_blocchi]]

```mermaid
flowchart LR
    FLOW["Flow"] -- "driver in bytecode" --> INT["Interprete<br/><small>pin · bus · impulsi · tempo</small>"]
    INT --> HAL["HAL"]
    HAL --> IRQ["Evento hardware"]
    IRQ -- "evento + timestamp" --> BUS["Bus pub/sub interno"]
    BUS --> PT["Protothread iscritti<br/><small>una coda ciascuno</small>"]
    BUS -- "iscritti remoti" --> CAN["Altre schede"]
    BUS --> FL2["Flow"]
    SIC["Sicurezza"] -. "reazioni urgenti" .-> HAL

    style INT fill:#d9e7d4,stroke:#8db07a
    style BUS fill:#d9e7d4,stroke:#8db07a
    style HAL fill:#fbe6cf,stroke:#d9a441
    style SIC fill:#f9d9d9,stroke:#c66
```

## 1 · Righe
- Configura la riga: VCC, GND, ingresso, Hi-Z.
- Cambio modo sicuro: prima scollega, poi ricollega.
- Legge la riga, digitale o analogica.
- Blocca le combinazioni vietate.
- LED di stato: colore per modo, lampeggio per errore o attività.
- Riporta stato ed errori a Flow.
- Futuro: riconoscimento del componente.

## 2 · Sicurezza e alimentazione
- Misura continua di tensione e corrente.
- Due livelli di soglia: limite fisso dell'hardware e limite utente da Flow (sotto il fisso). Ognuno con avviso e intervento, filtrato nel tempo per ignorare i picchi brevi.
- Stacca le righe su corto o sovracorrente.
- Riparte solo con un comando esplicito.
- Alimentazione condivisa con un budget tra schede.
- Segnala con LED, evento a Flow e registro degli interventi.
- Funziona anche se il programma utente è bloccato.
- Valori iniziali (11/12): ciclo 1 ms, filtro 10 ms, limite utente 300 mA, avviso all'80%, Alert a 1,3× ([[00_indice#Registro delle decisioni|D1–D2]]).

## 3 · Misura e generazione
- Lettura digitale: livello, fronti, frequenza, impulsi.
- Lettura analogica, singola o continua.
- Cattura di una sequenza di campioni per Flow (oscilloscopio semplice).
- Tensione di riferimento.
- Onda quadra con frequenza e duty.
- Solo su righe configurate correttamente.

## 4 · Dispositivi
**Deciso: metodo unico.** Nel firmware non c'è nessun sensore. Tutti i driver sono bytecode mandati da Flow ed eseguiti dall'interprete.

- Istruzioni dell'interprete:
  - pin: scrive e legge livello e tensione;
  - transazione su bus: manda e riceve byte, uguale per I2C, SPI, UART;
  - sequenza di impulsi: lista livello + durata, eseguita da una periferica hardware (es. RMT), per protocolli a tempi stretti;
  - tempo: attendi, ora.
- Bus a comandi singoli; protocolli a impulsi con la sequenza.
- HAL generica `pulse_send` / `pulse_receive` (pin, buffer, lunghezza, avviso di fine). Il BSP la traduce per la periferica del micro.
- Interrupt: la parte immediata nel firmware pubblica l'evento con timestamp sul bus interno. Ogni iscritto ha la sua coda e il protothread legge quando tocca a lui. Le reazioni urgenti le fa Sicurezza.
- Un solo bus interno per eventi, valori, dati CAN e dati verso Flow. Verso altre schede va solo ciò che ha iscritti remoti, secondo la topologia di Flow.
- Tiene per ogni dispositivo: dove sta (locale o remoto), stato (pronto, non raggiungibile, errore con ritentativi), inserimento e rimozione a caldo, scoperta dei moduli.

## 5 · Esecuzione
- Riceve il programma e lo verifica: lo accetta solo se è integro e compatibile.
- Due slot, attivo e nuovo: scambio senza fermare la scheda, ritorno al precedente se il nuovo fallisce.
- All'accensione avvia l'ultimo programma salvato, anche senza Flow.
- Esegue i protothread a ciclo continuo; ognuno si risveglia per tempo o per evento.
- Cessione del turno: dopo N istruzioni l'interprete interrompe il protothread e lo riprende al giro dopo, così nessuno blocca gli altri.
- Isolamento: un protothread non esce dalle sue risorse; un errore ferma solo lui.
- Controllo da Flow: avvia, ferma, pausa, passo-passo, breakpoint.

## 6 · Comunicazione
- Con Flow via USB-C: riceve programma, driver, topologia e impostazioni; manda dati dal vivo, eventi, log e stato. Lo stesso canale serve per l'aggiornamento firmware.
- Con le altre schede via CAN: fa da ponte tra il bus interno e il CAN. Pubblica i topic con iscritti remoti e ripubblica in locale quelli ricevuti.
- Scopre le schede, ognuna con un identificativo unico, e le segnala a Flow.
- Verifica la topologia: confronta la rete reale con quella di Flow e segnala le differenze (es. scheda mancante).
- Wi-Fi e Bluetooth: previsti, implementati più avanti. Sono canali di comunicazione come USB e CAN: stessi messaggi, stesse regole; anche Flow potrà collegarsi così.
- Stesso formato dei messaggi su tutti i canali: cambia solo il trasporto.

## 7 · Sistema
- Avvio: controlla l'hardware, carica le impostazioni e sceglie la modalità: normale, idle (nessun programma), sicura (dopo crash ripetuti) o recupero. Ogni modalità si riconosce dai LED.
- Impostazioni: salva e ricarica configurazioni, colori, limiti utente e identità. Si cambiano solo con comandi da Flow.
- Aggiornamento firmware via USB da Flow: verifica l'immagine e torna alla versione precedente se la nuova non parte.
- Supervisione: watchdog su ogni parte, controllo di memoria e carico, riavvio pulito.
- Diagnostica: log e scatola nera degli ultimi eventi prima di un crash, letta al riavvio e mandata a Flow.
- Informazioni: versione, identificativo, capacità, tempo di accensione.

## Collegamenti
### Per area
- 1 · Righe: [[flussi_1_righe|flussi]] (→ cap. 5) · [[sequenze_1_righe|sequenze]] (→ cap. 6) · [[interno_9_gestore_righe]] (→ cap. 8)
- 2 · Sicurezza e alimentazione: [[flussi_2_sicurezza|flussi]] (→ cap. 5) · [[sequenze_2_sicurezza|sequenze]] (→ cap. 6) · [[interno_6_supervisore_sicurezza]] (→ cap. 8) · [[interno_13_alimentazione]] (→ cap. 8)
- 3 · Misura e generazione: [[flussi_3_misura|flussi]] (→ cap. 5) · [[sequenze_3_misura|sequenze]] (→ cap. 6) · [[interno_10_misura_generazione]] (→ cap. 8)
- 4 · Dispositivi: [[flussi_4_dispositivi|flussi]] (→ cap. 5) · [[sequenze_4_dispositivi|sequenze]] (→ cap. 6) · [[interno_3_bus_interno]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_11_accesso_io]] (→ cap. 8)
- 5 · Esecuzione: [[flussi_5_esecuzione|flussi]] (→ cap. 5) · [[sequenze_5_esecuzione|sequenze]] (→ cap. 6) · [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_7_caricatore]] (→ cap. 8) · [[interno_17_controllo_debug]] (→ cap. 8)
- 6 · Comunicazione: [[flussi_6_comunicazione|flussi]] (→ cap. 5) · [[sequenze_6_comunicazione|sequenze]] (→ cap. 6) · [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- 7 · Sistema: [[flussi_7_sistema|flussi]] (→ cap. 5) · [[sequenze_7_sistema|sequenze]] (→ cap. 6) · [[interno_14_salute_diagnostica]] (→ cap. 8) · [[interno_15_avvio_impostazioni]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8)
