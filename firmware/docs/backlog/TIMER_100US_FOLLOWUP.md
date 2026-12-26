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

## Diagnosi e correzione orologi —25dicembre2026

[Rapporto](../../tools/TIMER_CLOCK_CAUSE_2026-12-25.md): notificaISR~2µs,
READY→resume~6µs, prima lettura~2µs; attesa maggiore prima diREADY.
Abbinamento contatore/timestamp corretto senza nuova RAM/IRAM, lead32 invariata.
Due finestre normali70276attese:media27,526µs,max283µs,1571oltre100µs(2,235%),
nessun anticipo o caso oltre500µs. **Il criterio stretto resta aperto.**
Checkpoint/registro/prefisso telemetria non adottati: vantaggio complessivo non
confermato. Non riaprire altre qualifiche; non promettere hard-real-time o CPU
invariata dal solo numero di attese. Consolidamento fisico mirato PASS: immagine28669d0e,35107attese,media27,565µs,max299µs,753oltre100µs. VM/debug/sessioni e3ADC+3digitali con due radioREADY passati. Nessun criterio100µs chiuso.

## Cinque confronti successivi su publish — nessuna adozione

[Risultati e patch](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md):
consegna differita, bitmap delle iscrizioni vuote, validazione immutabile e
combinazioni provate fisicamente per60s. Nessuna migliora insieme media e
frequenza degli extra oltre100us; tutte ripristinate. Riferimento fresco1bb4:
35325attese,media37,277us,max353,1813oltre100 (5,13%). Non promettere il100%
entro1,1ms. Nessuna nuova soglia, funzione ridotta, ora o CI dichiarata.
Prossima indagine: attribuzione degli sforamenti frequenti a fase/PC e distinzione
tra lavoro CPU e attese prima di ulteriori cambi permanenti. CAN resta in pausa.

## Risultato precedente conservato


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
