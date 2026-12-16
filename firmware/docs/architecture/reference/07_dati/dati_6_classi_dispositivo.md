---
tipo: architettura
livello: 7
area: [dispositivi]
aggiornato: 2026-12-12
tags: [architettura, area/dispositivi, dati, classi, firmware]
---

# 7.6 · Dati · Classi di dispositivo

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_5_strutture_interne]] · Avanti: [[dati_7_codifica_bytecode]]

> **Validato da Andrea l'11/12/2026.** Le 19 classi sono solo il **catalogo iniziale** (8 nella v1): il sistema è fatto per crescere con sensori che oggi non conosciamo.

## Classe e driver

| | Classe | Driver |
|---|--------|--------|
| Cos'è | Il contratto: grandezze, comandi, eventi, parametri | Bytecode che realizza una o più classi per un sensore preciso |
| Chi la definisce | Noi, nel catalogo delle classi | Chiunque, in Flow |
| Cosa vede il programma | Solo la classe | Niente |
| Cambia quando | Mai, si aggiunge soltanto | Cambia il componente |

```mermaid
classDiagram
    class Temperature {
        temperature : °C
        interval_ms
    }
    class Humidity {
        humidity : %
    }
    class DriverA["Driver sensore A"]
    class DriverB["Driver sensore B"]
    Temperature <|.. DriverA
    Temperature <|.. DriverB
    Humidity <|.. DriverB
```

Un driver che misura due cose (es. temperatura e umidità) realizza due classi.

## Il firmware non conosce le classi

Le classi esistono solo in Flow. Il firmware vede solo segnali, comandi ed eventi generici, ognuno con numero, tipo e unità.

```mermaid
flowchart LR
    CAT["Catalogo delle classi<br/><small>file versionato in Flow</small>"] --> FLOW["Flow: blocchi, controlli, compilazione"]
    FLOW -- "pacchetto: driver + descrittori<br/>(numeri, tipi, unità)" --> FW["Firmware"]
    FW --> GEN["Segnali, comandi, eventi generici"]
```

| Chi | Cosa sa delle classi |
|-----|----------------------|
| Catalogo | Tutto: nomi, grandezze, unità, comandi, eventi, parametri, versione |
| Flow | Usa il catalogo per i blocchi e per controllare il programma prima dell'invio |
| Firmware | Solo i descrittori nel pacchetto: id classe (un numero che non interpreta), segnali, comandi accettati, eventi |

Conseguenza: **una classe nuova non richiede un nuovo firmware.** Basta aggiornare il catalogo in Flow.

## Come si usa

| Cosa | Come | Dove |
|------|------|------|
| Grandezza | Un segnale per istanza e grandezza, es. `greenhouse_1.temperature` | [[interno_3_bus_interno]] (→ cap. 8) |
| Comando | Servizio `SYSCALL` "comando dispositivo" con istanza, numero del comando, argomenti | [[dati_1_bytecode]] |
| Evento | Segnale evento per istanza, es. `button_1.pressed` | [[interno_3_bus_interno]] (→ cap. 8) |
| Parametro | Valore scritto all'avvio dalla configurazione o con un comando | [[interno_8_registro_dispositivi]] (→ cap. 8) |
| Posizione | La sceglie il registro: locale o altra scheda | [[interno_8_registro_dispositivi]] (→ cap. 8) |

## Il catalogo è un dato

- Un file descrittivo versionato in Flow (YAML, D44). Da qui Flow genera i blocchi; al firmware arrivano solo numeri e descrittori dentro il pacchetto.
- Ogni classe ha un id a 16 bit e una versione; grandezze, comandi ed eventi hanno un numero dentro la classe.
- Si cresce solo per aggiunta: una classe o un comando pubblicato non cambia mai significato.
- Il catalogo si aggiorna con Flow, senza toccare il firmware.

## Più classi in un driver

Un driver può realizzare più classi (es. temperatura e umidità). In Flow compare come **un solo oggetto con più uscite**; sulla scheda ogni grandezza resta un segnale a sé.

## Classe Generico

Nel codice e nel catalogo: `Generic`. Per un dispositivo che non rientra in nessuna classe.

| Voce | Come funziona |
|------|---------------|
| Grandezze, comandi, eventi | Li dichiara il driver: nome, tipo, unità |
| In Flow | Blocchi generici "leggi grandezza", "manda comando" |
| Sulla scheda | Nessuna differenza: segnali, comandi ed eventi come gli altri |

## Espandere il catalogo

```mermaid
flowchart LR
    G["Driver Generico<br/><small>utente o community</small>"] --> U["Usato e provato"]
    U --> P["Promozione: proposta di classe<br/><small>nome, grandezze, unità, comandi, eventi</small>"]
    P --> V{"Rispetta le regole?"}
    V -- sì --> C["Nuova classe nel catalogo<br/><small>id nuovo, versione 1</small>"]
    V -- no --> G
    C --> D["Il driver Generico diventa driver della classe"]
```

