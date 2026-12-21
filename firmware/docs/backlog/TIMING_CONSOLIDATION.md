# Consolidamento temporale — priorità21dicembre2026

Richiesta utente: tenere aperta l’evoluzione futura e concentrarsi ora sul millisecondo. Non cambiare tolleranze o256criteri originali; nessun ticket chiuso da questa pagina. [Architettura corrente](../architecture/DEADLINE_SCHEDULING.md), [pianoR1](../architecture/PROPOSED_DEADLINE_TIMER_PRIORITY_R1_2026-12-21.md), [prove](../../tools/evidence/2026-12-21-deadline-r1/README.md).

| ID | Lavoro | Esito necessario |
|---|---|---|
| TIM-01 | Attribuire gli outlier di scadenza/ripresa, distinguendo tempo effettivo delwait e costo del syscall/misura | Spiegare/rimuovere il caso1000→2283µs senza anticipi, tolleranze allargate o campioni scartati |
| TIM-02 | Misurare e ridurre costoR1, soprattutto ricalcoli/guardie e percorsoVM temporizzato | Confronto stesso carico/flag; perdita di calcolo−21,77% esplicita, non accettata tacitamente; preservare guardie e capacità |
| TIM-03 | Qualificare contratto1ms nel perimetro di carico dichiarato | VM07originale100→600, delay1ms/10ms/100ms, più scadenze eStop/Pause/Swap, stabilità e regressioni di consolidamento; documentare limiti durante flash/servizi concorrenti, non presumere garanzie |
| TIM-04 | Precisione submillisecondo/microsecondo futura | Piano separato dopo misure; conservare adesso clock/APIµs e il confineHAL, nessun rifacimento dell’ISA |
| TIM-05 | Qualifica dei segnali temporizzati inhardware | Stimoli/misure esterne e driver delle periferiche; nessuna promessa di precisione di un pin dal solo delayVM |

Stato: R1 implementato solo come esperimento defaultOFF, riferimento25d53 ripristinato. Primo screening1ms superato nel casoVM07breve, controesempio presente in altra prova: **non esiste ancora una garanzia generale1ms**. Nessuna approvazione qui a separare task, cambiare priorità/sicurezza, introdurre busywait o abilitareR1 inmain/tag. Nuovi impatti architetturali seguonoAGENTS.md e un piano concreto.
