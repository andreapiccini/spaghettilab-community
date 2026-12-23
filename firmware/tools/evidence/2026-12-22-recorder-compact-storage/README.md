# Recorder compatto — prova fisica22dicembre2026

Candidato sperimentale, non v1/tag. BIN83110c70209a0cfd6494e62efdb9d22da465e69daee5c6547aa89d821c705179;
ELF e sorgenti nel manifest. Bitmap PSRAM e clusterIRAM17 invariati rispetto al
precedentefc5e. Solo rappresentazione privata recorder10B, wire12B e43690record
conservati; stesso budget512B/giro. Transazione samplerOFF. SDKconfig invariata.

- Vero recorder ASan/UBSan: gruppo passato0,44s, include50mila pubblicazioni e
  wrap della capacità, epoch/cancel, download parziale e timestampwrap.
- Fisico:3000valori0..2999 esatti,36000B, timestampmonotoni, rete/riserve zero;
  cursore2990→10record byte-identici. Due tentativi banco falliti conservati:
  primo vuoto perché Start attende trial5s e il programma aveva già finito;
  secondo rifiuto corretto0x0906 a read_variables senza pausa. Firmware invariato
  fra i tentativi, fixture corretta a6000ms e solo APIammessa dopoDone.
- Stesso test1ms60s:28733attese,mediaextra122,719277µs,min37,max935;
  0anticipi/oltre+1000µs/giàscadute. Quotaoltre100µs17422/28733.
  Un'unica finestra/layout diverso: non attribuire il piccolo guadagno alla
  compattazione né inventare CPU libera o percentili.
- Analogico:2×1000campioni a10kS/s su100ms, trasferimento/riuso passati.
  Nessuna precisione elettrica senza sorgente nota.
- Dopo queste prove PSRAM179136B liberi su2097132,occupata91,458048%; minimo
  storico singola regione178616B → picco91,482844%. Topicmemory_used91,45813%.
  Ordinaria interna7815B dopo worker persistente, RTC separata7788B.
  Risparmio rappresentazione87388B calcolato e applicato all'allocazione;
  delta libero osservato81920B contro la precedente sonda, con programmi/lazy
  allocazioni diversi. Non chiamarlo confronto isolato dello stesso carico.

SDK confermato alboot370; sonda19ms circa, core ripresi e resetnormale371,
crashcounter0, INFO/Idle/16righe isolate e archivio23/364 invariati.
Il minimo riguarda solo gli asset provati: programma massimo, radio, tutti i
worker, CAN e combinazioni rimangono da qualificare. Preservare D59, nessuna
soglia alzata. Compattazione utile come screening; nienteadozioneintegrale.