| Regola di compatibilità | Perché |
|-------------------------|--------|
| Una classe nuova ha un id nuovo, mai riusato | I programmi vecchi non cambiano significato |
| Si aggiungono grandezze, comandi ed eventi, mai si tolgono o cambiano | Un programma scritto per la versione 1 funziona con la 2 |
| Nomi e unità seguono le regole delle unità (sotto) | Classi simili restano confrontabili |
| Una classe che ne copre un'altra la estende, non la duplica | Niente doppioni |
| Gli id delle classi della community stanno in un intervallo separato da quelle ufficiali | Nessun conflitto quando una classe diventa ufficiale |

## Unità

SI, con eccezioni ammesse dove più comode: °C, hPa, %RH, mm, lx.

## Parte comune a tutte le classi

| Tipo | Nome | Note |
|------|------|------|
| Grandezza | `status` | pronto, non raggiungibile, errore |
| Parametro | `interval_ms` | ogni quanto pubblicare (sensori) |
| Comando | `restart` | reinizializza il dispositivo |
| Evento | `error` | con codice, vedi [[catalogo_errori]] (→ cap. 11) |

## Catalogo iniziale

Accanto al nome italiano (quello che si vede in Flow) c'è il nome nel catalogo, in inglese, come i nomi di grandezze, comandi ed eventi.

19 classi, di cui 8 nella v1 (D44). Le altre restano nel catalogo per dopo.

### Sensori

| Classe | Grandezze (unità) | Comandi | Eventi | Parametri |
|--------|-------------------|---------|--------|-----------|
| Temperatura `Temperature` | `temperature` (°C) | — | `threshold` | soglia, isteresi |
| Umidità `Humidity` | `humidity` (%RH) | — | `threshold` | soglia, isteresi |
| Pressione `Pressure` | `pressure` (hPa) | — | `threshold` | soglia |
| Distanza `Distance` | `distance` (mm) | — | `near` | soglia |
| Luce `Light` | `illuminance` (lx) | — | `threshold` | soglia |
| Movimento `Motion` | `acceleration` (m/s², 3 assi), `rotation` (°/s, 3 assi) | `calibrate` | `shock` | fondo scala |
| Ingresso digitale / pulsante `DigitalInput` | `level` (0/1) | — | `pressed`, `released`, `long_press` | debounce, tempo pressione lunga |
| Ingresso analogico `AnalogInput` | `value` (0–1), `voltage` (V) | — | `threshold` | scala, offset |
| Corrente / tensione `PowerMonitor` | `current` (A), `voltage` (V), `power` (W) | `reset` | `threshold` | shunt, fondo scala |
| Encoder `Encoder` | `position` (passi), `speed` (passi/s) | `reset` | `revolution` | passi per giro |
| Gas / qualità aria `AirQuality` | `concentration` (ppm) | `calibrate` | `threshold` | soglia |

### Attuatori

| Classe | Grandezze (unità) | Comandi | Eventi | Parametri |
|--------|-------------------|---------|--------|-----------|
| Uscita digitale / relè `DigitalOutput` | `status` (0/1) | `on`, `off`, `toggle`, `pulse(ms)` | — | logica invertita |
| LED `Led` | `brightness` (0–1) | `on`, `off`, `brightness(v)`, `blink(ms)` | — | — |
| LED indirizzabile `AddressableLed` | `led_count` | `color(i, r, g, b)`, `fill(r, g, b)`, `show` | — | numero di LED, ordine colori |
| Motore DC `DcMotor` | `speed` (−1…1) | `speed(v)`, `stop`, `brake` | `stalled` | rampa |
| Motore passo-passo `StepperMotor` | `position` (passi) | `go_to(p)`, `move(n)`, `speed(v)`, `stop`, `zero` | `arrived` | passi per giro, accelerazione |
| Servo `Servo` | `angle` (°) | `angle(a)`, `release` | — | angolo min / max |
| Buzzer `Buzzer` | — | `tone(hz, ms)`, `mute` | `done` | — |
| Display `Display` | `width`, `height` | `clear`, `text(x, y, t)`, `pixel(x, y, c)`, `rect(…)`, `show` | — | rotazione, luminosità |

## Collegamenti
- Funzionalità: cosa deve fare (cap. 3) — prima, per ripassare: [[funzionalita_blocchi#4 · Dispositivi]]
- Blocchi: chi lo fa (cap. 4) — prima, per ripassare: [[blocchi_software#4 · Dispositivi]]
- Forma dei dati (cap. 7): [[dati_1_bytecode]] · [[dati_5_strutture_interne]]
- Dentro il componente (cap. 8) — più avanti: [[interno_8_registro_dispositivi]] · [[interno_3_bus_interno]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D44 · Classi della v1 e file condiviso: **temperatura, umidità, pressione, distanza, luce, ingresso digitale, PWM/LED, servo; un solo file YAML**
- D37 · Comandi ai dispositivi: **servizio SYSCALL**
- D45 · Display e audio: **fuori dalla v1**
- D61 · Classi: **validate; le 19 sono il catalogo iniziale**
- D62 · Firmware e classi: **il firmware non conosce le classi, solo segnali, comandi ed eventi generici con numero, tipo e unità**
- D63 · Espansione: **catalogo versionato in Flow, cresce per aggiunta senza nuovo firmware; classe Generico e promozione Generico → classe**
- D64 · Unità e più classi: **SI con eccezioni comode (°C, hPa, %RH, mm, lx); un driver può realizzare più classi, in Flow un oggetto con più uscite**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
