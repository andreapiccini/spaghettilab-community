# DEC-BUS-INDEX-DRAM-TARGETED-20261225

Richiesta utente: causa del picco sulla variante4059b0, una correzione mirata,60s fisici, senza peggiorare funzioni o allargare soglie. Delega timing21dicembre inAGENTS ancora valida. Nessuna riscrittura codice qui: attivare soltanto l'indice DRAM esistente, defaultOFF, sul profilo4059b0.

Traccia cf96 funzionalmente4059: top8 inpublish, massimo nessun cambio task; scansione sottoscrizioni603+154→604+210=56us di parete, non esclusivaCPU. Altri tratti restano, non promettere100us. Worker3fcc respinto(21,372µsmedio/180max/137oltre100/peer2074437) contro4059(18,741/239/47/2418562).

L'indice per topic head[256]+next[256] è già implementato,1024Bstatici interni, protetto dallo stesso mutex. Segue ordine fisico crescente, conserva tutte256sottoscrizioni/256topic/48subscriber, filtri,eventi,callback e wake. Init/insert/unsubscribe/remove topics aggiornano indice sotto lo stesso lock. PSRAM, task/code,SDK,frequenze,stack,D10,protezioni,ISA/Flow immutati. Non usare il vecchio esperimento indicePSRAM(scadente47,267µs), bitmapattivi32B, chiavi512B oWorker. Questo tentativo cambia la struttura di accesso per topic e la collocazione rispettoPSRAMindex, non copiare il vecchioPASS.

Budget1024Bstatici+fino256BIRAMda quantificareentro8192 già autorizzati. Verificare che entrambe radioREADY e stesso fixture siano sostenibili; nessun recuperoRAM tramite riduzione capacità o stack. Se risultato utile, regressioni mirate su ordine/riuso/filtri/limiti/Stop/VMdebug e radio prima adozione. Se media/frequenza/peer peggiorano senza beneficio convincente, ripristino esatto4059b0 conSDKconfermato. Non aumentare soglie, non saltare controlli proprietario o qualità. Nessuna qualifica completa/worstcase da60s, preset invariato.


## Esito60s
E1d88869:33934attese,17,517829µsmedio,191max,56oltre100(0,1650%),0anticipi/oltre500/crash,erroriVM0,peer2335655. Controllo4059:18,741388/239/47oltre100su35242(0,1334%),peer2418562. Media−6,5%,massimo−20,1% nella singola finestra, ma frequenzaoltre100+24%relativa epeer−3,4%, con1024Bstatici interni aggiuntivi. Non conclusivo beneficio complessivo, nessuna adozione. Ripristino4059b0, nessuna soglia/capacità/frequenza/protezione modificata. Non dichiarare causalità su tutto191us o garanzia worstcase da60s; la scansione è solo una parte del ritardo. NessunJTAGnella ripresa. Suite estese non avviate in assenza di beneficio convincente.
