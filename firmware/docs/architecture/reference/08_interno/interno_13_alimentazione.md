---
tipo: architettura
livello: 8
area: [sicurezza]
aggiornato: 2026-12-11
tags: [alimentazione, architettura, area/sicurezza, firmware, interno]
---

# 8.13 · Interno · Misura e budget di alimentazione

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_12_scoperta_topologia]] · Avanti: [[interno_14_salute_diagnostica]]

**Scheda del componente:** [[schede_componenti#Misura e budget alimentazione|Misura e budget alimentazione]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Misura alimentazione

```mermaid
flowchart TB
    A([Ogni 1 ms]) --> B[HAL: leggi V e I di ogni uscita]
    B --> C{Lettura riuscita?}
    C -- no --> D[Errore di misura: Supervisore in prudenza]
    C -- sì --> E[Applica la calibrazione]
    E --> F[Aggiorna la misura per il Supervisore]
    F --> G[Pubblica sul bus interno<br/><small>a frequenza ridotta</small>]
```

## Budget tra schede

```mermaid
flowchart TB
    A([Serve più corrente]) --> B[Somma le quote annunciate dalle altre schede]
    B --> C[Libero = disponibile - quote]
    C --> D{Basta?}
    D -- sì --> E[Riserva e annuncia la nuova quota via CAN]
    E --> F([Supervisore: nuovo limite di quota])
    D -- no --> G([Negato: avviso a Flow])
    H([Quota non più usata]) --> I[Rilascia e annuncia]
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D7 · Chi conosce la corrente totale tra più schede: **la scheda collegata a Flow**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 2 · Sicurezza e alimentazione
- Funzionalità: [[funzionalita_blocchi#2 · Sicurezza e alimentazione]]
- Componenti: [[blocchi_software#2 · Sicurezza e alimentazione]]
- Flussi: [[flussi_2_sicurezza]]
- Sequenze: [[sequenze_2_sicurezza]]
- Interno: [[interno_6_supervisore_sicurezza]]
- Dati: [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_4_salvataggio]]


## Attuazione del budget (PWR-02)

Il totale iniziale è 1500 mA. Il master USB può ricevere un totale diverso tramite
power_set_available_ma; il parametro utente locale 0x11 continua a essere la soglia
D2 della corrente reale. Una scheda controllata attraverso CAN non annuncia un
totale: available_ma=0 significa soltanto «nessun totale fornito».
I totali non nulli sono scelti per UID confermato più basso, anche con più master.

power_request_quota/power_release_quota gestiscono riserve manuali distinte dalle
riserve di riga. I contatori e la somma usano controlli senza avvolgimenti a 16 bit.
Safety controlla senza consumare quota quando valuta il permesso. Prima di inviare
il vero comando VCC riserva una sola volta 300 mA per quella riga, ricontrollando
la disponibilità dopo la coda. La riserva resta anche durante HAL_BUSY o una
scrittura ambigua. Una scrittura OFF accettata non basta a liberarla: serve la
lettura effettiva HiZ, compresa la verifica della chiusura di sicurezza.

Solo il contesto CAN codifica e pubblica il soggetto 1990; gli altri contesti
segnalano una versione cambiata e lo risvegliano. L'annuncio avviene a ogni
modifica e ogni secondo; la congestione conserva la modifica da ritentare.
Le quote delle 31 identità remote sono vincolate al lifetime GetInfo e al primo
timestamp HAL del messaggio. Annunci non confermati, futuri, malformati o più
vecchi di 3 s non possono modificare la contabilità. Se il peer continua a essere
presente ma non rinnova la quota entro 3 s, non si presume libera la sua corrente:
nuove richieste sono negate fino al rinnovo o alla perdita dell'identità.

Un osservatore, chiamato fuori dal lock del budget e solo da CAN, aggiorna la
quota nell'inventario della medesima identità. Il rifiuto PWR_QUOTA_DENIED è
segnalato anche nel log di Flow al massimo una volta al secondo: arg0 è la
richiesta in mA, arg1 il totale in mA oppure -1 per annunci incerti.
Questo protocollo di somma annunciata non serializza richieste simultanee su
schede diverse. Misura reale, Alert e protezioni D2 restano indipendenti.
Le prove elettriche con alimentazione condivisa restano nel collaudo finale.
