---
tipo: indice
livello: 0
aggiornato: 2026-12-12
tags: [indice, moc, manuale]
---

# Manuale dell'architettura firmware Backbone

> **Stato: architettura completamente definita l'11/12/2026.** Tutte le decisioni sono nel registro in fondo (D1–D95; D78–D95 aggiunte il 12/12 con le scelte di implementazione), con valori iniziali rivedibili. Il backlog completo (106 ticket in 13 epic, 327 punti) è nel [[moc_backlog|capitolo 12]].

Avanti: [[principi_e_decisioni]]

## Come leggere questo manuale

Si legge in ordine, dall'inizio alla fine, come un libro: si parte dall'idea generale e ogni capitolo scende di un passo nel dettaglio, fino a quello che serve per scrivere il codice.

- In testa a ogni pagina **Indietro / Avanti** seguono un solo percorso, lo stesso di questo sommario.
- Ogni capitolo si apre con una pagina che dice **cosa impari** e **perché viene adesso**.
- Un link seguito da **(→ cap. N)** porta più avanti nel manuale: non serve aprirlo subito, verrà spiegato in quel capitolo.
- I valori numerici e le scelte sono nel **registro delle decisioni** in fondo a questa pagina: valori iniziali, rivedibili. Ogni pagina cita il numero della decisione (es. D15).

```mermaid
flowchart LR
    C0["0 · Introduzione"] --> C1["1 · Strati"] --> C2["2 · Funzioni"] --> C3["3 · Funzionalità"] --> C4["4 · Blocchi"]
    C4 --> C5["5 · Flussi"] --> C6["6 · Sequenze"] --> C7["7 · Dati"] --> C8["8 · Interno"]
    C8 --> C9["9 · Meccanismi"] --> C10["10 · Scheda"] --> C11["11 · Implementazione"] --> C12["12 · Backlog"]
```

## Sommario

### Capitolo 0 · Introduzione

*Perché è fatto così e che parole usa.*

- 0.1 · [[principi_e_decisioni|Principi e decisioni]]
- 0.2 · [[glossario|Glossario]]


### Capitolo 1 · [[moc_strati|Strati]]

*Come è diviso il firmware?*

- 1.1 · [[strati_firmware|Strati del firmware]]

### Capitolo 2 · [[moc_funzioni|Funzioni della scheda]]

*Quali sono le grandi aree di cosa fa la scheda?*

- 2.1 · [[funzioni_scheda|Funzioni della scheda]]

### Capitolo 3 · [[moc_funzionalita|Funzionalità]]

*Cosa deve saper fare ogni area?*

- 3.1 · [[funzionalita_blocchi|Funzionalità dei blocchi]]

### Capitolo 4 · [[moc_blocchi|Blocchi software]]

*Quali componenti lo fanno, in che strato, con chi parlano?*

- 4.1 · [[blocchi_software|Blocchi software]]
- 4.2 · [[esempio_temperatura_led|Esempio guidato · Temperatura su A accende un LED su B]]

### Capitolo 5 · [[moc_flussi|Flussi]]

*Come funziona ogni funzionalità vista da fuori?*

- 5.1 · [[flussi_1_righe|Flussi · Righe]]
- 5.2 · [[flussi_2_sicurezza|Flussi · Sicurezza e alimentazione]]
- 5.3 · [[flussi_3_misura|Flussi · Misura e generazione]]
- 5.4 · [[flussi_4_dispositivi|Flussi · Dispositivi]]
- 5.5 · [[flussi_5_esecuzione|Flussi · Esecuzione]]
- 5.6 · [[flussi_6_comunicazione|Flussi · Comunicazione]]
- 5.7 · [[flussi_7_sistema|Flussi · Sistema]]

### Capitolo 6 · [[moc_sequenze|Sequenze]]

*Come dialogano i blocchi, chi chiama chi?*

- 6.1 · [[sequenze_1_righe|Sequenze · Righe]]
- 6.2 · [[sequenze_2_sicurezza|Sequenze · Sicurezza e alimentazione]]
- 6.3 · [[sequenze_3_misura|Sequenze · Misura e generazione]]
- 6.4 · [[sequenze_4_dispositivi|Sequenze · Dispositivi]]
- 6.5 · [[sequenze_5_esecuzione|Sequenze · Esecuzione]]
- 6.6 · [[sequenze_6_comunicazione|Sequenze · Comunicazione]]
- 6.7 · [[sequenze_7_sistema|Sequenze · Sistema]]

