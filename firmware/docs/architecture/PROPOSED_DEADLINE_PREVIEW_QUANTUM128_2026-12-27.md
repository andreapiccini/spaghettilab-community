# DEC-DEADLINE-PREVIEW-QUANTUM128-C4 — confronto rapido

Delega utente vigente. C3cd300dd9:33965 campioni,6,825438µs medi,max28,
244>10,0>80/100/early/crash;peer2021559 contro2452750 diA (82,4%),quindi
NON adottato: criterio95% invariato. ArtefattiC3 congelati prima di questa prova.

C4 cambia soltanto il quantum dell’anteprima16→128. Il secondoIRQ chiude
sempre la preparazione e il poll resta PRIMA di ogni istruzione; whitelist
prima di avanzarePC,nessuna syscall o copia anticipata. Lo stesso ledgerD10
limita il turno logico a1024,senza concedere istruzioni extra. Margine e controllo
clock a confine frammento,budget extra128/200 e finestra≥1ms invariati.

Il controllo comandi/epoch fra gruppi è meno frequente in istruzioni,ma il
frammento si interrompe all’IRQ−20: finestra preparazione≤172µs,mentre il
percorso ordinario già ammette finoD10 con pollIRQ per istruzione. Stop ed epoch
sono applicati daRuntime ai confini; nessuna nuova istruzione dopoStop applicato.
Questo richiede regressioni dopo beneficio,non è una garanzia per ogni carico.

Parametro di sola compilazione per il banco:16 o128,solo conC3; nessun controllo
Flow o nuovaISA. Zero nuovaRAM rispettoC3; ricontrollareIRAM/catene. Stesso
minuto fisico fixtureA epeer,radiosREADY,SDK normale. Valutare timer ecompute,
non abbassare il criterio95%. Nessuna adozione senza verificheC3. Ripristino63a
ordinario pronto; niente bootloader/QE/eFuse/erase.
