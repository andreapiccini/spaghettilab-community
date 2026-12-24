# Cattura digitale in PSRAM con due radio — 24 dicembre 2026

**Lo screening fisico è passato:** tre catture da 15000 campioni a 10 kHz, 100 kHz e 1 MHz con Wi-Fi station e BluetoothREADY, trasferimento suTCP autenticato, un solo controlloreFlow. Finestra 60,002 s, 50 risposte di stato,90000 B di campioni ricevuti completi. Nessun buffer, frequenza, stack, coda o soglia ridotto. Il firmware finale è **4b09220cff39208fceb8daab7064c589e65077793021de8a7f21a47ba0769cee**,1438016 B. Non è ancora qualifica integrale v1.

## RAM e funzionamento

| Assetto misurato | Interna ordinaria libera | PSRAM libera |
|---|---:|---:|
| Dopo catture/Stop/Delete, TCP ancora attivo, entrambe radioREADY |16127B =15,7KiB |125004B =122,1KiB |
| Minimi conservativi registrati nel collaudo digitale |**11443B =11,2KiB** |**111652B =109,0KiB** |
| RadioOFF dopo tutte le prove, prima dell'OTA finale |80507B =78,6KiB |166592B =162,7KiB |

Minimi: somma dei minimi storici dei singoli heap dalboot 442, non fotografia simultanea o blocco contiguo massimo. RTC7788B separati. Pool ordinario245611B, PSRAM2097132B. Topicmemoria massimo94,3357%, sotto95% invariato; la percentuale è il massimo di due pool e includeRTC sul lato interno, non tradurla direttamente nei byte ordinari. Nessuna nuova percentualeCPU per core qualificata.

IlDMA usa32256B (8×4032B) già compresi nell'arena catturaPSRAM524288B. Meter separa una coda32320B con padding, ilDMA allinea il proprio intervallo64B, la finestra scrive soltanto nel prefisso. Verificati puntatore/range reali,3avvii in prestito/0owned e rilascio delDMA dopo le tre catture, senza leggere payload/stack/credenziali. LaFIFO8192campioni/16384B resta separata e integra, sorgente grezza1 MHz/16 bit invariata. Nessun nuovo pool grandePSRAM o nono owner persistente (restano8/8).

D53 resta 262144 campioni. Il limite245984 è solo la capacità privata del percorso in prestito: se la richiesta è più grande, tutta l'arena torna alla finestra e ilDMA usa il percorso interno originale quando le risorse lo ammettono. **Non tronchiamo richieste.** Verificato su scheda, radioOFF, fallback con262000campioni a1 MHz/262ms,524000B completi in12,30s sul client. I144campioni residui fino al massimo esatto sono coperti dal test nativo della finestra512KiB, non una prova elettrica del massimo esatto. Massima finestra con due radio resta dipendente dal budget e non qualificata da questo piano.

Dopo il fallback:1000campioniADC1/10 kHz e1000digitali/1 MHz completi, sullo stesso avvio. Ultima lettura conferma4prestiti/1owned, descrittori e flag prestito rilasciati. Preservati Stop/Delete, epoche, acquisizione unica, errori su dati incompleti e percorso ADC.

## Avvio corretto e tentativi conservati

Le prime varianti riservavano correttamente il buffer ma non ricevevano dati. A599 e275b: timeout della prima cattura, non test passati. La sola modifica del sincronismo non basta. Diagnosi successiva con213ee: il firmware registra una sola fotografia dei registri mentre attende e la si legge dopo isolamento, senza fermare ilmicro durante la cattura. GPIO41 commuta ePCLK seleziona41, datiDMAzero/FIFOvuoto; il vecchio driver non collegaHSYNC e mantiene i segnali di abilitazione in una sequenza incompleta.

La variante finale impostaHSYNC interno alto e abilitaVSYNC con un fronte0→1 dopo avvio del clock, mantenendo entrambi alti per la cattura uniforme. Nessun nuovo pin, timer o clock; resto della configurazione1 MHz/16 bit invariato. Descrittori interni, datiPSRAM con cache writeback/invalidate prima dell'avvio e M2C solo sui blocchi completati. Nessun accessoPSRAM inISR. SuStop,GDMAstop+reset FIFO/FSM precedono disconnect/delete/rilascio, così la memoria non viene riusata con trasferimenti pendenti.