### Capitolo 7 · [[moc_dati|Dati]]

*Che forma hanno programmi, messaggi, salvataggi e strutture?*

- 7.1 · [[dati_1_bytecode|Dati · Bytecode]]
- 7.2 · [[dati_2_protocollo_flow|Dati · Protocollo Flow ↔ scheda]]
- 7.3 · [[dati_3_protocollo_can|Dati · Protocollo tra schede (CAN)]]
- 7.4 · [[dati_4_salvataggio|Dati · Salvataggio]]
- 7.5 · [[dati_5_strutture_interne|Dati · Strutture interne]]
- 7.6 · [[dati_6_classi_dispositivo|Dati · Classi di dispositivo]]
- 7.7 · [[dati_7_codifica_bytecode|Dati · Codifica del bytecode]]
- 7.8 · [[dati_8_servizi|Dati · Servizi SYSCALL]]
- 7.9 · [[dati_9_tabelle_sistema|Dati · Tabelle di sistema]]
- 7.10 · [[dati_10_campi_messaggi|Dati · Campi dei messaggi]]

### Capitolo 8 · [[moc_interno|Interno]]

*Come funziona dentro ogni componente?*

- 8.1 · [[interno_1_vm|Interno · VM (interprete)]]
- 8.2 · [[interno_2_scheduler|Interno · Scheduler dei protothread]]
- 8.3 · [[interno_3_bus_interno|Interno · Bus interno]]
- 8.4 · [[interno_4_ponte_can|Interno · Ponte CAN]]
- 8.5 · [[interno_5_canale_flow|Interno · Canale Flow]]
- 8.6 · [[interno_6_supervisore_sicurezza|Interno · Supervisore sicurezza]]
- 8.7 · [[interno_7_caricatore|Interno · Caricatore del programma]]
- 8.8 · [[interno_8_registro_dispositivi|Interno · Registro dispositivi]]
- 8.9 · [[interno_9_gestore_righe|Interno · Gestore righe e LED]]
- 8.10 · [[interno_10_misura_generazione|Interno · Misuratore e generatore]]
- 8.11 · [[interno_11_accesso_io|Interno · Accesso I/O]]
- 8.12 · [[interno_12_scoperta_topologia|Interno · Scoperta e topologia]]
- 8.13 · [[interno_13_alimentazione|Interno · Misura e budget di alimentazione]]
- 8.14 · [[interno_14_salute_diagnostica|Interno · Supervisore salute e diagnostica]]
- 8.15 · [[interno_15_avvio_impostazioni|Interno · Avvio, modalità e impostazioni]]
- 8.16 · [[interno_16_aggiornamento_firmware|Interno · Aggiornamento firmware]]
- 8.17 · [[interno_17_controllo_debug|Interno · Controllo debug]]

### Capitolo 9 · [[moc_meccanismi|Meccanismi]]

*Come funzionano i meccanismi che attraversano più componenti?*


**9.1 · Segnali interni**

- 9.1.1 · [[segnali_1_modello|Modello]]
- 9.1.2 · [[segnali_2_consegna|Pubblicazione, smistamento e notifica]]
- 9.1.3 · [[segnali_3_ponte_can|Ponte CAN]]
- 9.1.4 · [[segnali_4_ponte_flow|Ponte Flow]]
- 9.1.5 · [[segnali_5_esempi|Esempi]]

**9.2 · Scheduler**

- 9.2.1 · [[scheduler_1_modello|Modello]]
- 9.2.2 · [[scheduler_2_giro|Il giro]]
- 9.2.3 · [[scheduler_3_attese|Attese e risvegli]]
- 9.2.4 · [[scheduler_4_esempi|Esempi]]

**9.3 · Registro dispositivi**

- 9.3.1 · [[registro_1_modello|Modello]]
- 9.3.2 · [[registro_2_topologia|Topologia]]
- 9.3.3 · [[registro_3_richieste|Letture e comandi]]
- 9.3.4 · [[registro_4_esempi|Esempi]]

