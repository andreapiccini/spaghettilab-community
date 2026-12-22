# R2 senza osservatori — due screening fisici e verifiche funzionali

Immagine `cc2f2e42ca1ce1cc68adeda5b4eb0414666721c942405bb159de14b9109a320e`,
ELF `01af1187487d113572af88da00485c21a67b42a1311fe6f978e7fe05c1c86fd7`.
Stessa politica R2/Q16/first-resume/reentry/post-wake/clock-bracket/finalizer1;
indicebus e vecchie politiche OFF. Tutti SBB_DIAG_* assenti dai veri comandi SDK;
logging normale, blackbox, debug VM/Flow e recorder presenti. Nessuna frequenza,
capacità o protezione ridotta. Una scheda B, sola USB, senza matrice o carichi.

Tempi sotto sono **ritardi aggiuntivi in µs**, non durate totali né garanzie.
Singolo usa deadline assoluta; concorrenti includono timestamp/setup della chiamata.

| Finestra | Prova | Campioni | Mediana | p99 | Massimo | Oltre +1 ms |
|---|---|---:|---:|---:|---:|---:|
| screen | assoluto 1 ms | 1000 | 203.5 | 452 | 530 | 0 |
| screen | concorrente 1 ms | 1000 | 203.0 | 581 | 669 | 0 |
| screen | concorrente 10 ms | 200 | 168.0 | 609 | 639 | 0 |
| screen | concorrente 100 ms | 50 | 223.0 | 519 | 519 | 0 |
| screen2 | assoluto 1 ms | 1000 | 211.0 | 465 | 556 | 0 |
| screen2 | concorrente 1 ms | 1000 | 205.0 | 482 | 670 | 0 |
| screen2 | concorrente 10 ms | 200 | 181.0 | 579 | 641 | 0 |
| screen2 | concorrente 100 ms | 50 | 205.0 | 531 | 531 | 0 |

Due finestre 60 s, 4500 campioni: nessuno anticipato o oltre +1 ms; nessun drop,
reset durante le catture o errore di lifecycle. Boot 330, poi normale reset 331.
Throughput compute 32587,95 e 32592,93 iter/s; contro 27602,81 con osservatori
compilati ma gated OFF: circa +18%. Non è la percentuale CPU libera del prodotto.

VM07 originale: 600/600 eventi in 60 s, massimo errore assoluto 958 µs entro
±1000 µs, fase indipendente letta dalla VM; non chiude il criterio originale.
Capacità 32/32 contesti verificata leggendo tutti i locali, minimo 7234 incrementi.
Nessuna pretesa di precisione temporale della sola prova capacità.

Risorse contro clock con osservatori: −720 B statici, −256 B IRAM/alias DRAM,
−5604 B testo; SDKconfig identica. Totale R2 contro 25d53: +1184 B statici,
+12444 B testo, +1280 B IRAM. Sonda nuova immagine 77,8 ms e core ripresi:
Runtime prefisso libero almeno 512 B, worker almeno 2048 B. Altri ruoli non
rimisurati. Heap iniziale R2 task 4456 + code 1224 + timer 248 = 5928 B.
Free 14723/largest 7680 sono snapshot di startup, **non heap live**.
Primo tentativo sonda fermato dal bind locale negato, prima di ogni halt;
retry autorizzato riuscito. Reset normale 330→331 e 10 s salutari prima screen2.
Archivio diagnostico generation22/boot311 conservato; INFO ripristinato.

Rispetto al raro +1093 µs di a1ebab, non ricompare in queste finestre; non è
dimostrata eliminazione universale del problema o limite sotto100 µs. I dati
mostrano utilità della variante senza osservatori, selezionata come riferimento
sperimentale per la prova successiva del solo indicebus; default sempre OFF.
Nessun main/tag/release o criterio originale chiuso. Nessun raw flash/NVS/stack
o pacchetto USB caricato: solo risultati, metadata e hash. Fonte checkpoint8b0ca2a;
build antecedente congelata nei manifest, non nuova CI di quel commit.
