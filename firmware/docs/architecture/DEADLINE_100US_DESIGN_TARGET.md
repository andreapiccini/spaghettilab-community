# Obiettivo di progetto: massimo 100 µs aggiuntivi su un’attesa da 1 ms

## Direzione aggiornata — progettazione R2 del 21 dicembre

L’utente precisa che 100 µs non è una soglia definitiva: vuole eliminare le
attese strutturali, considerando anche 10 µs (1% di 1 ms) e mirando al minor
ritardo possibile. Misurare il comportamento sul minimo di 1 ms, senza anticipi;
non trasformare percentuali indicative in garanzie o nuove tolleranze.
Consente di valutare lavoro di sistema sul core 0 se migliora realmente il core 1.

Il [progetto R2](PROPOSED_RUNTIME_EXECUTOR_WORKER_R2_2026-12-21.md) ora propone
Runtime esecutore sul core 1 e un worker di servizio sul core 0, richieste e
risultati correlati, proprietà unica della VM e controllo finale locale.
Include risveglio diretto, nuova politica dei frammenti con addebito al turno,
supervisione del worker, confronto dei core e budget espliciti. È una proposta
completa da confermare prima dell’implementazione; nessun codice o nuovo test
hardware in questo aggiornamento. La vecchia sonda non è l’intera soluzione.
Il testo sotto documenta il bersaglio iniziale del10%, ora superato da questa
direzione di progetto. I criteri originali restano invariati.


21 dicembre 2026. L’utente richiede di procedere verso un cambiamento
architetturale, se necessario, preservando gli altri servizi e puntando a un
ritardo del 10% su 1 ms. L’unità coerente è **100 microsecondi**, non 100
millisecondi. È un obiettivo da verificare sulla scheda, non una prestazione
ottenuta né una garanzia universale.

Il consenso all’obiettivo non approva un modello di task e proprietà dei dati
ancora da definire. Prima di implementare nuovi contratti valgono AGENTS.md e
CONTRIBUTING.md. Nessun nuovo codice o caricamento in questo aggiornamento.

## Che cosa dovrà significare «riuscito»

Per `wait_ms(1)` il primo bersaglio è una durata di **1.000–1.100 µs**, senza
anticipi. Non usare ±100 µs per autorizzare il risveglio a 900 µs.

Misurare separatamente:

- scadenza effettiva → prima istruzione;
- durata completa della chiamata vista dal programma;
- istante della pubblicazione o azione successiva.

Non dichiarare il problema risolto se soltanto la prima istruzione è puntuale
ma il lavoro successivo resta rinviato. Pubblicare minimo, mediana, percentili,
massimo, anticipi e superamenti: un percentile favorevole non prova un limite
massimo. Non estendere il 10% a richieste di 1 µs, a ogni carico possibile o alla
precisione elettrica di un pin.

I 256 criteri originali rimangono invariati. Il nuovo obiettivo è aggiuntivo,
più ambizioso: non sostituisce retroattivamente la soglia originale ±1 ms.

## Da dove partiamo

[Prove fisiche](../../tools/evidence/2026-12-21-deadline-burst/README.md).
Burst16, scheda B con sola USB: singolo timer da 1 ms entro la vecchia soglia in
1.000/1.000 misure, massimo 970 µs aggiuntivi; programma periodico originale
entro soglia in 600/600 eventi, massimo 767 µs.

Con tre timer da 1, 10 e 100 ms più calcolo: 3/1.000, 1/200 e 0/50 superamenti
di +1 ms. Massimi aggiuntivi: 1.102, 1.084 e 868 µs. L’attesa da 1 ms arriva
quindi a circa 2.102 µs. I quattro superamenti complessivi non sono quattro
misure tutte da 1 ms, né una probabilità garantita.

Il **ritardo mediano** è 277 µs nel caso singolo e 221 µs nel timer da 1 ms
concorrente. Per raggiungere 100 µs occorre ridurre anche il percorso ordinario,
non soltanto eliminare gli outlier.

La diagnostica separata, con sonda attiva e pacchetto diverso, osserva 1.196 µs
fra Ready e ingresso VM in un caso. Non distingue ancora la quota dovuta a
crediti, guardie, altri turni o interruzioni RTOS. Il massimo intervallo di lock
registrato riguarda un’altra scadenza e non spiega quel caso.