**9.4 · Canale Flow**

- 9.4.1 · [[canale_1_collegamento|Collegamento]]
- 9.4.2 · [[canale_2_messaggi|Messaggi e priorità]]
- 9.4.3 · [[canale_3_esempi|Esempi]]

**9.5 · Caricatore**

- 9.5.1 · [[caricatore_1_ricezione|Ricezione e verifica]]
- 9.5.2 · [[caricatore_2_cambio|Cambio di programma]]
- 9.5.3 · [[caricatore_3_esempi|Esempi]]

**9.6 · Righe e matrice**

- 9.6.1 · [[righe_1_modello|Modello]]
- 9.6.2 · [[righe_2_cambio|Cambio, reti e LED]]
- 9.6.3 · [[righe_3_esempi|Esempi]]

**9.7 · Supervisore di sicurezza**

- 9.7.1 · [[sicurezza_1_modello|Modello]]
- 9.7.2 · [[sicurezza_2_intervento|Intervento e ripartenza]]
- 9.7.3 · [[sicurezza_3_esempi|Esempi]]

**9.8 · Misura e generatore**

- 9.8.1 · [[misura_1_modello|Modello]]
- 9.8.2 · [[misura_2_cattura|Cattura e generazione]]
- 9.8.3 · [[misura_3_esempi|Esempi]]

**9.9 · Avvio e modalità**

- 9.9.1 · [[avvio_1_modalita|Modalità]]
- 9.9.2 · [[avvio_2_sequenza|Sequenza di avvio e impostazioni]]
- 9.9.3 · [[avvio_3_esempi|Esempi]]

**9.10 · Aggiornamento firmware**

- 9.10.1 · [[firmware_1_slot|Slot e regole]]
- 9.10.2 · [[firmware_2_passi|Passi]]
- 9.10.3 · [[firmware_3_esempi|Esempi]]

**9.11 · Log e diagnostica**

- 9.11.1 · [[log_1_log|Log]]
- 9.11.2 · [[log_2_salute|Salute e diagnostica]]
- 9.11.3 · [[log_3_esempi|Esempi]]

**9.12 · Debug**

- 9.12.1 · [[debug_1_modello|Modello]]
- 9.12.2 · [[debug_2_breakpoint|Breakpoint e passi]]
- 9.12.3 · [[debug_3_esempi|Esempi]]

### Capitolo 10 · [[moc_scheda_backbone|Scheda Backbone]]

*Com'è fatta la scheda reale e quali standard adotta?*

- 10.1 · [[mappa_hardware_backbone|Scheda · Mappa hardware Backbone]]
- 10.2 · [[standard_scheda|Scheda · Standard della Backbone]]

### Capitolo 11 · [[moc_implementazione|Implementazione]]

*Cosa serve per scrivere il codice?*

- 11.1 · [[schede_componenti|Implementazione · Schede dei componenti]]
- 11.2 · [[interfacce_blocchi|Implementazione · Interfacce tra blocchi]]
- 11.3 · [[macchine_a_stati|Implementazione · Macchine a stati]]
- 11.4 · [[catalogo_errori|Implementazione · Catalogo errori]]
- 11.5 · [[struttura_progetto|Implementazione · Struttura del progetto]]
- 11.6 · [[scelte_implementazione|Implementazione · Scelte di implementazione]]
- 11.7 · [[contesti_esecuzione|Implementazione · Contesti di esecuzione]]
- 11.8 · [[verifica_e_fatto|Implementazione · Verifica e definizione di fatto]]
- 11.9 · [[backlog_modello|Implementazione · Backlog: modello di ticket]]

### Capitolo 12 · [[moc_backlog|Backlog]]

*In che ordine si scrive il codice e cosa fa ogni ticket?*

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

## Cartelle

- `01_strati/` → [[moc_strati]]
- `02_funzioni/` → [[moc_funzioni]]
- `03_funzionalita/` → [[moc_funzionalita]]
- `04_blocchi/` → [[moc_blocchi]]
- `05_flussi/` → [[moc_flussi]]
- `06_sequenze/` → [[moc_sequenze]]
- `07_dati/` → [[moc_dati]]
- `08_interno/` → [[moc_interno]]
- `09_meccanismi/` → [[moc_meccanismi]]
- `10_scheda_backbone/` → [[moc_scheda_backbone]]
- `11_implementazione/` → [[moc_implementazione]]
- `12_backlog/` → [[moc_backlog]]

