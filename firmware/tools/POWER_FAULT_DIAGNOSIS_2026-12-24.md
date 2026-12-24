# Diagnosi del tripPower della qualifica

**Non ancora risolto: causa del rifiuto circoscritta, correzione di scheduling proposta e non implementata.** [Piano concreto](../docs/architecture/PROPOSED_INTERNAL_I2C_PRIORITY_2026-12-24.md), [perimetro diagnostico](../docs/architecture/POWER_FAILURE_DIAGNOSIS_2026-12-24.md).

4b09/boot447: metadati76failure/75retry, ultima8759470734us, trip8759472ms. Questo suggerisce seconda failure, non prova il codice originale. Dopo recuperoSAF-04 ordinario si carica la sola diagnostica+16B: immagine568cf4f0, SDK/profilo e soglie identici; costo totale rispetto682e112Bstatici, quindi+16B rispetto4b09,0IRAM. Auditencoder/ISRRMT e22simboliR2PASS,SDKconfermata. Non è una correzione operativa.

**Riproduzione fisica:** VM10/20ms, Wi-Fi+BLE_READY, alternanzaADC1000 e digitale15000 campioni, richieste ravvicinateUSB.67catture/33,492s prima deltrip; massimoheap93,9499%. Nessun debugger nella finestra. DopoStop/Delete/radioOFF, soli metadati e coresripresi23,2ms:

| Campo | Valore |
|---|---:|
| Failure/retry cumulativi |14/13 |
| Fase |VOLTAGE, jobcoppia |
| Codice originale |HAL_TIMEOUT0x0f04 |
| Durata coppia |3373us, oltre3000us |
| Età lettura precedente |141254us, ancora sotto150000us |
| Failure precedenti |1 |
| Ora ultima failure |68800388us |
| Safety_trip |68801ms/PWR_READING_FAILED |

È dunque documentato un timeout della coppia mentre è già presente una failure; non un superamento di corrente o della sogliaRAM. Il codice non distingue ancora timeoutSDK da rifiuto delwrapperperdurata; nessun dato è stato accettato tardivamente. L'attribuzione dell'eccesso aCPU/IRQ, e non al tempo fisicoI2C, va verificata. Proposta: workerinterno4→6, altri invariati, preservando tutti i tempi/controlli; approvazione architetturale richiesta prima del codice.

**Ripristino:** normaleSAF-04 accettato, Stop/Delete,16righe isolate/radioOFF; guardia finale448/crash0, archivio conservato, owner104chiuso8. Diagnostica568cf rimane installata, niente ora nuova né variantepriorità caricata. Nonmain/tag/release/eFuse/provisioning.

Host:13Powerpassano conretryOFF. ConPAIR_JOB+retryON,18test/4fallimenti; gli stessi4risultati sono riprodotti collegandoPoweroriginaleefe5f86 allo stesso testbinario. L'iniezione ritarda la consegna e presume il vecchio metodo; il jobcoppia conserva tempi fisici. È una discrepanza dei casi di test da correggere, non una nuova regressione dimostrata; non dichiarare tutti i gruppiONsuperati. Conservati entrambi i log. Nessun testhost sostituisce le misure fisiche.

[Evidenze](evidence/2026-12-24-power-fault-diagnosis/manifest.json). Binari completi, credenziali e rawdump esclusi. La prova intensa fallita non è la qualifica di un'ora. Proseguire con esperimento mirato solo dopo approvazione, poi nuovaqualifica solo dopo beneficio verificato.
