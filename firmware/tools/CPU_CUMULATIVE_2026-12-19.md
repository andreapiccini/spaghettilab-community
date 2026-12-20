# Somma delle prove CPU — stato aggiornato19 dicembre2026
## Aggiornamento R2 del 20 dicembre

Ultimo confronto coerente: Core 0 **45,55→43,15%**, Core 1 **38,11→27,49%** con diagnostica nella stessa immagine. Prodotto ordinario **41,87→35,65% aggregato**, senza nuova misura separata per core. [Rapporto R2](CORE1_IDLE_HINT_BOARD_2026-12-20.md). Il JSON contiene il gruppo `runtime_idle_hint_r2_selected`; non sommare questi delta alle tabelle storiche sotto.


## Aggiornamento: ultimo giro misurato

Con gli stessi osservatori: **Core0 52,71→44,13%, Core1 37,97→36,01%**. Comm equote mantenuti, driveridle eprima provaCore1 scartati. Senza diagnostica: **CPUaggregata44,7419→41,9677%**. [Rapporto](CPU_PASS_BOARD_2026-12-19.md). Nessuna misura separata percoreOFF. Il resto di questa pagina e i campi aritmetici storici delJSON descrivono lo stadioTunnel precedente; ilJSON ha una sezione current_ordered_pass per l’ultimo giro. Non sommare contributi di confronti diversi come se fossero indipendenti.


Ora sono mantenute **sei** ottimizzazioni: le cinque del riepilogo precedente più la guardiaFREE dei bufferTunnel, confermata nella versioneordinariaOFF. Ultimi valori osservati: **Core0 50,8327% eCore1 38,0264% con diagnosticaON**. Il binarioordinarioOFF37bc misura **44,7419% aggregato**, senza nuova misura percoreOFF. B/USB sola/nopeer/EMPTY/240MHz, senzaapplicativoutente: non qualifica scalabilità o worstcase.

## Contributi delle sei modifiche mantenute

Punti percentualiCPU occupata, segno−=menoCPU. La somma è aritmetica di confronti diversi, non una scomposizione causale indipendente. Base iniziale82,0563/40,2179%.

| Modifica | ΔCore0 punti | ΔCore1 punti |
|---|---:|---:|
|Discovery: slot remoti occupati|-16.6325|+1.5521|
|Clock: mappe dei peer|-3.2341|-3.6976|
|Segnali: coda vuota e drop pendenti|-3.3474|-0.7758|
|Richieste pendenti: lock e rivalidazione|-1.9381|+0.3725|
|RicevitoreRX: nessun nodo configurato|-4.9807|-1.2248|
|Tunnel: guardiaFREE prima delle copie5312B|-0.8269|+0.0229|
|Somma|-30.9596|-3.7507|

**Risultato lineare teorico: 51.0966%/36.4672%. Ultima misuraON reale:50,8327%/38,0264%.** Prima diRX il riferimento è passato56,9042/37,6691→56,6403/39,2282% durante aggiornamento delle sonde: quello scarto non viene assegnato a un’ottimizzazione funzionale. Non sottrarre una seconda volta i contributi dall’endpoint: vi sono giàcompresi. Le varianti possono influenzarsi reciprocamente e gli strumenti sono diversi.

## Tentativi scartati distinti, da non promuovere sommandoli

| Tentativo | ΔCore0 punti | ΔCore1 punti |
|---|---:|---:|
|Topology idle|-0.1323|+0.3106|
|Settings scan|+0.7953|+0.5792|
|Clock peer dirty|-0.9465|+0.3163|

Se si aggiungessero formalmente anche questi3delta, si otterrebbero50.8132%/37.6733%. Quell’insieme non è stato misurato e non è una previsione affidabile. I vecchi tentativiTunnelR1/R2 sono una stessa guardia: mai contarli due volte. Il primoR1−0,2765/+0,3245 e il fallimentoR2rispetto al suo filtro restano storici; selezione della logica basata sul nuovoOFF45,9677→44,7419% e sulle regressioni successive, senza riscrivere il filtroR2.

Non sommare osservatoriR1/R2/R3, alternativeRX iniziali o10Hz/CPU240 giànella base. Power10Hz ha un guadagnoaggregato, senza ripartizione percore da aggiungere. Lo scenario precedente delle sole5modifiche dava51,9235/36,4443% teorici e51,6597/38,0035% misuratiON; è conservato nel JSON come historical_rx_stage. L’attuale sesta riga non era compresa nel riepilogo dato prima della confermaOFF.

[Calcoli e fonti](CPU_CUMULATIVE_2026-12-19.json) · [ConfermaTunnelOFF](CORE0_TUNNEL_OFF_BOARD_2026-12-19.md) · [Prossimearee](CORE0_NEXT_AREAS_2026-12-19.md) · [Ripresa](RESUME_2026-12-19.md). Nessun criterio originale o qualifica integrale chiuso.
