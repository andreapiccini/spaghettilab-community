# Dispatch di prima ripresa: miglioramento sostenuto, raro picco singolo ancora aperto

Candidatoa1ebab2382a8e8e6b856fb60889f0d39bdb2d39a1b3f7cdec99952155194b9cd,
ELF98dbe4,SDKboot325; stessa B solaUSB/no matrice/no carichi,240MHz,True/True,
connessione mantenuta. R2/Q16/reentry/post-wake/finalizer1ON,vecchiofirst-step/
continuation/safepoints/indicebusOFF; osservatori compilati,gatingOFF nelle misure.
La nuova politica ammette prima i nuovi risvegli e poi le continuazioni1+15,
anche se una nuova attesa scade durante il gruppo. Limite count*16 più ordinario
immutato,nessuna nuova API/task/ISR o frequenza dei servizi cambiata.

## Due screening fisici60s,stessi asset

| Ritardo aggiuntivo µs | Primo325 | Dopo reset326 |
|---|---:|---:|
| Singolo1ms mediana/p99/max |242/541/726|245,5/538/1093|
| Singolooltre+1ms/1000 |0|1|
| Concorrente1ms mediana/p99/max |284/628/883|274/658/775|
| Concorrente10ms mediana/p99/max |215,5/638/710|253/672/779|
| Concorrente100ms mediana/p99/max |236/592/592|257/609/609|
| Oltre+1ms nei concorrenti1000+200+50 |0|0|
| Compute iterazioni/s |27712,75|27686,81|

Primo confronto controf099:1msconcorrente2→0oltre+1ms,max1291→883,p99817→628,
compute+2,54%. Anche contro il migliore precedente72f007:1msmax927→883,p99725→628,
10ms1071→710,compute+2,07%; singolo max577→726,quindi beneficio non uniforme.
Ripetizione dopo reset normale: concorrenti ancora tutti entro+1ms,ma un singolo
wait assoluto ha+1093µs. **Il problema non è completamente risolto**: una richiesta
1ms può in quel campione durare circa2,093ms. Non allargare la tolleranza.
Totale4500campioni di attesa,1oltre+1ms nel singolo; nessun anticipo/drop/reset
in entrambe le finestre. Non è garanzia worstcase o sotto100µs.

VM07originale600eventi/60s,fase indipendente da snapshot:600/600ordinati,
nessuno oltre±1ms,max883µs. Capacità32,10s:32/32avanzano,min6678incrementi.
Stop/Delete,pausa/debug,INFO/16righe isolate e archivio22 preservati.

## Risorse e verifiche

9gruppi ASanUBSanON+2OFF,SDKON e oggettoSchedulerOFF. Delta della sola politica
controf099:0RAMstatica/heap/IRAM,+144Btesto,+16BframeScheduler e catena,senza nuove
chiamate annidate. R2 completo con osservatori contro25d53:1904Bstatici,
risorse heap misurate task4456+code1224+timer248=5928B,entro12KiB.
SondaIdle84,1ms,core ripresi: sei ruoli registrati con prefissi intatti almeno512B,
worker almeno2048B. Sono limiti inferiori conservativi,non watermark esatti.
I contatori free/largest riportati sono all’avvio del worker,non heap libero live.
Reset normale325→326 e10s salutari PRIMA della seconda finestra.

Dopo VM07 il Mac ha perso l’handleUSB (Errno6). Riapertura di sola lettura sullo
stesso seriale/UID,boot325 e archivio22 invariati: nessun riavvio del micro provato,
nessun deploy/reset o VMStart nel recupero. Causa USB non attribuita; il banco ha
ripreso senza intervento fisico. Prova separata,non considerarla errore del timer.

FlagdefaultOFF,nessuna adozione prodotto/main/tag,nuovaCI o criteriooriginale chiuso.
Prossimo lavoro: diagnosi del singolo picco residuo e qualifica senza osservatori
prima di scegliere una nuova baseline. Riferimento prodotto storico25d53 resta
separato; lo stato fisico corrente è il candidato,non un restore già eseguito.
