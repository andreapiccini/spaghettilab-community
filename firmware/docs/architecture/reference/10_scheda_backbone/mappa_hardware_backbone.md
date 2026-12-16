---
tipo: scheda
livello: 10
area: [righe, sicurezza, misura, comunicazione, sistema]
aggiornato: 2026-12-11
tags: [scheda, bsp, hardware, backbone]
---

# 10.1 · Scheda · Mappa hardware Backbone

[[00_indice|Indice]] · [[moc_scheda_backbone|Cap. 10 · Scheda Backbone]] · Indietro: [[moc_scheda_backbone]] · Avanti: [[standard_scheda]]

**Dato della scheda, non architettura.** Qui stanno i valori che il BSP traduce per la HAL. Se cambia la scheda cambia solo questa pagina e il BSP.

**Fonte:** repo `spaghettilab-community`, branch `wire-matrix` (commit `510e92e`, 08/12/2026), ricavata dal PCB `hardware/backbone/backbone.kicad_pcb`. È la revisione più recente: `main` / tag `v3.0` è la versione andata in produzione, `wire-matrix` aggiunge la matrice e il generatore. Da riverificare quando cambia lo schema.

```mermaid
flowchart TB
    USB["USB-C<br/>5 V, dati"] --> P5["5 V"]
    CANC["Connettori CAN<br/>5 V, CAN, GND, TERM"] --- P5
    P5 --> BUCK["Buck → 3,3 V<br/>VCORE"]
    P5 & BUCK --> MUX["Selettore 5 V / 3,3 V"] --> LIM["Limitatore di corrente<br/>con EN"] --> SH["Shunt 40 mΩ<br/>misura V/I"] --> VPORT["VPORT"]
    VPORT --> ROW["16 righe<br/>P-MOS su VPORT · N-MOS su GND"]
    EXP["2 espansori I/O<br/>gate delle righe"] --> ROW
    ROW -- "330 Ω + clamp" --> MCU["MCU"]
    MCU -- "I2C interno" --> EXP & INA["Misura V/I"] & EXP3["Espansore matrice"]
    EXP3 --> MAT["Matrice 16×8"]
    GEN["Generatore<br/>PWM → RC → buffer"] --> MAT
    MAT --- ROW
    MCU --> LED["16 LED RGB indirizzabili"]
    MCU --> TR["Transceiver CAN"] --- CANC
    MCU --- QW["Qwiic 3,3 V"]
```

## Alimentazioni

| Rete | Da dove | Note |
|------|---------|------|
| VBUS | USB-C | sink con 5,1 kΩ su CC1 e CC2 |
| 5 V | VBUS tramite diodo SS54, oppure dai connettori CAN | alimenta espansori, LED, transceiver, buffer |
| VCORE 3,3 V | buck TPS562201 (33 k / 10 k → 3,30 V) | MCU, Qwiic, pull-up I2C interno |
| VPORT_MUX | selettore TPS2116 tra 5 V e 3,3 V, comandato da `VPORT_SEL` | tensione scelta per le righe |
| VPORT_RAW | limitatore SY6280, `EN` comandato dal MCU, R_ISET 3,6 kΩ | limite fisso hardware |
| VPORT | dopo shunt 40 mΩ 1 W | tensione che va sulle righe |

## Righe

16 righe: `PORT_A0…A7` e `UP1…UP8`. Ogni riga ha un doppio MOSFET AO6604 (P verso VPORT, N verso GND) e un collegamento al MCU tramite 330 Ω con diodi di protezione verso 3,3 V e GND.

| Stato | Gate P | Gate N | Riga |
|-------|--------|--------|------|
| VCC | basso | basso | collegata a VPORT |
| GND | alto | alto | collegata a GND |
| Hi-Z / ingresso | alto | basso | libera, letta dal MCU |
| **vietato** | basso | alto | corto VPORT-GND |

A riposo i gate restano spenti: P con pull-up 100 kΩ a VPORT, N con pull-down a GND. Il cambio sicuro deve passare sempre da Hi-Z.

| Riga | Gate (espansore, pin) | MCU | Riga | Gate (espansore, pin) | MCU |
|------|----------------------|-----|------|----------------------|-----|
| PORT_A0 | 0x20 P00/P01 | IO7 | UP1 | 0x22 P00/P01 | IO5 |
| PORT_A1 | 0x20 P02/P03 | IO8 | UP2 | 0x22 P02/P03 | IO6 |
| PORT_A2 | 0x20 P04/P05 | IO10 | UP3 | 0x22 P04/P05 | IO17 |
| PORT_A3 | 0x20 P06/P07 | IO9 | UP4 | 0x22 P06/P07 | IO18 |
| PORT_A4 | 0x20 P10/P11 | IO1 | UP5 | 0x22 P10/P11 | IO15 |
| PORT_A5 | 0x20 P12/P13 | IO2 | UP6 | 0x22 P12/P13 | IO16 |
| PORT_A6 | 0x20 P14/P15 | IO3 | UP7 | 0x22 P14/P15 | IO14 |
| PORT_A7 | 0x20 P16/P17 | IO4 | UP8 | 0x22 P16/P17 | IO13 |

