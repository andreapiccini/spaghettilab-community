---
tipo: architettura
livello: 8
area: [misura]
aggiornato: 2026-12-11
tags: [architettura, area/misura, firmware, interno, misura]
---

# 8.10 · Interno · Misuratore e generatore

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_9_gestore_righe]] · Avanti: [[interno_11_accesso_io]]

**Approfondimento:** [[misura_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Misuratore e generatore|Misuratore e generatore]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Misuratore

```mermaid
flowchart TB
    A([Richiesta: riga, tipo, parametri]) --> B{Riga in ingresso?}
    B -- no --> E([Errore])
    B -- sì --> C{Risorsa di misura libera?}
    C -- no --> E2([Errore: occupata])
    C -- sì --> D[Riserva la risorsa]
    D --> F{Tipo}
    F -- "livello o tensione" --> G[HAL: lettura singola]
    F -- "fronti, frequenza, impulsi" --> H[HAL: cattura per una finestra]
    F -- continua --> I[HAL: lettura a intervallo]
    F -- "cattura per Flow" --> J[[Cattura]]
    G & H --> K[Pubblica e libera la risorsa]
    I --> L[Pubblica ogni valore finché non arriva lo stop]
```

## Cattura

```mermaid
flowchart TB
    A([Righe, velocità, durata, trigger]) --> B[Riserva il buffer<br/><small>512 KB</small>]
    B --> C[HAL: campiona in un anello]
    C --> D{Trigger arrivato?}
    D -- no --> C
    D -- sì --> E[Continua per la parte dopo il trigger]
    E --> F[Ferma la cattura]
    F --> G[Manda a Flow a blocchi]
    G --> H([Libera il buffer])
```

## Generatore

```mermaid
flowchart TB
    A([Riferimento o onda quadra]) --> B{Riga pronta e uscita libera?}
    B -- no --> E([Errore])
    B -- sì --> C{Tipo}
    C -- riferimento --> D[HAL: uscita al valore] --> F[Misuratore: valore reale] --> G([Pubblica il valore reale])
    C -- "onda quadra" --> H{Frequenza possibile?}
    H -- no --> E
    H -- sì --> I[HAL: PWM con frequenza e duty] --> J([Attiva fino allo stop])
```

## Collegamenti
### Area 3 · Misura e generazione
- Funzionalità: [[funzionalita_blocchi#3 · Misura e generazione]]
- Componenti: [[blocchi_software#3 · Misura e generazione]]
- Flussi: [[flussi_3_misura]]
- Sequenze: [[sequenze_3_misura]]
- Dati: [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_5_strutture_interne]]


## Arresto del generatore non confermato · 15/12/2026

Un errore ADC, incluso HAL_BUSY, richiede subito l'azzeramento: non mantiene
il riferimento attivo per500ms senza controllo. Diverso il caso in cui sia
lo spegnimento stesso a restare occupato o in errore. Il generatore conserva
la proprietà dell'uscita e riprova, senza ammettere nuovi avvii.

Dal primo tentativo di arresto decorrono500ms, usando l'orologio locale64bit.
Richieste di cancellazione o Stop ripetute non spostano il termine. Se al primo
giro Runtime a scadenza lo spegnimento non è confermato, il generatore chiama
il supervisore con HAL_TIMEOUT/PART_RUNTIME: inibizione delle uscite, capsula
di errore e riavvio richiesto. I heartbeat Runtime continuano anche durante
questa attesa, quindi il normale controllo dei contesti non bastava a rilevarla.

La nuova condizione resta bloccata anche se la richiesta di riavvio ritorna;
non dichiara il generatore libero né completa l'operazione non confermata.
Un recupero prima del termine conferma invece lo spegnimento normalmente.
Nessun nuovo task, buffer o allocazione PSRAM; riusato il timestamp che non
serve più al campionamento durante l'arresto. Limiti di corrente,5ms di
assestamento e controllo ogni10ms invariati. Il limite è verificato nel modello
al giro Runtime, non certifica una latenza fisica end-to-end di500ms.


## Guadagno ADC di riga effettivamente applicato · 15/12/2026

0x0063 contiene un f32 reale0,9..1,1 (default1), non900..1100: quelli sono
i limiti dei metadati in milli-unità. Prima il parametro era salvato ma non
usato dalle letture di riga. Ora una funzione condivisa legge una copia
coerente dalla cache e applica il guadagno una sola volta dopo i mV della HAL.
Lo usano letture I/O, medie/cache/pubblicazioni del misuratore, lettura e
controllo del carico del generatore, verifica alimentazione/massa delle righe
e trigger/campioni delle catture analogiche. Il comando di uscita GEN resta
invariato, come i campioni digitali. Nessun accesso NVS durante le misure.

Ogni cattura conserva il guadagno iniziale per tutti i campioni e il trigger:
una modifica di collaudo durante l'acquisizione vale solo dalla successiva.
I limiti precedenti dei consumatori restano; nessun ritaglio di valori fuori
intervallo o riduzione di buffer. La verifica di alimentazione conserva le
sue tolleranze e le prove3,3V; non certifica la portata fisica dell'ADC.
Il ripristino di fabbrica conserva ancora0x0060..0x006F, incluso questo valore.


## Ripristino GPIO dopo ADC e uso esclusivo dei pin · 15/12/2026

La configurazione ADC del driver SDK disabilita ingresso digitale e pull.
La HAL ora configura il canale a ogni lettura e ripristina l'ultima richiesta
di ingresso prima di consegnare il valore, anche dopo errori/ADC2 occupato.
Non ripristina una vecchia uscita: ADC rifiuta pin pilotati o già posseduti
da PWM, impulsi, cattura fronti o campionamento digitale.

Una parola atomica per riga coordina proprietà, configurazione e guasti. Una
richiesta di ingresso durante la misura invalida stabilmente quell'acquisizione,
anche tornando allo stesso modo iniziale. I/O digitale e avvio ADC non hanno
una finestra tra controllo e uso. La richiesta di ingresso registra il modo
più recente e tenta subito il cambio direzione senza attendere un proprietario
bloccato nel driver; se non può confermare la configurazione ritorna occupato.
Un errore di ripristino blocca nuovi usi finché una configurazione di ingresso
riesce. Nessuno spegnimento o ripristino non confermato diventa un successo.

ADC continuo conserva il pin fino alla conferma di stop e distruzione del
driver. Anche PWM/cattura/impulsi mantengono il pin durante pulizie fallite;
gli avvii non ammessi annullano le prenotazioni parziali. I worker di cattura
e stream conservano l'errore di ripristino nella notifica finale. Nessuna
riduzione di righe, buffer o frequenze e nessun nuovo task/allocazione PSRAM.
