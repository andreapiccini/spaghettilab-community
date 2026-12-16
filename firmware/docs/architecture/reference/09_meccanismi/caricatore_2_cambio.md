---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, caricatore]
---

# 9.5.2 · Caricatore · Cambio di programma

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[caricatore_1_ricezione]] · Avanti: [[caricatore_3_esempi]]

Il cambio è il momento delicato: il vecchio programma si ferma, il nuovo parte. Qui: l'ordine dei passi e cosa sopravvive.

## Ordine dei passi

```mermaid
flowchart TB
    A([Avvia con pacchetto pronto]) --> B[Ferma i protothread a fine turno]
    B --> C[Righe in stato sicuro]
    C --> D[Togli segnali utente e iscrizioni]
    D --> E[Svuota il registro dispositivi]
    E --> F[Carica il nuovo: segnali, registro, protothread]
    F --> G[Applica le righe dichiarate]
    G --> H[Avvia]
    H --> I{Errori nel tempo di prova?}
    I -- no --> J[Segna nuovo come attivo]
    I -- sì --> K[Ferma, righe sicure, ricarica il precedente]
    J --> L([Esito ok a Flow])
    K --> M([Esito errore a Flow])
```

| Passo | Perché in quest'ordine |
|-------|------------------------|
| Prima fermare, poi righe sicure | Nessun programma tocca le righe mentre cambiano |
| Togliere i segnali utente | Regola S5 ([[segnali_1_modello]]) |
| Righe del nuovo prima dell'avvio | Il programma trova la breadboard già pronta |
| Tempo di prova | Un programma che cade subito non diventa quello di avvio |

## Cosa sopravvive

| Cosa | Al cambio | Al riavvio |
|------|-----------|------------|
| Segnali di sistema | restano | ricreati |
| Segnali e iscrizioni utente | tolti | ricreati dal programma attivo |
| Impostazioni | restano | restano |
| Topologia | resta | resta (D41) |
| Log e scatola nera | restano | scatola nera sì, log no |

## All'accensione

```mermaid
flowchart TB
    A([Accensione]) --> B{Slot attivo valido?}
    B -- no --> C[Idle: righe libere, LED arcobaleno]
    B -- sì --> D{Troppi crash di seguito?}
    D -- sì --> E[Modalità sicura: programma non avviato]
    D -- no --> F[Avvia il programma attivo]
```

## Eliminare il programma

Flow può eliminare il programma caricato. La scheda torna come appena uscita di fabbrica, ma tiene impostazioni e topologia.

```mermaid
flowchart TB
    A([Elimina da Flow, con conferma]) --> B{Aggiornamento o caricamento in corso?}
    B -- sì --> E([Errore: stato non ammesso])
    B -- no --> C[Ferma i protothread a fine turno]
    C --> D[Righe libere]
    D --> F[Togli segnali utente e iscrizioni, svuota il registro]
    F --> G[Cancella i due slot del programma]
    G --> H[Idle: LED arcobaleno]
    H --> I([Esito ok a Flow])
```

| Cosa | Dopo l'eliminazione |
|------|---------------------|
| Programma, anche il precedente | cancellati: non c'è ritorno |
| Impostazioni, topologia, calibrazione | restano |
| All'accensione | Idle |

**Un solo protothread non si elimina.** Il pacchetto è verificato tutto insieme: protothread, segnali, righe e globali sono legati tra loro, e togliere un pezzo darebbe un programma che nessuno ha controllato. Per toglierne uno, Flow invia un nuovo pacchetto senza quel protothread: il cambio di programma è rapido e mantiene il ritorno automatico. Per fermarne uno solo durante le prove c'è il debug (Pausa).

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_7_caricatore]] · [[interno_15_avvio_impostazioni]]
- Per implementare (cap. 11) — più avanti: [[macchine_a_stati]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D16 · Tempo di prova di un nuovo programma: **5 s**
- D17 · Crash di fila prima della modalità sicura: **3**
- D75 · Elimina programma: **comando Elimina, cancella i due slot, scheda in Idle; nessuna eliminazione del singolo protothread**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
