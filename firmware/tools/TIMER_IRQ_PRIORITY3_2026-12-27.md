# Timer: priorità dell’interrupt1→3 — confronto fisico27dicembre

Esperimento scartato,nessuna nuova funzione adottata. Lead64,clock240MHz,SDK5.5.4,DIO/PSRAM80,protezioni,capacità e carico invariati. Stesso pacchettoMCU-score fd32c056,due radioREADY (non traffico dati),programma di calcolo e attese1ms;60s per finestra. Extra rispetto a1ms,non tempo totale.

| Assetto | Attese | Media extraµs | Maxµs | Oltre10 | Oltre80 | Oltre100 | Compute iter/s |
|---|---:|---:|---:|---:|---:|---:|---:|
| Riferimento63a,IRQ1 |35754|8,292527|110|2983|5|1|35070,715|
| IRQ3 prima |35749|8,246720|86|2944|1|0|35059,454|
| IRQ3 ripetuta |35728|8,295594|132|2975|8|2|35034,502|

Zeroanticipi/crash/oltre1ms,nessuna modifica archivio,cleanup completato in tutte le finestre. Il massimo86 della prima finestra non è miglioramento dimostrato: seconda132. Quotaoltre10 quasiidentica(8,34%riferimento,8,24%/8,33%candidato); media equivalente e computeoltre99,8%riferimento. La sola prioritàIRQ non risolve: non promuovere la variazione. Non dimostra assenza di contributi degli interrupt o del tick; può restare attesa dopo la callback.

SDK ammette priorità1..3 eEXCM_LEVEL3; sezioni critiche continuano a mascherare anche3. Modifica isolata del solo inizializzatore GPTimer; RAMstatica/IRAMimmagine delta0,gruppo selezionato7911/8192B. ConfigSDK e macro compilazione identiche al riferimento,immagine1442704B,SHAcdc9e4c763dec5558bdf041683dd1460ea81e4e6221379f4b6639c59b8c33d99. Patch e manifest congelati nelle [evidenze](evidence/2026-12-27-irq-priority3/).

## Da dove vengono i ritardi: prove e limiti

La [sonda storica sul picco86](CACHE_INTERRUPT_ATTRIBUTION_2026-12-27.md) misurava nello stesso intervallo IRQ→clock151,18µs:111,73µsI_STALL_ALL a livello0,28,05µsfuori livello0,11,40µsrestanti. Allarme anticipato65µs:151−65≈86extra. I_STALL_ALL non equivale ai soli cachemiss; il tempo mascherato comprende IRQ e sezioni critiche. È una cattura di una versione precedente,non attribuzione retroattiva di tutti i nuovi picchi.

La sonda sull’ack e la fase mostra ritardi prima dell’ack e una forte correlazione con tickCore1,non causalità evento per evento. C6 con avvicinamento più lungo abbassa media e quotaoltre10,ma rallenta il compute:scartato. Le evidenze indicano un percorso software/memoria sensibile al momento di esecuzione; non un timer che conta erroneamente,né un limite fisso85µs.

## Stato e prosecuzione

Sorgente GPTimer ripristinato aIRQ1. Owner154 esclusivo:5OTA esatta63a e6guard10s accodati. Esito finale da riportare solo dopo completamento. NessunJTAG o bootloader/QE modificato nella campagna. Le qualifiche precedenti restano storiche; non dichiarare tutte le funzioni provate sul candidatoIRQ3. Proposta successivaCLAUDE086: non iniziare passi lunghi nella finestra precedente alla scadenza,senza riordinare o sopprimere servizi e preservando completamenti/timeout. Nessuna adozione senza screening e regressioni pertinenti.

**Ripristino concluso:** OTA63a96de5 confermataSDK eguard10sPASS,boot695/crash0,Standby/programma vuoto/16FREE/radioOFF/INFO originali,archivio invariato. Owner154 esclusivo inattivo dopo6,prossimo7. NessunJTAG dopoOTA né durante la campagna. Sorgente firmware normale invariato rispetto75f5674; solo piani/rapporti/evidenze nuovi.
