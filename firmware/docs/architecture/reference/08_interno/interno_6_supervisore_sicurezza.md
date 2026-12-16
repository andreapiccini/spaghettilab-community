---
tipo: architettura
livello: 8
area: [sicurezza]
aggiornato: 2026-12-11
tags: [architettura, area/sicurezza, firmware, interno, sicurezza]
---

# 8.6 · Interno · Supervisore sicurezza

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_5_canale_flow]] · Avanti: [[interno_7_caricatore]]

Ciclo di controllo indipendente dal programma utente.

**Usa:** limiti (fisso dal BSP, utente dalle impostazioni), stato delle righe ([[dati_4_salvataggio]], [[dati_5_strutture_interne]]).

**Approfondimento:** [[sicurezza_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Supervisore sicurezza|Supervisore sicurezza]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Ciclo di controllo

```mermaid
flowchart TB
    A([Ogni 1 ms]) --> B[Prendi l'ultima misura di V e I per uscita]
    B --> C[Per ogni uscita]
    C --> D[[Valuta soglie]]
    D --> E{Stato cambiato?}
    E -- sì --> F[[Azione]]
    E -- no --> G
    F --> G{Altre uscite?}
    G -- sì --> C
    G -- no --> H[Segno di vita al Supervisore salute] --> A
    I([Allarme hardware]) --> J[Salta il periodo: valuta subito] --> D
```

## Valuta soglie

```mermaid
flowchart TB
    A([Misura]) --> B[Scegli il limite più basso tra fisso e utente]
    B --> C{Oltre la soglia di intervento?}
    C -- sì --> D[Contatore di durata +1]
    D --> E{Oltre il filtro di tempo?}
    E -- sì --> INT([Stato: intervento])
    E -- no --> AVV
    C -- no --> F[Azzera il contatore]
    F --> G{Oltre la soglia di avviso?}
    G -- sì --> AVV([Stato: avviso])
    G -- no --> OK([Stato: normale])
```

## Azione

```mermaid
flowchart TB
    A([Nuovo stato]) --> B{Quale?}
    B -- intervento --> C[Gestore righe: stacca e blocca]
    C --> D[LED errore]
    D --> E[Registro interventi]
    E --> F[Evento sul bus interno]
    F --> G([Attendi ripartenza])
    B -- avviso --> H[Evento avviso sul bus interno]
    B -- normale --> I[Evento ritorno alla normalità]
```

## Controllo di un cambio di riga

```mermaid
flowchart TB
    A([Gestore righe chiede un cambio]) --> B{Uscita in intervento?}
    B -- sì --> N([No])
    B -- no --> C{Combinazione vietata?}
    C -- sì --> N
    C -- no --> D{Budget di corrente sufficiente?}
    D -- no --> N
    D -- sì --> S([Sì])
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D1 · Ciclo di sicurezza e filtro di tempo: **ciclo 1 ms, filtro 10 ms; allarme hardware senza filtro**
- D2 · Soglie di corrente su VPORT/righe (corrente data al circuito, non al micro): **limite utente predefinito 300 mA, alzabile da Flow fino al limite fisso; avviso all'80% dell'intervento; Alert hardware a 1,3× il limite utente; limite fisso da misurare (R_ISET 3,6 kΩ)**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 2 · Sicurezza e alimentazione
- Funzionalità: [[funzionalita_blocchi#2 · Sicurezza e alimentazione]]
- Componenti: [[blocchi_software#2 · Sicurezza e alimentazione]]
- Flussi: [[flussi_2_sicurezza]]
- Sequenze: [[sequenze_2_sicurezza]]
- Interno: [[interno_13_alimentazione]]
- Dati: [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_4_salvataggio]]
- [[dati_5_strutture_interne]]


## Permesso di corrente condivisa (PWR-02)

Un cambio verso POWER deve rispettare anche il budget annunciato dalle schede.
Il controllo di permesso non modifica la quota: è ripetuto all'accodamento e al
dispatch. Il dispatch VCC trattiene 300 mA una sola volta per riga, con nuova
verifica della somma; una richiesta concorrente non può sfruttare un permesso
precedente per superare il budget locale conosciuto. Rifiuto: PWR_QUOTA_DENIED,
senza alimentare la riga. Il limite fisso/utente D2 e l'Alert non sono allentati.

La riserva viene liberata solo da readback HiZ riuscito. Né la richiesta OFF,
né il suo ACK, né un errore ambiguo costituiscono prova di disconnessione.
La verifica della chiusura di sicurezza libera le riserve delle righe realmente
confermate isolate. Pubblicazione CAN e aggiornamento dell'inventario restano
fuori dal contesto Safety; questo segnala soltanto la modifica del budget.
