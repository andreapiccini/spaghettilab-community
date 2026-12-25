# Collaudi residui — 25 dicembre 2026

Questo è il punto di partenza corrente, insieme a [stato consegnato](RESUME_2026-12-25.md) e [rapporto per gruppo](DIGITAL_CAPTURE_2026-12-25.md). Le liste del 24 dicembre sono storiche. Nessun conteggio di 49/52 righe equivale automaticamente al residuo di oggi.

| Area | Stato e passo successivo | Occorrente |
|---|---|---|
| USB/rete automatici della campagna | VM, eventi, debug, settings, recorder, TCP/ADC, digitale lungo/limiti/trigger, negativi radio/OTA, ora e recovery eseguiti: vedere ogni risultato, non dedurre l'intero requisito da un caso | Nessun nuovo ciclo sano da ripetere senza ragione; riconfermare identità/profilo al prossimo banco |
| Timer | Media bassa; picchi conservati e criterio stretto non universalmente passato. Attribuire i picchi prima di un altro cambiamento, confronto fisico 60 s | Solo scheda USB/rete; decisione architetturale prima di nuovo codice fuori delega conclusa |
| Connessione Wi-Fi già in acquisizione | Casi riusciti e WiFiERROR conservati; non 20/20. Motivo 201 misurato su R16, non dimostrato per ogni errore | Rete disponibile e diagnosi mirata, senza prolungare timeout o ridurre acquisizioni |
| GATT sul candidato esatto | BLE READY non basta. Storico GATT su precedente immagine resta valido solo per quella | Mac sbloccato e possibile conferma di abbinamento dell'utente |
| ISA/debug/persistenza/eventi: criteri non coperti dai casi eseguiti | 17 VM, 11 debug, 17 settings, 15 segnali non provano ogni combinazione. Conservare PRG-01/70KB aperto; wrap ordinale 2^32 eventi diverso dal rollover timestamp già provato | Definire casi mirati dal criterio originale; niente mutazione privata dei contatori spacciata per esecuzione reale |
| ADC e digitale | Ingressi statici: flusso/conteggi/riuso provati; accuratezza, ordine bit e fronti non attestati | Generatore/sorgenti note, oscilloscopio o analizzatore; loopback cablato |
| PWM/RMT/IRQ, 1-Wire e bus esterni | Percorsi elettrici e temporali reali non qualificati dal solo USB | Periferiche, sensori e strumenti; verificare pinout prima dei collegamenti |
| Power/Safety/righe e I2C guasto | Nessun trip nel carico provato; non equivale a sovracorrente/guasto fisico o WCET universale | Alimentazione limitata, carichi controllati, multimetro/oscilloscopio e fixture I2C |
| Cold boot, power loss, flash interrotta | Reset normali, watchdog e rollback non sono perdita di alimentazione | Intervento utente o alimentazione controllabile; preservare dati/archivi |
| LED | Progresso OTA già confermato dall'utente senza lampi; altri colori/corrente da verificare | Osservazione visiva e misura di corrente |
| CAN/cluster/OTA remota | Separati dalla scheda singola; conservare problema alimentazione/hot-plug già segnalato | Seconda/terza scheda, collegamenti/terminazioni e alimentazione corretti |
| Matrice/DAC-opamp | Variante senza U77 correttamente esclusa; non prova la variante con matrice | Scheda CH446Q/U77 |

Non creare tag V1 dalla sola campagna. Le prove host/SDK/CI, il software sul dispositivo e i fenomeni elettrici hanno evidenze diverse. Restano separati nel backlog profili risorse, clock 160 MHz/adattivo, MCP e riconnessione/manifesto Flow. Nessuna autorizzazione permanente deriva dalla sessione autonoma conclusa.