Stato lasciato: riferimento esatto `25d53` ripristinato e confermato, boot 237,
controlli finali passati, USB chiusa. Tutte le varianti restano sperimentali OFF.

## Direzione architetturale

L’obiettivo è un percorso temporizzato breve che non attenda giri completi di
manutenzione e non rimanga bloccato sui lock del lavoro lento. Aggiungere un
task o aumentarne la priorità, da solo, non risolve questi vincoli.

Il codice conferma che Runtime possiede VM, Scheduler, stato dei programmi e
instradamento dei completamenti, insieme ai round di DeviceRegistry, Debug,
IO, Meter, Generator, RowManager e ProgramManager. ProgramManager carica e
scarica la VM e cambia l’epoch. Spostare semplicemente questi round in un task
concorrente violerebbe la proprietà unica C1 e la durata dei puntatori.

Il progetto deve mantenere:

| Percorso | Vincolo |
|---|---|
| VM, PC, stack, scadenze, Stop/Pause/Swap/debug | Un solo proprietario; nessuna VM nell’ISR |
| Timer hardware | ISR minima; avviso persistente e verifica della scadenza fuori ISR |
| Lavoro lento | Passi limitati o richieste asincrone, token ed epoch; niente puntatori VM condivisi |
| Ammissione all’esecuzione | Controlli completi e letture coerenti; nessuna guardia eliminata |
| Safety, Power e isolamento | Proprietà e scadenze conservate; nessun trasferimento arbitrario sul core 0 |
| Servizi e calcolo ordinario | Avanzamento misurato e budget espliciti; nessuna affamatura |

Le opzioni da confrontare sono un Runtime con manutenzione suddivisa in passi
brevi oppure un esecutore Runtime affiancato da un worker per il lavoro lento.
La seconda richiede contratti su concorrenza, code, stack, watchdog e
cancellazione, con budget propri: non rientra nei vecchi 512 B/4.096 B di R1.
Nessuna delle due è già autorizzata per un’implementazione indefinita.

## Primo passo concreto e approvazioni

La proposta già pronta
[DEC-DEADLINE-ADMISSION-TRACE-20261221](PROPOSED_DEADLINE_ADMISSION_TRACE_2026-12-21.md)
misura ingresso nel checkpoint, guardie, selezione, crediti e scadenza del
medesimo caso. Rimane in attesa di conferma esplicita: nessun codice applicato.

Il perimetro è una sonda privata di Scheduler, disattivata di default, massimo
48 B nuovi e 512 B totali; nessun task, coda o heap nuovo. Nessun cambiamento a
ordine, frequenze, priorità o protezioni. Prevede regressioni mirate, 60 secondi
sulla scheda e ripristino esatto. Non autorizza una riscrittura funzionale.

Dai risultati preparare il piano R2: proprietà dei dati, confini asincroni,
priorità e core, code e capacità, budget RAM/CPU, gestione della saturazione,
cancellazioni, heartbeat/watchdog, compatibilità ISA/Flow e ripristino.
Presentarlo all’utente e attendere conferma prima di implementarlo.

## Verifica della futura variante

1. Confronti fisici di 60 secondi per versione, stessa scheda, clock a 240 MHz,
   flag e pacchetti; riscaldamento separato, hash e boot registrati. Nessun
   debugger durante le finestre.
2. Timer da 1 ms singolo, con calcolo e tre timer concorrenti; statistiche,
   superamenti di 100 µs e 1.000 µs, anticipi, pubblicazioni ed eventi persi.
3. VM07 originale con 600 eventi, Pause/Resume/Stop/Swap e cancellazioni;
   capacità di 32 contesti preservata, correttezza degli altri servizi.
4. CPU per core, lavoro utile, memoria, stack, code e avanzamento dei servizi.
   Nessuna riduzione nascosta di frequenze, funzioni, controlli o capacità.
5. Estendere ai carichi reali disponibili dopo il beneficio iniziale. Il banco
   con sola USB non certifica CAN multi-scheda, radio, display, motori o il caso
   peggiore generale. Carichi di flash/OTA ed eventi eccezionali devono essere
   caratterizzati senza deroghe silenziose ai requisiti esistenti.
6. Se 100 µs non viene raggiunto, riportare il dato e il blocco residuo senza
   cambiare bersaglio. Nessuna promozione in main o tag finché restano aperti
   i criteri e i collaudi richiesti.
