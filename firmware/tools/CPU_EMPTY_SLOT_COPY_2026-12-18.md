# Confronto fisico delle copie di slot vuoti — 18 dicembre 2026

**Esito: beneficio CPU non dimostrato; candidata non adottata su main.** CTX-01/2 sotto il 5% rimane non superato. HLT-02, VM-07 e LOG-04 non risultano qualificati integralmente. Nessuna soglia, protezione, capacità o regola architetturale modificata per ottenere un risultato favorevole.

## Modifica e perimetro

Sorgente candidata7b4385abfe897809f559ce2416a30a53ed4846e0, ramo `firmware/cpu-empty-slot-copy`: `remote.c` evita le copie inutilizzate dei descrittori quando il flag dello slot, letto sotto il medesimo lock individuale, è vuoto. Stesso ordine, acquisizioni/rilasci per indice, copie dei descrittori occupati e controlli di identità/generation/epoch/deadline. Non attua il distinto piano DEC-CPU-REMOTE-SCAN-20261218 a maschere, ancora privo di conferma; non introdurre snapshot anticipati o nuovi stati per deduzione.

I gate software sono passati: dieci gruppi locali normali/sanitizzati selezionati; [CI50210662100](https://github.com/andreapiccini/spaghettilab-community/actions/runs/50210662100) sul sorgente7b4385a con153gruppiSIM,38nativi e1demo watchdog; quattro profili SDK con configurazioni complete identiche ai rispettivi riferimenti, IRAM/wrapper/image validi e RAM statica invariata. Sei trasferimenti del payload reale su host normale/sanitizzato sono verifiche distinte dal boot fisico.

Anche i1240comandi effettivi della build board coincidono con quelli della baseline, dopo sola normalizzazione dei percorsi sorgente/build e dei due define di versione; espansi i1240response-file per entrambi. Nessun flag Size/Performance o modifica SDK nascosta. [Verifica dei flag](evidence/2026-12-18-empty-slot-copy/compile-flags-comparison.json).

## CPU sulla scheda

SolaUSB, senzaU77/matrice, radio spenta, nessun peerCAN,240MHz, programma vuoto, modalitàIdle1 e identiche sottoscrizioni. Due sessioni separate, ciascuna con301campioni per600s e poi60s senzaFlow, senza debugger, reset, riconnessioni automatiche o variazioni dell'archivio515 durante i segmenti misurati.

| Immagine | CPU media aggregata | Min–max | Mediana / p95 |
| --- | ---: | ---: | ---: |
| Baseline0.0.0, SHA343f6ff3 |73,4950% |68–74% |74% /74% |
| Privata0.8.0, SHAc2c0555e |74,0399% |68–75% |74% /75% |

Nel confronto osservato la candidata è più alta di0,5449punti percentuali. Questo non prova una causa univoca dell'aumento, ma non soddisfa il requisito di miglioramento e non giustifica l'adozione. Le copie evitate nell'assembly non bastano a provare un guadagno sulla scheda.

OTA iniziale candidata passata:2813ACK,Begin38,951s/limite60s,End25,735s/limite30s, notifica positiva,60,109s stabili e nessun testo watchdog nel boot catturato. Immagine1439792byte/SHA256c2c0555ee57cbc79183380ad6bc8409f4c2b97331518480d3656d934534a77f2 riletta dalla flash,slot0/seq9/SDKVALID. Le due fasi600s/60s sono600,317s/60,005s. SDKVALID non equivale a qualificazione completa.

## Core e RAM: diagnosi separata della0.8.0

Cinque snapshot/quattro finestre di circa10s, simboli e layout verificati dall'ELF esatto, entrambi i core fermi durante le letture, nessuna API firmware chiamata. Pause osservate fino a circa0,42% della finestra; possibile costo degli stub/task correnti. Sono attribuzioni diagnostiche, non WCET o garanzia di latenza senza debugger.

| Core | Occupato medio | Libero medio |
| --- | ---: | ---: |
|0 sistema |99,03% |0,97% |
|1 Runtime/utente |45,36% |54,64% |

Sul core0:I²C32,23%,Safety32,75%,due taskCAN aggregati16,69%,Comm9,35%,timerSDK5,08%,task`system`1,51%,LED0,84%,USB0,58%. Sul core1:Runtime45,01%,IPC1circa0,34%. Sono percentuali del singolo core. Finestra diagnostica senzaFlow distinta dal confronto aggregato: le medie non devono coincidere esattamente. Non sono valori per core della baseline0.0.0 o della precedente0.6.0.

SnapshotRAM separato dopo le finestreCPU, con allocator verificati non bloccati:

| Risorsa | Libera allo snapshot | Somma dei minimi delle singole regioni |
| --- | ---: | ---: |
| Interna, tutte le regioni compatibili |23531B |19051B |
| PSRAM |105412B |105340B |

Il totale interno comprende7788B diRTC; il sottoinsieme internoDMA/8bit libero è15743B. Le regioni includono un pool riservato annidato: la somma delle dimensioni dei pool non rappresenta RAM fisica disgiunta e non va aggiunta alla memoria statica. I byte liberi sono sommati secondo le capabilitySDK; i minimi delle regioni non sono necessariamente simultanei. Blocco massimo, frammentazione, picchi e leak sotto tutti i carichi non misurati.

Stack: letti i prefissi ancora0xA5 delle16pile, non chiamate API né ridotte dimensioni. Runtime13416B,Comm3292B,Safety6384B,System6348B,I²C1912B ancora intatti nell'osservazione; gli altri valori sono nel manifest. Il prefisso osservato non garantisce il margine peggiore futuro. Il limite512B dell'OTA worker non viene esteso arbitrariamente agli altri task; nessuna nuova qualifica del worker da questi dati.

## Contatore, sensori e stato finale

Stesso pacchetto diagnostico senza contesto infinito usato sulla baselineattempt7, SHA307d108567335c764f2aeddadaabd3922733c1a787f3c4513876ceb06e9b4712:100valori consecutivi nel recorder,61dei100osservati anche viaFlow. Deadline ricostruite daPause/fence/snapshotPC36 e locali:ritardi373..2684µs,61su100oltre1ms. **Il limite±1ms resta non superato.** Non confrontare soltanto la percentuale dei campioni fuori limite come prova di miglioramento: fase e finestre sono distinte e il picco non migliora. Questa fixture non sostituisce il criterio originale con contesto infinito concorrente.

Sensori interni:qualitàGOOD e timestamp avanzanti su entrambi i topic; nessuna attestazione di precisione elettrica. Stop/Delete completati, programmaEMPTY,Idle1,righe libere e archivio515. Dopo il debugger eseguiti normali resetSDK, rilettura dell'immagine esatta0.8.0 e ulteriori60,239s stabili.

[Manifest dei risultati e limiti](evidence/2026-12-18-empty-slot-copy/physical-trial-summary.json). Il ripristino della baseline343 è terminato e verificato come descritto sotto. Nessun nuovo criterio originale chiuso; main conserva il codice precedente. Il lavoro CPU/RAM e il [collaudo delle funzioni](COLLAUDO_FUNZIONI.md) restano aperti.


## Ripristino verificato e baseline percore/RAM

FlowOTA0.8.0→0.0.0 passata:2812ACK,Begin41,869s/limite60s,End28,224s/limite30s, trasferimento682,001s, notifica positiva e60,114s iniziali stabili. Immagine343 riletta dalla flash,slot1/seq10/SDKVALID. Eseguita la diagnosi separata, poi normali resetSDK/readbackesatto e ulteriori60,222s senza debugger,Idle1,programmaEMPTY,righe libere e archivio515. Nessun processo USB/JTAG di questi controller rimasto attivo al termine.

[Manifest della baseline ripristinata](evidence/2026-12-18-empty-slot-copy/restored-baseline-core-ram.json). Core0medio98,9152%,core1medio46,4682%;4finestre di circa10s, pause osservate fino0,41% circa. Il carico del sistema resta elevato sulla baseline; non è un problema risolto annullando la candidata. Task principali sul core0:I²C36,13%,Safety31,89%,CAN15,99%,Comm7,18%. Le finestre separate non dimostrano una causa precisa per ogni differenza con la candidata.

RAMinterna libera23607B, somme minimi delle regioni19047B; PSRAM105412B libera/minimi105412B. Il totale interno include7788BRTC; il sottoinsiemeDMA/8bit libero è15819B. Sono snapshot a riposo, non un bilancio garantito sotto tutti i carichi.

Per la baseline è stata aggiunta una lettura limitata delle liste libereTLSF dopo le finestreCPU, senza API del firmware, allocazioni o modifiche della RAM target. Layout dicontrol_t/block_header_t e bitfield verificati dal suoELF; heap allocator non bloccati, bitmap/link/nodi/limiti controllati, byte liberi ricostruiti riconciliati esattamente con ogni contatoreSDK. Applicata la stessa formula diTLSFfit dellaSDK5.5.4. Blocco massimo riportato:interno7680B,internoDMA/8bit7424B,PSRAM104448B. Sono valori equivalenti alla metricaSDK, non tentativi di allocazione né garanzia per allineamenti aggiuntivi o picchi futuri. La candidata0.8.0 non aveva questa misura del blocco massimo: non inventarne un confronto.

Le storie degli stack sono diverse:la candidata aveva eseguito il programma/debug/recorder prima dello snapshot, la baseline qui era appena riavviata e senza nuovo programma. PrefissoRuntime14376B sulla baseline contro13416B sulla candidata non dimostra un risparmio di stack del firmware; entrambi sono soltanto uso osservato nelle rispettive storie. Nessuna dimensione è stata ridotta. Picchi, leak e frammentazione sotto carico rimangono aperti.

Per il prossimo intervento:il core0attuale da solo implica circa49,46% aggregato anche ipotizzando core1vuoto. Il lavoro non può concentrarsi soltanto sulle copie diRuntime. Qualsiasi modifica aperiodi,ownership,risorse,priorità,driver o contratti condivisi deve rispettare il piano e l'approvazione richiesti daAGENTS/CONTRIBUTING; nessuna riscrittura o rimozione di servizi per ottenere il numero desiderato. Il diverso piano a maschere resta pendente. Il ripristino non ha corretto il vecchio erroreSDKSize. La successiva [diagnosi del chiamante](SDK_WDT_IDLE_CALLER_2026-12-18.md) ha osservatoIDLE1/Core1 e ha prodotto un piano di correzione ancora da approvare.
