# DEC-R2-RECOVERY-EMPTY-HINT-20261222 — piano prima del codice

Delega timing corrente confermata dall'utente, piano documentato prima del codice.
VM-03,ROW-02,SAF-04 e TIMING_CONSOLIDATION; manuale7,8 e contratti Runtime/Safety.
Obiettivo ridurre blocchi inutili sul percorso Runtime, senza sopprimere funzioni.

## Stato e ipotesi

Riferimento e10, attese sostenute26566:mediaextra173µs,max885µs,nessunoltre1ms;
obiettivo100µs aperto. Cacheoperandi non migliora singolo202µs/33500iter/s contro
184µs/34232; concorrenti interrotti perUSB,sameboot344,non prova di tempi passata.
recovery_round legge Safety.lock+GPIO ad ogni giro anche a epoch0/no recupero.
Safety possiede quei controlli;non spostarli né usarne una copia come consenso.

## Modifica e responsabilità

Flag sperimentale defaultOFF SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT, richiedeR2+
firstresume. Safety pubblica con release un mirror atomico uint32 del SOLO
recovery_epoch, inizializzato0 e aggiornato solo dopo recupero riuscito mentre
Safety.lock protegge l'autorità. Getter readonly acquire, dichiarato solo nel
profilo sperimentale, NON rappresenta READY né autorizza energia/esecuzione.

RowManager mantiene uint32 privato recovery_done_epoch, proprietario UNICO il
Runtime/recovery_round; Init lo azzera prima dei task. Nessun altro contesto lo
legge/scrive. Se Safetyhint==done,non esiste lavoro di recupero da processare e
ritorna senza il getter completo. Se diverso, esegue esattamente il percorso
originale,compresi Safety.lock/alertGPIO/READY,barrier/stage/isolamento e tutte
le configurazioni/persistenze. Nel ramo protetto da rm.lock aggiorna done solo
se recovery_seen==epoch e restore_pending==0. Se restano righe pendenti non
memorizza done; dopo che l'ultimo pending è accettato farà ancora un giro completo
prima di poter saltare. restore_pending viene AGGIUNTO solo in recovery_round
al cambioepoch;gli altri writer possono solo cancellare intenti,non creare
lavoro invisibile. Nessun publisher aggiuntivo ad ogni row_unlock.

Se Safety cambiaepoch dopo il caricamento del hint,il giro successivo conserva
l'evento già esistente TOPIC_SAFETY_STATE/wake_runtime; anche il vecchio getter
poteva precedere un recupero concorrente. Nessun nuovo rate/delay/queue/task.
Zero cambia quando c'è lavoro,zero copia di GPIO/READY. Wrapepoch0 mantiene il
vecchio comportamento che non ripristina epoch0. APIShared nuova solohint:
Safety non dipende da RowManager e nessun accesso a privati altrui.

File:CMakeLists,Safety.c/header,RowManager.c e test pertinenti. ISA,Flow,
progetti,persistenza,dimensioni catture,capacità e protezioni invariati. Altri
esperimenti scartatiOFF;unico flag nuovo controe10. Alternativa:nohint mantiene
il costo;muovere tutto il recupero suCore0 cambierebbe ownership e non necessario.

## Risorse, verifiche e recupero

Massimo16Bstatici conpadding (8Boggetti),0heap/IRAM,frame<=+32B,testo<=2KiB;
budget R2globali invariati. Audit di tutti i writer epoch/pending e degli ingressi
Runtime. HostASan/UBSan Safety+RowManager+Scheduler+VM+debug/entry, nativirow/worker;
verificare epochinvariato sui rifiuti,incremento al successo,recupero dopo
isolamento,annullamento dell'intento,pendingriprovato e rifiuto fisico invariati.
Controllo negativo con mirror bloccato a0 deve fallire i recuperi già coperti;
non caricare mutanti sul dispositivo. DefaultOFF verificato. SDKconfig/protezioni
identici,e mirror in DRAM allineata senza helperatomici nuovi.

Poi60s fisici stessiasset1/10/100ms+compute,stessaUSB/INFO. Solo se beneficio
senza regressioni:60s sostenuti,VM07originale,32contesti,risorse e avvio. Nessuna
adozione con nuovisforamenti/anticipi,reset o funzioni perse;nessunaqualifica
fisica SAF/IO con scheda vuota. Ripristino esattoe10SDKconfermato se negativo.
Nessunmain/tag/release/CI/criteriooriginale chiuso,tolleranze invariate.

## Verifiche prima della misura

15 gruppi ASan/UBSan, 2 scenari nativi e 2 gruppi default OFF passati.
La prova aggiunta copre una transizione di un'altra riga prima dell'osservazione
del recupero e un secondo recupero dopo il completamento del primo. Il controllo
negativo privato che omette la pubblicazione fallisce 4 casi di recupero;
nessun mutante caricato. Getter Safety senza lock/call/helper, simboli allineati
in DRAM; nuovi frame Safety 32 byte, nessuna crescita dei frame preesistenti.
SDK: 8 byte statici, 92 byte testo, zero IRAM contro e10; configurazione identica.
Immagine 53e66d411f0287a08afc791d11a193a1828b6b48c56fc1516e2fafe08bb792bf,
ELF 0d0b15d7e4c3a070105d378b922673e560024a1f6e8d21e2fc19c8c98241edb7.
Conferma SDK dopo upload 77,52 s osservata; screening fisico da valutare.

## Esito fisico — scartato

Screening60s superato: singolo mediana203µs/max515,compute35102,04iter/s;
concorrenti1ms mediana189/max743,10ms mediana207,5/max531,100ms225,5/max557,
zero anticipi/oltre1ms. Vantaggio throughput circa2,5%,latenza nonuniforme.
Prova sostenuta60s:26732attese,media179,31µs,max1426µs,1oltre1ms,zeroanticipi,
richieste già scadute0. Criterio NON passato: variante scartata. Non è prova che
il hint causi da solo il picco; nessuna adozione senza beneficio qualificato.
Cleanup regolare,boot346 earchivio22/boot311 invariati. Ripristinoesattoe10richiesto.
