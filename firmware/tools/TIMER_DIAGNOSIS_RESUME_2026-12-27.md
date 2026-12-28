# Timer: stato e diagnosi da cui riprendere

L'obiettivo resta **extra medio e massimo osservato entrambi inferiori a 10 µs**.
Non è ancora raggiunto. Un minuto è uno screening, non una garanzia worst case.

## Riferimento normale conservato

| Variante | Finestre | Campioni | Extra medio | Massimo | Oltre 10 µs |
|---|---:|---:|---:|---:|---:|
| R13, senza sonde | 3 × 60 s | 124.764 | 6,996818 µs | 34 µs | 1.021 |

Preset `timer-round-accounting-candidate`, checkpoint `d7141f4`.
BIN SHA256 `4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f`.
IRAM selezionata: 8.027/8.192 byte, inclusi codice, literal e padding.
CPU aggregata circa 88,57%; circa 42.466 iterazioni di calcolo al secondo.
Sono misure del carico di banco, **non CPU a riposo e non misure per core**.

Banco invariato: una scheda UID `30962499065124`, sola USB, Wi-Fi e Bluetooth
READY, due programmi VM (attese da 1 ms e ciclo aritmetico con publish ogni
1.000 iterazioni). Il pacchetto è `fd32c0568ae6b23912b09994e8d413c932cb1620ecf65b985d2a8412d2e7be4d`.
Non equivale a traffico radio simultaneo con acquisizioni ADC attive.
Nessun campione iniziale viene escluso.

## Cosa è accertato

- L'interrupt arriva normalmente circa 60–69 µs prima della scadenza reale.
  Il preavviso non autorizza l'esecuzione anticipata del programma.
- Nei maggiori eventi di R19/R20, il ritardo precede il ritorno del programma
  allo stato pronto. R20 misura un ingresso tardivo nel checkpoint, mentre
  checkpoint→fine attesa richiede circa 2 µs e fine attesa→pronto circa 1,6 µs.
- Non è l'unico percorso: R22 ha catturato anche un evento con programma
  pronto a circa +2,5 µs e altri 33 µs prima della lettura dell'orologio.
- R17 non rileva selezioni di task vicine ai suoi otto massimi. Il nome del
  task presente in una fotografia vecchia non identifica la causa del picco.
- Il codice permette una finestra fra la lettura di `pending == 0`, il ritorno
  dal checkpoint e l'avvio del servizio successivo. Le fotografie sono
  compatibili con questa finestra; non contengono il PC esatto di ogni evento.
- Il raccordo Entry `deadline_checkpoint` è ancora in flash nel riferimento.
  R23b vede molti interrupt nella sua zona esterna; altri avvengono in Meter
  e nel percorso VM. Non attribuire tutti i picchi a una sola funzione.

## Contatori hardware: risultati e limiti

R25 usava un evento ICache interno non validato per ESP32-S3: il core dichiara
`XCHAL_ICACHE_SIZE=0`, perché la cache appartiene al SoC. I delta zero non
escludono attese di memoria. Questa attribuzione è stata scartata.

R26b e R27 hanno una calibrazione positiva prima della campagna. R27 conta
le attese del percorso istruzioni RAM/ROM/PIF (maschera `0x66`), non soltanto
miss della flash. Nel massimo da 34 µs registra circa 79,37 µs di stallo
nell'intervallo interrupt→lettura, che include circa 63,41 µs prima della
scadenza. Non sono 79 µs di errore aggiuntivo: il dato indica un eccesso
nominale di circa 16 µs anche assegnando agli stalli tutta la finestra iniziale.
Considerare circa 1,5 µs di incertezza dell'ancoraggio e il costo delle letture.

R25 ha anche catturato un evento da 1.512 µs a 5,003741 s dall'inizio. È
conservato, non filtrato. Il collegamento alla conferma del programma o a
scritture flash non è ancora dimostrato.

## Tentativi non adottati

R18b (predicati Meter in IRAM) peggiora il confronto: media 7,052783 µs,
massimo 41 µs, CPU aggregata 89,0566%.

R24 (preavviso 96 µs) mantiene la media a 6,986998 µs, ma lascia un massimo
di 39 µs e riduce il calcolo a 41.019 iterazioni/s, circa il 3,4% in meno.
È stata rimossa: il preavviso maggiore da solo non risolve il problema.

## R28 non adottata

