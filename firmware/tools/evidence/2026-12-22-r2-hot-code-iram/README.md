# R2 — due funzioni in IRAM, scartato

Esito corrente: variante esclusa per un timer1ms a+1255µs; ripristino cc2f confermato boot335. La preparazione sotto precede lo screening; gli esiti e il ripristino sono in fondo.

## Preparazione prima delle prove

Piano DEC-R2-HOT-CODE-IRAM-20261222 registrato prima di modificare codice.
Immagine9e42e6be0f3c093942da512a88b39ab75b0328d1161d60301b2073815776c898,
ELF4aadb51340e2e5fc722bf0bb436d1f05044526fe5c8856ae564e8efb3c4f7668.
Stesso profilo funzionale di cc2f senza osservatori e senza indicebus. Solo mapping
ldgen della piattaforma per interpreter_run_fragment e scheduler_executor_checkpoint.
Tutte le altre funzioni conservano regione flash/IRAM, incluse copie locali SDK
con nomi uguali. C Application invariato; sezioni testo/literal degli oggetti
selezionati identiche al precedente build (macro indice inutilizzata in quei file).
Gli indirizzi/chiamate al link cambiano; non è garanzia cache-off o ISR-safe.

+2304 B IRAM/aliasDRAM contro cc2f; totale R2+3584B contro25d53 entro4KiB.
Zero nuovi statici, +1288B testo controcc2f, totale+13732B entro64KiB. Costo
rendicontato per diverso rilassamento delle chiamate e literal al link, non zero.
Stesse compile definitions SBB, SDKconfig identica, audit compiler/IRQ/stack passati.
Prima guardia locale testo1KiB troppo stretta rispetto al budget globale, e
primo parser di simboli confondeva due copie SDK locali: rilievi conservati,
nessuna modifica al firmware per superarli; verifiche corrette prima dell'OTA.
Guardia configurazione rifiuta opzioneON senza R2/first-resume; defaultOFF.

Caricamento richiesto nella sessione71/comando19, prove MCU pendenti al checkpoint.
Non trasferire tempi/heap/watermark di cc2f a questa immagine. Nessun main/tag,
criterio originale, nuova CI o precisione attestata. Source overlay in source/
contro8b0, hash nel manifest; nessun raw dispositivo o binario pubblicato qui.


## Esito fisico — scartato

SDK confermato, boot334;60s stessiasset/USB/INFO. Singolo1ms1000campioni:
mediana165,p99413,max468µs extra,zero oltre+1ms;compute33870,52iter/s(+3,94%).
Concorrenti1ms1000:mediana172,5,p99448,max1255µs,UN campione oltre+1ms.
10ms200:mediana165,p99474,max534;100ms50:mediana215,p99508,max508.
Nessun anticipo/drop/reset; lifecycle/cleanup/INFO/righe/archive conservati.

La mediana migliore non risolve il raro sforamento: **scartato**,nessuna adozione.
VM07/32/nuova sonda memoria non eseguiti su una variante già esclusa. Non prova
causalità della collocazione rispetto al singolo evento, ma il criterio di adozione
non è soddisfatto. Ripristino ordinario esatto cc2f richiesto sessione71/comando21;
non attestarlo finché mancaresult. Opzione defaultOFF, mantenuta come esperimento
riproducibile, non guadagno produttivo. Obiettivo sotto100µs ancora aperto.

Ripristino cc2f successivamente confermato dal SDK; controllo readonly10s,boot335,Idle/Standby,16righe isolate,INFO e archivio22/boot311invariati. Nessuna sonda o reset dopo questo ripristino.