Pin pari = gate P, dispari = gate N. Nota: le righe UP3…UP8 sono su pin che con questo micro usano il secondo convertitore analogico, che può non essere disponibile con la radio accesa.

## Bus e indirizzi

| Bus | Pin MCU | Tensione | Dispositivi |
|-----|---------|----------|-------------|
| I2C interno | IO21 SDA, IO47 SCL | 3,3 V, pull-up 4,7 kΩ | misura V/I INA226 `0x40` |
| I2C interno lato 5 V | stesso bus tramite traslatore 2N7002 | 5 V, pull-up 4,7 kΩ | espansori TCA9555 `0x20` (righe A), `0x22` (righe UP), `0x21` (matrice) |
| I2C utente (Qwiic) | IO37 SDA, IO35 SCL | 3,3 V, pull-up 4,7 kΩ | moduli esterni |
| SPI espansione | IO42 SCLK, TXD0 MOSI, RXD0 MISO, IO33 CS | 3,3 V | moduli esterni |
| CAN | IO39 TX, IO38 RX | transceiver SIT1051 (5 V, I/O 3,3 V) | altre schede |
| USB | USB nativo del MCU, 33 Ω in serie | | Flow |
| LED | IO48 → buffer 5 V AHCT125 → 33 Ω | 5 V | 16 LED WS2812 in catena |

## Segnali di controllo

| Segnale | Pin MCU | Funzione |
|---------|---------|----------|
| `VPORT_SEL` | IO12 | sceglie 5 V o 3,3 V per VPORT |
| Abilita VPORT | IO34 | accende il limitatore (pull-up 100 kΩ) |
| Allarme corrente | IO36 | uscita Alert della misura V/I (pull-up 10 kΩ) |
| Generatore | IO40 | PWM → RC 3,6 kΩ / 10 nF due stadi → buffer LMV321 → 33 Ω → bus Y7 della matrice |
| BOOT | IO0 | avvio in programmazione |
| Liberi | IO11, IO41, IO45, IO46 | |

## Matrice

Commutatore analogico CH446Q, modo seriale (`P/S` a GND). X0…X15 = le 16 righe. Su questa revisione è usata solo la colonna Y7, collegata al generatore; Y0…Y6 non sono collegate. Comandato dall'espansore `0x21`: P00 RST, P01 DAT, P02 CS/CK, P03 STB.

## CAN

| Voce | Valore |
|------|--------|
| Connettori | 2 a 5 poli (ingresso / uscita), 2 a 5 poli femmina, 2 GH a 6 poli: 5 V, CAN_H, CAN_L, GND, TERM |
| Terminazione | automatica in hardware (PhotoMOS GAQY221S + transistori) con `TERM_CTRL_IN` / `TERM_CTRL_OUT`; nessun comando dal MCU |

## Limiti per le soglie

| Grandezza | Valore dallo schema | Conseguenza |
|-----------|---------------------|-------------|
| Fondo scala corrente VPORT | 81,92 mV / 40 mΩ = **2,048 A**, risoluzione ~62,5 µA | soglie sotto 2 A |
| Limite hardware VPORT | limitatore con R_ISET 3,6 kΩ (circa 1,7–1,9 A, da verificare sul datasheet) | è il "limite fisso" di Sicurezza |
| Allarme rapido | pin Alert della misura V/I su IO36 | ingresso per il corto, senza attendere il ciclo |
| Corrente per interruttore della matrice | ~15 mA (CH446Q) | il generatore con 33 Ω può superarla: limitare in software |
| Tensioni VPORT | 5 V o 3,3 V | il cambio di VPORT richiede tutte le righe in Hi-Z |
| Ingressi riga | 330 Ω + clamp a 3,3 V | lettura analogica 0–3,3 V anche con VPORT a 5 V |

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D2 · Soglie di corrente su VPORT/righe (corrente data al circuito, non al micro): **limite utente predefinito 300 mA, alzabile da Flow fino al limite fisso; avviso all'80% dell'intervento; Alert hardware a 1,3× il limite utente; limite fisso da misurare (R_ISET 3,6 kΩ)**
- D6 · Colonne Y0…Y6 della matrice e lettura CC della USB-C: **non usate in v1**
- D5 · Corrente del generatore verso la matrice (interruttore ~15 mA): **limite nel firmware; nessuna modifica hardware, per non limitare la velocità**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
