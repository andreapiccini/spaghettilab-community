---
tipo: architettura
livello: 7
area: [sistema]
aggiornato: 2026-12-14
tags: [architettura, area/sistema, dati, firmware, salvataggio]
---

# 7.4 · Dati · Salvataggio

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_3_protocollo_can]] · Avanti: [[dati_5_strutture_interne]]

```mermaid
flowchart TB
    subgraph P["Memoria persistente"]
        direction LR
        KV["Impostazioni<br/><small>chiave-valore</small>"]
        PR["Pacchetti<br/><small>slot attivo · nuovo</small>"]
        FW["Firmware<br/><small>slot attivo · nuovo</small>"]
        CR["Scatola nera dopo crash"]
    end
    subgraph V["Memoria che sopravvive al riavvio"]
        SN["Scatola nera"]
    end
    subgraph R["Memoria di lavoro"]
        direction LR
        LG["Log"]
        RG["Registratore segnali"]
        BI["Bus interno"]
    end
    SN -- "al riavvio dopo crash" --> CR
```

## Dove sta cosa

| Dato | Dove | Quando si scrive |
|------|------|------------------|
| Impostazioni | memoria persistente chiave-valore (es. NVS) | su comando da Flow |
| Pacchetto (programma + driver) | due slot persistenti | al caricamento, attivo solo dopo la prova |
| Topologia | a parte dal pacchetto, sopravvive al riavvio (D40–D41) | all'invio da Flow |
| Firmware | due slot persistenti | all'aggiornamento |
| Log | anello in memoria di lavoro | sempre |
| Registratore segnali | memoria di lavoro | se abilitato |
| Scatola nera | memoria che sopravvive al riavvio, ultimi ~200 record | sempre |
| Copia della scatola nera | memoria persistente | solo al riavvio dopo un crash |

## Impostazioni

Id, tipo, intervallo e predefinito di ogni chiave: [[dati_9_tabelle_sistema#Chiavi delle impostazioni]]. Partizioni e dimensioni: [[scelte_implementazione]] (→ cap. 11).

| Gruppo | Chiave | Chi scrive |
|--------|--------|------------|
| sistema | nome, contatore avvii, contatore crash, prossimo avvio in modalità sicura | Flow, sistema |
| alimentazione | sorgente, limite utente | Flow |
| LED | luminosità, tetto di corrente, colori | Flow |
| log | livello per sorgente | Flow |
| CAN | numero di nodo, velocità | sistema, Flow |
| pacchetto | slot attivo, integrità, nome | sistema |
| calibrazione | valori di fabbrica | solo collaudo |
| radio | credenziali (futuro), cifrate | Flow |

## Regole
- Flow scrive solo le chiavi ammesse; ogni chiave ha tipo e intervallo controllati.
- Il ripristino di fabbrica cancella tutto tranne la calibrazione.
- Niente scritture in persistente durante un crash: solo al riavvio.

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D41 · Topologia al riavvio: **salvata, sopravvive al riavvio**
- D53 · Slot del firmware e buffer di cattura: **due slot uguali; cattura 512 KB**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Flussi: [[flussi_7_sistema]]
- Sequenze: [[sequenze_7_sistema]]
- Interno: [[interno_14_salute_diagnostica]] (→ cap. 8) · [[interno_15_avvio_impostazioni]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]]

## Formato della topologia implementato · TOP-02 (14/12/2026)

La partizione topology da 64 KB contiene due banchi da 32 KB. Il banco nuovo
viene cancellato e preparato mentre quello precedente resta leggibile. Header
SBT2 con schema, generazione, versione completa, lunghezza e CRC; payload
semantico TPL1 little-endian; footer TCMT scritto per ultimo dopo l'accettazione
Runtime. Non si salva l'immagine in memoria di una struttura C.

Il piano compatto conserva UID, nomi, dispositivi e canali/iscrizioni usando
indici di scheda e maschere di 32 bit. La configurazione massima occupa 3308 byte
e viene riletta prima del programma. Questa codifica interna sostituisce la
proposta iniziale di lunghezza più protobuf integrale: consente il salvataggio
a due copie anche con tutte le iscrizioni, senza un Frame enorme in PSRAM.

Una scrittura preparata senza footer non diventa attiva al riavvio. Se la copia
nuova è corrotta si usa la precedente valida; se nessuna è valida si entra in
Sicura senza avviare codice. Nessuna cancellazione automatica su errore. Solo
una nuova topologia completa e validata, esplicitamente inviata da Flow, può
sostituire dati corrotti; pacchetti, impostazioni e calibrazione restano intatti.
Se la scrittura è riuscita ma il controllo successivo fallisce, Comm rilegge il
banco prima di decidere: se l'esito resta incerto, il programma resta fermo fino
al riavvio. La perdita di risposta non viene interpretata come annullamento.

Le prove software comprendono interruzioni simulate, scritture fallite,
rilettura persa e riavvio. Le prove fisiche di spegnimento restano al banco.
