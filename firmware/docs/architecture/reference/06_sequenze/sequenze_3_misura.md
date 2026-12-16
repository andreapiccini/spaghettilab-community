---
tipo: architettura
livello: 6
area: [misura]
aggiornato: 2026-12-11
tags: [architettura, area/misura, firmware, misura, sequenze]
---

# 6.3 · Sequenze · Misura e generazione

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_2_sicurezza]] · Avanti: [[sequenze_4_dispositivi]]

## Lettura digitale
Livello, fronti, frequenza o impulsi su una riga in ingresso.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant INT as Interprete
    participant MIS as Misuratore
    participant GR as Gestore righe
    participant HAL as HAL cattura
    PT->>INT: misura digitale
    INT->>MIS: measure(riga, tipo)
    MIS->>GR: riga in ingresso?
    GR-->>MIS: sì
    MIS->>HAL: avvia conteggio o cattura
    Note over PT: il protothread cede il turno
    HAL-->>MIS: risultato
    MIS-->>INT: valore
    INT-->>PT: risvegliato con il valore
```

## Lettura analogica continua
I valori arrivano sul bus finché non si ferma.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant MIS as Misuratore
    participant HAL as HAL analogico
    participant BUS as Bus interno
    PT->>MIS: avvia lettura continua
    loop intervallo dichiarato
        MIS->>HAL: leggi
        HAL-->>MIS: valore
        MIS->>BUS: pubblica
        BUS-->>PT: valore in coda
    end
    PT->>MIS: ferma
```

## Cattura di campioni per Flow
Oscilloscopio semplice.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant MIS as Misuratore
    participant HAL as HAL analogico/cattura
    F->>CF: cattura righe, velocità, durata, trigger
    CF->>MIS: cattura
    MIS->>HAL: prepara buffer e trigger
    HAL-->>MIS: buffer pieno
    MIS->>CF: blocco di campioni
    CF->>F: blocco
```

## Tensione di riferimento
Imposta e verifica il valore reale.

```mermaid
sequenceDiagram
    participant F as Flow
    participant GEN as Generatore
    participant GR as Gestore righe
    participant HAL as HAL analogico/PWM
    participant MIS as Misuratore
    F->>GEN: set_reference(riga, valore)
    GEN->>GR: riga pronta?
    GR-->>GEN: sì
    GEN->>HAL: imposta uscita
    GEN->>MIS: leggi valore reale
    MIS-->>GEN: valore
    GEN-->>F: valore reale
```

## Onda quadra
Resta attiva fino allo stop.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant GEN as Generatore
    participant HAL as HAL PWM
    PT->>GEN: square_wave(riga, frequenza, duty)
    GEN->>HAL: avvia
    HAL-->>GEN: attiva
    GEN-->>PT: ok
    PT->>GEN: stop
    GEN->>HAL: ferma
```

## Collegamenti
### Area 3 · Misura e generazione
- Funzionalità: [[funzionalita_blocchi#3 · Misura e generazione]]
- Componenti: [[blocchi_software#3 · Misura e generazione]]
- Flussi: [[flussi_3_misura]]
- Interno: [[interno_10_misura_generazione]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
