# DEC-BUS-TOPIC-KEYS-DRAM-20261225 — filtro caldo delle iscrizioni

Autorizzazione utente: risolvere picco299us prima di media10us;delega timing
21dicembre inAGENTS. Nessuna soglia,frequenza o capacità ridotta.

## Dati e scelta

Sonda3misura244us nel tratto scansione256Subscription da32Bciascuna inPSRAM,
oltre84us doporitornoSVC prima fineframmento. Tempo di parete,non CPUesclusiva.
PostServicePoll isolato è il riferimento più utile(27,795usmedio/max197/661oltre100).
Bitmap32B e combinazione non danno vantaggio netto:può ancora essere necessario
leggere recordPSRAM diiscrizioni usate ma riferite ad altri segnali,oltre al
costo di visita bit. Non dichiarare quanti siano usati sul banco senza misurarli.
TCPIPCore0,Runtimepriority2 eSafetyRecheckAtomic non risolvono ilpicco:OFF.

## Esperimento

Cacheprivata sotto lo stesso mutex: uint16_t key[256],512B DRAM.
key[i]=used?topicLocal+1:0;0èposto libero,1..256coprono tutti iTopicLocal8bit.
Publish mantiene ilfor0..255, ma scarta key!=local+1 prima di accedere PSRAM.
I record corrispondenti passano TUTTI i controlli originali(used/topic,proprietà,
filtri,code,eventi,qualità,callback,notifiche). Nessun ordine o commit diverso.

Init,creazione,unsubscribe,ritiroprogramma aggiornano key nelloSTESSO mutex
e gli stessi rami che modificano used. Canonico restaSubscription; la chiave
èindice derivato esatto,non autorizza accesso senza lock. Nessun campo/formato
API/ISA persistente modificato.256iscrizioni,48destinatari,8eventi ciascuno,
32PT,buffer/frequenze e consegna sincrona invariati.

NuovoflagdefaultOFF,mutualmente esclusivo con bitmapattivi eindiceperTopic1024B.
Previsione512Bstatici(allowlinker528B),0IRAMaggiunta rispettoPostServicePoll,
max16Bstack aggiuntivi. Nessun heap/task/coda/PSRAM nuovo. CostoRAMtotale
rispetto28669:512Bchiavi+256BIRAMpoll=768B. Èuntradeoff temporaneoesplicito.
Minimo interno storico delcaricoqualificato9675B non garantisce ilnuovo margine:
primaadozione verificare radio+ADC/digitale,datiTCP eallocazioni, senza ridurre
capacità o spostare protezioni. Se margine/regressioni/tempi non migliorano,ripristino.

## Prova

NormaleOTA/confermaSDK,60s stessafixture1ms+peer/radioREADY,sondeOFF. SDKconfig
originale,Runtimepriority1,SafetyRecheckAtomicOFF,PostServicePollON. Macrodelta
soltantoKEYS_DRAM rispettoPostServicePoll. Misurare media/max/sforamenti/anticipi/
peer,poi ripetizione seutile e regressionimirateordine/capacità/slot255/riuso/
ritiro/filtri/eventi/VM/debug/radioADC/digitale/TCP. Nessuna nuovaora o garanzia
hard-real-time. Ilcriterio tutte≤100us rimane invariato.
