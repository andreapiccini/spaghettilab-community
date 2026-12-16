---
tipo: architettura
livello: 9
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, firmware, meccanismi, flow, canale, esempio]
---

# 9.4.3 · Canale Flow · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[canale_2_messaggi]] · Avanti: [[caricatore_1_ricezione]]

## 1 · Collegamento

```mermaid
sequenceDiagram
    participant F as Flow
    participant C as Canale Flow
    F->>C: Ciao (versione protocollo)
    C-->>F: Info (id, hardware, versioni, limiti)
    F->>C: Schede
    C-->>F: BoardList
    F->>C: Iscriviti (segnali da mostrare)
    C-->>F: ok
    C--)F: Valori…
```

## 2 · Pezzo perso durante un caricamento

```mermaid
sequenceDiagram
    participant F as Flow
    participant C as Canale Flow
    participant L as Caricatore
    F->>C: LoadChunk 5
    C->>L: pezzo 5
    C-->>F: ricevuto 5
    F->>C: LoadChunk 7
    C-->>F: chiedi di nuovo 6
    F->>C: LoadChunk 6
    C->>L: pezzo 6
    F->>C: LoadChunk 7
    C->>L: pezzo 7
```

## 3 · Messaggio per un'altra scheda

```mermaid
sequenceDiagram
    participant F as Flow
    participant A as Scheda A (collegata)
    participant B as Scheda B
    F->>A: ReadRows, scheda = B
    A->>B: Tunnel su CAN
    B-->>A: risposta in Tunnel
    A-->>F: risposta (stesso numero)
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_6_comunicazione]]



## Uso da PC della selezione remota (CAN-04)

`tools/flow_cli.py --port <porta> --board <UID> rows` esegue prima Hello locale,
poi Hello della scheda selezionata e verifica l'identità. Il UID accetta decimale
o esadecimale a 64 bit. Senza --board si opera localmente. I Ping periodici del
PC vanno al gateway; questo mantiene le sessioni remote. Il budget ordinario
remoto è 6 s, salvo timeout espliciti del comando. Capture adatta il budget alla
durata e al trasferimento; recorder remoto usa 360 s salvo --timeout.

Lo strumento ripete al massimo tre volte gli stessi byte e lo stesso request_id
solo per IO_TIMEOUT di trasporto remoto, entro il termine originario. Un errore
operativo Result non viene ritentato. Questo recupera la cache della sessione
senza trasformare il tentativo in un nuovo comando.

Un Hello locale con request_id nuovo apre una nuova sessione logica anche senza
distacco fisico della porta USB; il reinvio dello stesso Hello resta idempotente.
La nuova sessione invalida caricamenti parziali, cache e stato di debug precedente.
Il programma PC riporta il UID delle notifiche remote in esadecimale e converte
la tensione non disponibile di ReadRows in null JSON. Le prove fisiche su due
schede restano rinviate al collaudo finale.