Nei tentativi falliti sono osservati anchePWR_READING_FAILED0x0301 e riga2LOCKED; recuperoSAF04 normale riuscito, nessuna forzatura/abbassamento soglie. Il precedente halt diagnostico26 ms può alterare la verifica3 ms della coppiaINA226; la causa di tutti gli interventi non è però isolata e non vengono attribuiti automaticamente aldebug. Gli eventi sono conservati. Nel log consegnato non si osservaSafety_trip delboot 442 finale; archivi e crashcounter restano invariati durante le prove positive. Annullamento/guasti negativi meritano qualifica dedicata successiva.

## Verifiche e stato finale

Unici macrodelta dal682e: DIGITAL_PSRAM_WORKSPACE=ON e SAMPLER_ALLOC_TRANSACTION=ON. Il secondo eraOFF nel riferimento, attivato come prerequisito già esistente del piano approvato. Flag nuovi restano defaultOFF. SDKconfig identico, dipendenza privataesp_mm dichiarata. Costo linker ** +96 B statici interni,0 IRAM** nel profilo diagnostico; nessun aumento stacktask. Tetto progetto perframe aggiuntivo128 B rispettato (massimo112 B per nuova funzione; meterround+16B). Audit sul nuovoELF di ISR/encoderRMTTX e22funzioniR2PASS, tettoIRAM8 KiB invariato. Quattro gruppi nativiON e quattroOFF PASS: sampler,capture_ring,capture_flow,adc_gpio. Nuovi casi: spaninvalido/overflow senza prenotazione, rifiuto prestitoADC, notifica terminale piena/quiescenza, wrap/pretrigger senza toccare tutta la coda prestata. Non sono prove fisiche delDMA; ASan/UBSan restano non qualificati come già documentato.

Timer60s con stesso asset:33173attese da1 ms, extra medio **48,843µs**, massimo **516µs**, zero anticipi o oltre+1 ms. Precedente682e:43,997µs medio; differenza di una singola finestra+4,846µs, senza attribuzione causale o promessa di miglioramento. Criterio esistente superato. Nessun debugger nelle finestre finali dati/ADC/timer; soli metadati dopo quiescenza e isolamento, guardia150 ms e ripresa controllata.

OTA in uscita verso la stessa immagine normalmente ammessa88,991s,SDKconfermato. Ultimo stato prima della chiusura delcheckpoint: **boot 443/crash 0**, VMferma/16 righe isolate/radioOFF, archivio27/427 conservato. Owner 101 chiuso al comando 21, porta rilasciata. Il successivo lavoro su singola scheda è autorizzato daAndrea e ha un nuovoowner; non confondere il checkpoint con lo stato di quella campagna. Nessun main/tag/release o provisioning.

## Limiti da mantenere visibili

Banco: una scheda solaUSB, riga2/GPIO10 senza sorgente nota. Quantità/trasferimento/descrittori non provano accuratezza elettrica, ordinebit/byte o assenza di campioni ripetuti/persi su un segnale noto. I tre hash uguali sono compatibili con ingresso costante/flottante: non usarli come prova di forma d'onda. Nessun trafficoGATT contemporaneo alTCP, un solo collegamentoFlow accettato dall'utente. Restano trigger/segnali noti, cancel/reconnect/pressione/verificatore e qualifica estesa, CANmultischeda/periferiche/carichi. Non chiudere tutti i106ticket/256criteri da questo screening.

[Evidenze e riproduzione](evidence/2026-12-24-digital-psram-workspace/manifest.json), [piano approvato](../docs/architecture/PROPOSED_DIGITAL_CAPTURE_PSRAM_WORKSPACE_2026-12-24.md). Manifest originale contiene commitbaseff713cc+hash dell'overlay, incluso nel commit di questo checkpoint. Usare ESP-IDF5.5.4, SDKconfig identico682e e argomenti CMake delbuild.json in cartella nuova. Rootlocale work/v1-digital-psram-gates-2026-12-24 congela4b09 e prove; prime tre rootdocumentano i fallimenti. Binari/credenziali restano locali. Rollback: immagine682e congelata o ricompilare esplicitamente entrambi i nuovi flagOFF; non usare cache mutabile come identità.
