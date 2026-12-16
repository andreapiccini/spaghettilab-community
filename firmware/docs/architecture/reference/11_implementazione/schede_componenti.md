---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-11
tags: [architettura, firmware, implementazione, componenti]
---

# 11.1 · Implementazione · Schede dei componenti

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[moc_implementazione]] · Avanti: [[interfacce_blocchi]]

Il punto di partenza per implementare un componente. Ogni scheda raccoglie, in ordine di lettura, tutte le pagine che lo riguardano: cosa deve fare, come dialoga, che dati usa, come funziona dentro, come si comporta insieme agli altri, la sua interfaccia, i suoi stati ed errori, i valori decisi, l'hardware e come si testa.

Ogni pagina `interno_*` rimanda qui, così il collegamento vale nei due sensi.

| Riga della scheda | A quale domanda risponde |
|---|---|
| Compito | Cosa deve fare e in quale strato (cap. 4) |
| Comportamento | Flussi e sequenze (cap. 5–6) |
| Dati | Strutture e messaggi che usa (cap. 7) |
| Interno | Come funziona dentro (cap. 8) |
| Meccanismo | Come si comporta con gli altri (cap. 9) |
| Hardware | Su cosa agisce nella scheda reale (cap. 10) |
| Interfaccia, stati, errori | Cosa offre, come cambia, cosa può andare storto (cap. 11) |
| Decisioni | Valori iniziali dal registro |
| Test | Come si verifica al PC e sulla scheda |

## Gestore righe

