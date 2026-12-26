# DEC-DEADLINE-LEAD64 — confronto controllato

La prova con margine48µs ha misurato36683attese,9,357441µs medi,125µs massimo e4sforamenti oltre100µs; nessun anticipo o crash. Progresso del peer2516681, circa0,7% meno del riferimento32µs(2534094): costo o variabilità non separati da una finestra. Non è garanzia hard real-time.

Nel perimetro di delega autonoma dell’utente, provare SOLO margine64µs rispetto48. La scadenza utente resta1ms, il criterio massimo100µs resta invariato; nessun programma viene ripreso prima dell’orario vero. Rimane il controllo della scadenza originale e la stessa breve attesa con interrupt abilitati. Tutti i servizi, capacità, timer e protezioni restano attivi. HelperIRAM e notifica condizionale esclusi; PMruntimeIRAM rimane come nelle prove precedenti.

Costo potenziale: ulteriori16µs attivi per attesa rispetto48, massimo3,2% diun core a1kHz rispetto32µs. È un compromesso di scheduling, non un risparmio CPU gratuito. Contare media, sforamenti e progresso del peer; una prova non basta a quantificare la CPU libera per core. Non adottare automaticamente se il costo riduce il margine necessario alle altre funzioni.

Flag64 defaultOFF, mutualmente esclusivo16/32/48, pairingPostCapture compatibile con le scelte controllate. File CMake e costanteHAL; nessun nuovo dato, task, heap, stack, buffer o protocollo. SDK identico, cap IRAM8192B invariato e verificato includendo codice/letterali/padding. OTA app confermata, prova fisica60s identica con due radioREADY e peer; poi ripetizione e regressioni mirate se utile. Ripristino a627/lead32 o b00/lead48 congelati se non migliora. Caso scrittura flash separato resta aperto, nessuna tolleranza allargata né filtraggio dei picchi.
