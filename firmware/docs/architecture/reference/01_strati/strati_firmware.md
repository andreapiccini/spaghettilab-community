---
tipo: architettura
livello: 1
area: []
aggiornato: 2026-12-11
tags: [architettura, backbone, firmware, strati]
---

# 1.1 · Strati del firmware

[[00_indice|Indice]] · [[moc_strati|Cap. 1 · Strati]] · Indietro: [[moc_strati]] · Avanti: [[moc_funzioni]]

```mermaid
flowchart TB
    APP["Application"]
    MW["Middleware"]
    HAL["HAL"]
    BSP["BSP / Platform"]
    SDK["MCU SDK"]
    HW["Hardware"]

    APP --> MW --> HAL --> BSP --> SDK --> HW

    style APP fill:#eef3ff,stroke:#9fb3f0,color:#5a6f9e
    style MW fill:#d9e7d4,stroke:#8db07a,color:#5c7a4a
    style HAL fill:#fbe6cf,stroke:#d9a441,color:#9a6a45
    style BSP fill:#e3d6e8,stroke:#9b7fae,color:#6a5478
    style SDK fill:#f4f4f4,stroke:#666666,color:#777777
    style HW fill:#e8e8e8,stroke:#444444,color:#444444
```

Le chiamate vanno solo verso il basso, uno strato alla volta. Il Middleware parla solo con la HAL.

| Strato | Cosa fa |
|--------|---------|
| Application | Il regista: decide cosa fare e quando. Parla solo con il Middleware. |
| Middleware | Servizi riusabili e dispositivi astratti. Eseguono senza sapere perché. |
| HAL | Interfaccia unica verso il basso: primitive hardware e servizi di piattaforma, uguali per ogni micro. Esegue e non decide. |
| BSP / Platform | Implementa la HAL (primitive e servizi) su questa scheda e su questo micro. |
| MCU SDK | Il software del produttore del micro. Non lo scriviamo noi. |
| Hardware | Micro, memorie e componenti sulla scheda. |

Esempio di come gli strati restano separati: la comunicazione. Sotto, la HAL offre solo trasporti di byte (USB, CAN e, più avanti, Wi-Fi e Bluetooth). Sopra, il Middleware li usa tutti allo stesso modo, come canali.
