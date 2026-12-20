# Core 1: attesa inattiva R2

La R2 approvata è mantenuta dopo il confronto sulla scheda e le regressioni software. Evita di ricontrollare tutti i servizi a ogni giro quando risultano inattivi. Il risultato viene invalidato appena arriva un evento. I servizi continuano a eseguire tutti i loro giri; l’attesa massima sulla coda è 2 ms soltanto senza lavoro pendente.

| Misura | Prima | R2 | Variazione |
|---|---:|---:|---:|
| Core 0, diagnostica attiva | 45,55% | 43,15% | −2,40 punti |
| Core 1, diagnostica attiva | 38,11% | 27,49% | −10,62 punti |
| Giri Runtime al secondo | 519,88 | 336,66 | −35,24% |
| Occupazione aggregata, diagnostica disattivata | 41,87% | 35,65% | −6,23 punti |

I primi due valori confrontano due modalità dello stesso binario e dello stesso avvio. Il valore aggregato confronta il prodotto ordinario con il riferimento fresco. **Le percentuali separate dei core non sono state misurate nella versione senza diagnostica.** Non sommare questi risultati ai tentativi scartati o a prove con strumenti diversi.

## Banco e immagini

Scheda B, UID 30962499065124, USB singola, altre schede separate, nessun applicativo, peer o carico, 240 MHz. U77/CH446 assente: variante normale senza matrice. Ogni segmento CPU dura 60 secondi; il riscaldamento è separato nei controller. Nessun servizio CAN o di sicurezza disattivato.

- Diagnostica attiva: sorgente `2825ae4`, immagine `24dbd6058be6d92d6597b32316bf23d5df623fb08d73fe131eb21de7eed77f9a`, 1449808 byte, avvio 159. Confronto originale 1 ms senza guardie contro R2 a 2 ms. Tabella dei livelli ripristinata; 26 finestre valide per modalità e nessun riavvio nei segmenti. La successiva correzione della notifica Hello non è inclusa in queste percentuali separate.
- Prodotto finale: sorgente `db0e287`, immagine `ebd7a15beb03209863f630350313f3ca167688b5e9f9ddd5548a49fb54d7584c`, 1442576 byte. Tutte le sei sonde disattivate. Configurazione SDK identica, checksum e verifiche IRAM passati. OTA di 81,78 s con conferma di avvio osservata; 31 campioni in 60 s, occupazione 35–36%, avvio 161 stabile.
- Riferimento ordinario: `2716e7eaff649078942ad70e2d4db136a10b6d8b2827846b06001958d3cb315e`, già ripristinato e nuovamente misurato prima di R2: 41,8710% aggregato.

Non è attestato un nuovo readback SDK o numero di sequenza dello slot. Ricompilare su un altro PC produce un nuovo artefatto da verificare: non eredita automaticamente il collaudo di questo hash.

## Perché il risparmio è reale

La prima integrazione R1 ripeteva circa 330 µs di scansioni per giro e non migliorava il prodotto ordinario: 42,2903% contro 41,8710%. È scartata. R2 riutilizza il risultato di inattività 19968 volte e lo rivaluta 112 volte, circa lo 0,56% dei giri osservati. La fase di scelta dell’attesa passa da circa 37 a 43 µs, contro i 333–335 µs di R1. Sono tempi trascorsi inclusivi di interrupt e attese, non CPU esclusiva.

Il flag privato occupa un byte nell’oggetto; il totale delle sezioni statiche del prodotto non cresce nel layout provato. Nessun nuovo heap, task, coda o dimensionamento di buffer e stack. Runtime resta a 16384 byte. Frame esistenti invariati; helper target massimo 48 byte e budget annidato 160 su 256 byte. La sottoscrizione SafetyState usa uno slot del pool già allocato, riutilizzando il subscriber delle impostazioni delle righe.

## Verifiche e problemi corretti

Sono passati 156 gruppi SIM normali e 156 con ASan/UBSan, più 38 scenari nativi concorrenti per ciascun profilo normale e sanitizzato. Sono verifiche di correttezza, non misure simulate della CPU. Otto casi del decoder portabile e la parità con entrambi i raw fisici sono passati.

