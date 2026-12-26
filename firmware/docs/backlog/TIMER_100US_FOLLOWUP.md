# FW-TIM-100US — richiesta aggiuntiva al collaudo20/20

**Stato: APERTO, miglioramento parziale verificato.** Richiesta utente: portare
tutte le attese nominali1 ms entro 1,1 ms sul carico di prova, preservando funzioni,
capacità, frequenze e protezioni. Non allargare le soglie né nascondere campioni.
Non aggiunge altre righe o obiettivi alla checklist USB/rete storica 20/20.

## Contratto di prova

Una scheda USB, Wi-Fi e BLE READY, fixture pubblica con un PT che attende una scadenza
`time_now+1000` e uno che calcola/pubblica ogni 1000 iterazioni. FinestraMCU60s,
stessa fixture/configurazione, hash immagine e sorgenti, logScheduler WARN nella
misura/INFO ripristinato. Riportare conteggio, media, massimo, oltre 100/500/800/
1000 µs, anticipi e avanzamento concorrente. Nessuna garanzia per carichi diversi
o periferiche non provate deriva automaticamente da questo contratto.

## Accettazione

- Tutti i campioni della finestra dichiarata entro+100 µs e nessun anticipo.
- Nessuna modifica di frequenza/capacità, soglie, watchdog, stack o buffer per
  promuovere il risultato; nessuna notifica/pubblicazione persa o successo anticipato.
- Controlli mirati di funzionalità, lifecycle/debug/sessioni e margini dopo il
  beneficio; conservare fallimenti e ripristino, distinguere observer e normale.
- Documentare le decisioni architetturali e la compatibilità prima del codice.
  La delega timing registrata consente gli interventi nel suo perimetro, non
  una modifica silenziosa della semantica dei servizi o delle protezioni.

## Ultimo risultato e ripresa

1bb48e23:35341 campioni, extra medio37,254 µs,massimo 322 µs,1863oltre100 µs (5,27%),
0oltre500/800/1000 e 0 anticipi. Il criterio100 µs quindi NONèsuperato.
Conservati soltanto getterepoch atomici e hint quiescenza ProgramManager,
24 B statici. Indici/polling/collocazioni ulteriori scartati. Pubblicazione sincrona
osservata fra le cause residue; non attribuire ogni campione a quella sola causa.

Prima di continuare leggere [rapporto completo](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md)
e [contratti correnti](../architecture/NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md).
La prossima proposta deve ridurre il costo dei percorsi non preemptibili senza
spezzare commit, ordine, filtri, ownership, consegna, debug o cancellazioni.
Non differire/rimuovere funzioni o sostituire il carico per ottenere il PASS.
CAN e misure elettriche su due schede restano in pausa.
