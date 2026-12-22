# DEC-R2-VPORT-COMM-HINT-20261222

Piano prima del codice, coperto dalla delega esplicita sul timing in corso.
Nuovo esperimento default OFF; nessuna adozione automatica o modifica di soglie.

## Problema e ipotesi

cc2f senza osservatori resta riferimento:4500campioni entro+1ms,mediane circa
200µs; nessuna garanzia universale o risultato sotto100µs. Indice e IRAM hanno
mostrato nuovi outlier e sono scartati. Ripristino cc2f dopo IRAM in corso.
Un precedente witness correlato ha mostrato Runtime in attesa di rm.lock per
1001µs; non è stato identificato il proprietario di quel preciso evento.
Non attribuiamo quindi i picchi attuali a Comm senza nuova prova.

Nel codice attuale Comm prende comunque rm.lock ogni giro soltanto per scoprire
che Vport non ha un commit da salvare. I giri restano entro WAIT_COMM_US=10000µs
o i risvegli già esistenti. Se Comm viene sospeso dal lavoro core0 mentre possiede
il mutex, Runtime può attendere anche quando non c'era alcun lavoro Vport.
L'ipotesi è eliminare questa opportunità di contesa nel caso vuoto, preservando
l'intero percorso quando un commit esiste. Non diminuire frequenze o servizi.

## Contratto, file e risorse

Solo row_manager.c e opzione CMake sperimentale, dipendente da R2 e dal già
approvato snapshot di ammissione delle righe. Atomic_uint privato che vale vero
se e solo se lo stato Vport pubblicato al rilascio del mutex è VP_COMMIT.
Inizializzato falso prima dei contesti; pubblicato con release da row_unlock
su TUTTI i percorsi esistenti, insieme allo snapshot già presente.

row_manager_comm_round conserva prima il controllo inizializzazione. Un load
acquire falso ritorna ERR_OK senza mutex; vero entra nel percorso originale,
che **ricontrolla sotto mutex** stage/generation prima di qualsiasi scrittura.
Non si usano altri campi senza lock. VP_COMMITTING pubblica falso; errore,
annullamento, ripristino e nuovo commit pubblicano lo stesso stato corrente.
Un vero ormai superato causa soltanto una presa di lock conservativa; non azioni
obsolete. Nessun formato/API, proprietario, callback, timer, task/core/priorità,
ISR, NVS, verifica elettrica, protezione o capacità cambia. Runtime resta autore
delle transizioni; Comm resta autore della persistenza, fuori dal mutex.

Un commit che viene pubblicato DOPO il load falso sarà servito al prossimo giro
Comm già previsto (timeout10ms o risveglio esistente). Il vecchio mutex poteva
occasionalmente aspettare uno scrittore e vedere quel lavoro futuro nello stesso
giro; il nuovo load è il punto di osservazione del caso vuoto. Nessuna garanzia
di persistenza sincrona nuova o frequenza ridotta; le verifiche di tensione e i
loro deadline10ms restano nel percorso Runtime invariato, prima di VP_COMMIT.
Non aggiungere code/risvegli né saltare un commit già pubblicato.

Costo atteso4B statici, massimo16B con padding; zero heap, zero nuova IRAM,
frame invariati; testo aggiuntivo massimo2KiB. Valgono inoltre i budget globali
R2static4KiB,IRAM4KiB,testo64KiB,heap iniziale task+code+timer12KiB.
Nessun include SDK negli strati superiori o nuova dipendenza.

## Verifiche e ripristino

Rivedere ogni scrittura di vport.stage e ogni rilascio rm.lock. Regressioni
esistenti RowManager includono sequenza fisica simulata, commit solo Comm,
fallimento persistenza con disabilitazione, annullamento e ripristino; aggiungere
solo un caso mancante sostanziale, non test che riscrivono l'implementazione.
ASan/UBSan R2 selezionato e defaultOFF, buildSDK con solo nuovo flagON, tutti
osservatori/indice/IRAM OFF e stesso cc2f funzionale. Audit config/stack/compiler/
IRQ e budget. Una prova nativa concorrente delle righe è funzionale, non misura
CPU o prova dei sensori reali.

Un OTA e60s stessiasset/USB/INFO:30s assoluto1ms+30s concorrenti1/10/100ms
con compute. Confrontare distribuzioni, overrun/anticipi, throughput e integrità.
Se utile e senza nuovi sforamenti: VM07originale600/60s,32contesti,risorse MCU,
reset dopo debugger e ripetizione mirata. Altrimenti ripristino ordinario esatto
cc2f con SDK confirmation e salute/archivio verificati. Conservare fallimenti.
Una finestra favorevole non prova causalità o worst case. Nessun main/tag/release,
nuova tolleranza o chiusura dei criteri originali. Stop propagazione se il hint
può perdere un commit o aggirare un controllo: nessun fallback permissivo.

## Esito e riferimento selezionato

e10acd/ELFe3564f,SDKboot336,due60s dopo reset337:4500campioni zero anticipi/oltre+1ms. Compute+5%circa,singolo mediana188/184µs,concorrenti simili. VM07originale600/600,max910µs;32/32contesti,heap5928B,prefissi Runtime>=512B/worker>=2048B. Selezionato come riferimento sperimentale,nessuna adozione prodotto/default. Fonte e dati in tools/evidence/2026-12-22-r2-vport-comm-hint/. Sotto100µs e collaudo elettrico Vport aperti.
