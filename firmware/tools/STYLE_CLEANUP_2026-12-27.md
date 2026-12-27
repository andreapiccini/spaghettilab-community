> **Confronto fisico concluso:** BIN1e1a4951 installato e confermatoSDK;
> 38308attese in60s,extra medio7,679310µs,max84µs,39oltre50,2oltre80,
> zero oltre100/anticipi/crash. Otto regressioni programma/sessione/rollback
> e guardia10s passate. Stesso codice/dati runtime delc2a41a82,nessun
> beneficio prestazionale attribuito al formato. Ripresa richiesta: timer,
> non altri obiettivi del backlog.

# Riordino del codice — 27 dicembre 2026

Lo standard è applicato a **547 file C, header e frammenti** e **68 file Python**
mantenuti dal progetto: quattro spazi, graffe Allman, corpi dei condizionali sempre
espliciti, una istruzione per riga e spazi intorno a operatori e assegnazioni.
Sono state sistemate anche 15 macro di istruzioni e le condizioni attraversate da
`#if` che il formatter lasciava aperte. L'audit finale trova zero violazioni.
I separatori delle clausole nell'header `for` non sono istruzioni adiacenti.

Sono stati migrati **2.153 identificatori interni in camelCase**, aggiornandone i
riferimenti. Restano stabili API pubbliche, SDK/POSIX, protocolli, ISA, persistenza,
simboli ISR/linker e globali osservati dagli strumenti. Python segue PEP 8 e
`snake_case`. Fornitori, file generati, SDK, prove storiche e file non tracciati
dell'utente sono esclusi. Le vecchie copie compatte restano immutabili perché i
loro hash descrivono le immagini provate allora.

Sono stati aggiunti dieci commenti brevi su proprietà della VM, scadenze reali,
frammenti dello stesso turno, cambio programma dopo la quiescenza, pubblicazione,
correlazione dell'upload e restituzione dei blocchi DMA. Nessuna descrizione riga
per riga e nessuna riscrittura dell'architettura.

## Verifiche

- Su 613 sorgenti preesistenti: verifica lessicale inversa delle rinomine C,
  salvo 6.470 coppie di graffe aggiunte; AST Python invariato. Questa verifica
  non costituisce da sola una prova universale di equivalenza.
- Su 72 combinazioni delle condizioni modificate manualmente: stessi token
  preprocessati, salvo graffe. Nessuna modifica dell'ordine degli include o
  delle stringhe e degli ID scritti nei sorgenti.
- Compilazione nativa completa e **161/161 regressioni passate**. Dopo gli ultimi
  ritocchi: nuova compilazione e **17/17 regressioni interessate passate**.
- Compilazione ESP32 del profilo wait/coldsplit passata, con configurazione SDK
  e flag identiche al riferimento. RAM statica e IRAM dell'immagine: variazione
  zero. Gruppo selezionato: **8.159 su 8.192 byte**.
- Confronto in sola lettura degli ELF: tutte le sezioni allocate di codice e
  dati sono identiche, compresa la forma e gli indirizzi BSS. Cambia soltanto
  `.flash.appdesc`, metadato dell'immagine, oltre ai dati di debug non allocati.

BIN formattato, SHA256:
`1e1a49510da59ae69258c6f240e3ffe83e281b15f9f960fd20d4d0a32fb37ad9`.
Artefatti locali: `work/timer-style-cleanup-final-2026-12-27`.
Log privati e checkpoint precedenti: `work/style-cleanup-2026-12-27`.
Nessuna nuova esecuzione CI dichiarata; nessun main, tag o release.

Lo standard e i controlli riproducibili sono in [CODING_STYLE.md](../CODING_STYLE.md),
[formatter](format_firmware.py), [audit](code_style_audit.py) ed
[evidenze](evidence/2026-12-27-style/summary.json).

## Ripresa

Andrea richiede il push e poi la prosecuzione del backlog firmware. La prima
priorità resta il timer SB-20: caricare il BIN formattato con OTA ordinaria e
conferma SDK, eseguire un nuovo minuto sulla fixture 50/80 e le otto regressioni
su comandi, sessione e rollback.

Il riferimento precedente contiene 38.276 attese, media aggiuntiva 7,702424 µs,
massimo 77 µs, 45 eventi oltre 50 µs e zero oltre 80/100 µs. Non è ancora un
consolidamento definitivo. Il codice macchina identico non viene presentato
come una nuova prova fisica. Poi proseguire gli aperti documentati: le decisioni
architetturali seguono AGENTS.md.
