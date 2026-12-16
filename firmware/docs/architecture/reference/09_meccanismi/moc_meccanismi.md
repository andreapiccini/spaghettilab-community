---
tipo: moc
livello: 9
aggiornato: 2026-12-11
tags: [moc, capitolo]
---

# Capitolo 9 · Meccanismi

[[00_indice|Indice]] · Indietro: [[interno_17_controllo_debug]] · Avanti: [[segnali_1_modello]]

**Domanda del capitolo:** Come funzionano i meccanismi che attraversano più componenti?

> **Regole validate da Andrea l'11/12/2026 (D72).**

## Cosa impari

I dodici meccanismi che tengono insieme i componenti, con metodo e diagrammi (niente codice): modello, regole, stati, casi limite ed esempi.

## Perché viene adesso

Il capitolo 8 guarda un componente alla volta; qui si segue un meccanismo attraverso tutti i componenti che tocca. È l'ultimo passo di progetto prima della scheda reale e del codice.

## Sezioni, in ordine di lettura

### 9.1 · Segnali interni

Il meccanismo che usano tutti gli altri: chi genera un segnale, come si consegna, come passa tra schede e verso Flow.

- 9.1.1 · [[segnali_1_modello|Segnali interni · Modello]]
- 9.1.2 · [[segnali_2_consegna|Segnali interni · Pubblicazione, smistamento e notifica]]
- 9.1.3 · [[segnali_3_ponte_can|Segnali interni · Ponte CAN]]
- 9.1.4 · [[segnali_4_ponte_flow|Segnali interni · Ponte Flow]]
- 9.1.5 · [[segnali_5_esempi|Segnali interni · Esempi]]

### 9.2 · Scheduler e risvegli

Come i protothread si dividono la VM, come aspettano senza bloccare, come vengono risvegliati dai segnali.

- 9.2.1 · [[scheduler_1_modello|Scheduler · Modello]]
- 9.2.2 · [[scheduler_2_giro|Scheduler · Il giro]]
- 9.2.3 · [[scheduler_3_attese|Scheduler · Attese e risvegli]]
- 9.2.4 · [[scheduler_4_esempi|Scheduler · Esempi]]

### 9.3 · Registro dispositivi e topologia

Come il programma usa un dispositivo senza sapere su quale scheda sta.

- 9.3.1 · [[registro_1_modello|Registro dispositivi · Modello]]
- 9.3.2 · [[registro_2_topologia|Registro dispositivi · Topologia]]
- 9.3.3 · [[registro_3_richieste|Registro dispositivi · Letture e comandi]]
- 9.3.4 · [[registro_4_esempi|Registro dispositivi · Esempi]]

### 9.4 · Canale Flow

Come Flow e la scheda si parlano: collegamento, messaggi, priorità.

- 9.4.1 · [[canale_1_collegamento|Canale Flow · Collegamento]]
- 9.4.2 · [[canale_2_messaggi|Canale Flow · Messaggi e priorità]]
- 9.4.3 · [[canale_3_esempi|Canale Flow · Esempi]]

### 9.5 · Caricatore e cambio di programma

Come arriva un nuovo programma e come si cambia senza rischi.

- 9.5.1 · [[caricatore_1_ricezione|Caricatore · Ricezione e verifica]]
- 9.5.2 · [[caricatore_2_cambio|Caricatore · Cambio di programma]]
- 9.5.3 · [[caricatore_3_esempi|Caricatore · Esempi]]

### 9.6 · Righe e matrice

Cosa può fare una riga, come si cambia modo senza corti, come si formano le reti con la matrice.

- 9.6.1 · [[righe_1_modello|Righe e matrice · Modello]]
- 9.6.2 · [[righe_2_cambio|Righe e matrice · Cambio, reti e LED]]
- 9.6.3 · [[righe_3_esempi|Righe e matrice · Esempi]]

### 9.7 · Supervisore di sicurezza

Come la scheda si protegge qualunque cosa faccia il programma.

- 9.7.1 · [[sicurezza_1_modello|Supervisore di sicurezza · Modello]]
- 9.7.2 · [[sicurezza_2_intervento|Supervisore di sicurezza · Intervento e ripartenza]]
- 9.7.3 · [[sicurezza_3_esempi|Supervisore di sicurezza · Esempi]]

### 9.8 · Misura e generatore

Cosa si può misurare e generare, come si condividono le risorse, come funziona la cattura.

- 9.8.1 · [[misura_1_modello|Misura e generatore · Modello]]
- 9.8.2 · [[misura_2_cattura|Misura e generatore · Cattura e generazione]]
- 9.8.3 · [[misura_3_esempi|Misura e generatore · Esempi]]

### 9.9 · Avvio e modalità

In che modalità è la scheda, cosa parte all'accensione e in che ordine, come si gestiscono le impostazioni.

- 9.9.1 · [[avvio_1_modalita|Avvio e modalità · Modalità]]
- 9.9.2 · [[avvio_2_sequenza|Avvio e modalità · Sequenza di avvio e impostazioni]]
- 9.9.3 · [[avvio_3_esempi|Avvio e modalità · Esempi]]

### 9.10 · Aggiornamento firmware

Come si cambia il firmware via USB senza mai restare con una scheda che non parte.

- 9.10.1 · [[firmware_1_slot|Aggiornamento firmware · Slot e regole]]
- 9.10.2 · [[firmware_2_passi|Aggiornamento firmware · Passi]]
- 9.10.3 · [[firmware_3_esempi|Aggiornamento firmware · Esempi]]

### 9.11 · Log e diagnostica

Come la scheda racconta cosa è successo, anche dopo un crash, e come controlla la propria salute.

- 9.11.1 · [[log_1_log|Log e diagnostica · Log]]
- 9.11.2 · [[log_2_salute|Log e diagnostica · Salute e diagnostica]]
- 9.11.3 · [[log_3_esempi|Log e diagnostica · Esempi]]

### 9.12 · Debug

Come si ferma un programma, ci si guarda dentro e si va avanti un passo alla volta.

- 9.12.1 · [[debug_1_modello|Debug · Modello]]
- 9.12.2 · [[debug_2_breakpoint|Debug · Breakpoint e passi]]
- 9.12.3 · [[debug_3_esempi|Debug · Esempi]]

## Dopo questo capitolo

Capitolo 10 · [[moc_scheda_backbone|Scheda Backbone]]
