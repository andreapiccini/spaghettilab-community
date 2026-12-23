# Prova rappresentativa — 22 dicembre 2026

Piano e criteri fissati in plan.json prima dell'avvio; nessuna modifica al codice firmware. Una scheda con sola USB, senza periferiche o peer.

Due attività VM periodiche a10ms/100ms, publish1Hzciascuna e misure VM del ritardo dopo wait_until.120acquisizioni DMA su due righe INPUT2/3 alternate (60perriga),1000campioni10kS/s100ms ciascuna, una coppia ogni secondo;1000campioni*120=120000campioni,240000BtrasferitiUSB in60s. Non due canali contemporanei o flusso continuo. API/HAL analog capture ammettono una sola riga attiva per volta. Nessuna qualifica di accuratezza/timing elettrico su ingressi senza sorgente.

Immagine CPUac055 con osservatore percore; finale7adc senza osservatore CPU per controllare stessi timer/acquisizioni e ripristinare il firmware di banco. Nessuna percentuale CPU attribuita alla versione senza osservatore. Statistiche timer nei locals includono anche il costo di time_now e coprono l'esecuzione VM (riscaldamento/lettura finale compresi), mentre CPU usa solo finestre complete all'interno dei60s.

Criteri: media CPU<=80%percore, ritardo medio<=100µspercadenzamento,0anticipi,0latenessoltre1000µs,120acquisizioni complete, progressi duePT, noreset/crash/Safety/archivechange. Risultati ancora da leggere nei sottodossier cpu/final; non inferire PASS dalla presenza dell'asset o dal solo caricamento. Il caso1ms senzaquestocarico ha già una prova distinta; questa prova non ne dimostra il comportamento conADC.

Risultati completi e decisione utente nel [rapporto](../../REPRESENTATIVE_LOAD_2026-12-22.md). Obiettivo praticoCPU/media accettato, criteri raw originari NONtutti superati; fallimenti preservati. Finale7adc,guardPASSboot399.
