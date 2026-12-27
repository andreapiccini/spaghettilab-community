# DEC-EARLY-WAKE-HANDOFF-R1 — prova autorizzata

Andrea approva correzione del risveglio anticipato e confronto fisico60s con
media,picchi,CPU e preservazione servizi. Base7589c06,normaleBIN63a96de5.
Impatto HAL/Scheduler: una nuova flag boardR2/lead64,OFF perdefault, conserva
pending se remaining>64 µs. Il checkpoint ricontrolla per un budget64 µs prima
di tornare ai servizi,cedendo subito a comandi in attesa o ammissione negata.
Nessun comando applicato nel ricontrollo: target/epoch restano Runtime-owned.
I confini esistenti gestiscono comandi, cancellazioni e completamenti.

La guardia settle remaining<=64 µs e la scadenza originale restano invariate.
Il budget di ricontrollo è distinto: fino64 µs prima delsettle,quindi fino128 µs
nominali totali esclusiIRQ/preemption. È costoCPU da misurare,non tolleranza
allargata. Su target anormalmente lontano il budget termina mantenendo pending:
nessuna attesa illimitata. Nessun servizio saltato,possibile differimento
limitato albudget. Nessuna nuovaRAM statica,stackextra≤128 B,IRAMtotale≤8192 B
includendo helper completo. Ordine,capacità,protezione,ISA,persistenza invariati.

Alternative: solo pairing clock riduce earlyIRQ ma non corregge ilcontratto;
aumento cieco settle o attesa illimitata esclusi. Una immagine,60s,CPUtopic1Hz,
fixturefd32c056 econtatorecalcoloMCU. Riferimento normale precedente medesimo
banco/config. Non adottare miglioramenti timer a costo di minore lavoro
concorrente. Controlli funzionali mirati dopo beneficio,nessuna qualifica
generale dalminuto. Conservare patch/esiti/hash. RipristinoOTA normale63a con
SDKconfermato se nonmigliorativo,regressivo obudgetfallito. Nessun JTAG,bootloader,
eFuse,main/tag o soglia modificati. Richiesta misurare prima,non provare a caso:
bersaglio è il ramo early>64 osservato5/5picchiR8,49eventi nella mappa normale.
