# Chiusura della qualifica: una scheda, USB e rete

**Checklist concordata chiusa: 20/20 PASS.** Questa conclusione riguarda il banco senza periferiche o strumenti; non equivale al tag V1 né alla qualifica elettrica, della matrice o di un cluster. Non sono stati aggiunti obiettivi.

## Immagine qualificata

- BIN SHA-256: `06263594a7193c3025f2d9b0a61f356eda620d4bf11bad0bfd964ff6d811b685`.
- ELF SHA-256: `c3d4b9b291d470f5008a0e12259e9e1373bae39de6ac91d3c0f7d55e5325729a`.
- Base sorgente: `cc22cb71138147a212316b91dfa9265d8988b02d`, più i file identificati nel manifest. La pubblicazione del ramo è autorizzata dall’utente; il commit Git identifica il pacchetto sorgente finale.
- Preset `v1-candidate`: `SBB_EXPERIMENT_VM_BUS_RETRY=ON` e `SBB_EXPERIMENT_REGISTRY_QUIET_GUARD=ON`, come nel binario provato. Osservatori di banco disattivati; CPU a 240 MHz, Flash e PSRAM a 80 MHz, impostazioni SDK e protezioni invariate.

## Risultati conclusivi

| Prova | Risultato |
|---|---|
| Ora continua | 3607.200 s, 571 acquisizioni: 285 ADC da 15.000 campioni e 286 digitali da 150.000 |
| Protezioni e integrità | Nessun nuovo intervento Safety, reset o crash; contatori I2C/Power e guasti DMA a zero |
| Bluetooth autenticato | 60.091 s, 45 risposte di stato e tre acquisizioni ADC da 15.000 campioni, con Wi-Fi pronto |
| Timer, prima finestra | 33.126 attese; extra medio 47,680 µs, massimo 819 µs |
| Timer, con tre scritture | 33.127 attese; extra medio 47,621 µs, massimo 783 µs |
| Criterio timer concordato | Su 66.253 attese: zero anticipi e zero extra oltre 1.000 µs |
| Memoria | Delta RAM statica e IRAM: 0 byte; frame Registry: 48 byte prima e dopo |
| Stato finale | Boot 533, programma assente, slot FF, 16 righe libere/isolate, radio spente, porta USB liberata |

Durante l’ora erano attivi due programmi VM con cadenze di 10/20 ms e due radio pronte; i dati passavano via USB. TCP e GATT sono stati verificati separatamente con acquisizioni: non si dichiara traffico contemporaneo sui due trasporti durante l’ora. Il massimo di occupazione heap osservato è 94.117%; non è una misura distinta della memoria interna, DMA e PSRAM libera.

La media del timer è circa 6 µs superiore al riferimento di 41,397 µs. Il contatore di lavoro concorrente sale da 2.001.437 a 2.286.267, circa il 14,2%; misura il lavoro del programma di prova, non la percentuale di CPU libera. I due massimi misurati non sono una garanzia per ogni possibile carico futuro.

## Funzioni consolidate

Sul candidato sono passati VM e verificatore (17 casi), segnali (15 casi e overflow), debug (11+8), impostazioni (17), recorder con 16 segnali per 60 secondi, ADC2 one-shot e rifiuto del DMA non supportato, 20 catture digitali lunghe e 12 casi sui limiti, quattro trigger, TCP per 60 secondi con ADC/digitale, dieci riconnessioni Wi-Fi con BLE pronto e digitale armato, due rifiuti OTA. Gli 11 gruppi host e i sette casi di retry verificano logica e stati, senza attestare tempi fisici.

La modifica evita l’attesa bloccante della VM sul mutex del bus e salta il giro Registry soltanto quando il registro autorevole, sotto lo stesso mutex, è completamente vuoto e senza lavoro locale/remoto pendente. Nessun servizio occupato viene diradato. Non cambiano frequenze, capacità, timeout o soglie. Vedere i [contratti di manutenzione](../docs/architecture/VM_BUS_RETRY_AND_QUIET_REGISTRY.md).

La lettura limitata dei contatori è avvenuta dopo l’ora, fuori dalla finestra funzionale. In seguito è stato reinstallato normalmente lo stesso binario, con conferma SDK e controllo finale di 10 secondi senza debugger, ripristinando il boot ordinario protetto. Il binario cresce di 400 byte; il cluster IRAM resta di 5.599 byte.

## Evidenze riusate e fallimenti conservati

Le prove con veri spegnimenti, autoboot, Delete dopo spegnimento, fault watchdog e rollback restano evidenze storiche R19: non vengono presentate come nuovi guasti o interruzioni fisiche su questo BIN. Sono riusate per i meccanismi non influenzati: bootloader, partizioni, persistenza, protocollo, protezioni e macchina OTA invariati. Il nuovo stato privato VM è azzerato nei percorsi esistenti di init/load/reset/trap/unload/Stop; gestione programmi, impostazioni, funzionamento VM e OTA normale/negativa sono stati ripetuti. Il manifest conserva gli hash delle sorgenti e la checklist mantiene le evidenze originali.

I tentativi di 75,892 s e 2.596,263 s, interrotti per il pairing, non sono ore superate né vengono sommati all’ora continua. Restano conservati i tentativi Bluetooth senza autenticazione, gli errori di preparazione dei fixture e lo Stop su programma già fermo (0x0906), seguito da Delete dell’esatto fixture con pulizia riuscita. L’asserzione aggiunta sul contatore Power totale del primo spezzone era errata: il timeout recuperato precedeva la finestra; dato e contesto sono conservati. La soglia firmware di 3 ms non è cambiata.

Il picco R19 di 1.331 µs e le varianti scartate rimangono nel registro. La chiusura attesta i criteri finiti concordati sul candidato. Le prove con strumenti, carichi, altre schede, matrice e gli altri elementi esclusi restano nel loro backlog, senza diventare nuove condizioni di questa campagna.

[Checklist canonica](SINGLE_BOARD_USB_NETWORK_CHECKLIST.md) · [Registro JSON](SINGLE_BOARD_USB_NETWORK_CHECKLIST.json) · [Manifest delle evidenze](evidence/2026-12-25-fixed-checklist/sb20-candidate/manifest.json).

Prossima campagna distinta: [preparazione delle due schede](TWO_BOARD_SETUP.md).
