---
tipo: scheda
livello: 10
area: [comunicazione, dispositivi, sistema]
aggiornato: 2026-12-11
tags: [scheda, standard, protocolli, area/comunicazione]
---

# 10.2 · Scheda · Standard della Backbone

[[00_indice|Indice]] · [[moc_scheda_backbone|Cap. 10 · Scheda Backbone]] · Indietro: [[mappa_hardware_backbone]] · Avanti: [[moc_implementazione]]

Qui si fissano i **protocolli e formati noti** adottati dalla scheda verso l'esterno. Sono contratti con Flow, con altre schede e con moduli di terzi: per questo si nominano esplicitamente. L'architettura interna resta astratta ([[principi_e_decisioni]], punto 2).

```mermaid
flowchart LR
    F["Flow"] -- "USB · CDC-ACM<br/>Protocol Buffers + COBS" --> B["Backbone"]
    B -- "CAN · Cyphal" --> A["Altre Backbone"]
    B -- "Qwiic · I2C" --> M["Moduli"]
    B -. "Wi-Fi · MQTT (futuro)" .-> R["Rete"]
    F -. "Wi-Fi o BLE, stessi messaggi (futuro)" .-> B
```

| Interfaccia | Standard | Stato | Note | Pagina |
|-------------|----------|-------|------|--------|
| Flow ↔ scheda, formato | **Protocol Buffers** | deciso 06/12 | schema unico condiviso con Flow, cresce solo per aggiunta | [[dati_2_protocollo_flow]] |
| Flow ↔ scheda, pacchetti | **COBS** (delimitatore 0x00) | deciso 06/12 | separa i messaggi sul flusso di byte | [[dati_2_protocollo_flow]] |
| Flow ↔ scheda, USB | **USB CDC-ACM** (seriale virtuale) | deciso 08/12 | nessun driver da installare | [[dati_2_protocollo_flow]] |
| Tra schede | **Cyphal/CAN** su CAN classico | deciso 06–08/12 | publish/subscribe, numero di nodo plug-and-play, presenza, informazioni, tempo comune | [[dati_3_protocollo_can]] |
| Tra schede, velocità | 500 kbit/s | deciso 11/12 (valore iniziale) | da riverificare col banco di prova sui connettori magnetici | [[dati_3_protocollo_can]] |
| Tra schede, tipi propri | `Value`, `Event`, `Tunnel` (definizioni Cyphal nostre) | deciso 08/12 | `Tunnel` porta un messaggio Flow | [[dati_3_protocollo_can]] |
| Moduli esterni | **Qwiic / STEMMA QT** (I2C 3,3 V, JST SH 4 poli) | proposto | il connettore della scheda è già così | [[mappa_hardware_backbone]] |
| LED | WS2812 (catena RGB indirizzabile) | di fatto (hardware) | 16 LED, uno per riga | [[mappa_hardware_backbone]] |
| Grandezze dei dispositivi | **Unità SI** (°C ammessi per temperatura) | proposto | vale per tutte le classi | [[dati_6_classi_dispositivo]] |
| Rete (futuro) | **MQTT** su Wi-Fi | previsto per versioni successive | Wi-Fi spento nella v1 | [[flussi_6_comunicazione]] |
| Flow ↔ scheda senza cavo (futuro) | Wi-Fi e **Bluetooth LE**, con gli stessi messaggi Protocol Buffers | previsto per versioni successive | stesso canale Flow, cambia solo il trasporto | [[canale_1_collegamento]] |
| Sicurezza dei canali radio (futuro) | abbinamento + protezione contro i messaggi ripetuti | deciso 08/12 | campo sicurezza già presente nei messaggi, vuoto su USB e CAN | [[dati_2_protocollo_flow]] |
| Aggiornamento firmware | SHA-256 in v1, firma Ed25519 dopo | deciso 11/12 | due slot con ritorno automatico | [[interno_16_aggiornamento_firmware]] |
| Aggiornamento via CAN | servizi standard Cyphal: **`uavcan.node.ExecuteCommand`** (comando "inizia aggiornamento software") + **`uavcan.file.Read`** (lettura a pezzi all'offset) | deciso 11/12 | il master fa da server del file, la scheda destinataria lo tira | [[firmware_2_passi]] |
| File tra schede (pacchetti) | **`uavcan.file.Read`** | deciso 11/12 | stesso servizio del firmware | [[dati_3_protocollo_can]] |
| Connettore CAN / alimentazione | 5 V, CAN_H, CAN_L, GND, TERM | nostro | terminazione automatica in hardware | [[mappa_hardware_backbone]] |

## Regole
- Uno standard scelto qui vale per tutte le schede e per Flow: cambiarlo è una nuova versione del protocollo.
- Sopra uno standard si aggiunge, non si cambia: nuovi messaggi e nuovi tipi sì, significati diversi no.
