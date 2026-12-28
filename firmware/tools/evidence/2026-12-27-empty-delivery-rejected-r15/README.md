# R15 — uscita diretta senza consegne, scartata

Stesso commit di valore/qualità/subscriptions/unlock, poi return solo con zero
callback/observer/inoltri/wakeup/overflow ed errOK. Percorsi reali non saltati.
Ipotesi di layout non confermata da un beneficio: **nessuna adozione**.

Firmware effettivamente provato34795988b3450c2050539c7bd9fe6cbe702956923563dc70ebfa92334fc24cd0.
41595campioni60s,media7,025267µs,max38µs,479oltre10,zeroanticipi/crash.
Compute42406,95/s,CPUaggregata88,264%. Media,max e quota ritardi peggiori diR13.
DRAMstatica+0,IRAM8027/8192B;SDK/protezioni invariati. Nessuna suite ampia
aggiunta su un tentativo non utile. Sorgente/flag/CMakeBus rimossi,patchconservata.

La prima compilazioneR15 preservava gli hooktrace ma ometteva i marcatoriLIGHT;
R15b conserva anche quelli. Nessuna immagineR15 iniziale è stata caricata.
Confronto delle sezioniELF allocate:identiche,ma BINdiverso per debugmetadata/
fingerprintELF; quindi caricata e misurata soltanto la realeR15b,senza attribuirle
un test dal solo confronto dei simboli. `trace-preservation-allocated-code.json`
conserva il confronto. Non annullare gli hash delle evidenze storiche.

DopoStop/Delete/radioOFF/16FREE si passa direttamente aR16, costruita daR13,
con il soloRuntime2: nessuna OTA intermedia ripetitiva per il riferimento già
misurato. Ritorno esattoR13 disponibile; R15 non entra nel codice selezionato.
