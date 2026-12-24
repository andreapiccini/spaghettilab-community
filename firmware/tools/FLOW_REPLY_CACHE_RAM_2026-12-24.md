# Cache Flow in PSRAM e RAM con radio/ADC — 24 dicembre 2026

Il recupero approvato è verificato sulla scheda: **4992 byte (4,875 KiB) di cache delle otto risposte Flow passano dalla RAM interna alla PSRAM**. Non cambiano numero di risposte, code, stack, frequenze, formati, autenticazione o protezioni. Il flag `SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM` resta **OFF di default**; il profilo di banco verificato lo abilita. Non è una release v1.

Immagine BIN `682e1013e80f436dd9b83d462613700fdcfbbef842ad5c5541dae2c4f3395f10`, 1436688 byte; ELF `aec42045e68dfc4304d21f1304834c794141010b4e7b123bbcfb7f46c5f325be`. Sorgenti della modifica nel commit `b8056e8`; il manifest originale conserva il commit base di compilazione e gli hash dell'overlay, ricontrollati uguali prima del flash. SDK identico al precedente 52eb, unica nuova opzione la cache Flow. Nessun altro recupero RAM implementato.

## RAM misurata sulla scheda

Una sola scheda UID `0x1c2904c21524`, sola USB, senza carichi/sorgente analogica esterna. Wi-Fi station: client TCP Flow autenticato, un solo controllore; Bluetooth acceso/READY. **Non è traffico GATT simultaneo al TCP.** Tre catture ADC1 su GPIO10, 15000 campioni ciascuna a 10 kS/s, durata 1,5 s: 90000 byte di dati complessivi, tutti ricevuti. Programma caricato dal percorso normale; nessuna valutazione di accuratezza analogica su riferimento noto.

| Assetto | Interna ordinaria libera | PSRAM libera |
|---|---:|---:|
| Due radio READY, prima del traffico | 16519 B = 16,1 KiB | 126980 B = 124,0 KiB |
| Dopo catture e Stop/Delete, TCP ancora autenticato e due radio READY | 16399 B = 16,0 KiB | 126544 B = 123,6 KiB |
| Minimi conservativi registrati dal boot del collaudo | **9403 B = 9,2 KiB** | **115144 B = 112,4 KiB** |
| Radio spente dopo le prove, prima dell'OTA finale | 80567 B = 78,7 KiB | 166684 B = 162,8 KiB |

I minimi sono la **somma dei minimi storici dei singoli heap**, non una fotografia simultanea né un blocco contiguo disponibile. Comprendono anche riscaldamento, timer e due tentativi sulla vecchia rete non disponibile; non sono minima esclusiva dei 60 s. RTC libera 7788 byte, riportata separatamente perché non sostituisce ordinaria/DMA per tutti gli usi. Capacità heap interno ordinario: **245707 B**, prima 240715 B, differenza esatta **+4992 B**. La cache usa 4992 B più overhead in PSRAM; verificati puntatore, collocazione e **8/8 proprietari persistenti**. Non espandere il limite: non resta un nono slot disponibile.

Confronto con [52eb](LED_OTA_RAM_2026-12-23.md): interna dopo il carico 11431 → 16399 B (**+4968 B**); minimo conservativo 5159 → 9403 B (**+4244 B**). Il recupero strutturale è 4992 B; le fotografie dinamiche dipendono anche da allocazioni, rete e storia del boot. La rete di casa è cambiata fra i due giorni: non attribuire causalmente ogni byte di differenza alla sola cache. PSRAM minima 120116 → 115144 B, coerente con il trasferimento. Il margine interno migliora ma resta da verificare per nuovi carichi/periferiche, soprattutto DMA digitale; non è una promessa di RAM aggiuntiva per ogni applicazione.

Finestra fisica **60,009 s**, 48 risposte di stato e tre catture complete; massimo topic memoria **94,1912%**, sotto la soglia 95% invariata. Il topic è il massimo fra due pool, non una traduzione diretta nei byte interni della tabella. Boot 436 e crash counter 0 invariati, archivio 27/427 conservato; Stop/Delete restituisce tutte le 16 righe isolate senza errori.

## Timer e regressioni

Stesso programma del confronto precedente: 60 s, attese da 1 ms e lavoro di calcolo. **33380 attese**, ritardo aggiuntivo medio **43,997 µs**, massimo **342 µs**, minimo 7 µs; 3261 oltre 100 µs, zero anticipi o ritardi oltre +1 ms. Il precedente 52eb: media 46,939 µs, massimo 826 µs. Non emerge peggioramento in questo screening; due finestre singole non dimostrano un'accelerazione causale. Il tempo medio totale è circa **1,044 ms**. Non è una nuova misura CPU per core né qualifica temporale sotto ogni carico.

