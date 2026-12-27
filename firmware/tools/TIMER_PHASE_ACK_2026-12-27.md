# Timer: margine di risveglio e fase periodica — 27 dicembre 2026

Prove fisiche da60s, una scheda USB, due radio READY, programma timer1ms e
peer di calcolo. Nessuna soglia allargata. Non sono qualifica worst case né
misure GPIO. I valori sono microsecondi AGGIUNTIVI rispetto alla scadenza.

| Variante | Campioni | Media extra | Massimo | Oltre10 | Oltre100 | Esito |
|---|---:|---:|---:|---:|---:|---|
| Riordino63a, vecchia fixture |37233|8,133806|81|2805|0|Nuovo riferimento misurato |
| A64, nuova fixture fase |35746|8,245650|104|2897|1|Riferimento per le righe seguenti |
| A64 + sonda ack |35757|8,261487|102|2954|1|Sonda causale, non ottimizzazione |
| B192, anticipo diagnostico |34716|6,902120|35|243|0|Non adottato: costo compute |
| C0, primo scan wait anticipato |35771|8,321965|90|2989|0|Scartato: nessun beneficio medio netto |

Zero anticipi, zero crash e archivio invariato nelle finestre completate.
Gli istogrammi e i programmi hanno SHA distinti: non confrontare direttamente
la vecchia fixture con A come se fosse lo stesso carico statistico.

## Causa ora misurata

Alla prima lettura del controllo finale,3324/35757 attese sono già scadute
(9,296%). Ritardo massimo in quel punto70µs. Otto bin: anticipo>40=17384,
20..40=9360,5..20=4663,0..5=1026; già scaduto0..10=1634,10..30=1382,
30..60=304,>60=4. Una lettura per target,conta totale uguale ai campioni.
Non sottrarre70 dal massimo102: i due massimi non sono associati per evento.

La sonda aggiunge48B statici (44utili+allineamento),zeroheap; riserva esatta
8151/8192B. Media+0,19% e quota oltre10+1,94% relativo rispettoA senza sonda:
perturbazione contenuta su questi indicatori; non prova equivalenza delle code.
Lettura debugger solo dopo Stop/Delete/radioOFF,halt16,45ms,cores ripresi;
poi B192 installato con OTA ordinaria e confermaSDK PRIMA della nuova misura.

## Perché B192 non è la soluzione definitiva

Risveglio a192 invece64µs prima,scadenza vera invariata. Oltre10 da8,105% a
0,700%,massimo104→35. Ma il peer compute ha fatto1884684 giri invece2452750,
circa23,16% meno nel guardhost di62s. È il progresso osservato del test,
non una percentuale di occupazione CPU. Il maggior busy-wait sottrae margine:
flag OFF di default,nessuna adozione o promozione della preset.

222/243 casi tardiviB cadono nello stesso bin relativo di100µs. Le esposizioni
sono normalizzate. È un indizio periodico forte,non la prova che ogni picco
sia il tick: prossimo passo confronto con fase del tick reale del soloCore1,
sonda separata senza modificare frequenza/priorità/configurazione SDK.

C0 anticipa un passaggio `wake_waits` e mantiene quello finale. Non migliora
la media,quindi sorgente sperimentale rimosso; patch riproducibile conservata
con base555225b. Le gare fra completamenti/timeout non sono dichiarate qualificate.

[Evidenze](evidence/2026-12-27-phase-ack/),
[piano sonda ack](../docs/architecture/PROPOSED_DEADLINE_ACK_HISTOGRAM_2026-12-27.md),
[piano B](../docs/architecture/PROPOSED_DEADLINE_LEAD192_DIAGNOSTIC_2026-12-27.md),
[piano fase tick](../docs/architecture/PROPOSED_CORE1_TICK_PHASE_2026-12-27.md).
Bootloader e flashQE ancora invariati; QIO resta prova successiva autorizzata,
con backup e ripristino previsti. Picchi durante scritture flash restano separati.
