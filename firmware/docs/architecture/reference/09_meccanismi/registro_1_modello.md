---
tipo: architettura
livello: 9
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, firmware, meccanismi, registro]
---

# 9.3.1 · Registro dispositivi · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[scheduler_4_esempi]] · Avanti: [[registro_2_topologia]]

**Parte da:** [[interno_8_registro_dispositivi]] · [[interno_12_scoperta_topologia]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il Registro dispositivi sa quali dispositivi esistono, dove stanno e in che stato sono. È il motivo per cui il programma non deve sapere su quale scheda sta un sensore.

## Parole

| Parola | Significato | Esempio |
|--------|-------------|---------|
| Classe | Contratto: cosa sa fare un tipo di dispositivo | "sensore di temperatura": leggi temperatura |
| Driver | Implementazione per un modello preciso, in bytecode | driver del modello X su bus |
| Dispositivo | Un oggetto reale collegato | il sensore sulla riga 3 |
| Id logico | Numero con cui il programma lo chiama | `greenhouse_temp` = 12 |
| Collegamento | Dove è attaccato | bus, indirizzo, righe usate |

## Voce del registro

| Campo | Contenuto |
|-------|-----------|
| Id logico | dato da Flow |
| Id classe | un numero dal catalogo in Flow; il firmware non lo interpreta ([[dati_6_classi_dispositivo]]) |
| Dove | questa scheda oppure id di un'altra scheda |
| Driver | solo se locale |
| Collegamento | solo se locale |
| Segnali | quelli che il dispositivo pubblica |
| Stato | vedi sotto |
| Tentativi | errori consecutivi |

## Stati del dispositivo

```mermaid
stateDiagram-v2
    [*] --> Dichiarato: topologia applicata
    Dichiarato --> Avvio: locale, driver avviato
    Dichiarato --> Atteso: remoto
    Avvio --> Pronto: prima lettura buona
    Atteso --> Pronto: primo valore ricevuto
    Pronto --> Errore: tentativi oltre il limite
    Errore --> Pronto: lettura buona
    Pronto --> NonRaggiungibile: scheda sparita
    Atteso --> NonRaggiungibile: scheda assente
    NonRaggiungibile --> Pronto: scheda torna e pubblica
    Pronto --> [*]: programma fermato
```

## Regole

| # | Regola |
|---|--------|
| R1 | Il programma usa solo id logici e funzioni della classe; il controllo sulla classe lo fa Flow, la scheda controlla solo i comandi accettati dal driver |
| R2 | Locale o remoto lo decide il Registro, dalla topologia |
| R3 | Un dispositivo ha un solo driver attivo, sulla sua scheda |
| R4 | Lo stato del dispositivo è anche un segnale, così il programma può reagire |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_6_classi_dispositivo]] · [[dati_5_strutture_interne]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_8_registro_dispositivi]]