Metadati heap e identità ELF letti solo dopo Stop/Delete e isolamento, fuori dalle finestre ADC/TCP/timer; nessun payload/stack/credenziale letto e nessuna chiamata di funzioni sul micro. Halt limitato a 150 ms, misurati circa 29–40 ms e ripresa controllata.

Audit nuovo ELF: cache esattamente 4992 B, collocazione IRQ/RMT TX e costanti PASS, SDK immutato; frame massimo aggiunto 32 B per il solo rollback privato, altre funzioni coinvolte senza aumento. Nessuna IRAM aggiuntiva rispetto 52eb. Le otto risposte e i sedici pending restano disponibili. Test nativi Flow: 39/39 con flag ON, inclusi cache piena/wrap/clear e init parziale/rollback/riprova. Dopo beneficio, sei gruppi deterministici ON e sei OFF PASS: Flow, codec, radio Flow, aggiornamento, catture Flow e client. Test dedicato `flow_threads` con flag ON PASS.

Conservati anche gli esiti negativi: inizialmente il client host non trovava protobuf nel Python SDK; il percorso dell'ambiente già installato risolve, senza cambiare codice. I test deterministici Flow/Capture eseguiti impropriamente con `SBB_SIM_THREADS=ON` falliscono (orologio reale/attese incompatibili con i casi a tempo simulato); **gli stessi otto casi falliscono anche con la cache OFF**. Il test concorrente dedicato passa; i sei gruppi nella modalità deterministica prevista passano. Non attestare tutta la suite threaded. ASan/UBSan restano non qualificati per il blocco indipendente già documentato, non dichiarati PASS.

## Connessione, aggiornamento e stato finale

La prima associazione Wi-Fi e una riprova usavano la precedente rete domestica: timeout, nessuna allocazione fallita. Diagnostica startup: step 14, SDK/HAL OK, zero fallimenti. Andrea fornisce la nuova rete TIM: entrambe radio READY e TCP autenticato riescono. Nessuna password o chiave è negli artefatti pubblicati.

Primo trasferimento candidato interrotto al chunk 1386: USB scomparsa e riapparsa, niente End/conferma; la scheda riparte ancora da 52eb. Non era una candidata avviata e non è dimostrata la causa elettrica del reset (il valore HAL 0 non basta). Una sola riprova normale completa in 83,140 s, conferma SDK e boot 436, candidato identificato dal metadato ELF. I fallimenti restano nelle evidenze; nessun reset globale USB, cancellazione o provisioning usato.

L'OTA in uscita dal nuovo profilo, verso la stessa immagine normalmente ammessa, è completata in **92.517 s**, con due ritrasmissioni logiche dello stesso End e conferma SDK. Cache PSRAM usata durante flash; nessuna nuova attestazione visiva LED richiesta in questa sessione (conferma dell'utente già registrata su 52eb). Ultimo stato verificato prima della chiusura: **boot 437/crash 0**, radio OFF, VM ferma, tutte le 16 righe isolate senza errori, archivio 27/427 conservato e livelli INFO ripristinati. Owner USB95 chiuso al comando 13, porta rilasciata; nessun test/debug rimasto attivo. Questo stato è osservato prima della chiusura, non una nuova interrogazione successiva.

## Ripresa e limiti

[Evidenze](evidence/2026-12-24-flow-reply-cache-board/manifest.json), [piano approvato](../docs/architecture/PROPOSED_FLOW_REPLY_CACHE_PSRAM_2026-12-23.md). Riprodurre con ESP-IDF 5.5.4, argomenti CMake del manifest e SDK identico, cache ON più prerequisiti; usare build nuova, non la cache mutabile. Per tornare a 52eb impostare **esplicitamente cache OFF** e ricompilare: la vecchia lista di opzioni non azzera un ON già in cache. Credenziali e binari locali non sono pubblicati.

Nessun main/tag/release e nessuna dichiarazione «tutte le funzioni collaudate». Restano CAN con più schede, periferiche/carichi e accuratezza analogica, pressione RAM/verificatore/DMA digitale e qualifica estesa. Non sono stati ridotti limiti o funzionalità per far passare questa prova. Collegare i nuovi margini ai profili risorse già nel backlog; non introdurre altre ottimizzazioni automaticamente. Dopo il checkpoint richiesto, stop.
