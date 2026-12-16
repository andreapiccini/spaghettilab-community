---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, backlog]
---

# 11.9 · Implementazione · Backlog: modello di ticket

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[verifica_e_fatto]] · Avanti: [[moc_backlog]]

> **Stile approvato da Andrea l'11/12/2026**, con i nomi di file, funzioni, tipi ed errori in inglese (D77). Il backlog completo è nel [[moc_backlog|capitolo 12]].

Il ticket non spiega l'architettura: quella è nel manuale. Il ticket dice **da dove partire, cosa usare, cosa fare, come si verifica**. Chi lo prende legge prima le pagine indicate, poi lavora.

## Epic e ordine di implementazione

Ogni epic chiude con una milestone dimostrabile.

| # | Epic | Milestone: cosa si vede alla fine | Dopo |
|---|------|-----------------------------------|------|
| E0 | Fondamenta | il progetto compila al PC e sulla scheda, i test girano, le tabelle di `definitions/` si generano | — |
| E1 | HAL e BSP di base | al PC (`platform/sim`) e sulla scheda: ora in µs, pin, bus, memoria, watchdog | E0 |
| E2 | Bus interno | segnali dichiarati, pubblicati, consegnati agli iscritti; log minimo | E1 |
| E3 | Interprete e scheduler | un programma di prova gira al PC: più protothread, attese, cessione, trap | E2 |
| E4 | Canale Flow e caricatore | Flow carica, avvia, ferma ed elimina un programma; Idle con arcobaleno | E3 |
| E5 | Righe, sicurezza, alimentazione, LED | righe pilotate sulla scheda, corto staccato, LED per stato e modalità | E1, E2 |
| E6 | Accesso I/O e dispositivi | un sensore I2C letto da un driver in bytecode, valore visto in Flow | E3, E5 |
| E7 | Misura e generatore | tensione letta, cattura con trigger in Flow, onda quadra | E5 |
| E8 | Sistema | modalità, impostazioni, supervisore salute, scatola nera | E4 |
| E9 | Debug | breakpoint, passo, watchpoint da Flow | E3, E4 |
| E10 | Più schede (CAN) | temperatura sulla scheda A accende un LED sulla scheda B | E6, E8 |
| E11 | Aggiornamento firmware | via USB e via CAN, con ritorno automatico | E8, E10 |
| E12 | Wi-Fi e Bluetooth (futuro) | Flow collegato senza cavo | E4 |

**Sicurezza prima dell'hardware:** nessun ticket che accende righe sulla scheda si chiude prima di E5.

Elenco completo, percorso e dipendenze: [[moc_backlog]].

## Modello di ticket

| Campo | Contenuto |
|-------|-----------|
| Titolo | `ID · verbo + cosa` (es. `BUS-01 · Dichiarare e pubblicare un valore`) |
| Tipo · Epic · Priorità · Stima | story / task / spike · E# · alta / media / bassa · punti 1, 2, 3, 5, 8 |
| Dipende da · Blocca | ticket |
| Obiettivo | una o due frasi |
| Da leggere prima | link precisi alle sezioni del manuale |
| Dove | modulo e cartella ([[struttura_progetto]]) |
| File da creare o modificare | **ogni file** che il ticket tocca, con le firme C esatte (tipi, funzioni, `REQUIRES`) e cosa ci va dentro; niente codice di implementazione. È la parte che si segue mentre si scrive il codice |
| Strutture | quali usare, con link alla tabella |
| Funzioni | da realizzare, con ingressi, uscite, errori |
| Algoritmo | flowchart |
| Passi suggeriti | l'ordine in cui fare le righe della tabella dei file; ogni passo deve finire con qualcosa che compila o un test che passa |
| Valori | dal registro delle decisioni (D#) |
| Non fare | i limiti del ticket |
| Accettazione | casi verificabili: dato, quando, allora |
| Fatto quando | criteri di [[verifica_e_fatto]] |

## Ticket di esempio

Tre ticket mostrano il modello su blocchi diversi:

- [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore|BUS-01 · Dichiarare e pubblicare un valore]]: un modulo del Middleware, solo al PC.
- [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno|VM-03 · Eseguire un turno]]: l'interprete, con l'algoritmo già nel manuale.
- [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus|IO-03 · Fare una transazione su bus]]: accesso all'hardware, al PC e sulla scheda.

## Da qui a GitHub

Per ora **tutto resta in locale**. Accanto al vault c'è la cartella `BACKLOG_GITHUB`, pronta per quando si deciderà:

| File | Contenuto |
|------|-----------|
| `issues/<ID>.md` | una issue per ticket, testo Markdown; i flowchart Mermaid si vedono su GitHub |
| `issues.csv` · `issues.json` | titolo, corpo, etichette, milestone, dipendenze di ogni ticket |
| `labels.json` | etichette `tipo:story`, `epic:E2`, `prio:alta`, `stima:3` |
| `milestones.json` | una milestone per epic, con la sua descrizione |
| `create_issues.sh` | script (non eseguito) che crea etichette, milestone e issue con `gh api`, poi sostituisce gli id dei ticket con i numeri `#` delle issue |
| `README.md` | come si usa (in italiano) |

| Ticket | GitHub |
|--------|--------|
| Tipo, Epic, Priorità, Stima | etichette |
| Epic | milestone |
| Dipende da / Blocca | riferimenti `#numero` (lo script li mette dopo aver creato le issue) |
| Link al manuale (doppie quadre) | testo "Manuale 9.1.1 · segnali_1_modello § Dichiarazione": il manuale è privato e GitHub non lo apre |

**Lingua.** Issue in una repo o in un progetto GitHub **privato**, in italiano come il manuale, con i nomi del codice già in inglese. Se un giorno il backlog va nella repo pubblica, si traduce il testo con la tabella [[glossario#Nomi nel codice]], dopo una revisione.