## Tracciabilità

| Area | Componenti | Flussi | Sequenze | Interno | Meccanismi |
|------|------------|--------|----------|---------|------------|
| 1 · Righe | Gestore righe, Gestore LED | [[flussi_1_righe]] | [[sequenze_1_righe]] | [[interno_9_gestore_righe]] | [[righe_1_modello]] · [[sicurezza_1_modello]] |
| 2 · Sicurezza e alimentazione | Supervisore sicurezza, Misura e Budget alimentazione | [[flussi_2_sicurezza]] | [[sequenze_2_sicurezza]] | [[interno_6_supervisore_sicurezza]] · [[interno_13_alimentazione]] | [[sicurezza_1_modello]] · [[sicurezza_2_intervento]] |
| 3 · Misura e generazione | Misuratore, Generatore | [[flussi_3_misura]] | [[sequenze_3_misura]] | [[interno_10_misura_generazione]] | [[misura_1_modello]] |
| 4 · Dispositivi | Registro dispositivi, Accesso I/O, Bus interno, driver ([[dati_6_classi_dispositivo\|classi]]) | [[flussi_4_dispositivi]] | [[sequenze_4_dispositivi]] | [[interno_8_registro_dispositivi]] · [[interno_11_accesso_io]] · [[interno_3_bus_interno]] | [[segnali_1_modello]] · [[registro_1_modello]] |
| 5 · Esecuzione | Gestore programmi, Interprete, Scheduler, Controllo debug | [[flussi_5_esecuzione]] | [[sequenze_5_esecuzione]] | [[interno_7_caricatore]] · [[interno_1_vm]] · [[interno_2_scheduler]] · [[interno_17_controllo_debug]] | [[scheduler_1_modello]] · [[caricatore_1_ricezione]] · [[debug_1_modello]] |
| 6 · Comunicazione | Canale Flow, Ponte CAN, Scoperta e topologia | [[flussi_6_comunicazione]] | [[sequenze_6_comunicazione]] | [[interno_5_canale_flow]] · [[interno_4_ponte_can]] · [[interno_12_scoperta_topologia]] | [[segnali_3_ponte_can]] · [[canale_1_collegamento]] · [[registro_2_topologia]] |
| 7 · Sistema | Gestore modalità, Impostazioni, Aggiornamento firmware, Supervisore salute, Diagnostica | [[flussi_7_sistema]] | [[sequenze_7_sistema]] | [[interno_15_avvio_impostazioni]] · [[interno_16_aggiornamento_firmware]] · [[interno_14_salute_diagnostica]] | [[avvio_1_modalita]] · [[firmware_1_slot]] · [[log_1_log]] |

## Registro delle decisioni

Decise l'11/12/2026 come **valori iniziali, rivedibili**. Per cambiarne una: aggiornare la riga qui e le pagine indicate.

