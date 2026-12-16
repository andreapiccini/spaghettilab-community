---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, firmware, esempio]
---

# 9.10.3 · Aggiornamento firmware · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[firmware_2_passi]] · Avanti: [[log_1_log]]

## 1 · Aggiornamento riuscito

```mermaid
sequenceDiagram
    participant F as Flow
    participant AG as Aggiornamento firmware
    participant MOD as Gestore modalità
    F->>AG: FirmwareBegin, pezzi, FirmwareEnd
    AG->>AG: integrità ok, da provare
    AG->>MOD: riavvio
    MOD->>AG: avvio completo
    AG->>AG: conferma
    F->>MOD: Ciao
    MOD-->>F: Info: nuova versione
```

## 2 · Il nuovo firmware non si avvia

```mermaid
sequenceDiagram
    participant AG as Aggiornamento firmware
    participant HW as Watchdog
    participant F as Flow
    AG->>AG: riavvio sul nuovo
    HW->>HW: avvio non completato: riavvio
    AG->>AG: ritorno al precedente
    F->>AG: Ciao
    AG-->>F: Esito: aggiornamento annullato, motivo
```

## 3 · Aggiornare una scheda senza USB

```mermaid
sequenceDiagram
    participant F as Flow
    participant M as Master
    participant B as Scheda B
    F->>M: FirmwareBegin (scheda = B), pezzi, FirmwareEnd
    M->>M: integrità ok, immagine nello slot libero
    M->>B: inizia aggiornamento (file, dimensione, SHA-256)
    B->>B: modalità aggiornamento
    loop fino all'ultimo pezzo
        B->>M: leggi offset
        M-->>B: pezzo
    end
    B->>B: SHA-256 ok, riavvio, prova, conferma
    B-->>M: Informazioni: nuova versione
    M-->>F: Esito ok per B
```

## 4 · Il bus si interrompe a metà

```mermaid
sequenceDiagram
    participant M as Master
    participant B as Scheda B
    participant F as Flow
    B->>M: leggi offset 40960
    Note over M,B: bus interrotto
    B->>B: 3 tentativi senza risposta
    B->>B: annulla, slot libero scartato, firmware vecchio
    Note over M,B: bus di nuovo attivo
    B-->>M: presenza, versione vecchia
    M-->>F: Esito errore per B: trasferimento interrotto
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_7_sistema]]



## Esempi eseguibili al PC · FW-02

`test/firmware_update/test_boot.c` usa entry, cinque contesti simulati, Flow
reale e memoria persistente: conferma senza USB, riavvio successivo stabile,
scadenza del timer senza avvio firmware, ritorno al vecchio slot e avviso al
primo collegamento. Copre anche avvio hardware fallito, conferma troppo tardi,
coda USB bloccata/espulsa e cambio di sessione prima della lettura della consegna.
`test_boot_threads.c` prova con thread nativi il timer senza alcun contesto e la
conferma dopo avvio concorrente completo. Il firmware in prova è simulato: il
vero ESP e l'immagine che si blocca si verificano soltanto al banco finale.
