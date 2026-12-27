# DEC-ROW-READERS — correzioni mirate dopo la traccia

Delega utente rinnovata:continuare autonomamente,documentando e preservando
funzioni e soglie,target tutti<10µs. Baseae4faf9,candidata951c8b36. La nuova
sondaRows trova8massimi validi(123/92/84/82/82/81/81/79): il123 trascorre106,41µs
nelgetter recheck(86,75dopo scadenza); altri7 hanno contributo maggiore nel
recupero(41,64–67,70µs dopo scadenza). Nessuna scansione fisica905–909 nei record.
Intervalli wall includonoIRQ/stall/probe. Callback−63..−71,ready→clock~5,4µs.

A: attivare SOLO l'esistente SAFETY_RECHECK_ATOMIC. Stessa variabileuint32
rende atomici tutti3accessi(init,writer sottoSafety.lock,getter). Stesso valore,
wrap e firma,nessuna autorizzazione derivata daltoken. Controlli reali,GPIO,
Safety.lock e io mantenuti ovunquealtrove. Nessuna nuovaRAM/IRAM/heap. Getter
acquire non attende più ilmutex. Piano originario25dicembre resta storico;
flag oggi OFF nelBIN951c,misurato nelmanifest,non presumere già adottata.

Solo dopo60s fisiciA ebeneficio senza perdita media/CPU/calcolo: B attiva SOLO
RECOVERY_EMPTY_HINT rispettoA. Riusa la variante esistente22dicembre:Safety
pubblicaepoch dopo recupero riuscito,Runtime ricordaepochgiàcompletato. Se uguale
non c'è lavoro di ripristino: evita il getter completo; se diverso,conserva
esattamenteSafety.lock/GPIO/READY/isolamento e tutte transizioni originali.
Init0,release/acquire,nessun rate nuovo,nessun nuovo lavoro ignorato. Epochdone
aggiornato solo con restorePending0; nuovi intenti aggiunti solo al cambioepoch.
8Boggetti,staticdelta≤16B conpadding,zeroIRAM/heap; fonte non è un consenso READY.
La prova22dicembre aveva fallito1picco>1ms su vecchiaVM,non riscriverla comePASS.
Nuovo confronto giustificato dalla localizzazione attuale e VM8µs,non dalvecchio
screening. NON adottare senza beneficio qui. Preset sperimentali dedicate per
riprodurre tutteflag effettive e non perdere ottimizzazioni nelle compilazioni.

Ogni variante60s fd32c056,stessoSDK/config,radioREADY,noADC/trafficodati,CPU1Hz,
calcoloMCU. Report chiaro anche se residui rimangono. Sonde rimosse e obbligatorio
OTA951c/SDKconfermato dopoJTAG prima dei confronti. Rollback951c oA migliore dopo
fallimento; checkpoint sorgenti/config/hash. Dopo beneficio controlli pertinenti
Safety/RowManager suhost(non performance) e I/O sulla scheda; nessuna falsa
qualifica elettrica di recovery senza guasto fisico. Nessun servizio/controllo
perso,sogliaallargata,bootloader/eFuse/chiavi/main/tag. CapIRAM8192 invariato.

## Revisione R2 dopo la misura A, prima di B

A:36673attese/media7,845881µs/max82;compute36005,59/s contro36335,97(−0,91%),
CPU90,830% contro90,630%(+0,20punti quantizzati). Media migliore ma non un
beneficio senza costi dimostrato: A non adottata come finale. B viene quindi
isolata rispetto al riferimento951c:AtomicOFF,soloRecoveryHintON. NON propagare
A come se fosse già qualificata. Una futura combinazione richiede confronto
proprio,non sommare vantaggi teorici. Il riferimento951c è congelato; nessun
bisogno di ricaricarlo prima di B perché il benchmark identico resta valido.

## Revisione R3 prima della combinazione C

B isolata:37838attese/media7,752524µs/max55,compute37350,81/s(+2,79% contro951c),
CPU90,358% contro90,630%. Beneficio misurato e nessuna perdita nei criteri.
C prova ENTRAMBI i reader rispetto a B,aggiungendo SOLO SafetyRecheckAtomicON.
A isolata rimane non adottata: la combinazione richiede la propria finestra60s.
MantenereC solo se conserva o migliora media/CPU/lavoro utile controB; altrimenti
ritorno esatto47a8c3ac(B)conSDKconfermato. Non sommare vantaggi delle finestre.
Controlli funzionali finali da eseguire sul vincitore,non sul candidato scartato.

C prima finestra:37797attese/media7,478900µs/max59,1355oltre10/80oltre40;CPU89,962%,compute37310,65/s(−0,108%vsB). Media eCPU migliori,ma max55→59 ecalcolo lievemente inferiore richiedono conferma. Ripetizione60s sulla STESSA immagine,senza build/OTA,giustificata dall’incertezza;non nuova variante. Non proclamare picchi sempre<60 o costoCPU nullo dalla singola finestra.
