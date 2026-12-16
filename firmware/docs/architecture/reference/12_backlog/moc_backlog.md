---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-14
tags: [backlog, firmware, implementazione, moc]
---

# Capitolo 12 · Backlog

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_modello]] · Avanti: [[backlog_e0_fondamenta]]

## Cosa impari

L'ordine in cui si scrive il firmware e cosa fare in ogni ticket: dove, con quali strutture e funzioni, con quale algoritmo e come si verifica.

## Perché viene adesso

Il ticket non spiega l'architettura: la spiegano i capitoli 1–11. Il ticket dice solo **da dove partire, cosa usare, cosa fare, come si verifica**, con link precisi alle pagine da leggere prima. Il modello è in [[backlog_modello]].

## Come si usa

1. Si prende il primo ticket non fatto nel **percorso** qui sotto, con tutte le dipendenze chiuse.
2. Si leggono le pagine di "Da leggere prima".
3. Si seguono i passi suggeriti; l'accettazione dice quando è finito.
4. Nessun ticket che accende righe sulla scheda si chiude prima di E5 (sicurezza prima dell'hardware).

Nomi di file, funzioni, tipi ed errori sono in inglese (D77); corrispondenze in [[glossario#Nomi nel codice]].

## Epic

| Epic | Milestone: cosa si vede alla fine | Dopo | Ticket | Punti |
|------|-----------------------------------|------|--------|-------|
| [[backlog_e0_fondamenta\|E0 Fondamenta]] | il progetto compila al PC e sulla scheda, i test girano, le tabelle di `definitions/` si generano | — | 7 | 16 |
| [[backlog_e1_hal_bsp\|E1 HAL e BSP di base]] | al PC (`platform/sim`) e sulla scheda: ora in µs, pin, bus, impulsi, USB, CAN, memoria, watchdog, interrupt | E0 | 14 | 47 |
| [[backlog_e2_bus_interno\|E2 Bus interno]] | segnali dichiarati, pubblicati, consegnati agli iscritti; log minimo | E1 | 6 | 16 |
| [[backlog_e3_interprete_scheduler\|E3 Interprete e scheduler]] | un programma di prova gira al PC e sulla scheda: più protothread, attese, cessione, trap | E2 | 12 | 39 |
| [[backlog_e4_canale_caricatore\|E4 Canale Flow e caricatore]] | Flow carica, avvia, ferma ed elimina un programma; la scheda riparte da sola con l'ultimo | E3 | 11 | 33 |
| [[backlog_e5_righe_sicurezza\|E5 Righe, sicurezza, alimentazione, LED]] | righe pilotate sulla scheda, corto staccato, LED per stato e modalità | E1, E2 | 11 | 36 |
| [[backlog_e6_io_dispositivi\|E6 Accesso I/O e dispositivi]] | un sensore I2C letto da un driver in bytecode, valore visto al PC | E3, E4, E5 | 8 | 25 |
| [[backlog_e7_misura_generatore\|E7 Misura e generatore]] | tensione letta, cattura con trigger, riferimento e onda quadra | E5, E6 | 5 | 16 |
| [[backlog_e8_sistema\|E8 Sistema]] | modalità all'avvio, impostazioni, supervisore salute, scatola nera, log a Flow | E4, E5 | 9 | 26 |
| [[backlog_e9_debug\|E9 Debug]] | breakpoint, passo, watchpoint da Flow | E3, E4 | 5 | 12 |
| [[backlog_e10_piu_schede\|E10 Più schede (CAN)]] | temperatura sulla scheda A accende un LED sulla scheda B | E6, E8 | 10 | 29 |
| [[backlog_e11_aggiornamento_firmware\|E11 Aggiornamento firmware]] | aggiornamento via USB e via CAN, con ritorno automatico | E8, E10 | 4 | 16 |
| [[backlog_e12_radio\|E12 Wi-Fi e Bluetooth (futuro)]] | Flow collegato senza cavo, stessi messaggi della USB | E4 | 4 | 16 |
| **Totale** | | | **106** | **327** |

```mermaid
flowchart LR
    E0["E0 · Fondamenta"]
    E1["E1 · HAL e BSP di base"]
    E2["E2 · Bus interno"]
    E3["E3 · Interprete e scheduler"]
    E4["E4 · Canale Flow e caricatore"]
    E5["E5 · Righe, sicurezza, alimentazione, LED"]
    E6["E6 · Accesso I/O e dispositivi"]
    E7["E7 · Misura e generatore"]
    E8["E8 · Sistema"]
    E9["E9 · Debug"]
    E10["E10 · Più schede (CAN)"]
    E11["E11 · Aggiornamento firmware"]
    E12["E12 · Wi-Fi e Bluetooth (futuro)"]
    E0 --> E1
    E1 --> E2
    E2 --> E3
    E3 --> E4
    E1 --> E5
    E2 --> E5
    E3 --> E6
    E4 --> E6
    E5 --> E6
    E5 --> E7
    E6 --> E7
    E4 --> E8
    E5 --> E8
    E3 --> E9
    E4 --> E9
    E6 --> E10
    E8 --> E10
    E8 --> E11
    E10 --> E11
    E4 --> E12
```

## Sezioni, in ordine di lettura

- 12.1 · [[backlog_e0_fondamenta|E0 Fondamenta]]
- 12.2 · [[backlog_e1_hal_bsp|E1 HAL e BSP di base]]
- 12.3 · [[backlog_e2_bus_interno|E2 Bus interno]]
- 12.4 · [[backlog_e3_interprete_scheduler|E3 Interprete e scheduler]]
- 12.5 · [[backlog_e4_canale_caricatore|E4 Canale Flow e caricatore]]
- 12.6 · [[backlog_e5_righe_sicurezza|E5 Righe, sicurezza, alimentazione, LED]]
- 12.7 · [[backlog_e6_io_dispositivi|E6 Accesso I/O e dispositivi]]
- 12.8 · [[backlog_e7_misura_generatore|E7 Misura e generatore]]
- 12.9 · [[backlog_e8_sistema|E8 Sistema]]
- 12.10 · [[backlog_e9_debug|E9 Debug]]
- 12.11 · [[backlog_e10_piu_schede|E10 Più schede (CAN)]]
- 12.12 · [[backlog_e11_aggiornamento_firmware|E11 Aggiornamento firmware]]
- 12.13 · [[backlog_e12_radio|E12 Wi-Fi e Bluetooth (futuro)]]

## Percorso

L'ordine consigliato: ogni ticket viene dopo tutte le sue dipendenze.

| # | Ticket | Epic | Stima |
|---|--------|------|-------|
| 1 | [[backlog_e0_fondamenta#FND-01 · Creare le cartelle e i moduli vuoti\|FND-01]] · Creare le cartelle e i moduli vuoti | E0 | 2 |
| 2 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] · Configurare la build al PC e per la scheda | E0 | 3 |
| 3 | [[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio\|FND-05]] · Stampare la versione dal tag git all'avvio | E0 | 1 |
| 4 | [[backlog_e0_fondamenta#FND-06 · Bloccare gli include dell'SDK sopra la HAL\|FND-06]] · Bloccare gli include dell'SDK sopra la HAL | E0 | 1 |
| 5 | [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] · Preparare il banco di prova sulla scheda | E0 | 2 |
| 6 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · Generare le definizioni condivise con Flow | E0 | 5 |
| 7 | [[backlog_e0_fondamenta#FND-03 · Far girare build e test a ogni modifica\|FND-03]] · Far girare build e test a ogni modifica | E0 | 2 |
| 8 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · Scrivere le interfacce della HAL | E1 | 3 |
| 9 | [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · Realizzare la piattaforma simulata al PC | E1 | 3 |
| 10 | [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] · Realizzare tempo, watchdog e riavvio sul micro | E1 | 3 |
| 11 | [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] · Avviare i contesti all'accensione | E1 | 3 |
| 12 | [[backlog_e1_hal_bsp#HAL-08 · Realizzare la comunicazione USB\|HAL-08]] · Realizzare la comunicazione USB | E1 | 3 |
| 13 | [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · Realizzare la memoria persistente e gli slot | E1 | 5 |
| 14 | [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · Scrivere le tabelle del BSP Backbone | E1 | 3 |
| 15 | [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] · Realizzare pin e analogico | E1 | 3 |
| 16 | [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · Realizzare il bus I2C, SPI e UART senza bloccare | E1 | 5 |
| 17 | [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · Realizzare l'invio e la ricezione di impulsi | E1 | 5 |
| 18 | [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] · Realizzare PWM e cattura dei fronti | E1 | 3 |
| 19 | [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · Realizzare la comunicazione CAN | E1 | 3 |
| 20 | [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · Registrare gli interrupt con la parte immediata | E1 | 3 |
| 21 | [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] · Realizzare la catena di LED | E1 | 2 |
| 22 | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · Scrivere il log minimo | E2 | 3 |
| 23 | [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · Dichiarare e pubblicare un valore | E2 | 3 |
| 24 | [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] · Consegnare gli eventi con le code degli iscritti | E2 | 3 |
| 25 | [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]] · Applicare i filtri per iscritto | E2 | 2 |
| 26 | [[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt\|BUS-04]] · Smistare gli eventi degli interrupt | E2 | 3 |
| 27 | [[backlog_e2_bus_interno#BUS-05 · Calcolare la qualità dei valori\|BUS-05]] · Calcolare la qualità dei valori | E2 | 2 |
| 28 | [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] · Scrivere l'assembler dei pacchetti di prova | E3 | 3 |
| 29 | [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · Preparare contesto e codice del protothread | E3 | 3 |
| 30 | [[backlog_e3_interprete_scheduler#VM-02 · Eseguire le istruzioni locali\|VM-02]] · Eseguire le istruzioni locali | E3 | 5 |
| 31 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · Eseguire un turno | E3 | 5 |
| 32 | [[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni\|VM-04]] · Eseguire salti, chiamate e ritorni | E3 | 3 |
| 33 | [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] · Chiamare i servizi con SYSCALL | E3 | 5 |
| 34 | [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] · Gestire le trap | E3 | 2 |
| 35 | [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] · Fare il giro dello scheduler | E3 | 3 |
| 36 | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] · Risvegliare per tempo e per topic | E3 | 3 |
| 37 | [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]] · Aspettare un'operazione con timeout | E3 | 2 |
| 38 | [[backlog_e3_interprete_scheduler#SCH-04 · Eseguire avvia, ferma, pausa e misurare il giro\|SCH-04]] · Eseguire avvia, ferma, pausa e misurare il giro | E3 | 2 |
| 39 | [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] · Preparare i programmi di prova e il gemello | E3 | 3 |
| 40 | [[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS\|COM-01]] · Codificare i messaggi con Protocol Buffers e COBS | E4 | 3 |
| 41 | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] · Ricevere e smistare i messaggi di Flow | E4 | 3 |
| 42 | [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] · Inviare risposte e notifiche con priorità | E4 | 2 |
| 43 | [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] · Ricomporre i messaggi grandi e ricordare le risposte | E4 | 3 |
| 44 | [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] · Gestire collegamento e scollegamento di Flow | E4 | 2 |
| 45 | [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow\|COM-06]] · Collegare il bus interno a Flow | E4 | 3 |
| 46 | [[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo\|PRG-01]] · Ricevere un pacchetto nello slot nuovo | E4 | 3 |
| 47 | [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]] · Verificare il pacchetto | E4 | 5 |
| 48 | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] · Scambiare programma, provarlo e tornare indietro | E4 | 5 |
| 49 | [[backlog_e4_canale_caricatore#PRG-04 · Eliminare il programma e andare in Idle\|PRG-04]] · Eliminare il programma e andare in Idle | E4 | 2 |
| 50 | [[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]] · Riavviare l'ultimo programma all'accensione | E4 | 2 |
| 51 | [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] · Misurare tensione e corrente ogni millisecondo | E5 | 3 |
| 52 | [[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza\|SAF-01]] · Valutare le soglie nel ciclo di sicurezza | E5 | 5 |
| 53 | [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] · Permettere o vietare un cambio di riga | E5 | 3 |
| 54 | [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] · Pilotare i gate delle righe in modo sicuro | E5 | 3 |
| 55 | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · Cambiare il modo di una riga | E5 | 5 |
| 56 | [[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice\|ROW-03]] · Gestire reti di righe e matrice | E5 | 3 |
| 57 | [[backlog_e5_righe_sicurezza#ROW-04 · Scegliere e abilitare VPORT\|ROW-04]] · Scegliere e abilitare VPORT | E5 | 2 |
| 58 | [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] · Colorare i LED delle righe | E5 | 3 |
| 59 | [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] · Intervenire su corto e sovracorrente | E5 | 5 |
| 60 | [[backlog_e5_righe_sicurezza#SAF-04 · Ripartire dopo un intervento e impostare il limite utente\|SAF-04]] · Ripartire dopo un intervento e impostare il limite utente | E5 | 2 |
| 61 | [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED\|LED-02]] · Mostrare la modalità con i LED | E5 | 2 |
| 62 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · Controllare risorse e righe prima di ogni accesso | E6 | 2 |
| 63 | [[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni\|IO-02]] · Leggere e scrivere pin e tensioni | E6 | 2 |
| 64 | [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] · Fare una transazione su bus | E6 | 5 |
| 65 | [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi\|IO-04]] · Inviare e ricevere sequenze di impulsi | E6 | 3 |
| 66 | [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] · Costruire il registro dei dispositivi locali | E6 | 3 |
| 67 | [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] · Mandare comandi ai dispositivi | E6 | 3 |
| 68 | [[backlog_e6_io_dispositivi#DEV-03 · Gestire stato e ritentativi dei dispositivi\|DEV-03]] · Gestire stato e ritentativi dei dispositivi | E6 | 2 |
| 69 | [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] · Far girare il primo driver I2C in bytecode | E6 | 5 |
| 70 | [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] · Misurare livello e tensione su una riga | E7 | 3 |
| 71 | [[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza\|MEAS-02]] · Misurare in continuo, fronti e frequenza | E7 | 3 |
| 72 | [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]] · Catturare con trigger e mandare a Flow | E7 | 5 |
| 73 | [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] · Generare una tensione di riferimento | E7 | 3 |
| 74 | [[backlog_e7_misura_generatore#GEN-02 · Generare un'onda quadra\|GEN-02]] · Generare un'onda quadra | E7 | 2 |
| 75 | [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] · Leggere e scrivere le impostazioni | E8 | 3 |
| 76 | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · Scegliere la modalità all'avvio | E8 | 5 |
| 77 | [[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio\|SYS-02]] · Controllare l'hardware all'avvio | E8 | 3 |
| 78 | [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] · Sorvegliare le parti e fare un riavvio pulito | E8 | 3 |
| 79 | [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti\|SYS-03]] · Entrare in modalità sicura dopo crash ripetuti | E8 | 2 |
| 80 | [[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]] · Controllare memoria e carico | E8 | 2 |
| 81 | [[backlog_e8_sistema#LOG-02 · Tenere la scatola nera\|LOG-02]] · Tenere la scatola nera | E8 | 3 |
| 82 | [[backlog_e8_sistema#LOG-03 · Mandare i log a Flow e scegliere i livelli\|LOG-03]] · Mandare i log a Flow e scegliere i livelli | E8 | 2 |
| 83 | [[backlog_e8_sistema#LOG-04 · Registrare i segnali\|LOG-04]] · Registrare i segnali | E8 | 3 |
| 84 | [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] · Mettere e togliere breakpoint | E9 | 3 |
| 85 | [[backlog_e9_debug#DBG-02 · Valutare condizione, conteggio e solo-log\|DBG-02]] · Valutare condizione, conteggio e solo-log | E9 | 3 |
| 86 | [[backlog_e9_debug#DBG-03 · Fare passo, continua e pausa\|DBG-03]] · Fare passo, continua e pausa | E9 | 3 |
| 87 | [[backlog_e9_debug#DBG-04 · Usare i watchpoint\|DBG-04]] · Usare i watchpoint | E9 | 2 |
| 88 | [[backlog_e9_debug#DBG-05 · Pulire il debug quando Flow si scollega\|DBG-05]] · Pulire il debug quando Flow si scollega | E9 | 1 |
| 89 | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · Avviare Cyphal con identità e presenza | E10 | 5 |
| 90 | [[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN\|CAN-02]] · Pubblicare i segnali su CAN | E10 | 3 |
| 91 | [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]] · Ricevere i segnali da altre schede | E10 | 3 |
| 92 | [[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede\|TOP-01]] · Tenere l'elenco delle schede | E10 | 2 |
| 93 | [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] · Applicare e salvare la topologia | E10 | 3 |
| 94 | [[backlog_e10_piu_schede#TOP-03 · Confrontare topologia e rete reale\|TOP-03]] · Confrontare topologia e rete reale | E10 | 2 |
| 95 | [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] · Usare dispositivi su altre schede | E10 | 3 |
| 96 | [[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda\|CAN-04]] · Inoltrare i messaggi di Flow a un'altra scheda | E10 | 3 |
| 97 | [[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede\|PWR-02]] · Dividere la corrente tra più schede | E10 | 3 |
| 98 | [[backlog_e10_piu_schede#CAN-05 · Provare l'esempio temperatura su A, LED su B\|CAN-05]] · Provare l'esempio temperatura su A, LED su B | E10 | 2 |
| 99 | [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] · Ricevere il firmware via USB | E11 | 5 |
| 100 | [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] · Confermare o tornare indietro al primo avvio | E11 | 3 |
| 101 | [[backlog_e11_aggiornamento_firmware#FW-03 · Aggiornare un'altra scheda dal master\|FW-03]] · Aggiornare un'altra scheda dal master | E11 | 3 |
| 102 | [[backlog_e11_aggiornamento_firmware#FW-04 · Aggiornarsi via CAN dalla scheda destinataria\|FW-04]] · Aggiornarsi via CAN dalla scheda destinataria | E11 | 5 |
| 103 | [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] · Studiare la HAL radio | E12 | 3 |
| 104 | [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]] · Collegare Flow via Wi-Fi | E12 | 5 |
| 105 | [[backlog_e12_radio#RAD-03 · Collegare Flow via Bluetooth\|RAD-03]] · Collegare Flow via Bluetooth | E12 | 5 |
| 106 | [[backlog_e12_radio#RAD-04 · Abbinare i dispositivi e bloccare i messaggi ripetuti\|RAD-04]] · Abbinare i dispositivi e bloccare i messaggi ripetuti | E12 | 3 |

## Esportazione per GitHub

Tutto resta in locale (D77). La cartella `BACKLOG_GITHUB` accanto al vault contiene una issue in Markdown per ticket, le etichette, le milestone e uno script che le crea quando si deciderà di farlo. Dettagli in [[backlog_modello#Da qui a GitHub]].

## Dopo questo capitolo

Fine del manuale. Si torna qui a ogni ticket nuovo.


## Avanzamento software · 14 dicembre 2026

Checkpoint FW-03/04 (#101–102): 102/106 ticket implementati a livello software.
Aggiornamento master/destinataria CAN, conferma remota del boot e piano con master
ultimo verificati con tre processi firmware e fault di rete/immagine/boot.
Prossimo RAD-01 (#103), poi RAD-02..04. Restano obbligatori gli audit complessivi
riportati in IMPLEMENTATION_STATUS.md (incluso il test nativo CAN/corrente rosso)
e tutte le prove hardware alla fine. Il contatore non certifica accettazione
fisica né completamento dell'obiettivo complessivo.
