# Servizi inattivi A — confronto fisico non migliorativo

Il piano precede il codice. Flag defaultOFF, SDK/protezioni/frequenze invariati.
Registry remoto visita solo slot occupati; watchpoint inattivi non prendono lock;
Debug inattivo segue il getter completo; retry I/O usa un indice dei227posti.
40byte statici,+572byte testo,0IRAM. Audit dei frame controe892d47: crescita
massima32byte; frame legacy Debug320byte invariato,non abbassato per far passare
l’audit. Prima verifica audit troppo restrittiva preservata.19gruppi ASan/UBSan,
6nativi,5OFF superati. Controlli negativi privati I/O e watch falliscono come
atteso;mai sul dispositivo. Nessuna prova host è una misura MCU.

Installazione ordinaria SDK confermata,boot350. Stesso programma sostenuto60s
del riferimentoe10:28012attese,media aggiuntiva200,778µs,min76,max864,
zero anticipi/giàscadute/oltre+1000µs. Media peggiore del riferimento173,2196µs
su53150attese: **A non selezionato come riferimento**. Il maggior numero di
giri non prova minore latenza o maggiore CPU libera. Nessuna causalità universale
del peggioramento attribuita a un singolo servizio. INFO ripristinata,programma
di banco rimosso,16righe isolate,boot e archivio diagnostico invariati.

Il successivoA+B è un altro esperimento,non somma teorica dei guadagni. Questa
campagna non sposta servizi sul Core0,non qualifica acquisizioni o carichi,
non chiude criteri originali e non pubblica tag/main/release. I binari/ELF sono
locali;hash e prove portabili qui. Log in testo con normalizzazione e hash;
nessun contenuto RAM/flash/NVS della scheda.
