# DEC-TCPIP-SYSTEM-CORE-20261225 — prova di affinitàSDK

Autorizzazione utente: taskdiSistema suCore0 se migliora realmenteCore1,delegatiming
21dicembre,e richiesta corrente picco299us prima di media10us. Piano prima
dell'esperimento,nessuna nuova funzione o qualifica generica.

## Dati e ipotesi, non causa già dimostrata

PostServicePoll isolato:35094attese,media27,795us,max197us,661oltre100us,0anticipi.
Il vecchio riferimento normale28669d0e ha27,565us/max299/753oltre100us.
Due tratti lunghi misurati nella sonda:scansioneiscrizioni e residuo del frammento.
La sola bitmap32B non dà un beneficio netto e rimaneOFF.

Runtime è suCore1 a priorità1 (r2core1servicepreemptOFF); TCPIP SDK ha priorità18
e NESSUNA affinità. Quindi può preemptareCore1, nonostante il contratto di
separazione sistema/utente. WiFi/BLE/esp_timer/main sono giàCore0. La traccia
IRQmostra Runtime al momentoIRQ ma non esclude altri task eseguiti DOPOIRQ;
i244us nella scansione sono tempo di parete, non necessariamente244us CPU.
Questa prova verifica l'ipotesi,senza affermare che TCPIP causasse il299us.

## Unico cambiamento rispetto al candidatoPostServicePoll

StandardKconfig LWIP_TCPIP_TASK_AFFINITY_CPU0=y,inveceNO_AFFINITY. Priorità18,
stack,mailbox/buffer,throughputlimiti,timeout,clock,VM/Core1 e altreaffinità
invariati. Nessun codiceSDK modificato. DeltaSDK ammesso SOLO le tre chiavi
NO_AFFINITY/CPU0/AFFINITY; verificare primaOTA. Stessa istruzione e buffer,
nessunaPSRAM/heap/task nuovo; misurare deltaELF. BitmapOFF,PostServicePollON,
tutte sondeOFF. ClusterR2≤8192B invariato.

Rischio: maggiore contesaCore0 con Safety/I2C/servizi. Non adottare senza
prova breve di datiTCP con ADC e radio entrambeREADY,assenza fault/protezioni
e progressoVM/debug. Non abbassare prioritàSafety,non allargare soglie o
ridurre frequenze. Se l'affinità non migliora tempi o penalizza altri servizi
ripristinare NO_AFFINITY e normale congelato.

## Confronto

OTA/confermaSDK,60s stessafixture1ms+peer/radioREADY,zeroJTAGnella finestra.
Media/max/oltre100/anticipi/peer. Ripetere se utile,poi regressionimirate
USB/VM/debug/bus/ADC/digitale/TCP+ADC. Nessuna nuovaora o limitehard garantito.
La media<10us viene affrontata soltanto dopo la coda,come richiesto.

Nota preflash:SDK5.5.4 genera anche i tre aliasdeprecatiCONFIG_TCPIP_TASK_*
delle tre chiaviLWIP_TCPIP_TASK_*. La guardia iniziale ha respinto la build
prima del flash perché contava3chiavi anziché6nomi equivalenti. Allowlist
estesa SOLTANTO ai tre alias con gli stessi valori; nessun'altra opzione
SDK ammessa. Non sono tre nuove modifiche di comportamento.
