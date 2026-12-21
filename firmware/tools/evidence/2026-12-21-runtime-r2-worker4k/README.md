# R2 worker4KiB — prove del21dicembre2026

Revisione approvata «si approvo+». Nessuna variante adottata/defaultON o tag.
BancoB,solaUSB,nessun peer/carico/matrice,240MHz; SDKprotetto invariato,
progettoPerformanceO2. Non è qualifica di tutte le funzioni o di worstcase.

## Memoria e avvio

Primo4KiB8f355c5f avviato/confermatoSDK, ma falsi watchdog Runtime prima dei
programmi di misura. Il difetto atomicoR2 leggeva now prima dello stamp: una
pubblicazione concorrente più recente produceva underflowunsigned. Corretto
leggendo lo stamp prima dell’orologio, per Runtime e worker; stesse soglie500ms,
lockrestanti,cleanup e hardwarewatchdog. OrdinevecchioFALLISCE il test mirato,
correttoPASSA (anche confine esatto e wrap32bit). Nessun risultato negativo nascosto.

Riferimento25d53 ripristinato dal caricatoreUSB solo nell’app attiva0x1a0000,
indirizzo letto dai logSDK,hashscrittura verificato. Nessun eraseglobale o modifica
bootloader/partizioni/NVS/eFuse.60s stabili inSafe boot267. Dopo corretto5397b336,
60s stabili inSafe boot268,uscitaSafe esplicitamente autorizzata,Delete eIdle;
archivio conservato,contatorecrash azzerato soltanto dal normale comando confermato.

| Worker | Stack richiesto | Minimo libero dopo carico | Runtime libero | Snapshot libero interno all’avvio | Blocco massimo |
|---|---:|---:|---:|---:|---:|
|core1|4096B|3188B|13096B|14583B|7680B|
|core0|4096B|3172B|13112B|14851B|7680B|

StackTCB effettivamente scandibile4085B/16377B per allineamento. Soglia worker
richiesta≥2048B rispettata nei carichi provati; nessuna qualifica per servizi futuri.
Allocazioni osservate task4456B+code1224B+timer248B=5928B, dentro12KiB; delta
prima/dopo può includere allocazioni concorrenti, non è attribuzione esclusiva.
Heap/blocco massimo sono snapshot di avvio, non minimi sotto carico.

Prima richiesta debugger rifiutata prima dell’esecuzione per il dumpRAM previsto.
Sostituita con conteggio aggregato nel debugger: nessun dump creato né contenuto
stack trasferito/salvato. Primo conteggio aggregato fallito per sintassiTcl,core
ripresi; successivi riusciti. Risultati pubblici senza comandi/contenuti RAM.

## Confronto fisico, stessa coppia di pacchetti

30s singolo+30s concorrente per variante,sonda runtimeOFF nelle catture;
logINFO originali ripristinati. Stesso banco,clock,configurazione e programmi.

| Worker | Singolo1ms: mediana/max aggiuntivi | Concorrente oltre+1ms:1/10/100ms | Massimo aggiuntivo sul1ms |
|---|---:|---:|---:|
|core1,5397b336|189/560µs|2/1000,1/200,0/50|1036µs|
|core0,442603e2|206,5/637µs|1/1000,0/200,0/50|1271µs|

Nessun anticipo. Il caso core0 da1ms arriva a circa2,271ms complessivi, incluso
il percorso di misura. Core0 riduce il conteggio dei superamenti ma peggiora il
massimo e il singolo: non è un vincitore uniforme e non risolve il criterio.
Nessun obiettivo≤100µs o≤10µs ottenuto. Sono screening,non stime statistiche
conclusive o garanzie di deadline. Non sono nuove misureCPU per singolo core.

Entrambi i posizionamenti: prova reale32contesti autostart,attese1ms+incrementi
per10s,pausa e snapshot di tutti32 (non dedurre32dalStatus limitato16). Tutti
hanno eseguito codice. Pause/Resume del calcolo nel test concorrente,Stop/Delete,
ritornoIdle/righeisolate/livelliINFO,stesso boot e archivio verificati.

## Attribuzione aggiuntiva, separata dal confronto

Traccia18s con diagnosticaON e bytecode diverso,non comparabile direttamente
alle finestreOFF.1000recordvalidi,invalid0,canceled0. Peggior campione traccia:
IRQ vicino alla scadenza (-7µs,allineamento degli orologi non qualificato alµs),
Ready+715µs,VM+796µs,Ready→VM81µs. Fase4=Scheduler. Lockmax245µs su un’altra
scadenza: non causa dimostrata del caso. Dettagli in `corrected-core0/trace-analysis.json`.

Ipotesi di polling disattivato perché active ignorava pending smentita dal
backendESP(active||pending). Variantea61b8380 ritirata,**mai caricata**,nessuna
prova fisica o adozione; il sorgente è tornato agli hash5397/4426. Nuova sonda
proposta per distinguere una syscall in corso da altre operazioni della fase4:
[richiede approvazione](../../../docs/architecture/PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md).

## Verifiche e provenienza

Audit di entrambi gliELF:SDKconfig invariata,1336B statici,+13752B testo percore1,
core0 nel relativoaudit,inclusi1280B IRAM; tutti nei tettiR2. Manifest per immagine
con baseafda940+hashdei sorgenti modificati/nontracciati: non attribuire gli
artefatti al checkout pulito di quella base. Finali4gruppi ASan/UBSan,2pthread e2OFF
pertinenti passati; test dell’ordinevecchio conservato come fallimento atteso.
Nessuna nuovaCI attestata.106ticket/256criteri originali invariati.

## Ripristino finale

Riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91
ricaricato e confermatoSDK boot270.60s stabili,31campioni,mediaCPU aggregata30,0323%
(non suddivisione percore). Archivio invariato,INFO e16righe isolate. Programma di
banco10s,Stop/Delete,SetRowsFREE e rifiuto della cattura invalida verificati.
VMvuota/Idle,sessione42 completata,USBchiusa. Prove strutturate in `final-reference/`.
Nessuna variante R2 adottata; non chiudere il criterio concorrente o il tagv1.
