---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, caricatore]
---

# 9.5.1 · Caricatore · Ricezione e verifica

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[canale_3_esempi]] · Avanti: [[caricatore_2_cambio]]

**Parte da:** [[interno_7_caricatore]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il Caricatore porta un nuovo programma (pacchetto) sulla scheda senza mai rompere quello che c'è. Qui: gli slot, gli stati del caricamento e cosa si controlla.

## Due slot

| Slot | Contenuto |
|------|-----------|
| Attivo | Il programma che gira, o che ripartirà all'accensione |
| Nuovo | Dove si scrive il pacchetto in arrivo |

Si scrive sempre nello slot che non gira. Se qualcosa va storto, lo slot attivo è intatto.

## Stati del caricamento

```mermaid
stateDiagram-v2
    [*] --> Inattivo
    Inattivo --> Ricezione: LoadBegin accettato
    Ricezione --> Verifica: LoadEnd, integrità ok
    Ricezione --> Inattivo: errore, annullato o Flow scollegato
    Verifica --> Pronto: tutti i controlli passati
    Verifica --> Inattivo: errore con posizione
    Pronto --> Scambio: Avvia
    Scambio --> Prova: nuovo programma avviato
    Prova --> Inattivo: ok, nuovo diventa attivo
    Inattivo --> Inattivo: Elimina, slot cancellati, scheda in Idle
    Prova --> Ritorno: errore nel tempo di prova
    Ritorno --> Inattivo: precedente riavviato
```

## Controlli

| Controllo | Cosa garantisce |
|-----------|-----------------|
| Dimensione e versioni (`isa`, `api_level`) | Il pacchetto è per questa VM |
| Integrità totale | Nessun byte rovinato |
| Intestazione | È davvero un pacchetto |
| Risorse dichiarate | Righe, bus, segnali esistono e sono permessi |
| Codici e salti | Ogni istruzione esiste, ogni salto resta nel suo capitolo |
| Tipi e pila | Nessuna istruzione trova la pila sbagliata |
| Limiti | protothread, globali, buffer, segnali entro il massimo |

Dopo questi controlli, a runtime restano solo i controlli sugli indici di buffer.

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_1_bytecode]] · [[dati_4_salvataggio]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_7_caricatore]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D51 · Controllo di integrità: **CRC-32 su pacchetti e pezzi, SHA-256 su programma e firmware completi**
- D18 · Verifica dei tipi: **sia in Flow sia sulla scheda**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
