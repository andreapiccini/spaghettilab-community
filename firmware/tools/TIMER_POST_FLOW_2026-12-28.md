# Timer dopo Flow: riferimento e causa accertata R63

Flow readback1653b724 conservato, sua consegna immutata. Target aperto:
extra picchi<10µs, poi media<5µs, senza perdita di funzioni/CPU/RAM permanenti.

| Profilo60s fisici | Campioni | Media extraµs | Maxµs | >10µs | Giri/s peer | CPU aggregata |
|---|---:|---:|---:|---:|---:|---:|
| Flow+R50 normale |41399|7.013116|49|422|41816.73|89.6415%|
| R63 sonda PM |39348|6.990800|37|297|VedereJSON|VedereJSON|

CPU è media dei due core sotto lavoro concorrente continuo,non idle/per-core.
Entrambe radio READY,nessun traffico/ADC/stressFlash aggiunto. Il normale commit
trial del pacchetto rimane; non dichiarare zero scrittureFlash. Avvio incluso.
Sonda NON adozione né confronto valido di beneficio CPU/throughput.

R63 dati39348/39348,count/somma/max/oltre10 coincidono con VM;0metadata invalidi,
0early/crash. Solo1evento>20µs:37µs. Intervallo IRQpreallerta→clock originale
100.15..106.15µs, I_STALL_ALL87.35..93.35µs, IRQ/critiche0..7.35µs.
ReaderTailconservativo6µs incluso nei bound; almeno17.20µs della classe I_STALL
ricadono oltre la scadenza. Non significa che tutti37µs siano cache o che ogni
picco abbia la stessa causa. Il contatore comprende anche stalli RAM/ROM,
RunStall esterno e moltiplicazione/divisione iterative.

Passo successivo: distinguere la sottoclasse prima di una correzione normale.
Nessuna soglia/clock/priorità/IRQ/SDKprotezione alterata. Sonda8187/8192B IRAM,
1696B temporanei,caller32B/collector80B; non trasferire questi costi al prodotto.
Report,raw e prove:[evidenze](evidence/2026-12-28-post-flow-timer-r63/README.md).