| | |
|---|---|
| Compito | Middleware · area 1 Righe · [[blocchi_software]] |
| Comportamento | [[flussi_1_righe]] · [[sequenze_1_righe]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | [[interno_9_gestore_righe]] |
| Meccanismo | [[righe_1_modello]] · [[righe_2_cambio]] · [[righe_3_esempi]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | [[macchine_a_stati]] (Riga) |
| Errori | `ROW` 0x01 in [[catalogo_errori]] |
| Decisioni | D5, D6, D8 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Gestore LED

| | |
|---|---|
| Compito | Middleware · area 1 Righe · [[blocchi_software]] |
| Comportamento | [[flussi_1_righe]] |
| Dati | — |
| Interno | [[interno_9_gestore_righe]] |
| Meccanismo | [[righe_2_cambio]] · [[avvio_1_modalita]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | LED per modalità in [[avvio_1_modalita]] |
| Errori | — in [[catalogo_errori]] |
| Decisioni | D56, D57, D74 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Supervisore sicurezza

| | |
|---|---|
| Compito | Middleware · area 2 Sicurezza · [[blocchi_software]] |
| Comportamento | [[flussi_2_sicurezza]] · [[sequenze_2_sicurezza]] |
| Dati | [[dati_4_salvataggio]] · [[dati_5_strutture_interne]] |
| Interno | [[interno_6_supervisore_sicurezza]] |
| Meccanismo | [[sicurezza_1_modello]] · [[sicurezza_2_intervento]] · [[sicurezza_3_esempi]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | stati dell'uscita in [[sicurezza_1_modello]] |
| Errori | `SAF` 0x02 in [[catalogo_errori]] |
| Decisioni | D1, D2, D3, D4 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Misura e budget alimentazione

| | |
|---|---|
| Compito | Middleware · area 2 Sicurezza · [[blocchi_software]] |
| Comportamento | [[flussi_2_sicurezza]] · [[sequenze_2_sicurezza]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | [[interno_13_alimentazione]] |
| Meccanismo | [[sicurezza_1_modello]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | — |
| Errori | `PWR` 0x03 in [[catalogo_errori]] |
| Decisioni | D1, D2, D7 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Misuratore e generatore

| | |
|---|---|
| Compito | Middleware · area 3 Misura · [[blocchi_software]] |
| Comportamento | [[flussi_3_misura]] · [[sequenze_3_misura]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | [[interno_10_misura_generazione]] |
| Meccanismo | [[misura_1_modello]] · [[misura_2_cattura]] · [[misura_3_esempi]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | stati della risorsa in [[misura_1_modello]] |
| Errori | `MEAS` 0x04 in [[catalogo_errori]] |
| Decisioni | D5, D9, D53 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Accesso I/O

| | |
|---|---|
| Compito | Middleware · area 4 Dispositivi · [[blocchi_software]] |
| Comportamento | [[flussi_4_dispositivi]] · [[sequenze_4_dispositivi]] |
| Dati | [[dati_1_bytecode]] |
| Interno | [[interno_11_accesso_io]] |
| Meccanismo | [[scheduler_3_attese]] |
| Hardware | [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | — |
| Errori | `IO` 0x05 in [[catalogo_errori]] |
| Decisioni | D14, D15, D39 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Registro dispositivi

| | |
|---|---|
| Compito | Middleware · area 4 Dispositivi · [[blocchi_software]] |
| Comportamento | [[flussi_4_dispositivi]] · [[sequenze_4_dispositivi]] |
| Dati | [[dati_5_strutture_interne]] · [[dati_6_classi_dispositivo]] |
| Interno | [[interno_8_registro_dispositivi]] |
| Meccanismo | [[registro_1_modello]] · [[registro_2_topologia]] · [[registro_3_richieste]] · [[registro_4_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | [[macchine_a_stati]] (Dispositivo) |
| Errori | `DEV` 0x06 in [[catalogo_errori]] |
| Decisioni | D35–D38, D61–D64 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Bus interno

| | |
|---|---|
| Compito | Middleware · area 4 Dispositivi · [[blocchi_software]] |
| Comportamento | [[flussi_4_dispositivi]] · [[sequenze_4_dispositivi]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | [[interno_3_bus_interno]] |
| Meccanismo | [[segnali_1_modello]] · [[segnali_2_consegna]] · [[segnali_3_ponte_can]] · [[segnali_4_ponte_flow]] · [[segnali_5_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | ciclo di vita in [[segnali_1_modello]] |
| Errori | `BUS` 0x07 in [[catalogo_errori]] |
| Decisioni | D21–D33 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Driver (bytecode)

| | |
|---|---|
| Compito | Application · area 4 Dispositivi · [[blocchi_software]] |
| Comportamento | [[esempio_temperatura_led]] · [[sequenze_4_dispositivi]] |
| Dati | [[dati_1_bytecode]] · [[dati_6_classi_dispositivo]] |
| Interno | [[interno_1_vm]] |
| Meccanismo | [[registro_1_modello]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | [[macchine_a_stati]] (Dispositivo) |
| Errori | `DEV` 0x06 e gruppi 0x80–0xFF del driver in [[catalogo_errori]] |
| Decisioni | D37, D38, D61–D64, D71 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Interprete (VM)

| | |
|---|---|
| Compito | Application · area 5 Esecuzione · [[blocchi_software]] |
| Comportamento | [[flussi_5_esecuzione]] · [[sequenze_5_esecuzione]] |
| Dati | [[dati_1_bytecode]] · [[dati_5_strutture_interne]] |
| Interno | [[interno_1_vm]] |
| Meccanismo | [[scheduler_1_modello]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | [[macchine_a_stati]] (Protothread) |
| Errori | `VM` 0x08 in [[catalogo_errori]] |
| Decisioni | D10, D19 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Scheduler

| | |
|---|---|
| Compito | Application · area 5 Esecuzione · [[blocchi_software]] |
| Comportamento | [[flussi_5_esecuzione]] · [[sequenze_5_esecuzione]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | [[interno_2_scheduler]] |
| Meccanismo | [[scheduler_1_modello]] · [[scheduler_2_giro]] · [[scheduler_3_attese]] · [[scheduler_4_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | [[macchine_a_stati]] (Protothread) |
| Errori | — in [[catalogo_errori]] |
| Decisioni | D10–D15, D21 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Gestore programmi

| | |
|---|---|
| Compito | Application · area 5 Esecuzione · [[blocchi_software]] |
| Comportamento | [[flussi_5_esecuzione]] · [[sequenze_5_esecuzione]] |
| Dati | [[dati_1_bytecode]] · [[dati_4_salvataggio]] |
| Interno | [[interno_7_caricatore]] |
| Meccanismo | [[caricatore_1_ricezione]] · [[caricatore_2_cambio]] · [[caricatore_3_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | [[macchine_a_stati]] (Pacchetto) |
| Errori | `PRG` 0x09 in [[catalogo_errori]] |
| Decisioni | D16–D18, D43, D51, D75 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Controllo debug

| | |
|---|---|
| Compito | Application · area 5 Esecuzione · [[blocchi_software]] |
| Comportamento | [[flussi_5_esecuzione]] · [[sequenze_5_esecuzione]] |
| Dati | [[dati_2_protocollo_flow]] |
| Interno | [[interno_17_controllo_debug]] |
| Meccanismo | [[debug_1_modello]] · [[debug_2_breakpoint]] · [[debug_3_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | stati del debug in [[debug_1_modello]] |
| Errori | `DBG` 0x0A in [[catalogo_errori]] |
| Decisioni | D19, D20 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Canale Flow e codifica messaggi

Oggi su USB e tunnel CAN; Wi-Fi e Bluetooth si aggiungeranno come altri trasporti dello stesso canale (D76).

| | |
|---|---|
| Compito | Middleware · area 6 Comunicazione · [[blocchi_software]] |
| Comportamento | [[flussi_6_comunicazione]] · [[sequenze_6_comunicazione]] |
| Dati | [[dati_2_protocollo_flow]] |
| Interno | [[interno_5_canale_flow]] |
| Meccanismo | [[canale_1_collegamento]] · [[canale_2_messaggi]] · [[canale_3_esempi]] · [[segnali_4_ponte_flow]] |
| Hardware | [[standard_scheda]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | stati del collegamento in [[canale_1_collegamento]] |
| Errori | `COM` 0x0B in [[catalogo_errori]] |
| Decisioni | D31, D32, D47–D50 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Ponte CAN

| | |
|---|---|
| Compito | Middleware · area 6 Comunicazione · [[blocchi_software]] |
| Comportamento | [[flussi_6_comunicazione]] · [[sequenze_6_comunicazione]] |
| Dati | [[dati_3_protocollo_can]] |
| Interno | [[interno_4_ponte_can]] |
| Meccanismo | [[segnali_3_ponte_can]] |
| Hardware | [[standard_scheda]] · [[mappa_hardware_backbone]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | [[macchine_a_stati]] (Scheda remota) |
| Errori | `CAN` 0x0C in [[catalogo_errori]] |
| Decisioni | D25, D30, D33–D35, D46 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Scoperta e topologia

| | |
|---|---|
| Compito | Middleware · area 6 Comunicazione · [[blocchi_software]] |
| Comportamento | [[flussi_6_comunicazione]] · [[sequenze_6_comunicazione]] |
| Dati | [[dati_2_protocollo_flow]] · [[dati_3_protocollo_can]] |
| Interno | [[interno_12_scoperta_topologia]] |
| Meccanismo | [[registro_2_topologia]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | — |
| Errori | `CAN` 0x0C in [[catalogo_errori]] |
| Decisioni | D40–D42 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Gestore modalità

| | |
|---|---|
| Compito | Application · area 7 Sistema · [[blocchi_software]] |
| Comportamento | [[flussi_7_sistema]] · [[sequenze_7_sistema]] |
| Dati | [[dati_4_salvataggio]] |
| Interno | [[interno_15_avvio_impostazioni]] |
| Meccanismo | [[avvio_1_modalita]] · [[avvio_2_sequenza]] · [[avvio_3_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Application]] |
| Stati | [[macchine_a_stati]] (Scheda e modalità) |
| Errori | `SYS` 0x0D in [[catalogo_errori]] |
| Decisioni | D17, D73, D74 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Impostazioni

| | |
|---|---|
| Compito | Middleware · area 7 Sistema · [[blocchi_software]] |
| Comportamento | [[flussi_7_sistema]] · [[sequenze_7_sistema]] |
| Dati | [[dati_4_salvataggio]] |
| Interno | [[interno_15_avvio_impostazioni]] |
| Meccanismo | [[avvio_2_sequenza]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | — |
| Errori | `SYS` 0x0D in [[catalogo_errori]] |
| Decisioni | D41 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Aggiornamento firmware

| | |
|---|---|
| Compito | Middleware · area 7 Sistema · [[blocchi_software]] |
| Comportamento | [[flussi_7_sistema]] · [[sequenze_7_sistema]] |
| Dati | [[dati_4_salvataggio]] · [[dati_3_protocollo_can]] |
| Interno | [[interno_16_aggiornamento_firmware]] |
| Meccanismo | [[firmware_1_slot]] · [[firmware_2_passi]] · [[firmware_3_esempi]] |
| Hardware | [[standard_scheda]] |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | [[macchine_a_stati]] (Aggiornamento firmware) |
| Errori | `FW` 0x0E in [[catalogo_errori]] |
| Decisioni | D51–D53, D60 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Supervisore salute e diagnostica

| | |
|---|---|
| Compito | Middleware · area 7 Sistema · [[blocchi_software]] |
| Comportamento | [[flussi_7_sistema]] · [[sequenze_7_sistema]] |
| Dati | [[dati_4_salvataggio]] · [[dati_5_strutture_interne]] |
| Interno | [[interno_14_salute_diagnostica]] |
| Meccanismo | [[log_1_log]] · [[log_2_salute]] · [[log_3_esempi]] |
| Hardware | — |
| Interfaccia | [[interfacce_blocchi#Middleware]] |
| Stati | — |
| Errori | `SYS` 0x0D in [[catalogo_errori]] |
| Decisioni | D13, D58, D59 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## HAL e BSP

| | |
|---|---|
| Compito | HAL, BSP / Platform · area tutte · [[blocchi_software]] |
| Comportamento | [[strati_firmware]] |
| Dati | [[dati_5_strutture_interne]] |
| Interno | — |
| Meccanismo | — |
| Hardware | [[mappa_hardware_backbone]] · [[standard_scheda]] |
| Interfaccia | [[interfacce_blocchi#HAL (famiglie)]] |
| Stati | — |
| Errori | — in [[catalogo_errori]] |
| Decisioni | D68 nel [[00_indice#Registro delle decisioni|registro]] |
| Test | [[verifica_e_fatto#Come si testa ogni blocco]] |

## Controllo di completezza

Ogni componente ha: compito, comportamento, dati, interno o meccanismo, interfaccia, errori o motivo per cui non ne ha, decisioni e test. Le righe con "—" indicano che quella voce non serve per quel componente (ad esempio un componente senza hardware diretto).