| # | Decisione | Valore iniziale | Pagine |
|---|-----------|-----------------|--------|
| D1 | Ciclo di sicurezza e filtro di tempo | ciclo 1 ms, filtro 10 ms; allarme hardware senza filtro | [[interno_6_supervisore_sicurezza]] · [[sicurezza_1_modello]] |
| D2 | Soglie di corrente su VPORT/righe (corrente data al circuito, non al micro) | limite utente predefinito 300 mA, alzabile da Flow fino al limite fisso; avviso all'80% dell'intervento; Alert hardware a 1,3× il limite utente; limite fisso da misurare (R_ISET 3,6 kΩ) | [[interno_6_supervisore_sicurezza]] · [[sicurezza_1_modello]] · [[mappa_hardware_backbone]] |
| D3 | Ripartenze dopo un intervento | al massimo 3 in 60 s, poi serve un comando da Flow | [[sicurezza_2_intervento]] |
| D4 | Chi può chiedere la ripartenza | programma e Flow; oltre il limite solo Flow | [[sicurezza_2_intervento]] |
| D5 | Corrente del generatore verso la matrice (interruttore ~15 mA) | limite nel firmware; nessuna modifica hardware, per non limitare la velocità | [[mappa_hardware_backbone]] |
| D6 | Colonne Y0…Y6 della matrice e lettura CC della USB-C | non usate in v1 | [[righe_1_modello]] · [[mappa_hardware_backbone]] |
| D7 | Chi conosce la corrente totale tra più schede | la scheda collegata a Flow | [[interno_13_alimentazione]] |
| D8 | Assestamento al cambio di modo di una riga | 1 ms, poi verifica | [[righe_1_modello]] · [[interno_9_gestore_righe]] |
| D9 | Limiti di misura e generazione | misura analogica 10 kS/s, digitale 1 MS/s; generatore DC lento + onda quadra fino a 1 MHz | [[misura_1_modello]] · [[misura_2_cattura]] |
| D10 | Istruzioni per turno (N) | 1000 | [[interno_1_vm]] · [[scheduler_1_modello]] |
| D11 | Ordine dello scheduler | solo a giro in v1 | [[interno_2_scheduler]] · [[scheduler_2_giro]] |
| D12 | Avviso sulla durata del giro | 10 ms | [[interno_2_scheduler]] · [[scheduler_2_giro]] |
| D13 | Watchdog | 1 s | [[log_2_salute]] · [[scheduler_2_giro]] · [[interno_14_salute_diagnostica]] |
| D14 | Operazioni in corso insieme per protothread | una | [[scheduler_3_attese]] |
| D15 | Timeout predefiniti delle operazioni | bus 100 ms, impulsi 1 s, misura quanto dichiarato | [[scheduler_3_attese]] · [[interno_11_accesso_io]] |
| D16 | Tempo di prova di un nuovo programma | 5 s | [[interno_7_caricatore]] · [[caricatore_2_cambio]] |
| D17 | Crash di fila prima della modalità sicura | 3 | [[avvio_1_modalita]] · [[caricatore_2_cambio]] |
| D18 | Verifica dei tipi | sia in Flow sia sulla scheda | [[interno_7_caricatore]] · [[caricatore_1_ricezione]] |
| D19 | Breakpoint | controllo a ogni istruzione solo con il debug attivo; fermare un protothread non ferma gli altri | [[interno_17_controllo_debug]] · [[interno_1_vm]] · [[debug_1_modello]] |
| D20 | Debug quando Flow si scollega | si tolgono i breakpoint e il programma riparte | [[canale_1_collegamento]] |
| D21 | Smistatore nel giro | sempre prima dei protothread | [[segnali_2_consegna]] |
| D22 | Durata massima di un'azione di sistema | 100 µs | [[segnali_2_consegna]] |
| D23 | Numero di rete del segnale | assegnato da Flow, 16 bit | [[segnali_1_modello]] |
| D24 | Numeri riservati ai segnali di sistema | 0x0000–0x00FF | [[segnali_1_modello]] |
| D25 | Canale CAN del segnale | assegnato da Flow nella topologia (0–999), uguale su tutte le schede; cambiata il 12/12 (prima: uguale al numero di rete, che non entra nei soggetti Cyphal) | [[segnali_3_ponte_can]] |
| D26 | Anello degli interrupt e code degli iscritti | anello 64, code 8 | [[dati_5_strutture_interne]] · [[segnali_2_consegna]] |
| D27 | Coda piena (predefinito) | si scarta il più vecchio | [[segnali_2_consegna]] |
| D28 | Quando un valore diventa "vecchio" | 3× il periodo atteso, minimo 1 s | [[interno_3_bus_interno]] |
| D29 | Piccolo blocco di byte | massimo 8 B | [[segnali_1_modello]] |
| D30 | Frequenza massima di un segnale su CAN | 100 Hz | [[segnali_3_ponte_can]] |
| D31 | Invio dei valori a Flow | un gruppo ogni 50 ms o ogni 1 KB | [[segnali_4_ponte_flow]] |
| D32 | Segnali osservati insieme da Flow | 64 | [[segnali_4_ponte_flow]] |
| D33 | Più lettori dello stesso sensore remoto | pubblicazione | [[dati_3_protocollo_can]] · [[segnali_3_ponte_can]] |
| D34 | Ritardo massimo sul CAN | 10 ms per la priorità alta | [[segnali_3_ponte_can]] |
| D35 | Ritentativi e scheda sparita | 3 tentativi; scheda sparita dopo 3 s senza presenza | [[dati_3_protocollo_can]] |
| D36 | Timeout dei comandi remoti | 100 ms | [[registro_3_richieste]] |
| D37 | Comandi ai dispositivi | servizio SYSCALL | [[dati_6_classi_dispositivo]] · [[registro_3_richieste]] |
| D38 | Come il driver riceve i comandi | da una sua coda, letta con un'attesa | [[dati_1_bytecode]] |
| D39 | Velocità predefinite dei bus | I2C 400 kHz, SPI 1 MHz, UART 115200 | [[backlog_modello]] |
| D40 | Topologia | messaggio a parte, non nel pacchetto | [[dati_2_protocollo_flow]] · [[registro_2_topologia]] |
| D41 | Topologia al riavvio | salvata, sopravvive al riavvio | [[dati_4_salvataggio]] · [[registro_2_topologia]] |
| D42 | Versione di topologia nella presenza | sì | [[registro_2_topologia]] |
| D43 | Ordine di invio | topologia, poi impostazioni, poi pacchetto | [[dati_2_protocollo_flow]] |
| D44 | Classi della v1 e file condiviso | temperatura, umidità, pressione, distanza, luce, ingresso digitale, PWM/LED, servo; un solo file YAML | [[dati_6_classi_dispositivo]] |
| D45 | Display e audio | fuori dalla v1 | [[dati_1_bytecode]] · [[dati_6_classi_dispositivo]] |
| D46 | Velocità del CAN | 500 kbit/s | [[dati_3_protocollo_can]] |
| D47 | Collegamento con Flow perso | dopo 3 s senza messaggi; Ping ogni 1 s | [[canale_1_collegamento]] |
| D48 | Risposte ricordate per le ripetizioni | 8 | [[canale_2_messaggi]] |
| D49 | Pezzi e coda di uscita verso Flow | pezzi 512 B, coda 4 KB | [[dati_2_protocollo_flow]] · [[canale_2_messaggi]] |
| D50 | Id dei servizi | una famiglia ogni 256 | [[dati_1_bytecode]] |
| D51 | Controllo di integrità | CRC-32 su pacchetti e pezzi, SHA-256 su programma e firmware completi | [[dati_1_bytecode]] · [[interno_16_aggiornamento_firmware]] · [[caricatore_1_ricezione]] · [[firmware_1_slot]] |
| D52 | Firma del firmware | in v1 solo SHA-256; firma Ed25519 in seguito | [[interno_16_aggiornamento_firmware]] · [[firmware_1_slot]] |
| D53 | Slot del firmware e buffer di cattura | due slot uguali; cattura 512 KB | [[dati_4_salvataggio]] · [[dati_5_strutture_interne]] · [[misura_1_modello]] |
| D54 | Linguaggio, build, definizioni | definizioni in YAML; linguaggio e strumenti in D78 | [[struttura_progetto]] · [[scelte_implementazione]] |
| D55 | Wi-Fi e riconoscimento dei componenti | fuori dalla v1 | [[flussi_1_righe]] · [[flussi_6_comunicazione]] |
| D56 | Colori delle righe | libera bianco tenue, guasto arancio lampeggiante, reti con colore comune; personalizzabili in Flow | [[righe_2_cambio]] |
| D57 | Tetto dei LED | regolabile; predefinito 10% di luminosità | [[righe_2_cambio]] |
| D58 | Dimensioni di log e registratore | anello del log 64 KB, registratore 512 KB in memoria esterna, scatola nera ~200 record | [[log_1_log]] |
| D59 | Soglie di memoria e carico | avviso all'80%, errore al 95% | [[log_2_salute]] |
| D60 | Aggiornamento firmware delle altre schede via CAN | previsto in v1: Flow → master via USB → CAN → scheda destinataria, una scheda alla volta, servizi standard Cyphal | [[firmware_2_passi]] · [[firmware_1_slot]] · [[firmware_3_esempi]] · [[dati_3_protocollo_can]] · [[interno_16_aggiornamento_firmware]] · [[sequenze_7_sistema]] · [[standard_scheda]] |
| D61 | Classi di dispositivo | validate; le 19 classi sono il catalogo iniziale (8 in v1) | [[dati_6_classi_dispositivo]] |
| D62 | Firmware e classi | il firmware non conosce le classi: solo segnali, comandi, eventi generici con numero, tipo, unità | [[dati_6_classi_dispositivo]] · [[registro_1_modello]] |
| D63 | Espansione del catalogo | file versionato in Flow, cresce per aggiunta senza nuovo firmware; classe Generico e promozione a classe, con regole di compatibilità | [[dati_6_classi_dispositivo]] |
| D64 | Unità e più classi per driver | SI con eccezioni comode (°C, hPa, %RH, mm, lx); un driver realizza più classi, in Flow un oggetto con più uscite | [[dati_6_classi_dispositivo]] |
| D65 | Interfacce tra blocchi | validate (con aggiornamento via CAN) | [[interfacce_blocchi]] |
| D66 | Funzioni non bloccanti | le operazioni lunghe partono subito e risvegliano il protothread | [[interfacce_blocchi]] · [[scheduler_3_attese]] |
| D67 | Errori | codici numerati restituiti al chiamante; i gravi anche evento sul bus interno e log | [[interfacce_blocchi]] · [[catalogo_errori]] |
| D68 | Strati | ogni strato chiama solo quello sotto; periferica nuova = nuova famiglia HAL | [[interfacce_blocchi]] · [[strati_firmware]] |
| D69 | Catalogo errori | validato; aggiunti FW_TRANSFER_INTERRUPTED (0x0E03) e FW_HARDWARE_MISMATCH (0x0E04) | [[catalogo_errori]] |
| D70 | Gravità degli errori | fissa per codice: informazione, errore, guasto; errore e guasto anche evento e log | [[catalogo_errori]] |
| D71 | Codici dei driver | gruppi 0x80–0xFF, dichiarati nel descrittore del driver | [[catalogo_errori]] · [[dati_6_classi_dispositivo]] |
| D72 | Regole dei meccanismi | validate (S, P, R, K, M, F, G, B e regole delle pagine del cap. 9); regole del registro rinominate R1–R4 | [[moc_meccanismi]] |
| D73 | Modalità Idle | nessun programma caricato: righe libere, LED arcobaleno che scorre come sul sito; all'accensione senza programma salvato; si esce caricando un programma | [[avvio_1_modalita]] · [[avvio_2_sequenza]] · [[macchine_a_stati]] |
| D74 | LED per modalità | sicura rosso pulsante lento su tutte le righe; recupero rosso fisso; aggiornamento blu che avanza; ogni modalità riconoscibile senza PC | [[avvio_1_modalita]] · [[righe_2_cambio]] |
| D75 | Elimina programma | comando `Delete` da Flow: ferma, righe libere, cancella i due slot e i segnali utente, scheda in Idle; un singolo protothread non si elimina (si manda un nuovo pacchetto) | [[caricatore_2_cambio]] · [[dati_2_protocollo_flow]] · [[interfacce_blocchi]] · [[catalogo_errori]] |
| D76 | Wi-Fi e Bluetooth | previsti, implementati più avanti; ora solo famiglia HAL radio; nel Middleware sono canali come USB e CAN (stessi messaggi, ponte, iscrizioni); Flow potrà collegarsi anche così; MQTT e BLE per versioni successive; abbinamento e anti-replay come deciso l'8/12 | [[canale_1_collegamento]] · [[interfacce_blocchi]] · [[standard_scheda]] · [[blocchi_software]] |
| D77 | Nomi nel codice | nomi di file, cartelle, moduli, funzioni, tipi, campi, messaggi e codici errore in inglese; testo del manuale e dei ticket in italiano; corrispondenze nel glossario; per ora tutto in locale | [[glossario#Nomi nel codice]] · [[struttura_progetto]] · [[interfacce_blocchi]] · [[dati_5_strutture_interne]] · [[macchine_a_stati]] |
| D78 | Linguaggio e strumenti (12/12) | C11 per il firmware, Python per gli strumenti, CMake, Unity, GitHub Actions | [[scelte_implementazione]] |
| D79 | Micro, SDK e bootloader (12/12) | ESP32-S3 N4R2, ESP-IDF 5.x solo in `platform/`, bootloader con ritorno automatico | [[scelte_implementazione]] |
| D80 | Librerie (12/12) | nanopb, libcanard v4 + o1heap, CRC/SHA/COBS portabili in `lib/` | [[scelte_implementazione]] |
| D81 | Formati binari (12/12) | little-endian, IEEE-754, ora interna 64 bit in µs | [[scelte_implementazione]] |
| D82 | Partizioni e PSRAM (12/12) | 2 slot firmware da 1,5 MB, 2 slot pacchetto da 128 KB; buffer grandi dei programmi fino a 768 KB | [[scelte_implementazione]] · [[dati_1_bytecode]] |
| D83 | Contesti di esecuzione (12/12) | due gruppi di fiducia: sistema (`safety`, `comm`, `can`, `system`) e utente (`runtime`); su ESP32-S3 sistema = core 0, utente = core 1; su un micro a un core solo priorità | [[contesti_esecuzione]] |
| D84 | Bus I2C interno (12/12) | di proprietà di `safety`; gli altri chiedono in coda | [[contesti_esecuzione]] |
| D85 | Comandi verso i protothread (12/12) | coda `runtime_commands` eseguita a fine turno | [[contesti_esecuzione]] |
| D86 | Codifica del bytecode (12/12) | isa 1.0 come in tabella; pila senza tipi; locali condivisi; pila di ritorno 8 | [[dati_7_codifica_bytecode]] |
| D87 | Driver e dispositivi (12/12) | un capitolo per driver, un protothread per dispositivo | [[dati_7_codifica_bytecode]] |
| D88 | Servizi di api_level 1 (12/12) | tabella completa; famiglia `0x09xx` Dispositivi; errori di programma = trap | [[dati_8_servizi]] |
| D89 | Tabelle di sistema (12/12) | topic, chiavi, sorgenti, messaggi del log, unità, segni di vita | [[dati_9_tabelle_sistema]] |
| D90 | Campi dei messaggi Flow (12/12) | `Frame` con `oneof`; pezzi confermati con `Ack(next_index)` | [[dati_10_campi_messaggi]] |
| D91 | Messaggi CAN (12/12) | tipi standard Cyphal + `spaghetti.*`; evento fino a 8 B su 2 frame | [[dati_10_campi_messaggi]] · [[dati_3_protocollo_can]] |
| D92 | Strutture interne (12/12) | tipi e dimensioni fissi; una coda per iscritto; `RowMode` a 6 valori | [[dati_5_strutture_interne]] |
| D93 | Firme della HAL (12/12) | righe e segnali invece dei pin; avviso di fine in coda; Catena LED; `pause_all` | [[interfacce_blocchi]] |
| D94 | Codice concreto nei ticket (12/12 sera) | ogni ticket ha la tabella "File da creare o modificare" con le firme C esatte; tipi in `hal_types.h` / `sbb_types.h`; contesti come funzioni di giro in `app/entry/contexts.c`; banco di prova sulla scheda (preset `bench`); HAL con `hal_storage_map`, `hal_big_alloc`, `hal_unique_id`, `hal_board_limits`, `hal_safety_alert_arm`, anello degli interrupt | [[struttura_progetto]] · [[interfacce_blocchi]] |
| D95 | Dipendenze tra moduli senza cicli (12/12 sera) | `diagnostics` foglia; `app` registra gestori in `flow_channel`; ganci al posto delle chiamate verso l'alto; VPORT nel Gestore righe; registratore dei segnali nel Misuratore; `operation_id` dato dall'interprete | [[struttura_progetto#Chi usa chi]] |

### Ancora aperti

Nessuno. D78–D95 (12/12) rendono concreta l'implementazione dopo la revisione del backlog: da confermare da Andrea.

Validati: catalogo delle classi (D61), interfacce tra blocchi (D65), catalogo errori (D69), regole dei meccanismi (D72).

**L'architettura è completamente definita (11/12/2026).** Prossimo passo: il backlog, nello stile di [[backlog_modello]].
