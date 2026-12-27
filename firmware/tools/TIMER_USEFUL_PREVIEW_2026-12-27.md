# Preview utile: due prototipi scartati — 27 dicembre 2026

Stesso banco efixtureA della [misura di fase](TIMER_PHASE_ACK_2026-12-27.md),
60s MCU,guardhost62s,radiosREADY,peer calcolo. Extra rispetto a1ms,non tempo totale.

| Assetto | Campioni | Media extraµs | Maxµs | Oltre10 | Giri compute |
|---|---:|---:|---:|---:|---:|
| A64 riferimento |35746|8,245650|104|2897|2452750|
| B192 spin diagnostico |34716|6,902120|35|243|1884684|
| C1 una istruzione/passaggio |33969|6,886897|42|256|1778183|
| C2 fino8,controllo per istruzione |33970|6,889873|56|352|1832571|

Zero anticipi,crash,oltre80/100 nei due prototipi; cleanup/archivio invariati.
Queste finestre non qualificano worstcase,altre funzioni o tutti i carichi.
Il progresso compute nello stesso guard è un indice del lavoro osservato,
non la percentuale CPU. C2 recupera circa3,06% suC1 ma rimane sottoB e circa
25,3% sottoA: entrambi scartati,nessuna adozione o preset promossa.

## Che cosa cambia e perché non resta

C1 prenota un anticipo maggiore soltanto con lavoro puroREADY,debugOFF e
attesa almeno200µs; budget extra128 per finestra almeno1ms,limite200. Esegue
istruzioni tramite ledgerD10 esistente fino a20µs prima della scadenza vera.
C2 ammortizza r2_run su8 ma ricontrolla margine/eleggibilità a ogni istruzione,
anche la prima. Nessuna syscall/I/O anticipata,niente nuovaISA o soglie allargate.
Le letture di clock e i controlli consumano troppo rispetto al lavoro recuperato.

Costo prototipi16B statici. C1 IRAM8087/8192B;C2 funzione predicato separata
8135/8192B. C2 richiede80B transitori aggiuntivi sulla catena stack,anziché64
stimati: revisioneR2 esplicita primaOTA,senza aumentare stack allocato o cambiare
protezioni. Tentativi offline non caricati: inline8431 supera8192;outline80
superava la prima stima64. Fallimenti conservati,non dichiaratiPASS.

Lettura aggregata dello stack dopoC1:intervalloTCB16369B,prefisso libero13056B.
Il guardhalt50ms FALLISCE (197ms),core ripresi: non è qualifica temporale e
nessun dump dello stack è pubblicato. Prima diC2 è stata fattaOTA ordinaria
confermataSDK; nessuna finestra misurata con watchdog alterati dal debugger.

DopoC2 ripristinato63a ordinario,confermaSDK,guardia10sPASS,Standby/righeFREE/
programma vuoto/radioOFF/crash0,nessunJTAGsuccessivo. Sorgenti eAPI dei prototipi
rimossi; patch riproducibili basated846bc7 ed evidenze conservate. Bootloader/QE
ancora intatti. Next: valutare secondo evento hardware che chiuda il preview,
riducendo le letture di clock per istruzione. Nessuna decisione di adozione.

[Evidenze e replay](evidence/2026-12-27-useful-preview/).
