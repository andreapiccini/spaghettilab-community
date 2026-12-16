---
tipo: architettura
livello: 6
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, sequenze, sistema]
---

# 6.7 · Sequenze · Sistema

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_6_comunicazione]] · Avanti: [[moc_dati]]

## Accensione
Scenario trasversale: dal controllo hardware al programma.

```mermaid
sequenceDiagram
    participant BSP as BSP avvio
    participant MOD as Gestore modalità
    participant HLT as Supervisore salute
    participant IMP as Impostazioni
    participant DIA as Diagnostica
    participant SUP as Supervisore sicurezza
    participant GP as Gestore programmi
    BSP->>MOD: firmware avviato
    MOD->>HLT: controllo hardware e crash precedenti
    HLT-->>MOD: esito
    MOD->>IMP: carica impostazioni
    MOD->>DIA: leggi scatola nera
    MOD->>SUP: avvia sicurezza
    alt modalità normale
        MOD->>GP: avvia ultimo programma
    else nessun programma salvato
        MOD->>MOD: idle, LED arcobaleno
    else sicura o recupero
        MOD->>MOD: niente programma utente, LED della modalità
    end
```

## Cambio di un'impostazione
Solo da Flow.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant IMP as Impostazioni
    participant HAL as HAL memoria
    participant B as Blocchi interessati
    F->>CF: scrivi impostazione
    CF->>IMP: valore
    IMP->>IMP: valido?
    IMP->>HAL: salva
    IMP->>B: impostazione cambiata
    IMP-->>F: conferma
```

## Aggiornamento firmware
Scenario trasversale: immagine via USB, riavvio, conferma o ritorno.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant UPD as Aggiornamento firmware
    participant HAL as HAL memoria/avvio
    participant BSP as BSP avvio
    F->>CF: immagine a blocchi
    CF->>UPD: blocchi
    UPD->>HAL: scrivi slot libero
    UPD->>UPD: immagine valida?
    UPD->>HAL: riavvia sulla nuova
    HAL->>BSP: avvio slot nuovo
    alt si conferma
        UPD->>HAL: conferma versione
        UPD-->>F: nuova versione attiva
    else non parte
        BSP->>BSP: torna alla precedente
        UPD-->>F: ritorno, al riavvio
    end
```

## Aggiornamento firmware di un'altra scheda via CAN
Scenario trasversale: solo il master è su USB; la scheda B tira l'immagine dal master.

```mermaid
sequenceDiagram
    participant F as Flow
    participant M as Master: Aggiornamento firmware
    participant CAN as Ponte CAN
    participant B as Scheda B: Aggiornamento firmware
    participant HB as Scheda B: HAL memoria/avvio
    F->>M: immagine a blocchi, scheda = B
    M->>M: integrità ok, tiene l'immagine
    M->>CAN: inizia aggiornamento verso B
    CAN->>B: comando
    loop pezzi
        B->>CAN: leggi offset
        CAN->>M: richiesta
        M-->>B: pezzo
        B->>HB: scrivi slot libero
    end
    B->>B: SHA-256 ok
    B->>HB: riavvia sulla nuova
    alt si conferma
        B-->>M: Informazioni: nuova versione
        M-->>F: esito ok
    else non parte o trasferimento interrotto
        B-->>M: versione vecchia
        M-->>F: esito errore
    end
```

## Supervisione
Ogni parte dà segno di vita; se manca, riavvio pulito.

```mermaid
sequenceDiagram
    participant P as Parti del firmware
    participant HLT as Supervisore salute
    participant DIA as Diagnostica
    participant HAL as HAL watchdog
    loop periodo del segno di vita
        P->>HLT: segno di vita
        HLT->>HAL: rinfresca watchdog
    end
    HLT->>HLT: una parte non risponde
    HLT->>DIA: causa nella scatola nera
    HLT->>HAL: riavvio pulito
```

## Diagnostica dopo un crash
La scatola nera arriva a Flow al primo collegamento.

```mermaid
sequenceDiagram
    participant DIA as Diagnostica
    participant CF as Canale Flow
    participant F as Flow
    DIA->>DIA: leggi scatola nera al riavvio
    F->>CF: collegato
    CF->>DIA: Flow presente
    DIA->>CF: ultimi eventi
    CF->>F: ultimi eventi
```

## Informazioni sulla scheda
Versione, identificativo, capacità, tempo di accensione.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant DIA as Diagnostica
    F->>CF: chi sei?
    CF->>DIA: informazioni
    DIA-->>CF: versione, id, capacità, tempo
    CF-->>F: informazioni
```

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Flussi: [[flussi_7_sistema]]
- Interno: [[interno_14_salute_diagnostica]] (→ cap. 8) · [[interno_15_avvio_impostazioni]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8)
- Dati: [[dati_4_salvataggio]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
