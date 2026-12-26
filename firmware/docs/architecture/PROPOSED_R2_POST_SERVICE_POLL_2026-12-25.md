# DEC-R2-POST-SERVICE-POLL-20261225

Autorizzazione utente: picco299us prima di media10us;60s fisici,funzioni/soglie
invariate,delega timing21dicembre inAGENTS. Diagnosi3:244us nel tratto scansione
publish e84us fra ritornoSVC e fineframmento; tempo di parete, non puroCPU.
Bitmap32B isolata:34497attese,media31,788us,max275us,786oltre100us(2,278%).
Non adottata come soluzione: media peggiore e coda non migliorata nettamente.

## Esperimento isolato

BitmapOFF. SoloR2: dopo una SYSCALL conclusa con successo eTURN_CONTINUE, dopo
i controlli debug, se IRQpending interrompere il frammento al nuovoPC senza
attendere il successivo multiplo16istruzioni. Risultato,stack,PC e conteggio
istruzioni già aggiornati rimangono; continuation=1 mantiene lo stesso turno
logico D10. Nessuna riscrittura/replay/publish doppia o successo anticipato.
WAIT/YIELD/HALT/trap/debug vengono trattati prima e NON cambiano semantica.
Se è raggiuntoD10, lasciare il percorso originale di esaurimento invece di
riaprire un turno. Vale anche per il frammento ordinario del checkpoint: ha
eseguito almeno una istruzione, quindi conserva il requisito di progresso.
Non esegue codice utente inISR e non introduce rischedulazioni dentro ilmutexBus.

FlagdefaultOFF, richiedeR2/deadlinetimer. Dati statici0B,nessuna coda/task/heap/
PSRAM aggiunta; incrementoIRAM≤256B da verificare insieme a codice/letterali/
allineamenti,cluster totale≤8192B invariato. IRAM èRAM interna sottratta
all'heap: quantificare il delta,non chiamarlo costoRAMzero. Stack invariato.
SDK/protezioni/frequenze/capacità e limiti D10 invariati; solo nuovo confine
cooperativo DOPO l'intera chiamata,nessun suo effetto viene perso.

NormaleOTA/confermaSDK,sondeOFF,stessofixture1ms+peer/radioREADY,60s,contare
media,max,oltre100/500/1000,anticipi,peer. Se utile ripetere60s,poi regressionimirate
sucommitunico/continuazione/debug/D10/VM/lifecycle/bus/catture. Nessuna nuovaora
o garanzia hard-real-time da due minuti. Se non migliora ripristinare28669d0e.
I picchi dentro la chiamata non sono risolti da questo controllo: non attribuire
un eventuale miglioramento a un'interruzione interna al commit.

## R2 combinazione dei due tratti misurati

PostServicePoll isolato35094attese:27,795usmedio,max197,661oltre100us.
TCPIPCore0 non porta beneficio convincente(27,768us/max187/731oltre100us) e
non viene adottato; SDKNoAffinity originale ripristinato.
CombinarePostServicePoll conbitmap32B già provata per verificare insieme
riduzione scanPSRAM e attesa dopoSVC. Non sommare i miglioramenti teorici:
60s fisici isolati,sondeOFF. Totale previsto32Bstatici+256BIRAM rispetto28669;
SDKconfig identico al riferimento. Nessuna ulteriore funzione/tempi/capacità
modificati e nessuna promozione senza beneficio netto e regressioni pertinenti.
