# Programmi complessi e stabilità singola scheda — 24 dicembre2026

Esito durata: **NON SUPERATO / INCOMPLETO: consultare esito e cleanup, nessun PASS della durata**. Immagine4b09220c, sorgente6fcab42; nessuna modifica firmware, clock, protezioni, capacità, stack o frequenze. Una schedaUID30962499065124, solaUSB, senza sorgenti/carichi esterni. Prove autorizzate daAndrea in autonomia fino al ritorno.

## Verificatore e VM

ConWi-Fi eBluetoothREADY, grafi128 e512diramazioni/ricongiungimenti conCALL/RET verificati ed eseguiti: contatore finale128/512. Caricamento e verifica rispettivamente0.493s e3.399s. Pacchetto con tipi globali incompatibili rifiutato0x0904 in entrambi i casi; hash e contenuto del programma valido conservati. Stop/Delete, radioOFF, boot/crash/archivio invariati. Non dimostra qualunque grafo o il massimo128KiB.

## Stabilità combinata

Obiettivo3600s; durata registrata **1765.856s**. DueVM conwait10/20ms, un capitolo di configurazione della riga2 inINPUT; Wi-Fi station eBluetoothREADY. Catture alternate: ADC1000campioni a10kHz/100ms, digitale15000campioni a1MHz/15ms, una richiesta circa ogni5s. Un controlloreFlowUSB; non trafficoTCP/GATT simultaneo. Nessun debugger nella finestra. Contatori letti solo dopo pausa debug al termine.

Acquisizioni complete: **353**, ADC176, digitali177, bytecampioni5662000. MassimoTOPIC_MEMORY_USED osservato **93.9619%**, massimo fra heapinterno ePSRAM; non identifica da solo il pool limitante o i byte liberi. Non è misura del blocco contiguo massimo, leak nullo o margine stack di tutti i task. Nessuna nuovaCPU per core.

Errore/interruzione riportati integralmente neiJSON; non trasformare una durata parziale in prova di un'ora. Bootfinale **non verificato**, crash **non verificato**. Guardia finale completa: **False**; solo se vera sono verificatiIdle/16righe isolate/radioOFF/archivio conservato. ProprietarioUSB103 chiuso; nessun processo di banco resta dopo la chiusura. Nessunmain/tag/release/eFuse/provisioning.

## Copertura ancora aperta

Il carico non è worstcase universale. Restano stackglobali, margini per altri grafi/massimo programma, recorderun'ora e rollover32bit, distacco fisico dei soli dati, trigger/pretrigger e ordinecampioni su segnali noti, precisione ADC/tensioni e protezioni elettriche, bus/periferiche esterne, CANmultischeda e variante matrice. La qualifica completa dei106ticket/256criteri non deriva da questo test. Il codiceerroreOTA non valida restaFW-NEG-01, senza modifiche alla verificaSDK.

CI: nessun runpush trovato per03b8c63; workflowfirmware-ci.yml limita i push automatici amain e ammettePR/manuale. NessunaCIverde dedotta dal push del ramo o dalla prova fisica. Non eseguito nuovoCIjob in questa campagna.

[Manifest e risultati](evidence/2026-12-24-single-board-complex/manifest.json). Rootlocale work/v1-single-board-complex-2026-12-24. Script/asset e logcampioni conservati; credenziali, binari completi firmware e rawdump esclusi. Leprove60sprecedenti e gli errori degli script restano nella cronologia.
