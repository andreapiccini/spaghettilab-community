# Chiamante del messaggio watchdog SDKSize — 18 dicembre 2026

**Riprodotto e osservato:il chiamante è IDLE1 sul core1. Nessuna correzione applicata, candidato non adottato.** Il vecchio fallimento della primaOTA0.7.0 resta registrato; non è stato un timeout dimostrato del watchdog o un reset dimostrato provocato da quel messaggio.

Il nuovo caricamento dello stesso payload0.7.0 è passato senza debugger e senza messaggio nel boot catturato,con notifica e60,063s stabili. Questo non cancella il fallimento originale. Identità e immagine fisica riletta conSHA256dd383107f935d5890fd6d38918663e9e83bc5c49595f09c421f818a546705856,slot0/seq11/SDKVALID verificati prima di usare gli indirizzi del debugger. Backup4MiB fresco privato conservato.

Diagnosi separata e limitata:dopo il reset controllato il breakpoint si ferma prima del primohealth round,armed0/state0. Poi viene verificato su entrambi i core il breakpoint nel solo ramoNULLdel lookup watchdog. Primo tentativo senza errore nella finestra; secondo tentativo conPC42066c83 suCore1,TCBcorrenteIDLE1,entryNULL ehandlecoincidente con quello del kernel. Il ritorno42066cd6 corrisponde alla call daidle_hook_cb dell'esattoELF0.7.0,con bytesverificati anche nel payload. Nessuna API del firmware chiamata,nessun dato o sorgente del firmware alterato; solo controlli del debugger e letture. Non riutilizzare questi indirizzi per un altroELF.

Il codiceSDK mostra il percorso:la riconfigurazione rimuove le registrazioniIdle,mentre un callback già iniziato può successivamente chiamare il reset. La riproduzione conferma quel chiamante; il primoerrore storico non aveva un trace e resta un evento distinto. L'errore è quindi da affrontare come sincronizzazione del ciclo di vita,non sopprimendo log o controlli.

Breakpoint rimossi,core ripresi e debugger chiuso. Eseguiti normali resetSDK,nuovo readbackesatto e60,125s stabili della0.7.0;archivio515invariato,programmaEMPTY,righe libere. [Manifest](evidence/2026-12-18-wdt-idle-hook/caller-diagnostic.json). Il ripristino della baseline343 è stato avviato dopo la diagnosi ed è ancora da confermare al momento della nota.

La patchSDK non è autorizzata dal precedente piano di sola compilazione. È stato preparato il [piano DEC-WDT-IDLE-HOOK-20261218](../docs/architecture/PROPOSED_WDT_IDLE_HOOK_FIX.md),che riusa lo spinlockSDK per serializzare callback e rimozione e lascia invariati i controlli pubblici e la politica watchdog. **Richiede conferma prima del codice.** Non è una promessa diCPU<5%:le altre misure/funzioni e il [collaudo](COLLAUDO_FUNZIONI.md) restano aperti.
