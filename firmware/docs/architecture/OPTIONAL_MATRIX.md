# Contratto della variante con matrice opzionale

Revisione normativa DEC-MATRIX-20261216, confermata dall'utente il 16 dicembre
2026. Integra SYS-02, ROW/GEN e il contratto Flow; lo snapshot `reference/` resta
immutato. Non è un'approvazione per altre modifiche architetturali.

## Identificazione e avvio

U77 TCA9555 viene assemblato soltanto insieme a U76 CH446Q. U77 controlla
esclusivamente RST, DAT, CS/CK e STB della matrice; gli altri dodici GPIO non
sono collegati. Il branch `wire-matrix` (`510e92eb8c0ea0c8b7efd1b52e9137febe20bdac`)
contiene questo circuito; `backbone-55x55` (`9027140afcb304293ae7fe50d7bbc71e04798c93`)
è privo della matrice. A2/A1 a massa e A0 alto selezionano l'indirizzo 0x21.
La corrispondenza U77/CH446 è un vincolo di assemblaggio confermato dall'utente:
un ACK non costituisce da solo una prova elettrica della CH446.

All'avvio, prima dei contesti applicativi, la presenza parte UNKNOWN. Restano
obbligatori INA226 0x40 e i gate U25 0x20/U73 0x22. La sonda dedicata di U77
classifica soltanto il NACK esplicito come ABSENT; ACK significa PRESENT.
Timeout, driver/bus guasto e completamenti non validi mantengono Recupero.
Non riclassificare come assente un componente già rilevato presente e poi guasto.
Non usare il risultato di una normale lettura registri per questa distinzione:
la mappatura storica dei trasferimenti aggrega più stati SDK in HAL_NO_ACK.

`hal_bus_probe` usa il worker/coda esistenti, con descrittore privato senza
payload e completamento di lunghezza zero. Non alloca un handle nella cache
I2C. `hal_bus_transfer` continua a rifiutare transazioni vuote. La cache atomica
HAL rows espone UNKNOWN/ABSENT/PRESENT; setter soltanto di avvio, getter da
ogni contesto senza I/O. Non è configurabile da Flow o programmi.

## Funzioni disponibili

ABSENT è una variante normale, senza SYS_HARDWARE_CHECK per quel solo motivo.
NET/Y7 e il riferimento analogico bufferizzato sono HAL_NOT_SUPPORTED.
L'isolamento della matrice assente completa come già isolato, senza accessi
I2C; conserva correlazione e gestione coda piena. UNKNOWN vieta connect.
Gate, alimentazione/protezioni, GPIO, ADC, PWM diretto e dispositivi esterni
restano soggetti ai propri controlli e non vengono disabilitati con U77.
Una richiesta manuale mista viene verificata interamente prima di ammetterla,
poi ricontrollata al confine Runtime: nessuna modifica parziale delle altre righe.

## Contratto Flow e interfaccia

Campi additivi di `Info`, schema autorevole `definitions/flow.proto`:

| Campo | Tag | Significato |
|---|---:|---|
| optional_hardware_known | 11 | classificazione completata, diversa da UNKNOWN |
| matrix_available | 12 | variante PRESENT, offre le primitive NET/Y7 esistenti |
| buffered_reference_available | 13 | riferimento analogico interno bufferizzato disponibile |

Protocol version resta 1; tag precedenti, ISA, capacità, partizioni e formato
persistente non cambiano. Un client legacy può ignorare i campi; il firmware
rifiuta comunque le operazioni incompatibili. Un nuovo client offre connessioni
elettroniche solo con known AND matrix_available, e il riferimento interno solo
con anche buffered_reference_available. Campi mancanti/UNKNOWN: non offrire
queste funzioni. Rileggere Info per ogni scheda/sessione e cancellare la cache
alla disconnessione o a handshake fallito; nessuna ereditarietà dal gateway.
Capacità non equivale a permesso operativo: proprietà, modalità e Safety restano
obbligatorie. Il flag non annuncia connessioni arbitrarie fra tutti i crosspoint.
Non nascondere DAC esterni o PWM diretto soltanto perché manca la matrice.

Il client di riferimento `tools/flow_cli.py` applica questo filtro e il comando
`info` lo visualizza. Il vecchio frontend `software/flow` usa un altro protocollo
CBOR: questa modifica non ne realizza la migrazione. La futura GUI Flow deve
integrare questo contratto in selettori e Planner; non è attestata qui una GUI
nuova implementata o collaudata.

Per prove, immagine fisica e limiti leggere [MATRIX_VARIANT.md](../../tools/MATRIX_VARIANT.md).
