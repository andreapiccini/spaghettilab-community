> Carico rappresentativo22dicembre: [risultati e decisione utente](REPRESENTATIVE_LOAD_2026-12-22.md). MargineCPU soddisfacente,media112µs/10msaccettata;picchi ePower restano registrati. Finale7adc,guardboot399. Nessuna qualifica universale.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](../docs/backlog/RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Timer VM: risultati del 22 dicembre 2026

## Risultato attuale

La migliore variante temporale misurata ha **38,98 µs di ritardo aggiuntivo
medio** su69.914 attese da1ms, in due finestre integrali da60s: circa
**1,039ms totali**. Zero anticipi e zero oltre+1ms in queste due prove;
3640campioni oltre100µs, massimo722µs. Non è garanzia universale: il picco
precedente di21.059µs resta da attribuire e risolvere, non viene cancellato.

| Variante sperimentale | Campioni | Ritardo aggiuntivo medio | Massimo |
|---|---:|---:|---:|
| Riferimento e10, due finestre |53150|173,22µs|942µs|
|17funzioni in RAM veloce, due finestre|57346|131,28µs|670µs|
|17funzioni +bitmapPSRAM|27842|128,47µs|811µs|
|17funzioni +bitmap +registratore compatto|28733|122,72µs|935µs|
|22funzioni +bitmap +registratore, due finestre|69979|68,17µs|21059µs|
|Stessa base, risveglio16µs prima|69966|52,78µs|946µs|
|Stessa base, risveglio32µs prima|69914|**38,98µs**|722µs|

Non sommare i risparmi come indipendenti. Nessuna scadenza logica è anticipata:
il risveglio hardware può avvenire prima, ma l'esecuzione utente deve aspettare
la scadenza originale. Due prove pervariante, senza osservatoriCPU.

### CPU: nuovo problema misurato, non ancora attribuito

Con un piccolo programma periodico1kHz e identici contatori Idle percore:

|Profilo strumentato|Core0 occupato|Core1 occupato|Copertura valida|
|---|---:|---:|---:|
|Lead32, retry completato|59,16%|92,08%|56,620182s|
|Lead16, completato|62,02%|94,02%|59,021480s|

La prima cattura32 mostrava95,53% suCore1 ma il banco si è fermato prima
dello snapshot finale per un vincolo arbitrario sul numero di finestre;
nessuna perdita, dati e fallimento conservati. Il retry corregge solo quel
vincolo, conserva copertura minima56s, sequenze contigue, zero errori eprogresso.
La variabilità della stessa immagine supera la differenza16/32: **non attribuire
la variazione all'anticipo**. Questi sono numeri strumentati sotto carico1kHz,
non idle, né misura della build senza osservatori, né32contesti sotto carico.

Prossima diagnosi fisica60s: costo delle12fasi Runtime esistenti, stessa
applicazione1kHz. Ipotesi: manutenzione completa a ogni risveglio. Nessuna
riduzione delle frequenze di acquisizione adottata; servizi attivi vanno
preservati. Piano PROPOSED_RUNTIME_PHASE_2026-12-22.md.

### Ottimizzazione Registry vuoto: CPU migliore, latenza ancora da scegliere

Diagnosi12fasi con stessa applicazione1kHz: circa1012giri/s, Registry253µs
nei duepassaggi. HintBisolato, senza diradare servizi attivi: Core1strumentato
95,26→79,49%, Registry17,4µs;giri1049/s. Core0 62,13→64,87%, variazione non
attribuita. I tempi delle fasi includono IRQ/lock: non sono CPU pura permodulo.
Il guadagno vale con registro vuoto, non si trasferisce a dispositivi configurati.

La variante16B senzaobserver dà però mediaextra63,07µs e2picchioltre+1ms,
max1417µs: nonadottata. Anche32B dà47,64µs e5picchioltre+1ms (max1402µs): scartata.
Il39µs originale è ripristinato, SDKboot383 eguardiareadonly10s completata.3regressioni Registry/commands/remote ASan/UBSan passate dopo
beneficio; non sono CANfisico. Dati in evidence/2026-12-22-registry-empty-recheck.

Requisito aggiuntivo [[FLOW-TIME-01]] /FlowF75 registrato:
[qualità temporale in Flow](../docs/backlog/FLOW_TIMER_QUALITY.md). Avviso sui
ritardi non autorizza alcuna perdita di funzionalità o degrado nascosto.

## Che cosa cambia

Le 22 funzioni conservano logica e controlli ma vengono eseguite dalla RAM
veloce. Le scadenze dei timer rimangono quelle originali. La variante migliore risveglia il task32µs prima; mantiene la scadenza vera
e attende fino ad essa con interrupt abilitati. Non esegue il programma prima. Il budget IRAM R2 è 7.424 byte su 8.192 concessi
per l'esperimento, contro 3.840 del gruppo da 17 funzioni.

Per rendere possibile l'avvio è stata spostata la bitmap completa dei token in
PSRAM, conservando tutti i 65.536 bit. Da sola superava però la soglia del 95%
per la memoria esterna. È stata quindi compattata la rappresentazione privata
del registratore: i due byte sempre zero di ogni record si ricostruiscono
nell'invio. Restano **43.690 record**, con lo stesso formato di 12 byte ricevuto
da Flow. Il risparmio di allocazione è 87.388 byte; la capacità non è ridotta.

## Prove già eseguite

- Registratore reale: 3.000 valori consecutivi corretti, formato e byte riservati
  verificati, lettura degli ultimi 10 record identica alla coda originale.
- 16 casi pertinenti del vero registratore con ASan/UBSan, compresi ring pieno,
  riavvolgimento, trasferimenti parziali, timestamp, annullamento ed epoch.
- Due acquisizioni analogiche consecutive da 1.000 campioni a 10 kS/s anche con
  le 22 funzioni, con rilascio corretto. Non prova l'accuratezza elettrica.
- PSRAM: 179.136 byte liberi su 2.097.132, occupazione 91,458%; massimo storico
  osservato 91,483% nel carico provato. Nessuna soglia è stata alzata.
- RAM ordinaria interna: 4.211 byte dopo il worker analogico; 8.859 dopo reset
  senza quel worker. RTC separata: 7.788 byte. Serve ancora margine per i servizi
  simultanei: questi valori non certificano tutte le combinazioni.

Una diagnosi distinta con 6 secondi iniziali di attesa, seguiti da 60 secondi di
misura, dà media 67,05 µs e massimo 380 µs. Non sostituisce le finestre complete.
Il picco originale vicino a 5 secondi coincide con il periodo in cui il programma
viene confermato e salvato in NVS. Il percorso è verificato nel codice; che quel
picco sia causato dalla cancellazione di una pagina flash resta da dimostrare.

## Stato operativo e prossimi passi

La soluzione è **candidata**, non release v1.0. Sono passati anche il confronto singolo/concorrente 1/10/100 ms, il timer
periodico originale (600 eventi su 600, massimo errore 616 µs) e tutti i 32
contesti utente. Restano da verificare la pausa rara e il margine con gli altri
servizi. I test su scheda vuota non qualificano CAN multi-scheda,
sensori, carichi, matrice assente o precisione elettrica.

Migliore immagine temporale senza osservatori: `410a7e7ec7536b3fcd3ded87710dc7f83989fbe08f1dfffac12e87436a21c59a`.
Questa stessa immagine410a è stata ripristinata esattamente dopo i confronti,
SDKboot383, guardiareadonly10scompletata. Programma fermo,16righe isolate,INFO,
crashcounter0 earchivio23/364 invariato. Diagnosi eBrestanoOFF. Nessuna nuova
misuraCPU percore del410a; la guardia non rimisura la latenza storica. I flag sono sperimentali
OFF di default: la build di produzione senza quei flag non replica queste misure.
Non sono stati creati tag, modificati main o pubblicata una nuova CI.

[Prove complete](evidence/2026-12-22-r2-wake-extended-compact/README.md) ·
[Registratore](evidence/2026-12-22-recorder-compact-storage/README.md) ·
[Scambio con Claude](coordination/COORDINAMENTO_TIMING.md)