Spostare **soltanto il raccordo Entry invariato** in IRAM. Nessun cambiamento
al corpo C, stack, ordine dei servizi, timeout, capacità, priorità o IRQ.
Non è una dichiarazione di sicurezza durante cache disabilitata: il percorso
di errore conserva le normali chiamate in flash.

Flag `SBB_EXPERIMENT_CHECKPOINT_PREFIX_IRAM`, OFF per default.
IRAM selezionata 8.103/8.192 byte, +76 byte rispetto a R13; DRAM statica
invariata. L’IRAM totale dell’immagine cresce di 256 byte per gli allineamenti,
non di soli 76 byte: usa memoria interna e non è memoria gratuita.
SDK e flag di compilazione identici. BIN candidato:
`8d5b46256e084e3bd604253adfc73b671c9f486a56a24de0fb313adf3373a41b`.

La prova R28 non migliora: media 7,021335 µs, massimo 43 µs, CPU 89,4444%,
calcolo 40.907/s. Il controllo R13 successivo torna a 6,998605 µs, massimo
34 µs, CPU 88,6296% e 42.475/s. **R28 è rimossa e non adottata.**

## Procedura operativa

1. Leggere [lo stato macchina](TIMER_LATEST_STATE_2026-12-27.json) e la ricevuta
   dell'ultimo comando dell'owner USB esclusivo. Non rieseguire comandi già
   consumati e non avviare un secondo proprietario della porta.
2. R29b, R30c, R31 e R32 sono terminate e non selezionate. Prima della prossima
   correzione, correlare il picco al tratto effettivamente interrotto: il nome
   del servizio o un PC letto dopo il risveglio non ne dimostrano la causa.
   Confrontare sempre media, massimo, frequenza dei picchi, CPU e lavoro utile.
3. Se resta un picco, aggiornare cause accertate e piano prima della prossima
   modifica. Preservare tutti i servizi e le soglie. Il target rimane aperto.
4. Prima di fermarsi, ripristinare il normale selezionato con conferma SDK e
   controllo finale. Non lasciare una sonda come firmware definitivo.

I log diagnostici possono riproporre vecchi rapporti: `LogRecord.time_ms` è
in **millisecondi**. Il lettore seleziona il rapporto congelato emesso dopo
il marker di fine campagna, non elimina campioni VM. Conservare anche i
fallimenti dei lettori e delle calibrazioni.

Piani e cronologia in
[PROPOSED_TIMER_RESIDUAL_ATOMIC_2026-12-27.md](../docs/architecture/PROPOSED_TIMER_RESIDUAL_ATOMIC_2026-12-27.md).
Evidenze R17–R27 sotto `tools/evidence/2026-12-27-*`.

## Ultime prove concluse: nessuna nuova variante adottata

| Variante | Media extra | Massimo | CPU aggregata | Esito |
|---|---:|---:|---:|---|
| R29b lookup diretto, due minuti | 6,5866 µs combinati | 47 µs | 88,87–88,91% | Media migliore, picchi/CPU non migliorati |
| R30c separazione debug/fast | 7,0854 µs | 28 µs | 88,98% | Recupera 768 B ma non migliora media/CPU |
| R31 guardia coda Capture vuota | 7,0010 µs | 27 µs | 88,65% | Nessun beneficio netto dimostrato |
| R32 prefisso Capture in RAM, prima | 6,9894 µs | 26 µs | 88,17% | CPU e calcolo migliori, picchi presenti |
| R32 ripetizione | 6,9848 µs | 39 µs | 88,13% | Picchi non risolti, non adottata |

R32: 85.608 attese complessive, 674 oltre 10 µs, nessun anticipo o riavvio.
Il codice delle varianti è archiviato, non attivo nel sorgente selezionato.
Il PASS del runner è integrità/limite storico 100 µs, non il target stretto 10 µs.
Nessuna nuova qualifica completa delle funzioni è rivendicata da questi minuti.

Nuovo requisito futuro: [FW-TIM-US-01](../docs/backlog/DELAY_MICROSECONDS.md),
`delayMicroseconds()` con obiettivo massimo 100 ns di errore su 1 µs. È pianificato,
non implementato, non altera le attese attuali e non interrompe questa diagnosi.

Ripristino finale dopo R32: immagine R13 esatta, conferma SDK e guardia di 10 s
PASS, boot 776/crash 0, archivio invariato, radio spente, nessun programma e
16 righe libere/isolate. Owner157, comando58 completato. Nessun test automatico
successivo è accodato; il proprietario USB resta in sola sorveglianza.
