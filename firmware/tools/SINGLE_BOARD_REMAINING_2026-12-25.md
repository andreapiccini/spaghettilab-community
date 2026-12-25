> **Stato corrente — qualifica USB/rete chiusa20/20:** candidato `06263594…` consolidato, Bluetoothdati e ora continua superati; ultimo boot 533, nessunprogramma,16righeisolate,radioOFF. Preset `v1-candidate` allineata ai flag realmente provati. [Rapporto finale](SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md). I NEXT sottostanti sono cronologia e non riaprono il perimetro fisso. Nessun tagV1 o qualifica elettrica/cluster implicita.

> **Checklist definitiva, perimetro fisso:** [20 righe USB/rete](SINGLE_BOARD_USB_NETWORK_CHECKLIST.md). 19 PASS; unico blocco tecnico SB-20, timer come ultimo punto. Le liste sottostanti sono cronologia e non aggiungono condizioni di chiusura a questa campagna.

> **Aggiornamento DEC-VM-BUS-RETRY:** piano approvato, quattro varianti e confronti fisici da60s completati,15controlli fisici bus e6gruppi host passati. Nessuna variante adottata: R4 media44,258µs contro41,397µs del riferimento; due finestre da un minuto senza extra>1ms non eliminano la possibilità di picchi rari. Sonda R3: IRQ puntuale,1164µs fino aREADY, task Runtime/faseRegistry; causa esclusiva ancora da attribuire. Codice ripristinato e patch conservata. Scheda R19/boot529/crash0,16righe isolate,nessun programma,radioOFF,USBchiusa. [Rapporto e ripresa](VM_BUS_RETRY_2026-12-25.md).

> **Timer aggiornato:** [diagnosi e ripristino](TIMER_OUTLIER_DIAG_2026-12-25.md). Meccanismo bus bloccante identificato su sonda; due algoritmi locali esclusi. [Retry VM](../docs/architecture/PROPOSED_VM_BUS_RETRY_2026-12-25.md) non implementato, da approvare; picchi ancora aperti. Riferimento normale ripristinato e banco chiuso.

> **Aggiornamento:** [campagna R19 aggiuntiva](SINGLE_BOARD_R19_FOLLOWUP_2026-12-25.md). GATT sul candidato esatto, debug/sessioni, VM07, cold boot e persistenza Delete sono ora verificati nei casi documentati. Leggere i limiti prima di usare la tabella storica sotto.

# Collaudi residui — 25 dicembre 2026

Questo è il punto di partenza corrente, insieme a [stato consegnato](RESUME_2026-12-25.md) e [rapporto per gruppo](DIGITAL_CAPTURE_2026-12-25.md). Le liste del 24 dicembre sono storiche. Nessun conteggio di 49/52 righe equivale automaticamente al residuo di oggi.

| Area | Stato e passo successivo | Occorrente |
|---|---|---|
| USB/rete automatici della campagna | VM, eventi, debug, settings, recorder, TCP/ADC, digitale lungo/limiti/trigger, negativi radio/OTA, ora e recovery eseguiti: vedere ogni risultato, non dedurre l'intero requisito da un caso | Nessun nuovo ciclo sano da ripetere senza ragione; riconfermare identità/profilo al prossimo banco |
| Timer | Media bassa; picchi conservati e criterio stretto non universalmente passato. Attribuire i picchi prima di un altro cambiamento, confronto fisico 60 s | Solo scheda USB/rete; decisione architetturale prima di nuovo codice fuori delega conclusa |
| Connessione Wi-Fi già in acquisizione | Casi riusciti e WiFiERROR conservati; non 20/20. Motivo 201 misurato su R16, non dimostrato per ogni errore | Rete disponibile e diagnosi mirata, senza prolungare timeout o ridurre acquisizioni |
| GATT sul candidato esatto | PASS: 60 s, Wi-Fi pronto e tre catture ADC da 15.000 campioni; vedere campagna R19 aggiuntiva | Nessuna ripetizione senza cambio immagine o problema nuovo |
| ISA/debug/persistenza/eventi: criteri non coperti dai casi eseguiti | 17 VM, 11 debug, 17 settings, 15 segnali non provano ogni combinazione. Conservare PRG-01/70KB aperto; wrap ordinale 2^32 eventi diverso dal rollover timestamp già provato | Definire casi mirati dal criterio originale; niente mutazione privata dei contatori spacciata per esecuzione reale |
| ADC e digitale | Ingressi statici: flusso/conteggi/riuso provati; accuratezza, ordine bit e fronti non attestati | Generatore/sorgenti note, oscilloscopio o analizzatore; loopback cablato |
| PWM/RMT/IRQ, 1-Wire e bus esterni | Percorsi elettrici e temporali reali non qualificati dal solo USB | Periferiche, sensori e strumenti; verificare pinout prima dei collegamenti |
| Power/Safety/righe e I2C guasto | Nessun trip nel carico provato; non equivale a sovracorrente/guasto fisico o WCET universale | Alimentazione limitata, carichi controllati, multimetro/oscilloscopio e fixture I2C |
| Cold boot, power loss, flash interrotta | Cold boot/autoboot e Delete persistente PASS dopo due veri spegnimenti. Perdita durante scrittura e slot corrotto NON provati | Per i casi invasivi servono piano di recupero e autorizzazione specifica; preservare credenziali/calibrazione/archivi |
| LED | Progresso OTA già confermato dall'utente senza lampi; altri colori/corrente da verificare | Osservazione visiva e misura di corrente |
| CAN/cluster/OTA remota | Separati dalla scheda singola; conservare problema alimentazione/hot-plug già segnalato | Seconda/terza scheda, collegamenti/terminazioni e alimentazione corretti |
| Matrice/DAC-opamp | Variante senza U77 correttamente esclusa; non prova la variante con matrice | Scheda CH446Q/U77 |

Non creare tag V1 dalla sola campagna. Le prove host/SDK/CI, il software sul dispositivo e i fenomeni elettrici hanno evidenze diverse. Restano separati nel backlog profili risorse, clock 160 MHz/adattivo, MCP e riconnessione/manifesto Flow. Nessuna autorizzazione permanente deriva dalla sessione autonoma conclusa.
