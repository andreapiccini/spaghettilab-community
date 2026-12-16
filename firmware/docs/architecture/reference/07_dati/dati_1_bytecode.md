---
tipo: architettura
livello: 7
area: [dispositivi, esecuzione]
aggiornato: 2026-12-12
tags: [architettura, area/dispositivi, area/esecuzione, bytecode, dati, firmware]
---

# 7.1 · Dati · Bytecode

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[moc_dati]] · Avanti: [[dati_2_protocollo_flow]]

Un solo formato per programmi utente e driver dei dispositivi. Interprete a stack, set minimo che cresce **solo per aggiunta**. Qui il modello; byte per byte in [[dati_7_codifica_bytecode]], contratto dei servizi in [[dati_8_servizi]].

```mermaid
flowchart LR
    subgraph PRG["Pacchetto da Flow"]
        direction TB
        H["Intestazione"]
        PT["Protothread"]
        DRV["Driver"]
        K["Costanti e buffer"]
        R["Risorse dichiarate"]
        C["Codice"]
    end
    PRG --> V{"Verifica"} --> S["Slot nuovo"] --> I["Interprete"]
```

## Formato del pacchetto

| Sezione | Campi |
|---------|-------|
| Intestazione | magic, versione `isa` (major.minor), `api_level`, dimensione, controllo di integrità |
| Protothread | per ognuno: punto di ingresso, capitolo di codice, dimensione del contesto |
| Driver | per ognuno: classe di dispositivo, capitolo di codice, topic che pubblica, comandi che accetta |
| Costanti e buffer | valori costanti, testi, dimensione di ogni buffer |
| Risorse dichiarate | righe e modi, bus, topic pubblicati e iscrizioni |
| Codice | le istruzioni |

## Tipi

| Tipo | Uso |
|------|-----|
| intero 32 bit | interi, booleani, righe, id |
| decimale 32 bit | misure e calcoli |
| buffer | riferimento a un buffer di byte di dimensione fissa, dichiarato nel pacchetto |

Niente memoria dinamica. Le istruzioni sono tipizzate e i tipi li controlla la verifica.

## Istruzioni del nucleo

| Gruppo | Istruzioni |
|--------|------------|
| Costanti e stack | `NOP` `PUSH_I8` `PUSH_I32` `PUSH_F32` `PUSH_K` `PUSH_B` `DUP` `DROP` `SWAP` |
| Variabili | `LOAD_L` `STORE_L` · `LOAD_G` `STORE_G` |
| Interi | `ADD_I` `SUB_I` `MUL_I` `DIV_I` `MOD_I` `NEG_I` |
| Decimali | `ADD_F` `SUB_F` `MUL_F` `DIV_F` `NEG_F` · `I2F` `F2I` |
| Confronti | `EQ_I` `NE_I` `LT_I` `LE_I` · `EQ_F` `NE_F` `LT_F` `LE_F` |
| Bit | `AND` `OR` `XOR` `NOT` `SHL` `SHR` |
| Buffer | `BUF_GET` `BUF_SET` `BUF_LEN` |
| Controllo | `JMP` `JZ` `JNZ` · `CALL` `RET` · `YIELD` · `HALT` |
| Servizi | `SYSCALL id` |

| Codici | Uso |
|--------|-----|
| `0x00–0x7F` | nucleo |
| `0x80–0xEF` | riservato a versioni future |
| `0xF0–0xFE` | sperimentale |
| `0xFF` | prefisso per codici a 2 byte |

## Servizi (`SYSCALL id`, id a 16 bit, una famiglia ogni 256)

| Famiglia | id | Funzioni |
|----------|----|----------|
| Tempo | `0x00xx` | attendi, ora |
| Pin | `0x01xx` | scrivi livello, leggi livello, leggi tensione |
| Bus | `0x02xx` | transazione: manda e ricevi byte (uguale per I2C, SPI, UART) |
| Impulsi | `0x03xx` | invia sequenza, ricevi sequenza |
| Bus interno | `0x04xx` | pubblica, leggi ultimo valore, attendi topic |
| Righe | `0x05xx` | configura riga |
| Misura e generazione | `0x06xx` | misure digitali e analogiche, riferimento, onda quadra |
| Buffer | `0x07xx` | lettura e scrittura a 16 bit, CRC, copia, formattazione |
| Debug | `0x08xx` | log di valori (il testo sta in Flow) |
| Dispositivi | `0x09xx` | comando a un dispositivo; per i driver: prossimo comando, risposta, collegamento, errore |

Le funzioni che aspettano sospendono solo il protothread che le chiama.

**Sequenza di impulsi:** lista di coppie *livello + durata*; in ricezione la stessa lista si riempie con quello che arriva.

## Limiti

| Voce | Limite |
|------|--------|
| Codice | 64 KB per slot, due slot |
| Protothread | 32 (programmi + un'istanza per dispositivo), contesto ~280 B ciascuno |
| Pila / locali | 32 valori / 16 per protothread |
| Globali | 256 |
| Buffer veloci | 4 KB in memoria interna |
| Buffer grandi | in memoria esterna, fino a 768 KB (D82) |
| Numeri | 32 bit; i tempi si confrontano per differenza |

## Isolamento

| Meccanismo | Effetto |
|------------|---------|
| Un capitolo di codice per protothread e per driver | confini scritti nell'intestazione |
| Salti solo a destinazione fissa, controllati dalla verifica | non si salta fuori dal proprio capitolo |
| Pila di ritorno separata, gestita dall'interprete | il bytecode non tocca gli indirizzi di ritorno |
| Nessun puntatore | accesso solo per indice a locali, globali e buffer |
| Controlli a runtime | indice fuori limite, divisione per zero, troppe chiamate annidate: si ferma solo quel protothread |

## Compatibilità

| # | Regola |
|---|--------|
| 1 | Un codice o un id pubblicato non cambia mai significato e non si riusa. |
| 2 | Nuove istruzioni: `isa` minor +1. Nuovi servizi: `api_level` +1. |
| 3 | La scheda accetta il pacchetto se `isa` major è uguale, minor e `api_level` non superano i suoi; altrimenti Flow propone l'aggiornamento firmware. |
| 4 | Flow conserva i sorgenti e può sempre ricompilare. |

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D50 · Id dei servizi: **una famiglia ogni 256**
- D38 · Come il driver riceve i comandi: **da una sua coda, letta con un'attesa**
- D45 · Display e audio: **fuori dalla v1**
- D51 · Controllo di integrità: **CRC-32 su pacchetti e pezzi, SHA-256 su programma e firmware completi**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Flussi: [[flussi_4_dispositivi]]
- Sequenze: [[sequenze_4_dispositivi]]
- Interno: [[interno_3_bus_interno]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_11_accesso_io]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]]

### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]]
- Interno: [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_7_caricatore]] (→ cap. 8) · [[interno_17_controllo_debug]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]]
