---
tipo: architettura
livello: 8
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, firmware, interno, io]
---

# 8.11 · Interno · Accesso I/O

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_10_misura_generazione]] · Avanti: [[interno_12_scoperta_topologia]]

**Scheda del componente:** [[schede_componenti#Accesso I/O|Accesso I/O]] (→ cap. 11): tutte le pagine che servono per implementarlo.

Porta tra le istruzioni hardware dell'interprete e la HAL. Controlla sempre la riga prima di agire.

## Ingresso comune

```mermaid
flowchart TB
    A([Servizio pin, bus, impulsi]) --> B{Righe coinvolte dichiarate nel pacchetto?}
    B -- no --> E([Errore])
    B -- sì --> C{Righe nel modo giusto?}
    C -- no --> E2([Errore: riga non configurata])
    C -- sì --> D{Risorsa hardware libera?}
    D -- no --> W[Metti in attesa il protothread] --> D
    D -- sì --> F([Procedi alla famiglia])
```

## Transazione su bus

```mermaid
flowchart TB
    A([Bus, indirizzo, byte, quanti ricevere]) --> B[Riserva il bus]
    B --> C[HAL: avvia la transazione]
    C --> D[Il protothread aspetta]
    D --> F{Fine o timeout?<br/><small>timeout: bus 100 ms, impulsi 1 s</small>}
    F -- fine --> G[Copia i byte nel buffer del protothread]
    F -- timeout --> H[Errore timeout]
    G & H --> I[Libera il bus]
    I --> J([Risveglia il protothread])
```

## Sequenza di impulsi

```mermaid
flowchart TB
    A([Lista livello + durata]) --> B{Lunghezza entro il limite?}
    B -- no --> E([Errore])
    B -- sì --> C[Riserva la periferica impulsi]
    C --> D[HAL: pulse_send o pulse_receive]
    D --> F[Il protothread aspetta]
    F --> G[Avviso di fine dalla HAL]
    G --> H[Libera la periferica]
    H --> I([Risveglia con il risultato])
```

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Flussi: [[flussi_4_dispositivi]]
- Sequenze: [[sequenze_4_dispositivi]]
- Interno: [[interno_3_bus_interno]] · [[interno_8_registro_dispositivi]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_1_bytecode]]
