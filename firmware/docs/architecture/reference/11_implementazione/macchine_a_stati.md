---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-11
tags: [architettura, firmware, implementazione, stati]
---

# 11.3 · Implementazione · Macchine a stati

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[interfacce_blocchi]] · Avanti: [[catalogo_errori]]

## Riga · [[interno_9_gestore_righe]]

```mermaid
stateDiagram-v2
    [*] --> Libera
    Libera --> InCambio: configura
    Collegata --> InCambio: nuovo modo
    InCambio --> Collegata: come atteso
    InCambio --> Guasto: non come atteso
    Collegata --> Bloccata: intervento Sicurezza
    Bloccata --> Collegata: ripartenza
    Guasto --> Libera: ripartenza
    Collegata --> Libera: Hi-Z
```

**Nel codice:** tipo `RowState` · Libera = `FREE` · InCambio = `CHANGING` · Collegata = `CONNECTED` · Bloccata = `LOCKED` · Guasto = `FAULT`

## Pacchetto (programma) · [[interno_7_caricatore]]

```mermaid
stateDiagram-v2
    [*] --> Vuoto
    Vuoto --> InRicezione: load_begin
    InRicezione --> InVerifica: load_end
    InVerifica --> Rifiutato: non valido
    InVerifica --> InProva: valido
    InProva --> Attivo: prova superata
    InProva --> Rifiutato: errore, torna al precedente
    Attivo --> Fermo: ferma
    Fermo --> Attivo: avvia
    Rifiutato --> [*]
```

**Nel codice:** tipo `PackageState` · Vuoto = `EMPTY` · InRicezione = `RECEIVING` · InVerifica = `VERIFYING` · InProva = `TRIAL` · Attivo = `ACTIVE` · Fermo = `STOPPED` · Rifiutato = `REJECTED`

## Protothread · [[interno_2_scheduler]]

```mermaid
stateDiagram-v2
    [*] --> Pronto: avvia
    Pronto --> InEsecuzione: turno
    InEsecuzione --> Pronto: N istruzioni o YIELD
    InEsecuzione --> InAttesa: attesa tempo o topic
    InAttesa --> Pronto: risveglio o timeout
    InEsecuzione --> InPausa: breakpoint o pausa
    InPausa --> Pronto: continua
    InEsecuzione --> Errore: trap
    InEsecuzione --> Finito: HALT
    Errore --> [*]
    Finito --> [*]
```

**Nel codice:** tipo `ProtothreadState` · Pronto = `READY` · InEsecuzione = `RUNNING` · InAttesa = `WAITING` · InPausa = `PAUSED` · Errore = `ERROR` · Finito = `DONE`

## Dispositivo · [[interno_8_registro_dispositivi]]

```mermaid
stateDiagram-v2
    [*] --> Avvio
    Avvio --> Pronto: driver avviato
    Pronto --> Riprova: errore o valore vecchio
    Riprova --> Pronto: valore buono
    Riprova --> Errore: tentativi esauriti
    Riprova --> NonRaggiungibile: scheda sparita
    NonRaggiungibile --> Pronto: scheda tornata
    Errore --> Avvio: riavvia
    Pronto --> NonPresente: rimosso a caldo
    NonPresente --> Avvio: inserito
```

**Nel codice:** tipo `DeviceState` · Avvio = `STARTING` · Pronto = `READY` · Riprova = `RETRYING` · Errore = `ERROR` · NonRaggiungibile = `UNREACHABLE` · NonPresente = `ABSENT`

## Scheda e modalità · [[interno_15_avvio_impostazioni]]

```mermaid
stateDiagram-v2
    [*] --> Avvio
    Avvio --> Recupero: hardware non ok
    Avvio --> Sicura: crash ripetuti o richiesta
    Avvio --> Normale: programma salvato
    Avvio --> Idle: nessun programma
    Idle --> Normale: carica e avvia
    Normale --> Attesa: ferma
    Attesa --> Normale: avvia
    Normale --> Idle: elimina
    Attesa --> Idle: elimina
    Normale --> Sicura: riavvia in sicura
    Sicura --> Attesa: conferma da Flow
    Sicura --> Idle: elimina
    Normale --> Aggiornamento: fw_begin
    Idle --> Aggiornamento: fw_begin
    Aggiornamento --> Avvio: riavvio
    Normale --> Avvio: watchdog
```

**Nel codice:** tipo `BoardMode` · Avvio = `BOOT` · Idle = `IDLE` · Normale = `NORMAL` · Attesa = `STANDBY` · Sicura = `SAFE` · Recupero = `RECOVERY` · Aggiornamento = `UPDATING`

## Scheda remota (vista da un'altra) · [[interno_4_ponte_can]]

```mermaid
stateDiagram-v2
    [*] --> Sconosciuta
    Sconosciuta --> Presente: presenza ricevuta
    Presente --> Silenziosa: presenza in ritardo
    Silenziosa --> Presente: presenza ricevuta
    Silenziosa --> Sparita: tempo scaduto
    Sparita --> Presente: presenza ricevuta
```

**Nel codice:** tipo `RemoteBoardState` · Sconosciuta = `UNKNOWN` · Presente = `PRESENT` · Silenziosa = `SILENT` · Sparita = `LOST`

### Transizioni riservate al flusso firmware (FW-01)

La matrice delle richieste generiche resta quella sopra. Il flusso firmware
aggiunge ingressi protetti Attesa/Sicura → Aggiornamento, soltanto dopo la
barriera Runtime e la conferma fisica Hi-Z; non deve avviare un programma fermo
per poterlo aggiornare. L'errore/interruzione prima del commit può uscire da
Aggiornamento verso Attesa se la VM è ancora collegata, oppure Idle se assente.
Queste uscite richiedono la conclusione della barriera e mantengono il programma
fermo. Un programma salvato ma non caricato resta tale. Il percorso riuscito
resta Aggiornamento → Avvio con slot in prova. I test USB esercitano questi
percorsi separatamente dalla matrice delle richieste generiche.

## Aggiornamento firmware · [[interno_16_aggiornamento_firmware]]

```mermaid
stateDiagram-v2
    [*] --> Inattivo
    Inattivo --> InRicezione: fw_begin
    InRicezione --> Rifiutato: immagine non valida
    InRicezione --> DaProvare: fw_end valido
    DaProvare --> Confermato: avvio completo
    DaProvare --> Ritorno: avvio fallito
    Ritorno --> Inattivo: versione precedente
    Confermato --> Inattivo
    Rifiutato --> Inattivo
```

**Nel codice:** tipo `FirmwareUpdateState` · Inattivo = `IDLE` · InRicezione = `RECEIVING` · DaProvare = `PENDING_TRIAL` · Confermato = `CONFIRMED` · Ritorno = `ROLLBACK` · Rifiutato = `REJECTED`