I casi mirati coprono mailbox capture/recorder prima della riserva hardware, richieste remote con inventario vuoto, replay conservato, righe e fault, coda di risveglio piena e tutti i 16 posti della coda comandi.

Sono stati conservati e risolti questi problemi:

1. La notifica di connessione occupava un posto comandi con CMD_DEBUG. Ora connect invia soltanto un risveglio; disconnect mantiene il comando di confine. Il test esistente della capacità completa passa senza ridurre il limite.
2. Due prove native inducevano una pausa di 5 ms, insufficiente dopo DEC-POWER-10HZ, che ammette una misura vecchia fino a 150 ms. Il fallimento è riprodotto anche sul sorgente precedente `d5cf6ac`. È stata corretta solo la prova usando `POWER_READING_MAX_AGE_US`: verifica sensore raggiungibile, cache realmente scaduta, causa watchdog di Safety, inibizione, taglio VPORT, notifica e arresto della cattura senza dati. Il watchdog di vitalità resta a 50 ms, con controllo ogni 100 ms: può intervenire prima della scadenza Power a 150 ms. In questa pausa dell’intero contesto sono ammessi soltanto gli esiti di cattura MEAS_ROW_NOT_READY o IO_TIMEOUT; il blocco dell’ADC può scadere prima della pulizia. I casi di sensore mancante/lento mantengono l’obbligo PWR_READING_FAILED e il test Safety dedicato verifica la scadenza della cache. Entrambi i casi corretti passano normalmente e con sanitizzatori; gli altri 36 scenari erano già passati. Nessuna soglia del prodotto modificata.
3. Il controller persistente riusava un vecchio modulo Python e falliva nel postprocesso. I segmenti fisici erano completi. I raw originali sono stati rianalizzati separatamente verificando hash, avvio, modalità e copertura, senza ripetere i caricamenti. Usare un nome modulo unico o un processo separato; cambiare solo sys.path non ricarica un modulo.

Sul prodotto finale sono passati due comandi FREE con rilettura e una cattura invalida rifiutata con SYS_INVALID_VALUE; la comunicazione successiva resta valida. Circa 16 ms per FREE e 4 ms per il rifiuto sono tempi USB complessivi, non latenza IRQ. Avvio 161 invariato, tutte le 16 righe isolate, nessuna alimentazione di riga attivata. Porta chiusa regolarmente a fine banco.

Tra la chiusura del vecchio controller e la nuova apertura è stato osservato il passaggio da avvio 159 a 160: causa non stabilita. Nessun reset nei segmenti CPU qualificati, nei comandi funzionali o nel successivo segmento finale OFF.

Il manifest della misura OFF conserva lo stato storico «regressioni da completare». La [decisione finale](evidence/2026-12-20-core1-idle-hint-r2-off/final-decision.json), successiva al consolidamento, ne registra il superamento senza riscrivere il manifest originale.

## Limiti e manutenzione

Questo banco vuoto non dimostra tutte le funzioni elettriche, applicativi attivi, rete fisica o worst case. CPU sotto il 5%, CAN multi-scheda, collaudi originali, PRG-01 e nuova CI rimangono aperti. Nessun criterio originale chiuso; main e release invariati.

Preservare il [contratto Runtime](../docs/architecture/RUNTIME_IDLE_WAIT.md): ogni nuovo lavoro asincrono pubblica prima i dati e poi notifica; una nuova scadenza deve impedire il suggerimento di inattività o invalidarlo. Attese oltre 2 ms, clock a 160 MHz o adattivo e altre ottimizzazioni richiedono un nuovo piano e il consenso pertinente.

[Decisione](QUALIFIED_IDLE_HINT_R2_2026-12-20.json) · [Confronto ON](evidence/2026-12-20-core1-idle-hint-r2-on/comparison.json) · [Regressioni](evidence/2026-12-20-core1-idle-hint-r2-on/consolidation.json) · [Prova OFF](evidence/2026-12-20-core1-idle-hint-r2-off/bench-state.json) · [Comandi fisici finali](evidence/2026-12-20-core1-idle-hint-r2-off/physical-functional-off.json).
