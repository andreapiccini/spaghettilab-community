# Diagnosi causale R1 — prima partizione completa

Stessoasset b2e427...;soloSBB_DIAG_R2_CAUSAL_TIMING rispettoe10/Q16,vecchi
osservatoriA/B/operand/recoveryOFF. SDK/protezioni identici,296Bstatici,+2200Btesto,
256BIRAM,frameaggiuntivomax64B/gettime+16B.20gruppiASan/UBSan superati,di cui il
nuovo verifica somme/correlazione/fullalarm64bit/reset/cancellati/ordine invalido.
PrimoCMakeflag collocato troppo tardi e warningindentSDK corretti prima del flash;
fallimenti conservati.20gruppi non sono prove di precisioneMCU.

OTA77,56s/SDKconfermato,boot356. Stessoasset60s OFF:24642attese,media+221,280µs,
max1068,1oltre+1000,zeroanticipi. ON:23747attese,media+230,853,max924,zeroanticipi/
oltre+1000. Somma5482072µs esattamenteuguale fraVM eosservatore;23747/23747IRQ
correlati all’alarm_value64bit/target/serialefresco,0invalidi/mismatch/cancellati/
IRQrespinti. Tutte le14fasi partizionano esattamente la stessa somma.

| Tratto | Mediaµs,stessi23747campioni |
|---|---:|
| Deadline→IRQ | 26,395 |
| IRQ→READY | 130,609 |
| READY→ingressoVM,dopo bounds capitolo | 48,694 |
| IngressoVM→valoretime_now | 25,155 |

Solo29APIreceive attraversano l’IRQ (0,122%):il relativoIRQ→uscitaAPI è4,034µs,
poiREADY115,448µs. Non chiamare l’intero130,609 «risveglioFreeRTOS» o affermare
che gli altri campioni fossero certamente in esecuzione:non è unhookkernel.
Le fasi wall includono preemption/lock:Registry52,858µs,Scheduler76,802,
checkpoint81,763;altri19,430µs circa. Non sono costiCPUesclusivi o disgiunti
dai quattro tratti sopra,non sommarli ai tratti. MissingIRQ0 in questa prova,
nessuna garanzia universale. Nessuna causalità di un singolo servizio prima
dell’esclusione controllata.

L’immagine compilataOFF è già più lenta del riferimentoe10 173,220µs:gli hook
eil layout cambiano il percorso. ONvsOFF aggiunge9,574µs qui. **Diagnosi,non
ottimizzazione o qualifica del firmware definitivo**;nessun trasferimento dei
valori assoluti alla baseline. Prossimo confrontoA/B/A stessaimmagine:Registry
attivo/escluso/attivo,protezioni sempre attive. Stop/Delete,INFO/16righe isolate,
boot356 earchivio22/boot311 conservati. NessunrawRAM/flash/NVS o segreto pubblicato.
