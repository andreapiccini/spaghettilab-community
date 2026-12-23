# Prova estesa IRAM: avvio fallito, nessuna misura temporale

Andrea approva solo una prova entro8KiB aggiuntivi R2 sul riferimento25d53.
Il22dicembre è stato compilato il cluster22simboli:7424Btotali,6144vs e10,
3584inpiù rispetto al candidato positivo f0db9184. StessiC/SDK/task/priorità.

OTAterminata,boottrial364 fallito perSYS_OUT_OF_MEMORY. Il record di startup
identificaCONTEXT_RUNTIME1,stack16384B:fallisce la creazione del taskVM.
Non abbiamo misurato largestfree oheapminimo,quindi non attribuiamo il difetto
con certezza a frammentazione rispetto alla quantità totale.

SDKrollbackautomatico al precedente:logELFddfc51778...prima,3e7458697...dopo,
Flow«Previous firmware trial failed»,boot365. Test60s rifiutato dalla guardia
di confermaSDK;nessunaStart/nuovoasset eseguito. Nessun risultato di latenza
perquesta immagine. Non allargate soglie né ridotti stack/buffer/protezioni.

Controllo di sola lettura10s passato:Idle,16righe isolate,INFO. Crashcounter1;
archivio23/boot364/cause0x0d03/partSystem/isolamentoconfermato,prima22/311.
Il cambiamento archivio è evidenza del guasto,non va cancellato. F0db9184
resta il candidato positivo da131,277µs;8KiB non promossi o mantenuti.
Una diversa allocazione/ordine di avvio è soltanto ipotesi da discutere.
