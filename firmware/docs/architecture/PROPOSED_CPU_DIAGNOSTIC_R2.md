# DEC-CPU-DIAGNOSTIC-R2-20261218 — alleggerire la sola sonda

**PROPOSTA,NON APPROVATA.NON IMPLEMENTARE PRIMA DELLA CONFERMA.** Distinta da SDKIdle-hook,remote-scan e ottimizzazioni funzionali.

## Motivo

LaR1 approvata raccoglie dati integri senza fermare i core,ma il confronto fisico600s+60s mostra75,1628% contro73,8837%,+1,2791punti:oltre il limite1punto. Non è qualificata come osservatore. Anche il ripristinoOTA dallaR1 ha superato30s di End:baseline recuperata tramite selezioneSDK dell’immagine già verificata,con controllo finale separato. Non è un successo del percorsoOTA. [Rapporto e dati](../../tools/CPU_PROFILE_BOARD_2026-12-18.md). Non è stata dimostrata la causa unica di questa differenza;non attribuirla automaticamente ai log o al compilatore.

LaR1 controlla il tempo della pubblicazione Safety circa1000volte/s,e invoca il controllo Power a ogni coppia/completamento. Prima di introdurre altre sonde o modificare le protezioni,si propone di ridurre il lavoro caldo dell’osservatore mantenendo le quantità contate.

## Modifica proposta

Solo nel flagdiagnosticoON già esistente:

1. Safety continua a incrementare ogni esito della coda. Controlla l’orologio del report ogni256timer oppure ogni128timeout,invece che a ogni evento eleggibile. Il limite temporale minimo2s resta;la finestra nominale diventa circa2,048s con timer regolare. Timestamp/durata effettivi vengono sempre pubblicati. Nessun timer,callback o heartbeat funzionale viene saltato.
2. Power continua a contare tutte le coppie,errori e durate. Controlla la pubblicazione ogni128esiti,invece di chiamare il controllo a ogni coppia/errore. Usa ancora i timestamp operativi già disponibili. Con circa760coppie/s,il controllo avviene circa6volte/s;la finestra sana può estendersi oltre2s di circa168ms. In errori lenti il report può arrivare più tardi:conteggi conservati,durata effettiva esplicita,nessun dato inventato. I log funzionali dei guasti e Safety restano immediati secondo le regole esistenti.
3. Health e il campionatoreHAL per core rimangono invariati. Stessi ID,16B,sequenze e decoder,nessuna nuova API. Riutilizzare i contatori già proprietari:nessun nuovo stato condiviso,heap,task o buffer. Massimo256B statici e8record/s invariati;verificare il risultato reale,non presumere che112B restino identici senza una build.

Questa proposta cambia la cadenza dell’osservazione,quindi richiede conferma secondo la regola architetturale,anche se non cambia i tempi di sicurezza.

## Perimetro e invarianti

Solo app/entry/contexts.c,middleware/power/power.c e relativi test/strumenti/documenti. Soglia minima2s dei report mantenuta;nessun rallentamento di Safety1ms,Power,freschezza3ms,heartbeatSafety50ms,watchdog1s,Runtime500ms,Comm2s o Flow3s. Clock240MHz,core/priorità,stack,code,capacità e SDK invariati. Nessuna patchSDK,nuovo servizioFlow o modifica del filtro di sovracorrente.

Le3/6transizioni d’errore Power osservate all’avvio restano tracciate:non eliminarle né convertirle in successi. Il programma di banco rimane vuoto,solaUSB/senzaU77.

## Verifiche e decisione

- Test dei contatori:ogni evento contato,nessuna perdita nei gruppi,finestre reali e rate massimo. Coprire timer,timeout,coppie,errori lenti,wrap,reset e fine segmento. Aggiornare solo le attese relative alla sonda;non allargare le deadline del prodotto.
- Regressioni richieste da CONTRIBUTING,configurazioniOFF/ON,quattro profili,IRAM,immagini,statica/stack compilato e wrapper/assertion. OFF non raccoglie nulla. Nessun nuovo significato attribuito alle prove fisiche precedenti.
- Baseline343 recuperabile e backup privato. Confronti600s+60s senzaFlow,stesso assetto e nessun debugger che fermi i core. Delimitare il segmento conPong,conservare preludio e dati grezzi. Nessun nuovo guasto/incoerenza e aumento medioCPU non oltre1punto. Anche unaR2 coerente viene respinta se supera questa soglia:non promettere il guadagno prima di misurarlo.
- Entrambe le direzioniOTA sane devono superare realmente Begin60s/End30s,notifica,boot e statoSDK. Una selezione manualeSDK può recuperare la scheda ma non supera questo requisito;non allargare End per far passareR2.
- Ripristino esatto343,hash selezionato/SDKVALID,stato/righe/archivio verificati. Non lasciareON come firmware operativo. Se passa,usare i dati per presentare separatamente un piano di riduzione CPU del firmware. CTX-01/2 sotto5% e temporizzazioni già fallite restano aperti.

Nessun codiceR2 prima della conferma esplicita dell’utente. La vecchia approvazioneR1 o un invito generale a continuare non autorizzano questa revisione.
